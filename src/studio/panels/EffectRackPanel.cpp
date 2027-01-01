#include "EffectRackPanel.h"
#include "PanelText.h"
#include "../ToastSystem.h"
#include "../../core/Language.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../../input/InputManager.h"
#include "../../input/GamepadManager.h"
#include "../../midi/MidiLearnManager.h"
#include "../../midi/MidiDeviceManager.h"
#include "../commands/EditCommands.h"
#include "../commands/CommandManager.h"

#include <imgui.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <iostream>
#include <iterator>

namespace bbfx {

// ── Render ───────────────────────────────────────────────────────────────────

void EffectRackPanel::render() {
    ImGui::Begin(trLabel("Effect Rack"));

    auto* animator = Animator::instance();
    if (!animator) {
        ImGui::TextDisabled(tr("No animator"));
        ImGui::End();
        return;
    }

    const auto names = animator->getVisibleNodeNames();
    if (names.empty()) {
        ImGui::TextDisabled(tr("No nodes in graph"));
        ImGui::End();
        return;
    }

    // Keyboard learn status banner
    if (!mKeyLearnNodeName.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.f, 1.f, 1.f));
        ImGui::Text(tr("KEY LEARN: press a key for '%s'..."), mKeyLearnNodeName.c_str());
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Cancel##keylearn"))) mKeyLearnNodeName.clear();
        ImGui::Separator();
    }

    // Gamepad learn status banner
    if (!mGamepadLearnNodeName.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.8f, 0.2f, 1.f));
        ImGui::Text(tr("GAMEPAD LEARN: press a button for '%s'..."), mGamepadLearnNodeName.c_str());
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Cancel##glearn"))) mGamepadLearnNodeName.clear();
        ImGui::Separator();
    }

    std::string dropKey, dropPad;           // liaisons retirées d'un clic droit, une fois la liste dessinée
    for (const auto& name : names) {
        auto* node = animator->getRegisteredNode(name);
        if (!node) continue;

        // Ce que montrent les trois boutons : la commande reliée, « ... » quand elle est attendue, sinon une lettre.
        auto& mlm = MidiLearnManager::instance();
        const auto& midiBindings = mlm.getBindings();
        const auto midiAt = std::find_if(midiBindings.begin(), midiBindings.end(), [&](const MidiBinding& b) {
            return b.target.type == "rack_toggle" && b.target.nodeName == name; });
        const MidiBinding* midiBinding = midiAt == midiBindings.end() ? nullptr : &*midiAt;
        const bool isMidiLearning = mlm.isLearning() && mlm.getLearnTarget().type == "rack_toggle" && mlm.getLearnTarget().nodeName == name;
        const auto gpIt = mGamepadBindings.find(name);
        const auto keyIt = mKeyBindings.find(name);
        const bool hasGpBinding = gpIt != mGamepadBindings.end(), hasKeyBinding = keyIt != mKeyBindings.end();
        const bool isGpLearning = mGamepadLearnNodeName == name, isKeyLearning = mKeyLearnNodeName == name;
        const std::string midiLabel = isMidiLearning ? "...##midi" : !midiBinding ? "M##midi"
            : (midiBinding->midiType == "cc" ? "CC" : "N") + std::to_string(midiBinding->number) + "##midi";
        const std::string padLabel = isGpLearning ? "...##gp" : hasGpBinding ? gpIt->second + "##gp" : "G##gp";
        // Une espace : la touche « # » se lit aussi.
        const std::string keyLabel = isKeyLearning ? "...##key" : hasKeyBinding ? std::string(sdlKeyName(keyIt->second)) + " ##key" : "K##key";

        ImGui::PushID(name.c_str());
        bool enabled = node->isEnabled();

        // ── LED indicator ────────────────────────────────────────────────
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImU32 ledColor = enabled
            ? IM_COL32(0, 220, 0, 255)
            : IM_COL32(220, 0, 0, 255);
        ImGui::GetWindowDrawList()->AddCircleFilled(
            ImVec2(pos.x + 6, pos.y + 8), 5.f, ledColor);
        ImGui::Dummy(ImVec2(16, 0));
        ImGui::SameLine();

        // ── Enable/Disable checkbox (undo-able) ─────────────────────────
        if (ImGui::Checkbox("##toggle", &enabled)) {
            CommandManager::instance().execute(
                std::make_unique<SetEnabledCommand>(name, !enabled, enabled));
        }
        ImGui::SameLine();

        // ── Node name + type (dimmed when disabled) ─────────────────────
        if (!enabled) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.f));
        // Le nom, puis le type, se raccourcissent s'il le faut : les trois boutons restent toujours atteignables.
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        float buttons = 0.0f;
        for (const auto* label : {&midiLabel, &padLabel, &keyLabel}) buttons += wideEnough(label->c_str(), 0.0f) + gap;
        const float room = std::max(ImGui::GetContentRegionAvail().x - buttons, 0.0f);
        const auto shownName = fitText(name, room);
        ImGui::TextUnformatted(shownName.c_str());
        if (shownName != name && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", name.c_str());
        if (const float left = room - ImGui::CalcTextSize(shownName.c_str()).x - gap; left > ImGui::GetFontSize() * 2.0f) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", fitText("(" + Language::instance().nodeName(node->getTypeName()) + ")", left).c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", node->getTypeName().c_str());
        }
        if (!enabled) ImGui::PopStyleColor();

        // ── MIDI Learn button ────────────────────────────────────────────
        ImGui::SameLine();
        if (isMidiLearning) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.f, 0.f, 1.f, 1.f));
            if (ImGui::SmallButton(midiLabel.c_str())) mlm.cancelLearn();
            ImGui::PopStyleColor();
        } else if (midiBinding) {
            if (ImGui::SmallButton(midiLabel.c_str())) {
                MidiLearnTarget t;
                t.type = "rack_toggle";
                t.nodeName = name;
                mlm.startLearn(t);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("MIDI: %s %d turns this effect on, then off (click to re-learn)"),
                midiBinding->midiType == "cc" ? tr("CC") : tr("Note"), midiBinding->number);
        } else {
            if (ImGui::SmallButton(midiLabel.c_str())) {
                MidiLearnTarget t;
                t.type = "rack_toggle";
                t.nodeName = name;
                mlm.startLearn(t);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("MIDI Learn: the next button or note you press turns this effect on, then off"));
        }

        // ── Gamepad Learn button ─────────────────────────────────────────
        ImGui::SameLine();
        if (isGpLearning) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.f, 0.8f, 0.2f, 1.f));
            if (ImGui::SmallButton(padLabel.c_str())) mGamepadLearnNodeName.clear();
            ImGui::PopStyleColor();
        } else if (hasGpBinding) {
            if (ImGui::SmallButton(padLabel.c_str())) {
                // Re-learn
                learnGamepad(name);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Gamepad: %s (click to re-learn, right-click to remove)"), gpIt->second.c_str());
            if (ImGui::BeginPopupContextItem("##gpmore")) {
                if (ImGui::MenuItem(trLabel("Remove"))) dropPad = name;
                ImGui::EndPopup();
            }
        } else {
            if (ImGui::SmallButton(padLabel.c_str())) {
                learnGamepad(name);
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Gamepad Learn: the next button you press turns this effect on, then off"));
        }

        // ── Keyboard Learn button ────────────────────────────────────────
        ImGui::SameLine();
        if (isKeyLearning) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.f, 0.f, 1.f, 1.f));
            if (ImGui::SmallButton(keyLabel.c_str())) mKeyLearnNodeName.clear();
            ImGui::PopStyleColor();
        } else if (hasKeyBinding) {
            if (ImGui::SmallButton(keyLabel.c_str())) {
                mKeyLearnNodeName = name;
            }
            if (ImGui::IsItemHovered()) {
                if (isConflictingKey(keyIt->second)) {
                    ImGui::SetTooltip(tr("Key: %s (in the way of another shortcut, which no longer answers)\nClick to re-learn, right-click to remove"),
                        sdlKeyName(keyIt->second));
                } else {
                    ImGui::SetTooltip(tr("Key: %s (click to re-learn, right-click to remove)"), sdlKeyName(keyIt->second));
                }
            }
            if (ImGui::BeginPopupContextItem("##keymore")) {
                if (ImGui::MenuItem(trLabel("Remove"))) dropKey = name;
                ImGui::EndPopup();
            }
        } else {
            if (ImGui::SmallButton(keyLabel.c_str())) {
                mKeyLearnNodeName = name;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Keyboard Learn: the next key you press turns this effect on, then off"));
        }

        ImGui::PopID();
    }
    if (!dropKey.empty()) mKeyBindings.erase(dropKey);
    if (!dropPad.empty()) mGamepadBindings.erase(dropPad);

    ImGui::End();
}

