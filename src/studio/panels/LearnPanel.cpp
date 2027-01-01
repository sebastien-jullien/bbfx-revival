#include "LearnPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../../core/AnimationPort.h"
#include "../../core/ParamSpec.h"
#include "../../midi/MidiMessage.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../input/InputManager.h"
#include "../../input/GamepadManager.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <set>
#include <utility>
#include <nlohmann/json.hpp>

namespace bbfx {

const char* LearnPanel::sourceTypeLabel(LearnBindingManager::SourceType t) {
    switch (t) {
    case LearnBindingManager::SourceType::MidiCC:        return "MIDI CC";
    case LearnBindingManager::SourceType::MidiNote:      return tr("MIDI Note");
    case LearnBindingManager::SourceType::GamepadButton: return tr("Gamepad Btn");
    case LearnBindingManager::SourceType::GamepadAxis:   return tr("Gamepad Axis");
    case LearnBindingManager::SourceType::KeyboardKey:   return tr("Key");
    }
    return "?";
}

std::string LearnPanel::bindingLabel(const LearnBindingManager::Binding& b) {
    char buf[64];
    const bool button = b.sourceType == LearnBindingManager::SourceType::GamepadButton;
    if (button || b.sourceType == LearnBindingManager::SourceType::GamepadAxis)
        for (const auto& control : gamepadControls())
            if (control.button == button && control.id == b.sourceId) return Language::instance().portName("GamepadNode", control.name);
    if (b.sourceType == LearnBindingManager::SourceType::KeyboardKey) return SDL_GetKeyName(static_cast<SDL_Keycode>(b.sourceId));
    if (b.channel > 0) std::snprintf(buf, sizeof(buf), "%s #%d ch%d", sourceTypeLabel(b.sourceType), b.sourceId, b.channel);
    else               std::snprintf(buf, sizeof(buf), "%s #%d", sourceTypeLabel(b.sourceType), b.sourceId);
    return std::string(buf);
}

// ── Port collection ──────────────────────────────────────────────────────
std::vector<PortRef> LearnPanel::collectPorts() const {
    std::vector<PortRef> out;
    auto* animator = Animator::instance();
    if (!animator) return out;
    for (const auto& nodeName : animator->getVisibleNodeNames()) {
        auto* n = animator->getRegisteredNode(nodeName);
        if (!n) continue;
        for (auto& [portName, port] : n->getInputs()) {
            if (!port->isLinkOnly()) out.push_back({nodeName, portName});
        }
    }
    for (int i = 1; i <= 8; ++i) out.push_back({LearnBindingManager::kPerformance, "fader" + std::to_string(i)});
    for (int i = 1; i <= 16; ++i) out.push_back({LearnBindingManager::kPerformance, "pad" + std::to_string(i)});
    return out;
}

namespace {

enum class PortKind { Number, Whole, Switch, Trigger };

/// Ce qu'une entrée attend, d'après le réglage du même nom ou son propre nom.
PortKind kindOf(const PortRef& p) {
    static const std::set<std::string> triggers = {"trigger", "reset", "tap", "play", "stop", "next", "prev", "send", "record", "capture", "hit"};
    if (p.node == LearnBindingManager::kPerformance && p.port.starts_with("pad")) return PortKind::Trigger;
    if (p.port == "enabled") return PortKind::Switch;
    const auto* node = Animator::instance()->getRegisteredNode(p.node);
    const auto* spec = node ? node->getParamSpec() : nullptr;
    if (const auto* param = spec ? spec->getParam(p.port) : nullptr) {
        if (param->type == ParamType::BOOL) return PortKind::Switch;
        if (param->type == ParamType::INT || param->type == ParamType::ENUM) return PortKind::Whole;
    }
    const auto dot = p.port.rfind('_');
    return triggers.count(p.port) || (dot != std::string::npos && triggers.count(p.port.substr(dot + 1))) ? PortKind::Trigger : PortKind::Number;
}

} // namespace

bool LearnPanel::passesFilters(const PortRef& p) const {
    if (!mFilterNodeName.empty() && p.node != mFilterNodeName) return false;
    if (mSearch[0]) {
        const auto* node = Animator::instance()->getRegisteredNode(p.node);
        if (!containsText(p.label() + ' ' + (node ? Language::instance().portName(node->getTypeName(), p.port) : p.port), mSearch)) return false;
    }
    switch (kindOf(p)) {
    case PortKind::Switch:  return mFilterBool;
    case PortKind::Whole:   return mFilterInt;
    case PortKind::Trigger: return mFilterTrigger;
    default:                return mFilterFloat;
    }
}

const std::vector<PortRef>& LearnPanel::listPorts() {
    const auto* animator = Animator::instance();
    const auto wanted = std::to_string(animator ? animator->getChanges() : 0) + (mFilterFloat ? 'f' : '-') + (mFilterInt ? 'i' : '-') +
                        (mFilterBool ? 'b' : '-') + (mFilterTrigger ? 't' : '-') + mFilterNodeName + '\n' + mSearch;
    if (wanted == mRowsFor) return mRows;
    mRowsFor = wanted;
    mRows = collectPorts();
    std::erase_if(mRows, [this](const PortRef& p) { return !passesFilters(p); });
    return mRows;
}

void LearnPanel::playPerformance(const std::string& command, float value, float before) const {
    if (command.starts_with("fader")) {
        if (onFader) onFader(std::atoi(command.c_str() + 5) - 1, std::clamp(value, 0.0f, 1.0f));
    } else if (command.starts_with("pad") && (value >= 0.5f) != (before >= 0.5f)) {
        if (onPad) onPad(std::atoi(command.c_str() + 3) - 1, value >= 0.5f);
    }
}

// ── Capture flow ─────────────────────────────────────────────────────────
void LearnPanel::startLearn(const PortRef& target) {
    mLearning = target;
    if (auto* input = InputManager::instance()) mGamepad.start(input->getJoystick());
}

void LearnPanel::cancelLearn() {
    mLearning = {};
    mAutoMapAll = false;
    mAutoMapList.clear();
    mAutoMapIndex = 0;
}

void LearnPanel::renameNode(const std::string& from, const std::string& to) {
    if (mLearning.node == from) mLearning.node = to;
    for (auto& port : mAutoMapList) if (port.node == from) port.node = to;
}

void LearnPanel::forgetNode(const std::string& name) {
    // Les entrées déjà passées gardent leur rang : seules les suivantes s'en vont.
    const auto next = mAutoMapList.begin() + static_cast<std::ptrdiff_t>(std::min(mAutoMapIndex + 1, mAutoMapList.size()));
    mAutoMapList.erase(std::remove_if(next, mAutoMapList.end(), [&](const PortRef& port) { return port.node == name; }), mAutoMapList.end());
    if (mLearning.node != name) return;
    mLearning = {};
    if (mAutoMapAll) advanceAutoMap();
}

bool LearnPanel::completeLearn(LearnBindingManager::SourceType type, int sourceId, int channel, int deviceId) {
    if (mLearning.empty() || (mAutoMapAll && !mAutoMapUsed.emplace(type, sourceId, channel, deviceId).second)) return false;
    auto& mgr = LearnBindingManager::instance();
    LearnBindingManager::Binding b;
    b.target     = mLearning;
    b.sourceType = type;
    b.sourceId   = sourceId;
    b.channel    = channel;
    b.deviceId   = deviceId;
    b.scale      = 1.0f;
    b.offset     = 0.0f;
    b.invert     = false;
    // Un stick va de -1 à 1, un fader de 0 à 1 ; vers le haut, un stick donne -1.
    if (b.target.node == LearnBindingManager::kPerformance && type == LearnBindingManager::SourceType::GamepadAxis
        && sourceId != SDL_GAMEPAD_AXIS_LEFT_TRIGGER && sourceId != SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
        b.scale = b.offset = 0.5f;
        b.invert = sourceId == SDL_GAMEPAD_AXIS_LEFTY || sourceId == SDL_GAMEPAD_AXIS_RIGHTY;
    }
    // Une entrée n'a qu'une commande : la nouvelle prend la place de l'ancienne.
    mgr.change(tr("Learn a binding"), [&] {
        for (size_t i = mgr.bindingCount(); i-- > 0;)
            if (mgr.getBinding(i).target == b.target) mgr.removeBindingAt(i);
        mgr.addBinding(b);
    });
    mLearning = {};
    if (mAutoMapAll) advanceAutoMap();
    return true;
}

void LearnPanel::advanceAutoMap() {
    mAutoMapIndex++;
    if (mAutoMapIndex >= mAutoMapList.size()) {
        mAutoMapAll = false;
        mAutoMapIndex = 0;
        mAutoMapList.clear();
        return;
    }
    startLearn(mAutoMapList[mAutoMapIndex]);
}

void LearnPanel::capture(const std::vector<MidiMessage>& messages) {
    if (mLearning.empty()) return;
    for (const auto& msg : messages) {
        if (msg.type() == MidiMessage::ControlChange && completeLearn(LearnBindingManager::SourceType::MidiCC, msg.data1, msg.channel(), msg.deviceId)) return;
        if (msg.isNoteOn() && completeLearn(LearnBindingManager::SourceType::MidiNote, msg.data1, msg.channel(), msg.deviceId)) return;
    }
}

void LearnPanel::update(const std::vector<MidiMessage>& messages) {
    auto* im = InputManager::instance();
    GamepadManager* gamepad = im ? &im->getJoystick() : nullptr;
    capture(messages);
    if (gamepad && isLearning())
        if (const auto* control = mGamepad.moved(*gamepad))
            completeLearn(control->button ? LearnBindingManager::SourceType::GamepadButton : LearnBindingManager::SourceType::GamepadAxis,
                          control->id);

    auto& mgr = LearnBindingManager::instance();
    const bool* keys = SDL_GetKeyboardState(nullptr);

    for (size_t i = 0; i < mgr.bindingCount(); ++i) {
        auto& b = mgr.getBindingMut(i);
        switch (b.sourceType) {
        case LearnBindingManager::SourceType::MidiCC:
            for (const auto& m : messages) if (b.hears(m)) push(b, m.data2 / 127.0f);
            break;
        case LearnBindingManager::SourceType::MidiNote: {
            if (std::exchange(b.released, false)) push(b, 0.0f);
            // Un pad du spectacle joue chaque message ; une entrée du graphe garde l'appui jusqu'à l'image suivante, pour qu'il soit lu.
            const bool atOnce = b.target.node == LearnBindingManager::kPerformance;
            bool struck = false;
            for (const auto& m : messages) {
                if (!b.hears(m)) continue;
                if (m.isNoteOn()) {
                    // La force règle un nombre ; un oui/non ou un déclencheur prend toute note jouée pour un appui.
                    const auto kind = kindOf(b.target);
                    push(b, kind == PortKind::Switch || kind == PortKind::Trigger ? 1.0f : m.data2 / 127.0f);
                    struck = true;
                    b.released = false;
                } else if (struck && !atOnce) {
                    b.released = true;
                } else {
                    push(b, 0.0f);
                }
            }
            break;
        }
        case LearnBindingManager::SourceType::GamepadButton:
            if (gamepad) push(b, gamepad->isButtonDown(0, b.sourceId) ? 1.0f : 0.0f);
            break;
        case LearnBindingManager::SourceType::GamepadAxis:
            if (gamepad) push(b, gamepad->getAxisValue(0, b.sourceId));
            break;
        case LearnBindingManager::SourceType::KeyboardKey: {
            const SDL_Scancode code = SDL_GetScancodeFromKey(static_cast<SDL_Keycode>(b.sourceId), nullptr);
            if (keys && code != SDL_SCANCODE_UNKNOWN) push(b, keys[code] ? 1.0f : 0.0f);
            break;
        }
        }
    }
}

void LearnPanel::push(LearnBindingManager::Binding& b, float value) const {
    if (value == b.lastValue) return;
    const float before = std::exchange(b.lastValue, value);
    const float wanted = LearnBindingManager::applyTransform(b, value);
    if (auto* target = findInput(b.target)) target->setValue(wanted);
    else if (b.target.node == LearnBindingManager::kPerformance)
        playPerformance(b.target.port, wanted, LearnBindingManager::applyTransform(b, before));
}

// ── ImGui render ─────────────────────────────────────────────────────────
void LearnPanel::render() {
    if (!mVisible) return;
    ImGui::SetNextWindowSize({900.0f, 520.0f}, ImGuiCond_FirstUseEver);
    const bool open = ImGui::Begin(trLabel("Learn Bindings"), &mVisible, ImGuiWindowFlags_NoCollapse);
    if (!mVisible) cancelLearn();       // fermée par sa croix : plus rien n'est attendu
    if (!open) { ImGui::End(); return; }

    // ── Toolbar ──────────────────────────────────────────────────────────
    if (ImGui::Button(trLabel("Auto-map all"))) {
        // Snapshot the visible port list and start sequentially.
        mAutoMapList = listPorts();
        mAutoMapUsed.clear();
        if (!mAutoMapList.empty()) {
            mAutoMapAll = true;
            mAutoMapIndex = 0;
            startLearn(mAutoMapList[0]);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Clear All"))) mPendingClearAll = true;
    ImGui::SameLine();
    if (!mLearning.empty()) {
        if (ImGui::Button(trLabel("Cancel learn"))) cancelLearn();
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f),
                           tr("Learning '%s' - move a control..."),
                           mLearning.label().c_str());
        if (mAutoMapAll) {
            ImGui::SameLine();
            ImGui::TextDisabled(tr("%zu / %zu, one control each"), mAutoMapIndex + 1, mAutoMapList.size());
        }
    }

    ImGui::Separator();

    // ── Filters ──────────────────────────────────────────────────────────
    ImGui::SetNextItemWidth(wideEnough(tr("Search ports..."), 200.0f));
    ImGui::InputTextWithHint("##search", tr("Search ports..."), mSearch, sizeof(mSearch));
    for (auto [name, on] : {std::pair{trLater("Float"), &mFilterFloat}, std::pair{trLater("Int"), &mFilterInt},
                            std::pair{trLater("Bool"), &mFilterBool}, std::pair{trLater("Trigger"), &mFilterTrigger}}) {
        sameLineIfFits(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(tr(name)).x);
        ImGui::Checkbox(trLabel(name), on);
    }

    ImGui::Separator();

    // ── Confirm modal: Clear All ─────────────────────────────────────────
    if (mPendingClearAll) {
        ImGui::OpenPopup("Clear all bindings?");
        mPendingClearAll = false;
    }
    if (ImGui::BeginPopupModal(trLabel("Clear all bindings?"), nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text(tr("This will remove all %zu Learn bindings. Cannot be undone."),
                    LearnBindingManager::instance().bindingCount());
        ImGui::Separator();
        if (wideButton(trLabel("Clear All"), 120.0f)) {
            LearnBindingManager::instance().clearAll();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("Cancel"), 120.0f)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    // ── Main table ───────────────────────────────────────────────────────
    if (ImGui::BeginTable("##LearnTable", 7,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg
          | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn(trLabel("Node"),       ImGuiTableColumnFlags_WidthStretch, 0.30f);
        ImGui::TableSetupColumn(trLabel("Port"),       ImGuiTableColumnFlags_WidthStretch, 0.45f);
        ImGui::TableSetupColumn(trLabel("Mapped to"),  ImGuiTableColumnFlags_WidthStretch, 0.25f);
        fixedColumn(trLabel("Scale"), 80.0f);
        fixedColumn(trLabel("Offset"), 80.0f);
        fixedColumn(trLabel("Invert"), 60.0f);
        fixedColumn(trLabel("Actions"), 120.0f);
        ImGui::TableHeadersRow();

        auto& mgr = LearnBindingManager::instance();
        const auto& ports = listPorts();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(ports.size()), ImGui::GetFrameHeightWithSpacing());
        while (clipper.Step()) for (int line = clipper.DisplayStart; line < clipper.DisplayEnd; ++line) {
            const auto& p = ports[line];
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ImGui::GetFrameHeightWithSpacing());

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(p.node.c_str());
            ImGui::TableNextColumn();
            const auto* node = Animator::instance()->getRegisteredNode(p.node);
            const auto shown = node ? Language::instance().portName(node->getTypeName(), p.port) : p.port;
            ImGui::TextUnformatted(fitText(shown, ImGui::GetContentRegionAvail().x).c_str());
            if (node && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", (shown + '\n' + p.port).c_str());

            // Première association de cette entrée
            int bindingIdx = -1;
            for (size_t i = 0; i < mgr.bindingCount(); ++i) {
                if (mgr.getBinding(i).target == p) {
                    bindingIdx = static_cast<int>(i); break;
                }
            }

            ImGui::TableNextColumn();
            if (mLearning == p) {
                // Pulse the row to show capture is active.
                const auto t = static_cast<float>(ImGui::GetTime());
                float pulse = 0.5f + 0.5f * std::sin(t * 6.0f);
                ImGui::TextColored(ImVec4(1.0f, 0.7f * pulse, 0.0f, 1.0f),
                                   tr("Listening..."));
            } else if (bindingIdx >= 0) {
                ImGui::TextUnformatted(bindingLabel(mgr.getBinding(bindingIdx)).c_str());
            } else {
                ImGui::TextDisabled("-");
            }

            // Scale / Offset / Invert (only if a binding exists)
            ImGui::TableNextColumn();
            if (bindingIdx >= 0) {
                ImGui::PushID(bindingIdx);
                ImGui::SetNextItemWidth(-1);
                ImGui::DragFloat("##scale",
                                 &mgr.getBindingMut(bindingIdx).scale,
                                 0.01f, 0.01f, 10.0f, "%.2f");
                ImGui::PopID();
            }
            ImGui::TableNextColumn();
            if (bindingIdx >= 0) {
                ImGui::PushID(bindingIdx);
                ImGui::SetNextItemWidth(-1);
                ImGui::DragFloat("##offset",
                                 &mgr.getBindingMut(bindingIdx).offset,
                                 0.01f, -1.0f, 1.0f, "%.2f");
                ImGui::PopID();
            }
            ImGui::TableNextColumn();
            if (bindingIdx >= 0) {
                ImGui::PushID(bindingIdx);
                ImGui::Checkbox("##invert", &mgr.getBindingMut(bindingIdx).invert);
                ImGui::PopID();
            }

            // Actions
            ImGui::TableNextColumn();
            if (bindingIdx >= 0) {
                ImGui::PushID(bindingIdx);
                if (ImGui::SmallButton(trLabel("Clear"))) mgr.change(tr("Clear a binding"), [&] { mgr.removeBindingAt(bindingIdx); });
                ImGui::PopID();
            } else if (mLearning != p) {
                ImGui::PushID(p.label().c_str());
                if (ImGui::SmallButton(trLabel("Learn"))) { cancelLearn(); startLearn(p); }       // une seule ligne : le parcours s'arrête
                ImGui::PopID();
            }
        }

        ImGui::EndTable();
    }

    ImGui::End();
}

// ── Persistence ──────────────────────────────────────────────────────────
nlohmann::json LearnPanel::toJson() const {
    return LearnBindingManager::instance().toJson();
}

void LearnPanel::fromJson(const nlohmann::json& j) {
    LearnBindingManager::instance().fromJson(j);
}

} // namespace bbfx
