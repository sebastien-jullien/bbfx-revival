#include "Assistant.h"
#include "Channel.h"
#include "Service.h"
#include "../SettingsManager.h"
#include "../StudioApp.h"
#include "../commands/CommandManager.h"
#include "../panels/DocumentationPanel.h"
#include "../panels/NodeEditorPanel.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/LeftRunning.h"
#include "../../core/PlainText.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Transport.h"
#include "../../core/UserPaths.h"
#include "../../network/Secret.h"

#include <algorithm>
#include <ctime>
#include <format>
#include <fstream>
#include <iterator>
#include <map>

namespace bbfx::assistant {

namespace fs = std::filesystem;
using nlohmann::json;
using Clock = std::chrono::steady_clock;

static constexpr std::size_t kRetold = 12;                          // messages redits à un fournisseur qui ne les connaît pas
static constexpr std::size_t kRetoldText = 3000;                    // et la part de chacun

static std::string timeNow() {
    const auto at = std::time(nullptr);
    char text[32] = {};
    std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M", std::localtime(&at));
    return text;
}

/// Le début d'un texte, sur une ligne, sans couper une lettre accentuée.
static std::string startOf(const std::string& text, std::size_t most) {
    std::string out;
    for (const char c : text) out += c == '\n' || c == '\r' || c == '\t' ? ' ' : c;
    return out.size() <= most ? out : beginningOf(out, most) + "...";
}

static const AssistantSettings& settings() { return SettingsManager::instance().get().assistant; }

static AssistantChoice choiceOf(const std::string& provider) {
    const auto& choices = settings().choices;
    const auto at = choices.find(provider);
    return at == choices.end() ? AssistantChoice() : at->second;
}

Assistant::Assistant(StudioApp& app, Channel& channel, Tools& tools, fs::path folder)
    : mApp(app), mChannel(channel), mTools(tools), mFolder(std::move(folder)), mConversations(mFolder / "conversations"), mConversation(Conversations::fresh()) {
    mChannel.forbids = [this](const Call& call) { return forbids(call); };
    mChannel.began = [this](const Call& call) { toolBegan(call); };
    mChannel.ended = [this](const Call& call, const Reply& reply) { toolEnded(call, reply); };
    mTools.groupOf = [this](const Call& call) { return groupOf(call); };
    mTools.cards().asked = [this](const Card& card) { cardAsked(card); };
    mTools.cards().answered = [this](const Card& card, Answer given) { cardAnswered(card, given); };
}

Assistant::~Assistant() { close(); }

void Assistant::close() {
    if (mAnswer) stop();
    dropCheck();
    mLeaving.clear();
    mChannel.forbids = {};
    mChannel.began = {};
    mChannel.ended = {};
    mTools.groupOf = {};
    mTools.cards().asked = {};
    mTools.cards().answered = {};
}

// ── Demander ──

bool Assistant::isReady() const {
    if (!trial.empty()) return true;
    const auto& now = settings();
    return now.enabled && !now.provider.empty() && choiceOf(now.provider).checked;
}

void Assistant::ask(const std::string& text) {
    if (text.empty()) return;
    if (mAnswer) {
        mQueue.push_back(text);
        return;
    }
    if (isReady()) send(text);
}

void Assistant::forgetWaiting(std::size_t index) {
    if (index < mQueue.size()) mQueue.erase(mQueue.begin() + static_cast<std::ptrdiff_t>(index));
}

static fs::path bridgeOf() { return UserPaths::programDir() / fs::path("bbfx-mcp").replace_extension(UserPaths::programFile().extension()); }

std::pair<std::string, std::vector<std::string>> Assistant::bridgeFor(const Channel& channel) {
    return {bridgeOf().string(), {"--channel", channel.file().string(), "--docs", DocumentationPanel::folder().string()}};
}

void Assistant::dropCalls() {
    if (mDropped) *std::exchange(mDropped, nullptr) = true;
}

std::unique_ptr<Answering> Assistant::start(const std::string& provider, Question question) {
    dropCalls();
    mDropped = std::make_shared<bool>(false);
    if (provider == kTrial) {
        auto steps = std::move(trial.front());
        trial.pop_front();
        trialHeard.clear();
        return askTrial(std::move(steps), "trial-" + question.conversation, toolsFor(question.conversation, kTrial), &trialHeard);
    }
    const auto choice = question.conversation == mCheckConversation ? mCheckedChoice : choiceOf(provider);
    question.program = choice.program;
    question.model = choice.model;
    question.effort = choice.effort;
    question.workspace = mFolder / "workspace";
    question.bridge = bridgeOf();
    question.channel = mChannel.ownFile();
    question.docs = DocumentationPanel::folder();
    question.guide = guide();
    if (provider != kService) return askProgram(provider, std::move(question));
    const bool checking = question.conversation == mCheckConversation;
    const auto tools = toolsFor(question.conversation, kService);
    const auto key = checking ? mCheckedKey : serviceKey.empty() ? secret::unlock(settings().key) : serviceKey;
    return askService({checking ? mCheckedAddress : settings().address, key, mChannel.pictures()}, std::move(question), tools);
}

/// Un fournisseur dont BBFx tient l'échange demande ses outils par le même chemin que les autres, sans le réseau.
CallTool Assistant::toolsFor(const std::string& conversation, const char* client) {
    return [this, conversation, client, dropped = mDropped](const std::string& name, const json& args, std::function<void(Reply)> then) {
        Call call;
        call.conversation = conversation;
        call.client = client;
        call.name = name;
        call.args = args;
        call.answer = std::move(then);
        call.dropped = dropped;
        mChannel.submit(std::move(call));
    };
}

void Assistant::send(const std::string& text) {
    mHold = false;
    mProvider = trial.empty() ? settings().provider : kTrial;
    // Ce que le fournisseur doit savoir se lit avant que la question n'entre dans la conversation.
    Question question;
    question.text = contextFor(mProvider) + text;
    question.conversation = mConversation.id;
    // Un service en ligne ne retient rien : la conversation lui est redite à chaque fois.
    if (const auto session = mConversation.sessions.find(mProvider); session != mConversation.sessions.end()) question.session = session->second;
    mResumed = !question.session.empty();
    mSent = question.text;
    if (mConversation.title.empty()) mConversation.title = startOf(text, 60);
    Message mine;
    mine.mine = true;
    mine.at = timeNow();
    mine.pieces.push_back({Piece::Kind::Text, text, {}, {}});
    mConversation.messages.push_back(std::move(mine));
    Message reply;
    reply.at = timeNow();
    reply.provider = mProvider;
    reply.model = choiceOf(mProvider).model;
    reply.group = "answer-" + mConversation.id + "-" + std::to_string(mConversation.messages.size());
    mGroup = reply.group;
    mGroupTitle = trWith("Assistant: {}", startOf(text, 40));
    mConversation.messages.push_back(std::move(reply));
    mCalls = 0;
    mElapsed = 0.0;
    mLast = Clock::now();
    mAnswer = start(mProvider, std::move(question));
    mConversations.save(mConversation);
    ++mVersion;
}

void Assistant::stop() {
    mQueue.clear();
    if (!mCheckConversation.empty()) return forgetCheck();
    if (!mAnswer) return;
    mAnswer->stop();
    finish(tr("You stopped this answer."), false);
}

void Assistant::update() {
    std::erase_if(mLeaving, [](const auto& one) { one->read(); return one->over(); });
    if (mLocalCheck.valid() && isOver(mLocalCheck)) {
        mChecking->steps = mLocalCheck.get();
        const bool sound = std::none_of(mChecking->steps.begin(), mChecking->steps.end(), [](const Check& one) { return one.state == Check::State::Bad; });
        if (!sound) mChecking->over = true;
        else if (!mChannel.open()) {
            mChecking->steps.push_back({Check::State::Bad, tr("BBFx could not open its link with the assistant")});
            mChecking->over = true;
        } else {
            Question question;
            question.conversation = mCheckConversation;
            question.text = "This is a test of the link with BBFx. Call the tool \"state\" once, then answer with one short sentence that says how many nodes the graph has.";
            mCheckTool = false;
            mCheckSaid.clear();
            mElapsed = 0.0;
            mLast = Clock::now();
            mAnswer = start(mChecking->provider, std::move(question));
        }
    }
    if (!mAnswer) {
        if (!mHold && !mQueue.empty() && isReady()) {
            const auto next = std::move(mQueue.front());
            mQueue.pop_front();
            send(next);
        }
        return;
    }
    // Le temps passé devant une carte est celui de l'utilisateur.
    const auto cards = mTools.cards().list();
    const bool asking = std::any_of(cards.begin(), cards.end(), [&](const Card* one) { return one->conversation == mConversation.id; });
    const auto now = Clock::now();
    if (!asking) mElapsed += std::chrono::duration<double>(now - mLast).count();
    mLast = now;
    auto signals = mAnswer->read();
    if (!mCheckConversation.empty()) return hearCheck(std::move(signals));
    hear(std::move(signals));
    if (mAnswer && mElapsed > settings().minutes * 60.0) {
        mAnswer->stop();
        finish(trWith("BBFx stopped this answer after {} minutes. Ask it to go on, or allow more time in Settings, Assistant.", settings().minutes), false);
    }
}

void Assistant::hear(std::vector<Signal> signals) {
    for (auto& one : signals) {
        auto& pieces = answer().pieces;
        switch (one.kind) {
            case Signal::Kind::Session: mConversation.sessions[mProvider] = one.text; break;
            case Signal::Kind::Block:
                if (!pieces.empty() && pieces.back().kind == Piece::Kind::Text && !pieces.back().text.empty()) pieces.push_back({});
                break;
            case Signal::Kind::Text:
                if (pieces.empty() || pieces.back().kind != Piece::Kind::Text) pieces.push_back({});
                pieces.back().text += one.text;
                break;
            case Signal::Kind::Note: pieces.push_back({Piece::Kind::Note, one.text, {}, {}}); break;
            case Signal::Kind::Tokens: answer().sent += one.sent, answer().received += one.received; break;
            case Signal::Kind::Done: return finish({}, false);
            case Signal::Kind::Error: {
                // Une session que le fournisseur a oubliée : on recommence en lui redisant la conversation.
                const bool forgotten = answer().text().empty() && mResumed
                    && (one.text.find("ession") != std::string::npos || one.text.find("onversation") != std::string::npos) && one.text.find("ound") != std::string::npos;
                if (forgotten) {
                    mConversation.sessions.erase(mProvider);
                    mConversation.known.erase(mProvider);
                    mConversation.messages.pop_back();
                    const auto question = answer().text();
                    mConversation.messages.pop_back();
                    mLeaving.push_back(std::move(mAnswer));
                    return send(question);
                }
                const auto trouble = explained(mProvider, one.text);
                return finish(trouble.text, trouble.kind == Trouble::Kind::Quota);
            }
        }
    }
}

void Assistant::finish(const std::string& trouble, bool quota) {
    auto& last = answer();
    std::erase_if(last.pieces, [](const Piece& one) { return one.kind == Piece::Kind::Text && one.text.empty(); });
    last.trouble = trouble;
    last.quota = quota;
    mHold = !trouble.empty();
    if (mAnswer) mLeaving.push_back(std::move(mAnswer));
    mAnswer.reset();
    mTools.cards().refuseAll(mConversation.id);
    dropCalls();
    for (auto& one : last.pieces)
        if (one.state == Piece::State::Running) one.state = Piece::State::Bad;
    // Il connaît la conversation jusqu'ici, sauf si elle s'est mal finie : on la lui redira.
    if (trouble.empty() && mConversation.sessions.contains(mProvider)) mConversation.known[mProvider] = mConversation.messages.size();
    mConversations.save(mConversation);
    ++mVersion;
}

// ── Ce qui part avec une question ──

std::string Assistant::guide() const {
    std::ifstream in(UserPaths::programDir() / "resources" / "assistant" / "guide.md", std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

std::string Assistant::contextFor(const std::string& provider) const {
    std::string out = "[Given by BBFx, not written by the user]\n";
    const auto& path = mApp.getProjectPath();
    out += "Interface in " + std::string(Language::instance().code() == "fr" ? "French" : "English") + ". Project: " + (path.empty() ? "not saved yet" : "\"" + fs::path(path).stem().string() + "\"") + ", "
         + std::to_string(Animator::instance()->getVisibleNodeNames().size()) + " nodes. Mode: " + (mApp.isPerformanceMode() ? "Performance, a show may be running" : "design") + ". ";
    if (const auto* clock = RootTimeNode::instance()) out += std::string(Transport::instance().isPaused() ? "Paused" : "Playing") + " at " + barText(clock->getExactBeat()) + ".";
    out += '\n';
    if (const auto& chosen = mApp.getNodeEditorPanel()->getSelectedNodeNames(); !chosen.empty()) {
        out += "Selected node:";
        for (const auto& name : chosen)
            if (const auto* node = Animator::instance()->getRegisteredNode(name)) out += " \"" + name + "\" (" + node->getTypeName() + ")";
        out += '\n';
    }
    if (const auto& panel = mApp.getActivePanel(); !panel.empty()) out += "Panel the user was in: " + panel + "\n";
    if (const auto problems = findProblems(mApp).size()) out += std::to_string(problems) + " problems in the project: the tool problems lists them.\n";
    // Ce qu'il n'a pas vu : une conversation commencée avec un autre, ou reprise après une panne.
    const auto known = mConversation.known.find(provider);
    std::size_t from = known == mConversation.known.end() ? 0 : known->second;
    const auto count = mConversation.messages.size();
    if (count > from + kRetold) from = count - kRetold;
    std::string earlier;
    for (std::size_t i = from; i < count; ++i) {
        const auto& message = mConversation.messages[i];
        if (const auto text = message.text(); !text.empty()) earlier += std::string(message.mine ? "User: " : "You: ") + (text.size() > kRetoldText ? startOf(text, kRetoldText) : text) + "\n";
    }
    if (!earlier.empty()) out += "Earlier in this conversation:\n" + earlier;
    return out + "[End]\n\n";
}

// ── Les outils appelés ──

std::optional<Reply> Assistant::forbids(const Call& call) {
    if (call.conversation.empty()) {
        if (settings().otherPrograms) return std::nullopt;
        return Reply::refused("closed", "BBFx does not let other programs in: the user can allow them in Settings, Assistant.");
    }
    if (!mCheckConversation.empty() && call.conversation == mCheckConversation) {
        if (call.name == "state") return std::nullopt;
        return Reply::refused("closed", "Only the tool state answers during the test.");
    }
    if (!mAnswer || call.conversation != mConversation.id) return Reply::refused("closed", "This answer is over.");
    if (++mCalls > settings().calls) return Reply::refused("limit", std::format("This answer has used its {} tools. Conclude now with what you know, and say what is left to do.", settings().calls));
    return std::nullopt;
}

std::optional<Tools::Group> Assistant::groupOf(const Call& call) const {
    if (!mAnswer || call.conversation != mConversation.id) return std::nullopt;
    return Tools::Group{mGroup, mGroupTitle};
}

/// Un appel tel qu'on le déplie dans la conversation.
static std::string detailOf(const Call& call) { return call.name + (call.args.empty() ? std::string() : " " + call.args.dump(1, ' ', false, json::error_handler_t::replace)); }

void Assistant::toolBegan(const Call& call) {
    if (!mAnswer || call.conversation != mConversation.id) return;
    answer().pieces.push_back({Piece::Kind::Tool, saidOf(call.name, call.args), call.name, detailOf(call), Piece::State::Running});
}

void Assistant::toolEnded(const Call& call, const Reply& reply) {
    if (!mCheckConversation.empty() && call.conversation == mCheckConversation) mCheckTool = mCheckTool || reply.ok;
    if (!mAnswer || call.conversation != mConversation.id) return;
    auto& pieces = answer().pieces;
    const auto detail = detailOf(call);
    auto at = std::find_if(pieces.rbegin(), pieces.rend(), [&](const Piece& one) { return one.kind == Piece::Kind::Tool && one.state == Piece::State::Running && one.detail == detail; });
    if (at == pieces.rend()) {                  // refusé avant de commencer
        pieces.push_back({Piece::Kind::Tool, saidOf(call.name, call.args), call.name, detail, Piece::State::Bad});
        at = pieces.rbegin();
    }
    at->state = reply.ok ? Piece::State::Good : Piece::State::Bad;
    if (!reply.said.empty()) at->text = reply.said;
    at->detail += "\n\n" + reply.text;
}

void Assistant::cardAsked(const Card& card) {
    if (!mAnswer || card.conversation != mConversation.id) return;
    answer().pieces.push_back({Piece::Kind::Card, card.title, std::to_string(card.id), {}, Piece::State::Running});
}

void Assistant::cardAnswered(const Card& card, Answer given) {
    if (card.conversation != mConversation.id || mConversation.isEmpty()) return;
    for (auto& one : answer().pieces)
        if (one.kind == Piece::Kind::Card && one.name == std::to_string(card.id)) {
            one.state = given == Answer::Accepted ? Piece::State::Good : Piece::State::Bad;
            one.name.clear();
        }
}

std::string saidOf(const std::string& tool, const json& args) {
    const auto word = [&](const char* name) { const auto at = args.is_object() ? args.find(name) : args.end(); return args.is_object() && at != args.end() && at->is_string() ? at->get<std::string>() : std::string(); };
    if (tool == "state") return tr("read the state of the project");
    if (tool == "nodes") return tr("read the graph");
    if (tool == "node") return trWith("read the settings of {}", word("node"));
    if (tool == "picture") return tr("looked at the picture");
    if (tool == "measure" || tool == "performance") return tr("measured the picture");
    if (tool == "problems") return tr("looked for problems");
    if (tool == "music") return tr("read the track");
    if (tool == "score") return tr("read the score");
    if (tool == "controllers" || tool == "outputs") return tr("looked at the devices");
    if (tool == "node_type") return trWith("read what {} does", Language::instance().nodeName(word("type")));
    if (tool == "doc_read") return tr("read the documentation");
    if (tool == "light_rig") return tr("looked at the lamps");
    if (tool == "light_library" && !word("lamp").empty()) return trWith("read the sheet of {}", word("lamp"));
    if (tool.starts_with("find_") || tool == "doc_search" || tool == "light_library") {
        const auto text = word("text");
        return text.empty() ? std::string(tr("looked in the library")) : trWith("searched for {}", text);
    }
    // Les autres disent eux-mêmes ce qu'ils ont fait. Avant, ou après un refus : ce qu'ils voulaient faire.
    static const std::map<std::string, std::pair<const char*, const char*>> kWanted = {
        {"build", {trLater("create and link nodes"), nullptr}}, {"set", {trLater("change {}"), "node"}}, {"link", {trLater("link nodes"), nullptr}},
        {"unlink", {trLater("unlink nodes"), nullptr}}, {"remove", {trLater("remove nodes"), nullptr}}, {"rename", {trLater("rename {}"), "node"}},
        {"add_content", {trLater("add {}"), "name"}}, {"react", {trLater("make a setting react"), nullptr}}, {"look", {trLater("change the look of the image"), nullptr}},
        {"image_effects", {trLater("change the image effects"), nullptr}}, {"camera", {trLater("move the camera"), nullptr}}, {"edit_score", {trLater("change the score"), nullptr}},
        {"undo_answer", {trLater("undo this answer"), nullptr}}, {"bind_control", {trLater("bind a control"), nullptr}}, {"learn_control", {trLater("bind a control"), nullptr}},
        {"transport", {trLater("play or pause"), nullptr}}, {"go_to_scene", {trLater("change scene"), nullptr}}, {"trigger", {trLater("press a pad"), nullptr}},
        {"open", {trLater("open a panel or a page"), nullptr}}, {"show_me", {trLater("show {}"), "label"}}, {"set_output", {trLater("change an output"), nullptr}},
        {"live_camera", {trLater("turn the camera on or off"), nullptr}},
        {"light_place", {trLater("add {}"), "name"}}, {"light_address", {trLater("change the addresses of the lamps"), nullptr}}, {"light_layer", {trLater("put a pattern or a picture on the lamps"), nullptr}},
        {"light_look", {trLater("keep or change a look"), nullptr}}, {"light_desk", {trLater("change the lights"), nullptr}}, {"set_zone", {trLater("change a zone"), nullptr}}, {"open_project", {trLater("open a project"), nullptr}}, {"save_project", {trLater("save the project"), nullptr}},
        {"export_film", {trLater("export a film"), nullptr}}, {"write_script", {trLater("write the code of {}"), "node"}}, {"write_scene", {trLater("write the scene {}"), "name"}}};
    if (const auto at = kWanted.find(tool); at != kWanted.end()) return at->second.second ? trWith(at->second.first, word(at->second.second)) : std::string(tr(at->second.first));
    return trWith("used the tool {}", tool);
}

// ── Conversations ──

void Assistant::startNew() {
    if (mAnswer) stop();
    mQueue.clear();                             // ces questions appartenaient à l'autre conversation
    if (!mConversation.isEmpty()) mConversation = Conversations::fresh();
    ++mVersion;
}

bool Assistant::open(const std::string& id) {
    if (id == mConversation.id) return true;
    auto one = mConversations.read(id);
    if (!one) return false;
    if (mAnswer) stop();
    mQueue.clear();
    mConversation = std::move(*one);
    ++mVersion;
    return true;
}

void Assistant::rename(const std::string& id, const std::string& title) {
    if (title.empty()) return;
    if (id == mConversation.id) mConversation.title = title, mConversations.save(mConversation, false);
    else if (auto one = mConversations.read(id)) one->title = title, mConversations.save(*one, false);
    ++mVersion;
}

void Assistant::pin(const std::string& id, bool on) {
    if (id == mConversation.id) mConversation.pinned = on, mConversations.save(mConversation, false);
    else if (auto one = mConversations.read(id)) one->pinned = on, mConversations.save(*one, false);
    ++mVersion;
}

void Assistant::remove(const std::string& id) {
    if (id == mConversation.id) {
        if (mAnswer) stop();
        mQueue.clear();
        mConversation = Conversations::fresh();
    }
    mConversations.remove(id);
    ++mVersion;
}

fs::path Assistant::save(const std::string& id) {
    const auto one = id == mConversation.id ? std::optional(mConversation) : mConversations.read(id);
    if (!one) return {};
    const auto file = UserPaths::datedFile(UserPaths::documentsDir("Assistant"), ".md");
    std::ofstream out(file, std::ios::binary);
    out << Conversations::markdown(*one);
    return out ? file : fs::path();
}

void Assistant::undo(const std::string& group) {
    if (!isAnswering()) CommandManager::instance().undoGroup(group);
}

Assistant::Situation Assistant::situation() const {
    const auto nodes = Animator::instance()->getVisibleNodeNames().size();
    if (!findProblems(mApp).empty()) return Situation::Trouble;
    if (!mApp.getNodeEditorPanel()->getSelectedNodeName().empty()) return Situation::Chosen;
    return nodes == 0 ? Situation::Empty : Situation::Project;
}

std::vector<std::string> Assistant::starters() const {
    switch (situation()) {
        case Situation::Trouble: return {tr("What is wrong in my project?"), tr("Repair what you can, and tell me the rest"), tr("Explain this error to me")};
        case Situation::Chosen: {
            const auto name = mApp.getNodeEditorPanel()->getSelectedNodeName();
            return {trWith("What is {} for?", name), trWith("Make {} react to the music", name), trWith("What can I connect to {}?", name)};
        }
        case Situation::Empty: return {tr("Make me a first scene that moves with the music"), tr("Show me what BBFx can do"), tr("How do I connect my MIDI controller?")};
        case Situation::Project: break;
    }
    return {tr("Look at the picture: what would make it better?"), tr("Add something that reacts to the bass"), tr("How do I make a video of this?")};
}

// ── Fournisseurs ──

std::string Assistant::otherProvider() const {
    for (const char* one : {kCodex, kClaude, kService})
        if (one != settings().provider && choiceOf(one).checked) return one;
    return {};
}

void Assistant::continueWith(const std::string& provider) {
    if (mAnswer || mConversation.isEmpty()) return;
    auto all = SettingsManager::instance().get();
    all.assistant.provider = provider;
    SettingsManager::instance().set(all);
    SettingsManager::instance().save();
    // La dernière question, et la réponse qui n'est pas venue, laissent la place à la nouvelle.
    while (!mConversation.isEmpty() && !answer().mine) mConversation.messages.pop_back();
    if (mConversation.isEmpty()) return;
    const auto text = answer().text();
    mConversation.messages.pop_back();
    send(text);
}

void Assistant::check(const std::string& provider, const AssistantChoice& choice, const std::string& address, std::optional<std::string> key) {
    if (isAnswering()) stop();
    dropCheck();
    mChecking = Checking{provider, {}, false, false};
    mCheckedChoice = choice;
    mCheckedAddress = address;
    mCheckedKey = key ? *key : serviceKey.empty() ? secret::unlock(settings().key) : serviceKey;
    mCheckConversation = "check-" + Conversations::fresh().id;
    mLocalCheck = std::async(std::launch::async, [provider, program = choice.program] { return checkProgram(provider, program); });
}

void Assistant::forgetCheck() {
    const bool asking = !mCheckConversation.empty();
    dropCheck();
    if (asking) mApp.applyChannel();                            // la boucle se referme si rien d'autre ne la demande
}

void Assistant::dropCheck() {
    leaveRunning(mLocalCheck);
    if (!mCheckConversation.empty() && mAnswer) {
        dropCalls();
        mAnswer->stop();
        mLeaving.push_back(std::move(mAnswer));
        mAnswer.reset();
    }
    mCheckConversation.clear();
    mChecking.reset();
}

void Assistant::hearCheck(std::vector<Signal> signals) {
    using State = Check::State;
    const auto end = [&](Check step, bool passed) {
        mChecking->steps.push_back(std::move(step));
        mChecking->over = true;
        mChecking->passed = passed;
        dropCalls();
        mAnswer->stop();
        mLeaving.push_back(std::move(mAnswer));
        mAnswer.reset();
        mCheckConversation.clear();
        mApp.applyChannel();                    // la boucle se referme si rien d'autre ne la demande
    };
    for (const auto& one : signals) {
        if (one.kind == Signal::Kind::Text) mCheckSaid += one.text;
        else if (one.kind == Signal::Kind::Error) return end({State::Bad, explained(mChecking->provider, one.text).text}, false);
        else if (one.kind == Signal::Kind::Done) {
            if (!mCheckTool) return end({State::Bad, trWith("It answers, but does not reach BBFx: {}", startOf(mCheckSaid, 200))}, false);
            return end({State::Good, trWith("It answered in {} seconds: {}", std::format("{:.0f}", mElapsed), startOf(mCheckSaid, 200))}, true);
        }
    }
    if (mElapsed > 120.0) end({State::Bad, tr("No answer after two minutes: try again later.")}, false);
}

} // namespace bbfx::assistant