// ── Binding update (called unconditionally, even when panel is hidden) ────────

void EffectRackPanel::learnGamepad(const std::string& node) {
    mGamepadLearnNodeName = node;
    if (auto* input = InputManager::instance()) mGamepad.start(input->getJoystick());
}

void EffectRackPanel::updateGamepad() {
    auto* im = InputManager::instance();
    auto* animator = Animator::instance();
    if (!im || !animator) return;
    auto& gm = im->getJoystick();

    if (!mGamepadLearnNodeName.empty()) {
        // Seul un bouton allume et éteint : un stick ou une gâchette n'est pas retenu.
        const auto* control = mGamepad.moved(gm);
        if (control && control->button) {
            mGamepadBindings[mGamepadLearnNodeName] = control->name;
            mGamepadPrevButtonState[mGamepadLearnNodeName] = true;      // l'appui qui apprend ne bascule pas
            mGamepadLearnNodeName.clear();
        }
    }

    for (const auto& [nodeName, source] : mGamepadBindings) {
        auto* node = animator->getRegisteredNode(nodeName);
        const auto* control = findGamepadControl(source);
        if (!node || !control || !control->button) continue;

        bool pressed = gm.isButtonDown(0, control->id);
        bool& prev = mGamepadPrevButtonState[nodeName];

        // Un jeu, pas une modification : comme en MIDI, il n'entre pas dans l'historique.
        if (pressed && !prev) node->setEnabled(!node->isEnabled());
        prev = pressed;
    }
}

