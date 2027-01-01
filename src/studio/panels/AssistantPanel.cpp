#include "AssistantPanel.h"
#include "PanelText.h"
#include "../MarkdownRenderer.h"
#include "../OpenExternal.h"
#include "../SettingsManager.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../../core/Language.h"

#include <imgui_internal.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <format>
#include <utility>

namespace bbfx {

using namespace assistant;
using Clock = std::chrono::steady_clock;

static constexpr ImVec4 kWarning{1.0f, 0.72f, 0.35f, 1.0f}, kGood{0.55f, 0.85f, 0.55f, 1.0f};
static constexpr std::size_t kDetail = 8000;                    // ce qu'on montre d'un outil déplié

AssistantPanel::AssistantPanel(Assistant& assistant, Tools& tools, Host host) : mAssistant(assistant), mTools(tools), mHost(std::move(host)) {}

void AssistantPanel::write(const std::string& text) {
    const auto size = std::min(text.size(), mInput.size() - 1);
    std::memcpy(mInput.data(), text.data(), size);
    mInput[size] = 0;
    mFocus = true;
}

// ── Les fenêtres ──

void AssistantPanel::render(bool* open) {
    if (!*open) return;
    ImGui::SetNextWindowSizeConstraints({260.0f, 200.0f}, {FLT_MAX, FLT_MAX});
    if (ImGui::Begin(trLabel("Assistant"), open)) renderInside();
    ImGui::End();
}

float AssistantPanel::widthBeside() { return std::clamp(ImGui::GetMainViewport()->WorkSize.x * 0.28f, 300.0f, 520.0f); }

void AssistantPanel::renderBeside(bool* open, float width) {
    if (!*open) return;
    const auto* view = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos({view->WorkPos.x + view->WorkSize.x - width, view->WorkPos.y});
    ImGui::SetNextWindowSize({width, view->WorkSize.y});
    constexpr auto kFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin((std::string(tr("Assistant")) + "###AssistantBeside").c_str(), open, kFlags)) renderInside();
    ImGui::End();
}

void AssistantPanel::renderInside() {
    renderHead();
    if (mListed) return renderList();           // éteint, il laisse relire ses conversations
    if (!mAssistant.isReady() && mAssistant.conversation().isEmpty()) return renderSetUp();
    if (ImGui::BeginChild("##talk", {0.0f, -mFoot})) mAssistant.conversation().isEmpty() ? renderStart() : renderTalk();
    ImGui::EndChild();
    const float before = ImGui::GetCursorPosY();
    renderFoot();
    mFoot = ImGui::GetCursorPosY() - before + ImGui::GetStyle().ItemSpacing.y;
}

void AssistantPanel::renderSetUp() {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(tr("The assistant knows BBFx: it explains, looks for effects, builds and adjusts scenes with you, and finds what does not work."));
    ImGui::Spacing();
    ImGui::TextUnformatted(tr("It runs with Claude Code or Codex, installed on this PC and signed in to your subscription. An online service with its own key works too."));
    ImGui::Spacing();
    ImGui::PopTextWrapPos();
    if (ImGui::Button(trLabel("Set up the assistant..."))) mHost.settings();
}

// ── En haut : la conversation, et les autres ──

void AssistantPanel::renderHead() {
    if (ImGui::Button(trLabel("New conversation"))) {
        mHost.later([this] { mAssistant.startNew(); });
        mListed = false;
        mFocus = true;
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Start another conversation. This one is kept."));
    ImGui::SameLine();
    if (ImGui::Button(mListed ? trLabel("Back") : trLabel("Conversations"))) mListed = !mListed;
    ImGui::SameLine();
    const auto& title = mAssistant.conversation().title;
    if (!mListed && !title.empty()) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", fitText(MarkdownRenderer::printable(title), ImGui::GetContentRegionAvail().x).c_str());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", title.c_str());
    } else ImGui::NewLine();
    ImGui::Separator();
}

