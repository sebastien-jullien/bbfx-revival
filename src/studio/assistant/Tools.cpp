#include "Tools.h"
#include "Documentation.h"
#include "Pointer.h"
#include "../StudioApp.h"
#include "../nodes/LiveCameraNode.h"
#include "../panels/DocumentationPanel.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../core/PortRef.h"
#include "../../core/Score.h"
#include "../../input/InputManager.h"
#include "../../light/Desk.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../video/Cameras.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <set>

namespace bbfx::assistant {

using nlohmann::json;

Tools::Tools(StudioApp& app, sol::state& lua, Channel& channel) : mApp(app), mLua(lua), mChannel(channel), mPointer(std::make_unique<Pointer>()) {
    addSeeing(mWorks);
    addFinding(mWorks);
    addBuilding(mWorks);
    addPlaying(mWorks);
    addFiling(mWorks);
    addLighting(mWorks);
}

Tools::~Tools() = default;

const Documentation& Tools::documentation() {
    if (!mDocumentation) mDocumentation = std::make_unique<Documentation>(DocumentationPanel::folder());
    return *mDocumentation;
}

// ── Passer un appel ──

/// Une faute dans un outil est une réponse, pas un arrêt.
template <class Do>
static Outcome guarded(Do&& act) {
    try {
        return act();
    } catch (const std::exception& e) {
        return Reply::refused("invalid", e.what());
    }
}

/// Un travail qui ajoute une caméra ne l'allume pas : elle attend sa carte, et le modèle l'apprend.
template <class Do>
static Outcome watchingCameras(StudioApp& app, Do&& act) {
    const auto count = [] { return Animator::instance()->nodesOf<LiveCameraNode>().size(); };
    const auto before = count();
    auto outcome = guarded(act);
    if (count() <= before || Cameras::instance().isAllowed()) return outcome;
    app.getCameraConsent().leaveToCard();
    const auto told = [](Reply& reply) {
        if (reply.ok) reply.text += "\nThe camera stays off and a film plays in its place. To film for real, call live_camera with on = true: the user approves it.";
    };
    if (auto* reply = std::get_if<Reply>(&outcome.is)) told(*reply);
    else if (auto* later = std::get_if<Later>(&outcome.is))
        return Later([later = std::move(*later), told]() mutable {
            auto reply = later();
            if (reply) told(*reply);
            return reply;
        });
    return outcome;
}

Tools::Group Tools::groupFor(const Call& call) {
    if (!call.conversation.empty() && groupOf)
        if (auto group = groupOf(call)) return *group;
    // Un autre programme n'a pas de « réponse » : chacun de ses appels s'annule à part.
    const auto who = call.client.empty() ? std::string(tr("Another program")) : call.client;
    return {"call-" + std::to_string(++mCalls), who + ": " + call.name};
}

std::string Tools::busy(const Tool& tool) const {
    if (tool.nature == Nature::Read) return {};
    if (mApp.getExporter().isExporting()) return "A film is being exported: nothing can change until it ends. Reading still works.";
    if (mApp.isAskingToLeave()) return "BBFx is asking the user whether to save the project. Wait for the answer.";
    return {};
}

void Tools::run(Call call) {
    if (auto why = busy(*call.tool); !why.empty()) return call.answer(Reply::refused("busy", std::move(why)));
    const auto& work = mWorks.at(call.name);
    const auto nature = call.tool->nature;
    auto group = nature == Nature::Read ? Group{} : groupFor(call);
    const auto act = [this, &work](const Call& asked) {
        const Desk desk{mApp, mLua, *this, asked};
        return work.run(desk, asked.args);
    };
    // Des gens peuvent être sous de vraies lampes, et n'importe quel nœud peut en conduire une : une image, un lien, une scène.
    // Le réglage n'y change rien. Seul le noir va tout de suite, il ne met personne en danger.
    const bool real = light::Desk::instance().isSending() && !(call.name == "light_desk" && call.args == nlohmann::json{{"blackout", true}});
    if ((nature == Nature::Build || nature == Nature::Play) && work.tell && (real || (asksWhilePlaying && mApp.isPerformanceMode()))) {
        const Desk desk{mApp, mLua, *this, call};
        Told told;
        try { told = work.tell(desk, call.args); }
        catch (const std::exception& e) { return call.answer(Reply::refused("invalid", e.what())); }
        if (!told.title.empty()) {
            Request request{std::move(told.title), std::move(told.lines), {}, {}, tr("Do it"), {}};
            if (real) request.lines.push_back(tr("The real lamps are on, and may change too"));
            request.act = [act, call] { return act(call); };
            return ask(std::move(call), std::move(group), std::move(request));
        }
    }
    Outcome outcome = [&] {
        const CommandManager::Grouping scope(group.key, group.title);
        return watchingCameras(mApp, [&] { return act(call); });
    }();
    settle(std::move(call), std::move(group), std::move(outcome));
}

void Tools::settle(Call call, Group group, Outcome outcome) {
    if (auto* reply = std::get_if<Reply>(&outcome.is)) {
        // Tout geste entré dans l'historique se défait, quelle que soit la sorte d'outil.
        if (reply->ok && call.conversation.empty() && !group.key.empty() && CommandManager::instance().placeOf(group.key) == CommandManager::Place::Top)
            mKeys[call.client].push_back(group.key);
        call.answer(std::move(*reply));
    } else if (auto* later = std::get_if<Later>(&outcome.is)) {
        mRunning.push_back({std::move(call), std::move(group), std::move(*later)});
    } else {
        ask(std::move(call), std::move(group), std::move(std::get<Request>(outcome.is)));
    }
}

void Tools::ask(Call call, Group group, Request request) {
    Card card;
    card.conversation = call.conversation;
    card.client = call.client;
    card.title = std::move(request.title);
    card.lines = std::move(request.lines);
    card.note = std::move(request.note);
    card.code = std::move(request.code);
    card.accept = request.accept.empty() ? std::string(tr("Accept")) : std::move(request.accept);
    call.waiting();
    const auto dropped = call.dropped;
    // La réponse arrive pendant le dessin de l'interface : le travail attend la fin de l'image.
    mCards.ask(std::move(card), dropped, [this, call = std::move(call), group = std::move(group), act = std::move(request.act)](Answer given) {
        if (given == Answer::Accepted) mAccepted.push_back({call, group, act});
        else if (given == Answer::Refused) call.answer(Reply::refused("refused", "The user refused. Do not ask for the same thing again: ask what they would rather have."));
        else call.answer(Reply::refused("expired", "The user did not answer the card in time."));
    });
}

void Tools::update() {
    followControllers();
    mCards.update();
    for (auto& one : std::exchange(mAccepted, {})) {
        if (*one.call.dropped) continue;
        if (auto why = busy(*one.call.tool); !why.empty()) {
            one.call.answer(Reply::refused("busy", std::move(why)));
            continue;
        }
        Outcome outcome = [&] {
            const CommandManager::Grouping scope(one.group.key, one.group.title);
            return watchingCameras(mApp, one.act);
        }();
        settle(std::move(one.call), std::move(one.group), std::move(outcome));
    }
    for (auto& one : std::exchange(mRunning, {})) {
        if (*one.call.dropped) continue;
        std::optional<Reply> reply;
        {
            const CommandManager::Grouping scope(one.group.key, one.group.title);
            try { reply = one.later(); }
            catch (const std::exception& e) { reply = Reply::refused("invalid", e.what()); }
        }
        if (reply) settle(std::move(one.call), std::move(one.group), std::move(*reply));
        else mRunning.push_back(std::move(one));
    }
    mPhotographer.update();
}

void Tools::draw() { mPointer->draw(mApp.getTestEngine()); }

void Tools::release() {
    mRunning.clear();
    mAccepted.clear();
    mPhotographer.release();
}

Tools::Undone Tools::undoLast(const Call& call) {
    auto& commands = CommandManager::instance();
    const auto undo = [&](const std::string& key) {
        const auto place = commands.placeOf(key);
        if (place == CommandManager::Place::Nowhere) return Undone::Nothing;
        if (!commands.undoGroup(key)) return Undone::Covered;
        return commands.placeOf(key) == CommandManager::Place::Nowhere ? Undone::Yes : Undone::Part;     // l'utilisateur a agi pendant la réponse
    };
    if (!call.conversation.empty() && groupOf)
        if (const auto group = groupOf(call)) return undo(group->key);
    auto& keys = mKeys[call.client];
    while (!keys.empty()) {
        const auto done = undo(keys.back());
        if (done == Undone::Covered) return done;
        keys.pop_back();
        if (done == Undone::Yes || done == Undone::Part) return done;
    }
    return Undone::Nothing;
}

void Tools::followControllers() {
    if (const auto* devices = MidiDeviceManager::instance())
        for (const auto& message : devices->messages()) {
            const auto channel = message.channel();
            if (message.type() == MidiMessage::ControlChange) mMoved = {std::format("midi_cc {} on channel {}, value {}", message.data1, channel, message.data2), std::chrono::steady_clock::now()};
            else if (message.isNoteOn()) mMoved = {std::format("midi_note {} on channel {}, strength {}", message.data1, channel, message.data2), std::chrono::steady_clock::now()};
        }
    auto* input = InputManager::instance();
    if (!input || input->getJoystick().getCount() == 0) return mGamepad.clear();
    const auto& gamepad = input->getJoystick();
    const auto& controls = gamepadControls();
    const bool first = mGamepad.size() != controls.size();
    mGamepad.resize(controls.size());
    for (std::size_t i = 0; i < controls.size(); ++i) {
        const float now = controls[i].button ? (gamepad.isButtonDown(0, controls[i].id) ? 1.0f : 0.0f) : gamepad.getAxisValue(0, controls[i].id);
        if (!first && std::abs(now) > 0.5f && std::abs(mGamepad[i]) <= 0.5f) mMoved = {std::string("gamepad ") + controls[i].name, std::chrono::steady_clock::now()};
        mGamepad[i] = now;
    }
}

// ── Aides communes ──

std::string shortNumber(double value) { return std::format("{:.4g}", std::abs(value) < 1e-6 ? 0.0 : value); }

std::string barText(double beat) {
    const double at = std::max(0.0, beat) + 1e-6;
    const auto bar = static_cast<long long>(at / Score::kBeatsPerBar);
    return std::format("bar {}, beat {}", bar + 1, static_cast<int>(at - static_cast<double>(bar) * Score::kBeatsPerBar) + 1);
}

void addLine(std::string& text, const std::string& line) { text += line + '\n'; }

std::string joined(const std::vector<std::string>& words, const char* between) {
    std::string out;
    for (const auto& word : words) out += (out.empty() ? "" : between) + word;
    return out;
}

static std::string lowered(const std::string& text) {
    std::string out = withoutAccents(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

/// Lettres à changer pour passer d'un mot à l'autre.
static std::size_t distance(const std::string& a, const std::string& b) {
    std::vector<std::size_t> row(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) row[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        std::size_t before = std::exchange(row[0], i);
        for (std::size_t j = 1; j <= b.size(); ++j)
            before = std::exchange(row[j], std::min({row[j] + 1, row[j - 1] + 1, before + (a[i - 1] == b[j - 1] ? 0 : 1)}));
    }
    return row[b.size()];
}

std::string unknownName(const std::string& what, const std::string& wanted, const std::vector<std::string>& known) {
    std::vector<std::pair<std::size_t, std::string>> close;
    const auto asked = lowered(wanted);
    for (const auto& name : known) {
        const auto one = lowered(name);
        const bool inside = !asked.empty() && (one.find(asked) != std::string::npos || asked.find(one) != std::string::npos);
        const auto away = inside ? 0 : distance(asked, one);
        if (inside || away <= std::max<std::size_t>(2, asked.size() / 3)) close.emplace_back(away, name);
    }
    std::stable_sort(close.begin(), close.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::string> names;
    for (std::size_t i = 0; i < close.size() && i < 8; ++i) names.push_back('"' + close[i].second + '"');
    if (names.empty())
        for (std::size_t i = 0; i < known.size() && i < 24; ++i) names.push_back('"' + known[i] + '"');
    if (names.empty()) return what + " \"" + wanted + "\", and there is none to choose from.";
    return what + " \"" + wanted + "\"; " + (close.empty() ? "there are: " : "close names: ") + joined(names) + ".";
}

AnimationNode& nodeNamed(const std::string& name) {
    auto* animator = Animator::instance();
    auto* node = Animator::isInternal(name) ? nullptr : animator->getRegisteredNode(name);
    if (!node) throw std::invalid_argument(unknownName("No node is called", name, animator->getVisibleNodeNames()));
    return *node;
}

/// Sépare « nœud.port » : le plus long nom de nœud qui existe l'emporte, car un nom peut contenir des points.
static PortRef placeNamed(const std::string& place, bool input) {
    auto* animator = Animator::instance();
    std::optional<PortRef> found;
    for (auto dot = place.find('.'); dot != std::string::npos; dot = place.find('.', dot + 1)) {
        PortRef one{place.substr(0, dot), place.substr(dot + 1)};
        const auto* node = Animator::isInternal(one.node) ? nullptr : animator->getRegisteredNode(one.node);
        if (!node) continue;
        const auto& ports = input ? node->getInputs() : node->getOutputs();
        if (ports.contains(one.port)) return one;
        found = std::move(one);
    }
    const std::string kind = input ? "input" : "output";
    if (!found) {
        const auto dot = place.rfind('.');
        if (dot == std::string::npos) throw std::invalid_argument("\"" + place + "\": \"node." + kind + "\" is expected.");
        throw std::invalid_argument(unknownName("No node is called", place.substr(0, place.find('.')), animator->getVisibleNodeNames()));
    }
    std::vector<std::string> names;
    const auto* node = animator->getRegisteredNode(found->node);
    for (const auto& [name, port] : input ? node->getInputs() : node->getOutputs()) names.push_back(name);
    throw std::invalid_argument(unknownName("\"" + found->node + "\" (" + node->getTypeName() + ") has no " + kind + " called", found->port, names));
}

PortRef inputNamed(const std::string& place) { return placeNamed(place, true); }
PortRef outputNamed(const std::string& place) { return placeNamed(place, false); }

std::vector<PortRef> inputsNamed(const std::string& place) {
    for (auto dot = place.find('.'); dot != std::string::npos; dot = place.find('.', dot + 1)) {
        const auto name = place.substr(0, dot), port = place.substr(dot + 1);
        const auto* node = Animator::isInternal(name) ? nullptr : Animator::instance()->getRegisteredNode(name);
        if (!node || node->getInputs().contains(port)) continue;
        for (const std::string_view parts : {"xyz", "rgb"}) {
            std::vector<PortRef> all;
            for (const char part : parts)
                if (auto one = port + '.' + part; node->getInputs().contains(one)) all.push_back({name, std::move(one)});
            if (all.size() == parts.size()) return all;
        }
    }
    return {inputNamed(place)};
}

std::string valueText(const ParamDef& param) {
    const auto list = [](const float* values, int count) {
        std::string out = "[";
        for (int i = 0; i < count; ++i) out += (i ? ", " : "") + shortNumber(values[i]);
        return out + "]";
    };
    switch (param.type) {
        case ParamType::FLOAT: return shortNumber(param.floatVal);
        case ParamType::INT:   return std::to_string(param.intVal);
        case ParamType::BOOL:  return param.boolVal ? "true" : "false";
        case ParamType::COLOR: return list(param.colorVal, 3);
        case ParamType::VEC3:  return list(param.vec3Val, 3);
        default:               return json(param.stringVal).dump(-1, ' ', false, json::error_handler_t::replace);
    }
}

std::string shownNode(const AnimationNode& node) { return node.getName() + " (" + Language::instance().nodeName(node.getTypeName()) + ")"; }

double matchOf(const std::string& asked, const std::string& title, const std::string& text) {
    static const std::set<std::string, std::less<>> kEmpty = {"un", "une", "des", "les", "le", "la", "de", "du", "et", "en", "au", "aux", "qui", "que", "avec", "pour", "dans", "sur",
                                                              "truc", "chose", "faire", "the", "of", "to", "in", "on", "and", "or", "that", "with", "for", "an", "some", "something"};
    const auto head = lowered(title), body = lowered(text);
    double score = 0.0;
    std::size_t words = 0, found = 0;
    std::string word;
    const auto flush = [&] {
        if (word.size() > 1 && !kEmpty.contains(word)) {
            ++words;
            if (word.size() > 4 && (word.back() == 's' || word.back() == 'x')) word.pop_back();
            const bool titled = head.find(word) != std::string::npos;
            // Au début d'un mot : « feu » ne trouve pas « neufeu ».
            bool starts = false;
            for (auto at = body.find(word); at != std::string::npos && !starts; at = body.find(word, at + 1))
                starts = at == 0 || !std::isalnum(static_cast<unsigned char>(body[at - 1]));
            // Un mot de la même famille compte moins : « oscillateur » trouve « oscillation ».
            const auto stem = word.substr(0, std::max<std::size_t>(6, word.size() - std::min<std::size_t>(word.size(), 4)));
            const bool kin = !titled && !starts && word.size() > 7 && (head + '\n' + body).find(stem) != std::string::npos;
            if (titled || starts || kin) ++found, score += titled ? 3.0 : starts ? 1.0 : 0.5;
        }
        word.clear();
    };
    for (const char c : lowered(asked)) {
        if (std::isalnum(static_cast<unsigned char>(c))) word += c;
        else flush();
    }
    flush();
    if (!words) return 1.0;                     // rien de cherché : tout convient
    return found ? score * static_cast<double>(found) / static_cast<double>(words) : 0.0;
}

} // namespace bbfx::assistant