// ── Keyboard learn ───────────────────────────────────────────────────────────

bool EffectRackPanel::handleKeyEvent(const SDL_Event& evt) {
    if (mKeyLearnNodeName.empty()) return false;
    if (evt.type != SDL_EVENT_KEY_DOWN) return false;

    SDL_Keycode key = evt.key.key;
    if (key == SDLK_ESCAPE) { cancelLearn(); return true; }

    // On écrit dans un champ, ou le nœud n'est plus là : il n'y a plus rien à apprendre.
    if (ImGui::GetIO().WantTextInput || !Animator::instance()->getRegisteredNode(mKeyLearnNodeName)) {
        cancelLearn();
        return false;
    }
    // Un raccourci suit son chemin.
    if (evt.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) return false;

    // Ces touches ne se relient pas seules.
    if (key == SDLK_LSHIFT || key == SDLK_RSHIFT ||
        key == SDLK_LCTRL || key == SDLK_RCTRL ||
        key == SDLK_LALT || key == SDLK_RALT ||
        key == SDLK_LGUI || key == SDLK_RGUI ||
        key == SDLK_CAPSLOCK || key == SDLK_NUMLOCKCLEAR) {
        return false;
    }
    if (isTaken(evt.key)) {
        ToastSystem::instance().toast(trWith("{} already has a role in BBFx: choose another key", sdlKeyName(key)), ToastSeverity::Warning, 4.0f);
        return true;            // l'apprentissage continue
    }

    // Remove any existing binding for this key (avoid duplicates)
    for (auto it = mKeyBindings.begin(); it != mKeyBindings.end(); ) {
        if (it->second == key && it->first != mKeyLearnNodeName) {
            std::cout << "[EffectRack] Key " << sdlKeyName(key)
                      << " reassigned from '" << it->first << "'" << std::endl;
            it = mKeyBindings.erase(it);
        } else {
            ++it;
        }
    }

    mKeyBindings[mKeyLearnNodeName] = key;

    if (isConflictingKey(key)) {
        std::cout << "[EffectRack] WARNING: " << sdlKeyName(key)
                  << " no longer answers as a global shortcut" << std::endl;
    }

    std::cout << "[EffectRack] Key: " << mKeyLearnNodeName
              << " -> " << sdlKeyName(key) << std::endl;
    mKeyLearnNodeName.clear();
    return true;  // consumed
}

bool EffectRackPanel::pressKey(SDL_Keycode key) {
    bool used = false;
    for (const auto& [name, bound] : mKeyBindings) {
        auto* node = bound == key ? Animator::instance()->getRegisteredNode(name) : nullptr;
        if (!node) continue;
        node->setEnabled(!node->isEnabled());
        used = true;
    }
    return used;
}