void AssistantPanel::renderList() {
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##search", tr("Search the conversations..."), mSearch, sizeof mSearch);
    if (mListVersion != mAssistant.version() || mSearched != mSearch) {
        mListVersion = mAssistant.version();
        mSearched = mSearch;
        mLines = mAssistant.conversations().list(mSearched);
    }
    if (mLines.empty()) quietText(mSearch[0] ? tr("No conversation contains this.") : tr("The conversations are kept here."));
    if (ImGui::BeginChild("##list"))
        for (const auto& line : mLines) {
            ImGui::PushID(line.id.c_str());
            const float day = ImGui::CalcTextSize("0000-00-00").x, more = ImGui::CalcTextSize("...").x + ImGui::GetStyle().FramePadding.x * 2.0f;
            const float width = std::max(60.0f, ImGui::GetContentRegionAvail().x - day - more - ImGui::GetStyle().ItemSpacing.x * 2.0f);
            const auto title = (line.pinned ? "* " : "") + (line.title.empty() ? std::string(tr("Untitled")) : MarkdownRenderer::printable(line.title));
            if (ImGui::Selectable((fitText(title, width) + "###open").c_str(), line.id == mAssistant.conversation().id, 0, {width, 0.0f})) {
                mHost.later([this, id = line.id] {
                    if (!mAssistant.open(id)) ToastSystem::instance().toast(tr("This conversation cannot be read"), ToastSeverity::Error, 5.0f);
                });
                mListed = false;
                mFocus = mAtEnd = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", title.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("%s", line.changed.substr(0, 10).c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("...")) ImGui::OpenPopup("##more");
            bool rename = false, remove = false;
            if (ImGui::BeginPopup("##more")) {
                rename = ImGui::MenuItem(trLabel("Rename..."));
                if (ImGui::MenuItem(line.pinned ? trLabel("Unpin") : trLabel("Pin at the top"))) mHost.later([this, id = line.id, on = !line.pinned] { mAssistant.pin(id, on); });
                if (ImGui::MenuItem(trLabel("Save as text")))
                    mHost.later([this, id = line.id] {
                        const auto file = mAssistant.save(id);
                        if (file.empty()) ToastSystem::instance().toast(tr("This conversation could not be saved"), ToastSeverity::Error, 5.0f);
                        else ToastSystem::instance().toast(trWith("Saved in {}", file.string()), ToastSeverity::Info, 6.0f);
                    });
                ImGui::Separator();
                remove = ImGui::MenuItem(trLabel("Delete..."));
                ImGui::EndPopup();
            }
            if (rename || remove) {
                mChosen = line.id;
                const auto size = std::min(line.title.size(), sizeof(mTitle) - 1);
                std::memcpy(mTitle, line.title.data(), size);
                mTitle[size] = 0;
                ImGui::OpenPopup(rename ? "##rename" : "##delete");
            }
            askAll(line.id.c_str(), title);
            ImGui::PopID();
        }
    ImGui::EndChild();
}

/// Les deux petites questions d'une conversation : son nouveau nom, ou la supprimer.
void AssistantPanel::askAll(const char* id, const std::string& name) {
    if (mChosen != id) return;
    if (ImGui::BeginPopup("##rename")) {
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18.0f);
        const bool entered = ImGui::InputText("##title", mTitle, sizeof mTitle, ImGuiInputTextFlags_EnterReturnsTrue);
        if ((ImGui::Button(trLabel("Rename")) || entered) && mTitle[0]) {
            mHost.later([this, one = mChosen, title = std::string(mTitle)] { mAssistant.rename(one, title); });
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopup("##delete")) {
        ImGui::TextUnformatted(trWith("Delete \"{}\" for good?", fitText(name, ImGui::GetFontSize() * 20.0f)).c_str());
        if (ImGui::Button(trLabel("Delete"))) {
            mHost.later([this, one = mChosen] { mAssistant.remove(one); });
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Cancel"))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

// ── La conversation ──

void AssistantPanel::renderStart() {
    if (Clock::now() - mStartersAt > std::chrono::seconds(1)) {         // relire tout le graphe à chaque image coûterait
        mStartersAt = Clock::now();
        mStarters = mAssistant.starters();
    }
    ImGui::Spacing();
    quietText(tr("Ask anything about BBFx, or what you want to see. For instance:"));
    ImGui::Spacing();
    for (const auto& one : mStarters) {
        const float width = ImGui::GetContentRegionAvail().x, pad = ImGui::GetStyle().FramePadding.x * 2.0f;
        const auto size = ImGui::CalcTextSize(one.c_str(), nullptr, false, width - pad * 2.0f);
        ImGui::PushID(one.c_str());
        const auto at = ImGui::GetCursorScreenPos();
        if (ImGui::Button("##starter", {width, size.y + pad * 1.5f})) send(one);
        ImGui::GetWindowDrawList()->AddText(nullptr, 0.0f, {at.x + pad, at.y + pad * 0.75f}, ImGui::GetColorU32(ImGuiCol_Text), one.c_str(), nullptr, width - pad * 2.0f);
        ImGui::PopID();
    }
}

void AssistantPanel::renderTalk() {
    const auto& conversation = mAssistant.conversation();
    const float width = ImGui::GetContentRegionAvail().x, size = ImGui::GetFontSize();
    if (mMeasured != conversation.id || mWidth != width || mSize != size) {
        mMeasured = conversation.id;
        mWidth = width;
        mSize = size;
        mHeights.clear();
    }
    mHeights.resize(conversation.messages.size(), 0.0f);
    const bool atEnd = std::exchange(mAtEnd, false) || ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 2.0f;
    const float top = ImGui::GetScrollY(), bottom = top + ImGui::GetWindowHeight();
    for (std::size_t i = 0; i < conversation.messages.size(); ++i) {
        const auto& message = conversation.messages[i];
        const bool last = i + 1 == conversation.messages.size();
        const float y = ImGui::GetCursorPosY();
        if (!last && mHeights[i] > 0.0f && (y + mHeights[i] < top || y > bottom)) {
            ImGui::SetCursorPosY(y + mHeights[i]);
            continue;
        }
        ImGui::PushID(static_cast<int>(i));
        if (message.mine) drawMine(message);
        else drawAnswer(message, last);
        ImGui::PopID();
        ImGui::Spacing();
        mHeights[i] = ImGui::GetCursorPosY() - y;
    }
    ImGui::Dummy({1.0f, 1.0f});
    if (atEnd) ImGui::SetScrollHereY(1.0f);
}

void AssistantPanel::drawMine(const Message& message) const {
    const float width = ImGui::GetContentRegionAvail().x, pad = ImGui::GetFontSize() * 0.5f;
    const auto text = MarkdownRenderer::printable(message.text());
    const float room = std::max(40.0f, width * 0.9f - pad * 2.0f);
    const auto size = ImGui::CalcTextSize(text.c_str(), nullptr, false, room);
    const auto at = ImGui::GetCursorScreenPos();
    const ImVec2 from{at.x + width - size.x - pad * 2.0f, at.y};
    auto* list = ImGui::GetWindowDrawList();
    list->AddRectFilled(from, {at.x + width, at.y + size.y + pad * 1.5f}, ImGui::GetColorU32(ImGuiCol_FrameBg), pad);
    list->AddText(nullptr, 0.0f, {from.x + pad, from.y + pad * 0.75f}, ImGui::GetColorU32(ImGuiCol_Text), text.c_str(), nullptr, room);
    ImGui::Dummy({width, size.y + pad * 1.5f});
    if (ImGui::BeginPopupContextItem("##mine")) {
        if (ImGui::MenuItem(trLabel("Copy"))) ImGui::SetClipboardText(message.text().c_str());
        if (ImGui::MenuItem(trLabel("Ask again"), nullptr, false, !mInput[0])) const_cast<AssistantPanel*>(this)->write(message.text());
        ImGui::EndPopup();
    }
}

void AssistantPanel::drawAnswer(const Message& message, bool last) {
    const bool writing = last && mAssistant.isAnswering();
    for (std::size_t i = 0; i < message.pieces.size(); ++i) drawPiece(message.pieces[i], static_cast<int>(i));
    if (writing) {
        const bool asking = std::any_of(message.pieces.begin(), message.pieces.end(), [](const Piece& one) { return one.kind == Piece::Kind::Card && one.state == Piece::State::Running; });
        const auto dots = std::string(1 + static_cast<std::size_t>(ImGui::GetTime() * 2.0) % 3, '.');
        ImGui::TextDisabled("%s %s", asking ? tr("Waiting for your answer") : message.pieces.empty() ? tr("Thinking") : tr("Working"), dots.c_str());
        return;
    }
    if (!message.trouble.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, kWarning);
        ImGui::TextWrapped("%s", message.trouble.c_str());
        ImGui::PopStyleColor();
        if (const auto other = last && message.quota ? mAssistant.otherProvider() : std::string(); !other.empty())
            if (ImGui::Button((trWith("Continue with {}", providerName(other)) + "###continue").c_str())) mHost.later([this, other] { mAssistant.continueWith(other); });
    }
    const auto text = message.text();
    if (!text.empty()) {
        if (ImGui::SmallButton(trLabel("Copy"))) ImGui::SetClipboardText(text.c_str());
        ImGui::SameLine();
    }
    const auto place = CommandManager::instance().placeOf(message.group);
    if (place != CommandManager::Place::Nowhere) {
        ImGui::BeginDisabled(place != CommandManager::Place::Top);
        if (ImGui::SmallButton(trLabel("Undo this answer"))) mHost.later([this, group = message.group] { mAssistant.undo(group); });
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip(place == CommandManager::Place::Top ? tr("Puts the project back as it was before this answer") : tr("The project has changed since: undo what came after first, in Undo History."));
        ImGui::SameLine();
    }
    if (message.sent + message.received > 0) {
        char used[96];
        std::snprintf(used, sizeof used, tr("%lld tokens sent, %lld received"), message.sent, message.received);
        if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(used).x) ImGui::NewLine();
        ImGui::TextDisabled("%s", used);
    } else ImGui::NewLine();
}

void AssistantPanel::drawPiece(const Piece& piece, int index) {
    if (piece.kind == Piece::Kind::Text) {
        ImGui::PushID(index);
        MarkdownRenderer::draw(piece.text, [this](const std::string& link) { follow(link); });
        ImGui::PopID();
        return;
    }
    if (piece.kind == Piece::Kind::Note) {
        ImGui::PushStyleColor(ImGuiCol_Text, kWarning);
        ImGui::TextWrapped("%s", piece.text.c_str());
        ImGui::PopStyleColor();
        return;
    }
    if (piece.kind == Piece::Kind::Card) {
        const auto* card = piece.state == Piece::State::Running && !piece.name.empty() ? mTools.cards().find(std::atoi(piece.name.c_str())) : nullptr;
        if (card) return drawCard(*card);
        const bool given = piece.state == Piece::State::Good;
        ImGui::PushStyleColor(ImGuiCol_Text, given ? kGood : kWarning);
        ImGui::TextWrapped("%s", trWith(given ? "Allowed: {}" : "Not allowed: {}", MarkdownRenderer::printable(piece.text)).c_str());
        ImGui::PopStyleColor();
        return;
    }
    const auto color = piece.state == Piece::State::Bad ? ImVec4(kWarning.x, kWarning.y, kWarning.z, 0.75f) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    const auto label = fitText(MarkdownRenderer::printable(piece.text) + (piece.state == Piece::State::Bad ? std::string(" (") + tr("refused") + ")" : ""), ImGui::GetContentRegionAvail().x - ImGui::GetFontSize() * 1.6f);
    if (ImGui::TreeNodeEx((label + "###tool" + std::to_string(index)).c_str(), ImGuiTreeNodeFlags_SpanAvailWidth)) {
        ImGui::TextWrapped("%s", MarkdownRenderer::printable(piece.detail.substr(0, kDetail)).c_str());
        ImGui::TreePop();
    }
    ImGui::PopStyleColor();
}

// ── Les accords ──

void AssistantPanel::drawCard(const Card& card) {
    ImGui::PushID(card.id);
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    if (ImGui::BeginChild("##card", {0.0f, 0.0f}, ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(MarkdownRenderer::printable(card.title).c_str());
        for (const auto& line : card.lines) {
            ImGui::Bullet();
            ImGui::TextUnformatted(MarkdownRenderer::printable(line).c_str());
        }
        if (!card.note.empty()) ImGui::TextDisabled("%s", trWith("It says: \"{}\"", MarkdownRenderer::printable(card.note)).c_str());
        ImGui::PopTextWrapPos();
        if (!card.code.empty()) {
            const float most = ImGui::GetFontSize() * 20.0f, needed = ImGui::CalcTextSize(card.code.c_str()).y + ImGui::GetStyle().WindowPadding.y * 2.0f + ImGui::GetStyle().ScrollbarSize;
            if (ImGui::BeginChild("##code", {0.0f, std::min(most, needed)}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar)) ImGui::TextUnformatted(card.code.c_str());
            ImGui::EndChild();
        }
        const auto answer = [&](Answer given) { mHost.later([this, id = card.id, given] { mTools.cards().answer(id, given); }); };
        const auto accept = (card.accept.empty() ? std::string(tr("Allow")) : card.accept) + "###accept";
        if (ImGui::Button(accept.c_str())) answer(Answer::Accepted);
        sameLineIfFits(trLabel("Refuse"));
        if (ImGui::Button(trLabel("Refuse"))) answer(Answer::Refused);
        if (const double left = mTools.cards().timeLeft(card.id); left < 60.0) {
            ImGui::SameLine();
            ImGui::TextDisabled(tr("%d s left"), static_cast<int>(left));
        }
    }
    ImGui::EndChild();
    // Montrée si ses boutons le sont : hors de la vue, elle s'ouvre aussi dans sa fenêtre. Une carte neuve a le temps de se placer.
    const auto low = ImGui::GetItemRectMax();
    const bool fresh = mTools.cards().timeLeft(card.id) > static_cast<double>(mTools.cards().patience.count()) - 0.5;
    if (fresh || ImGui::IsRectVisible({ImGui::GetItemRectMin().x, low.y - ImGui::GetFrameHeightWithSpacing()}, low)) mDrawn.insert(card.id);
    ImGui::PopStyleColor();
    ImGui::PopID();
}

void AssistantPanel::renderCards() {
    const auto drawn = std::exchange(mDrawn, {});
    std::vector<const Card*> others;
    for (const auto* card : mTools.cards().list())
        if (!drawn.contains(card->id)) others.push_back(card);
    if (others.empty()) return;
    const auto* view = ImGui::GetMainViewport();
    const float width = std::min(ImGui::GetFontSize() * 32.0f, view->WorkSize.x * 0.9f);
    ImGui::SetNextWindowPos({view->WorkPos.x + view->WorkSize.x * 0.5f, view->WorkPos.y + view->WorkSize.y * 0.15f}, ImGuiCond_Appearing, {0.5f, 0.0f});
    ImGui::SetNextWindowSizeConstraints({width, 0.0f}, {width, view->WorkSize.y * 0.8f});
    constexpr auto kFlags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin((std::string(tr("Permission needed")) + "###AssistantCards").c_str(), nullptr, kFlags)) {
        if (ImGui::IsWindowAppearing()) ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());     // devant, sans prendre le clavier
        for (const auto* card : others) {
            const auto who = !card->conversation.empty() ? std::string(tr("The assistant asks:"))
                           : trWith("Another AI program, {}, asks:", fitText(MarkdownRenderer::printable(card->client), width * 0.5f));
            ImGui::TextDisabled("%s", who.c_str());
            drawCard(*card);
        }
    }
    ImGui::End();
    mDrawn.clear();
}

// ── En bas : écrire ──

void AssistantPanel::renderFoot() {
    const auto& settings = SettingsManager::instance().get().assistant;
    const auto name = providerName(settings.provider);
    if (!mAssistant.isReady()) {
        quietText(tr("The assistant is off: this conversation can only be read."));
        if (ImGui::Button(trLabel("Set up the assistant..."))) mHost.settings();
        return;
    }
    if (!settings.warned && mAssistant.trial.empty()) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(trWith("Before the first question: what you write goes to {}, with the names in your project, and pictures of the image when the assistant looks at it. "
                                      "Your files and your keys stay on this PC.", name).c_str());
        ImGui::PopTextWrapPos();
        if (ImGui::Button(trLabel("I understand"))) {
            auto all = SettingsManager::instance().get();
            all.assistant.warned = true;
            SettingsManager::instance().set(all);
            SettingsManager::instance().save();
            mFocus = true;
        }
        return;
    }
    const auto& waiting = mAssistant.waiting();
    for (std::size_t i = 0; i < waiting.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::SmallButton("x")) mHost.later([this, i] { mAssistant.forgetWaiting(i); });
        ImGui::SameLine();
        ImGui::TextDisabled("%s", fitText(trWith("Next: {}", MarkdownRenderer::printable(waiting[i])), ImGui::GetContentRegionAvail().x).c_str());
        ImGui::PopID();
    }
    const auto& style = ImGui::GetStyle();
    const float width = ImGui::GetContentRegionAvail().x, line = ImGui::GetTextLineHeight();
    const float needed = ImGui::CalcTextSize(mInput.data(), nullptr, false, width - style.FramePadding.x * 2.0f - style.ScrollbarSize).y;
    if (std::exchange(mFocus, false)) ImGui::SetKeyboardFocusHere();
    const auto at = ImGui::GetCursorScreenPos();
    constexpr auto kFlags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CtrlEnterForNewLine | ImGuiInputTextFlags_WordWrap;
    const bool entered = ImGui::InputTextMultiline("##question", mInput.data(), mInput.size(), {width, std::clamp(needed + line, line * 2.0f, line * 9.0f) + style.FramePadding.y * 2.0f}, kFlags);
    // Échap quitte le champ : ImGui rend alors le texte d'avant la saisie, on garde celui qui était écrit.
    if (ImGui::IsItemActive()) mWritten = mInput.data();
    else if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Escape)) mInput[mWritten.copy(mInput.data(), mInput.size() - 1)] = 0;
    if (!mInput[0] && !ImGui::IsItemActive())
        ImGui::GetWindowDrawList()->AddText({at.x + style.FramePadding.x, at.y + style.FramePadding.y}, ImGui::GetColorU32(ImGuiCol_TextDisabled), tr("Your question"));
    const std::string text = mInput.data();
    const bool empty = text.find_first_not_of(" \r\n\t") == std::string::npos;
    ImGui::BeginDisabled(empty);
    const bool pressed = ImGui::Button(trLabel("Send"));
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip(tr("Enter sends, Shift+Enter starts a new line"));
    if ((entered || pressed) && !empty) {
        send(text);
        mInput[0] = 0;
    }
    if (mAssistant.isAnswering()) {
        sameLineIfFits(trLabel("Stop"));
        if (ImGui::Button(trLabel("Stop"))) mHost.later([this] { mAssistant.stop(); });
        ImGui::SameLine();
        ImGui::TextDisabled("%d s", static_cast<int>(mAssistant.elapsed()));
    }
    const auto label = name.empty() ? std::string(tr("Settings...")) : name;
    const float room = ImGui::CalcTextSize(label.c_str()).x + style.FramePadding.x * 2.0f;
    sameLineIfFits(room);
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - room));
    if (ImGui::SmallButton((label + "###settings").c_str())) mHost.settings();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Who answers, with which model: opens the settings of the assistant"));
}

void AssistantPanel::send(const std::string& text) {
    if (!mAssistant.isReady()) return mHost.settings();
    if (!SettingsManager::instance().get().assistant.warned && mAssistant.trial.empty()) return write(text);     // rien ne part avant l'avertissement
    mHost.later([this, text] { mAssistant.ask(text); });
    mFocus = mAtEnd = true;
}

/// Les liens écrits par l'assistant mènent quelque part dans le Studio ; les autres s'ouvrent dans le navigateur.
void AssistantPanel::follow(const std::string& link) {
    const auto after = [&](const char* mark) { return link.starts_with(mark) ? link.substr(std::strlen(mark)) : std::string(); };
    if (const auto panel = after("panel:"); !panel.empty()) mHost.later([this, panel] { mHost.showPanel(panel); });
    else if (const auto node = after("node:"); !node.empty()) mHost.later([this, node] { mHost.showNode(node); });
    else if (const auto page = after("page:"); !page.empty()) {
        const auto mark = page.find('#');
        mHost.later([this, name = page.substr(0, mark), section = mark == std::string::npos ? std::string() : page.substr(mark + 1)] { mHost.showPage(name, section); });
    } else openLink(link);
}

} // namespace bbfx