// ── Helpers ──────────────────────────────────────────────────────────────────

const char* EffectRackPanel::sdlKeyName(SDL_Keycode key) {
    return SDL_GetKeyName(key);
}

bool EffectRackPanel::isTaken(const SDL_KeyboardEvent& key) {
    const auto code = key.key;
    // En AZERTY, le tiret est sur la touche 6 : c'est la touche 6 (même règle que StudioApp::handleShortcut).
    const bool digit = key.scancode >= SDL_SCANCODE_1 && key.scancode <= SDL_SCANCODE_0;
    return code == SDLK_SPACE || code == SDLK_F11 || (code >= SDLK_F1 && code <= SDLK_F9) || code == SDLK_KP_PLUS || code == SDLK_KP_MINUS
        || (!digit && (code == SDLK_PLUS || code == SDLK_EQUALS || code == SDLK_MINUS));
}

bool EffectRackPanel::isConflictingKey(SDL_Keycode key) {
    // Pads et vues gardées : la place sur le clavier, comme dans StudioApp.
    const auto place = SDL_GetScancodeFromKey(key, nullptr);
    if (place >= SDL_SCANCODE_1 && place <= SDL_SCANCODE_9) return true;
    static constexpr SDL_Scancode kPads[] = {SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T};
    static constexpr SDL_Keycode kOthers[] = {
        SDLK_DELETE, SDLK_HOME, SDLK_TAB, SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN, SDLK_KP_1, SDLK_KP_3, SDLK_KP_7,
        SDLK_G, SDLK_R, SDLK_S, SDLK_A, SDLK_E, SDLK_T, SDLK_F, SDLK_H, SDLK_M, SDLK_L};
    const auto in = [](const auto& list, auto one) { return std::find(std::begin(list), std::end(list), one) != std::end(list); };
    return in(kPads, place) || in(kOthers, key);
}

// ── Serialisation ────────────────────────────────────────────────────────────

void EffectRackPanel::renameNode(const std::string& from, const std::string& to) {
    const auto move = [&](auto& bindings) {
        auto entry = bindings.extract(from);
        if (entry.empty()) return;
        bindings.erase(to);             // une liaison restée d'un nœud supprimé qui portait ce nom
        entry.key() = to;
        bindings.insert(std::move(entry));
    };
    move(mGamepadBindings);
    move(mKeyBindings);
    if (mGamepadLearnNodeName == from) mGamepadLearnNodeName = to;
    if (mKeyLearnNodeName == from) mKeyLearnNodeName = to;
}

void EffectRackPanel::forgetNode(const std::string& name) {
    if (mKeyLearnNodeName == name || mGamepadLearnNodeName == name) cancelLearn();
}

nlohmann::json EffectRackPanel::toJson() const {
    nlohmann::json j;

    // Key bindings
    nlohmann::json keys = nlohmann::json::object();
    for (const auto& [nodeName, key] : mKeyBindings) {
        keys[nodeName] = static_cast<int>(key);
    }
    j["keyBindings"] = keys;

    // Gamepad bindings
    nlohmann::json gp = nlohmann::json::object();
    for (const auto& [nodeName, source] : mGamepadBindings) {
        gp[nodeName] = source;
    }
    j["gamepadBindings"] = gp;

    // MIDI bindings are handled by MidiLearnManager (no duplication)
    return j;
}

bool EffectRackPanel::cancelLearn() {
    const bool learning = !mKeyLearnNodeName.empty() || !mGamepadLearnNodeName.empty();
    mKeyLearnNodeName.clear();
    mGamepadLearnNodeName.clear();
    return learning;
}

void EffectRackPanel::fromJson(const nlohmann::json& j) {
    cancelLearn();
    mKeyBindings.clear();
    mGamepadBindings.clear();

    if (j.contains("keyBindings") && j["keyBindings"].is_object()) {
        for (auto& [nodeName, val] : j["keyBindings"].items()) {
            mKeyBindings[nodeName] = static_cast<SDL_Keycode>(val.get<int>());
        }
    }

    if (j.contains("gamepadBindings") && j["gamepadBindings"].is_object()) {
        for (auto& [nodeName, val] : j["gamepadBindings"].items()) {
            mGamepadBindings[nodeName] = val.get<std::string>();
        }
    }
}

} // namespace bbfx
