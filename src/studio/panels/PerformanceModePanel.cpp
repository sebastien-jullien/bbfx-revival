#include "PerformanceModePanel.h"
#include "../../core/Language.h"
#include "PanelText.h"
#include "../ShownNames.h"
#include <format>
#include "../ResourceEnumerator.h"
#include "../ToastSystem.h"
#include "../Debugger.h"
#include "../LightLooks.h"
#include "../LightRig.h"
#include "../PresetLoader.h"
#include "../StudioEngine.h"
#include "../commands/CommandManager.h"
#include "../nodes/PostProcessNode.h"
#include "../nodes/ControlsNode.h"
#include "../nodes/SceneNode.h"
#include "../../core/Score.h"
#include "../../core/Transport.h"
#include "../../core/Stage.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../../core/AnimationPort.h"
#include "../../core/PrimitiveNodes.h"
#include "../../audio/AudioAnalyzer.h"
#include "../../audio/BeatDetector.h"

#include "../../core/ParamSpec.h"
#include "../../core/PortRef.h"
#include "../../midi/MidiLearnManager.h"
#include "../SurfaceMap.h"
#include "../OutputManager.h"

#include <imgui.h>
#include <sol/sol.hpp>
#include <GL/gl.h>
#include <OgreRoot.h>
#include <OgreViewport.h>
#include <OgreSceneManager.h>
#include <OgreCamera.h>
#include <algorithm>
#include <set>
#include <iostream>
#include <filesystem>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <tuple>
#include <utility>

namespace bbfx {

/// Étiquette d'office d'un pad. Le pad la coupe à sa largeur, à la lettre entière.
static std::string autoLabel(const std::string& action) {
    if (action.empty()) return "+";
    if (action == "blackout") return "Blackout";
    if (action == "freeze") return "Freeze";
    if (action == "flash") return "Flash";
    if (auto look = LightRig::lookOf(action); !look.empty()) return look;
    const auto colon = action.find(':');
    if (colon == std::string::npos) return action;
    const std::string kind = action.substr(0, colon), target = action.substr(colon + 1);
    if (kind == "chord" || kind == "scene" || kind == "section") return target;
    if (kind == "enable") return trWith("En {}", target);
    if (kind == "disable") return trWith("Di {}", target);
    if (kind == "preset") return "P:" + target;
    if (kind == "compositor") return "C:" + target;
    if (kind == "set_param") {
        const auto equal = target.rfind('=');
        const auto ref = PortRef::split(target.substr(0, equal));
        return "S:" + (ref.port.empty() ? target : ref.port + (equal == std::string::npos ? "" : target.substr(equal)));
    }
    return action;
}

FaderInput PerformanceModePanel::faderInput(AnimationNode& node, const std::string& port, float value) {
    const auto [low, high] = node.inputRange(port);
    return {port, low, high, value};
}

std::vector<FaderInput> PerformanceModePanel::mainInputs(AnimationNode& node) {
    static const char* const kNames[] = {"amplitude", "displacement", "speed", "frequency", "scale", "intensity", "density",
                                         "amount", "radius", "power", "alpha", "mix", "hue", "decay", "attack"};
    std::vector<FaderInput> found;
    for (const auto& [port, input] : node.getInputs()) {
        // Une composante seule (position.x, scale.y) ou une entrée déjà pilotée n'est pas un réglage de scène.
        if (port.find('.') != std::string::npos || !Animator::instance()->getSourceNodes(input).empty()) continue;
        std::string lower = port;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (std::any_of(std::begin(kNames), std::end(kNames), [&](const char* n) { return lower.find(n) != std::string::npos; }))
            found.push_back(faderInput(node, port, input->getValue()));
    }
    return found;
}

void PerformanceModePanel::assign(FaderSlot& fader, const std::string& node, const FaderInput& input) {
    fader.nodeName = node;
    fader.portName = input.port;
    fader.minVal = input.min;
    fader.maxVal = input.max;
    fader.value = input.value;
    fader.lent.clear();
}

void PerformanceModePanel::lendControls() {
    auto* animator = Animator::instance();
    if (!animator) return;
    const auto& shown = Stages::instance().getMix().to;
    std::vector<std::tuple<std::string, const ControlsNode::Knob*>> knobs;
    for (const auto* controls : animator->nodesOf<ControlsNode>())
        if (controls->getStage() == shown)
            for (const auto& knob : controls->getKnobs()) knobs.emplace_back(controls->getName(), &knob);
    auto next = knobs.begin();
    for (auto& fader : mFaders) {
        if (!fader.nodeName.empty() && fader.lent.empty()) continue;
        if (next == knobs.end()) { fader = {}; continue; }
        const auto& [node, knob] = *next++;
        if (fader.nodeName == node && fader.portName == knob->id) continue;
        fader = {node, knob->id, knob->value, 0.0f, 1.0f, knob->label};
    }
}

/// Raccourcit un texte à la largeur donnée.
/// Accords allumés dans le système d'accords Lua.
static std::vector<std::string> activeChords(sol::state& lua) {
    std::vector<std::string> names;
    if (sol::optional<sol::table> active = lua["ChordSystem"]["_active"])
        for (const auto& [name, on] : *active)
            if (on.as<bool>()) names.push_back(name.as<std::string>());
    return names;
}

/// Éteint tous les accords, puis allume ceux de la liste.
static void setActiveChords(sol::state& lua, const std::vector<std::string>& names) {
    sol::optional<sol::table> chords = lua["ChordSystem"];
    if (!chords) return;
    (*chords)["panic"](*chords);
    for (const auto& name : names) (*chords)["activate"](*chords, name);
}

PerformanceModePanel::PerformanceModePanel(sol::state& lua) : mLua(lua) { reset(); }

void PerformanceModePanel::reset() {
    static const char* defaultChords[16] = {
        "Intro","Verse","Chorus","Bridge",
        "Drop","Build","Break","Outro",
        "FX1","FX2","FX3","FX4",
        "Trig1","Trig2","Trig3","Trig4"
    };
    std::array<TriggerSlot, 16> page{};
    for (int i = 0; i < 16; ++i) {
        page[i].label = defaultChords[i];
        page[i].action = std::string("chord:") + defaultChords[i];
        page[i].hue = static_cast<float>(i % 4) / 4.0f;
    }
    mTriggerPages = {page};
    mCurrentTriggerPage = 0;
    for (auto& fader : mFaders) fader = {};
    mWheelPresets.clear();
    mWheelInstances.clear();
    mWheelSelection = 0;
    mMacroRunner.cancel();
    mAwaitedPresets.clear();
    mChordSnapshots.clear();
    mChordZoneSnapshots.clear();
    mChordOrder.clear();
    mSides[0] = mSides[1] = {};
    mRestSnapshot = {};
    mRestZones.clear();
    mFadeAtRest = false;
    mCrossfadePos = 0.0f;
    mAppliedPos = -1.0f;
    mCrossfadeActive = mAutoFading = false;
}

static const char* const kBandNames[5] = {trLater("Sub"), trLater("Low"), trLater("Mid"), trLater("High"), trLater("Air")};
/// Écart entre deux barres de niveau, nom compris.
static float levelStep() {
    float widest = 28.0f;
    for (const char* name : kBandNames) widest = std::max(widest, ImGui::CalcTextSize(tr(name)).x);
    return widest + 6.0f;
}
// Le tempo en grand, à droite des niveaux : son début et sa fin dans la vue.
static float tempoStart() { return 10.0f + 5 * levelStep() + 20.0f; }
static std::string shownTempo() { return std::format("{:.0f} BPM", RootTimeNode::instance() ? RootTimeNode::instance()->getBPM() : 0.0f); }
static float tempoEnd() { return tempoStart() + ImGui::GetFont()->CalcTextSizeA(36.0f, FLT_MAX, 0.0f, shownTempo().c_str()).x; }

/// Largeur d'une des quatre colonnes de pads et de faders.
static float cellWidth() {
    return std::floor((ImGui::GetContentRegionAvail().x - 3.0f * ImGui::GetStyle().ItemSpacing.x) / 4.0f);
}

MidiLearnTarget PerformanceModePanel::midiTarget(const char* type, int index) {
    MidiLearnTarget target;
    target.type = type;
    target.index = index;
    return target;
}

std::string PerformanceModePanel::midiSource(const MidiLearnTarget& target) {
    const auto* binding = MidiLearnManager::instance().find(target);
    if (!binding) return {};
    std::string text = (binding->midiType == "cc" ? "CC " : "Note ") + std::to_string(binding->number);
    if (binding->channel > 0) text += " ch " + std::to_string(binding->channel);
    return text;
}

void PerformanceModePanel::toggleFaderLearn(int index) {
    auto& learn = MidiLearnManager::instance();
    const auto target = midiTarget("fader", index);
    if (learn.isLearning(target)) learn.cancelLearn();
    else learn.startLearn(target);
}

void PerformanceModePanel::writeFader(const FaderSlot& fader, bool record) {
    auto* port = findInput({fader.nodeName, fader.portName});
    if (!port) return;
    port->setValue(fader.value);
    if (record && mIsRecording && mRecordValueCb) mRecordValueCb(fader.nodeName, fader.portName, fader.value, mCurrentBeat);
}

void PerformanceModePanel::moveFader(int index, float part) {
    if (index < 0 || index >= static_cast<int>(std::size(mFaders))) return;
    auto& fader = mFaders[index];
    fader.value = fader.minVal + part * (fader.maxVal - fader.minVal);
    writeFader(fader, true);
}

void PerformanceModePanel::nudgeFader(float part) {
    const auto& fader = mFaders[mChosenFader];
    if (fader.maxVal > fader.minVal)
        moveFader(mChosenFader, std::clamp((fader.value - fader.minVal) / (fader.maxVal - fader.minVal) + part, 0.0f, 1.0f));
}

void PerformanceModePanel::holdTrigger(int slot, bool pressed) {
    if (mTriggerPages.empty() || slot < 0 || slot >= static_cast<int>(mTriggerPages[mCurrentTriggerPage].size())) return;
    if (pressed) {
        auto& trig = mTriggerPages[mCurrentTriggerPage][slot];
        trig.held = trig.momentary;
        if (trig.held) press(trig, true);
        else clickTrigger(mCurrentTriggerPage, slot);
        return;
    }
    // Le pad tenu peut être sur une page quittée depuis.
    for (auto& page : mTriggerPages)
        if (auto& trig = page[static_cast<std::size_t>(slot)]; std::exchange(trig.held, false)) press(trig, false);
}

/// Un pad « Momentary » suit l'appui. Ce qui est allumé d'ailleurs, par une prise ou par un noir d'urgence, n'est pas à lui : le
/// lâcher n'y touche pas.
void PerformanceModePanel::press(TriggerSlot& trig, bool pressed) {
    if (pressed) {
        if (trig.mine || (trig.active && !launches(trig))) return;
        trig.active = trig.mine = true;
        return activateTrigger(trig);
    }
    if (!std::exchange(trig.mine, false) || !trig.active) return;
    trig.active = false;
    deactivateTrigger(trig);
}

void PerformanceModePanel::letGo() {
    for (auto& page : mTriggerPages)
        for (auto& trig : page)
            if (trig.mine && !trig.held && trig.drawn != ImGui::GetFrameCount()) press(trig, false);
}

void PerformanceModePanel::noteItem(const char* name) { note(name, ImGui::GetItemRectMin(), ImGui::GetItemRectMax()); }

void PerformanceModePanel::update(float beat, float played) {
    mCurrentBeat = beat;
    lendControls();
    followStates();
    followAwaitedPresets();
    advanceMacro(played);
    advanceCrossfade(played);
}

void PerformanceModePanel::render(StudioEngine* engine, float beside) {
    mLayout.clear();
    // Fill the entire screen with the OGRE viewport
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize({vp->WorkSize.x - beside, vp->WorkSize.y});
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::Begin("##PerfMode", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav);

    // L'image prend quatre cinquièmes de la largeur ; la colonne garde de quoi lire ses boutons.
    ImVec2 avail = ImGui::GetContentRegionAvail();
    float viewW = avail.x - std::clamp(avail.x * 0.20f, std::min(ImGui::GetFontSize() * 20.0f, avail.x * 0.4f), avail.x * 0.4f);
    float viewH = avail.y;

    // L'image vient d'être calculée, effets compris, au début de cette image du programme.
    if (engine) {
        ImTextureID texId = engine->getRenderTextureID();
        if (texId) {
            int winW = 0, winH = 0;
            SDL_GetWindowSize(engine->getSDLWindow(), &winW, &winH);
            const CoveringPart part(static_cast<float>(winW), static_cast<float>(winH), viewW, viewH);
            ImGui::Image(texId, {viewW, viewH}, part.from, part.to);
            mViewCorner = {ImGui::GetItemRectMax().x - 10.0f, ImGui::GetItemRectMax().y - 10.0f};
        }
    }

    // Right column: trigger grid + faders
    ImGui::SameLine();
    ImGui::BeginChild("##PerfRight", {avail.x - viewW - 4, viewH}, false);
    if (LightDeskBar::isNeeded()) {
        mLightDesk.noted = [this](const char* name) { noteItem(name); };
        mLightDesk.render();
        ImGui::Separator();
    }
    renderTriggerGrid();
    ImGui::Separator();
    renderFaders();
    ImGui::Separator();
    renderCrossfader();
    ImGui::Separator();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled(tr("F5 or Esc: back to the workspace. 1 to 9, then the row below: pads. Left, Right: choose a fader. Up, Down: move it. Tab: next pads. Space: pause."));
    ImGui::PopTextWrapPos();
    ImGui::EndChild();

    // Bottom overlays (drawn over the viewport)
    renderVUMeters();
    renderBPMOverlay();

    // Preset wheel (top-left of viewport)
    ImGui::SetCursorPos({10, 10});
    renderPresetWheel();

    // Bas de la vue : niveaux à gauche, tempo, PANIC au centre.
    // Vue étroite : le bouton passe après le tempo, qui se lit toujours.
    ImGui::SetCursorPos({std::max(viewW / 2 - 60, tempoEnd() + 12.0f), viewH - 50});
    renderPanicButton();
    noteItem("panic");

    // Beat flash border
    {
        float beatFrac = 0.0f;
        auto* rootTime = RootTimeNode::instance();
        if (rootTime) {
            auto& outs = rootTime->getOutputs();
            auto bfIt = outs.find("beatFrac");
            if (bfIt != outs.end()) beatFrac = bfIt->second->getValue();
        }
        float alpha = std::max(0.0f, 1.0f - beatFrac * 3.0f) * 0.4f;
        if (alpha > 0.01f) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 wp = ImGui::GetWindowPos();
            ImVec2 ws = ImGui::GetWindowSize();
            dl->AddRect(wp, {wp.x + ws.x, wp.y + ws.y},
                IM_COL32(0, 220, 220, static_cast<int>(alpha * 255)), 0, 0, 3.0f);
        }
    }

    ImGui::End();
}

/// Battements demandés par « wait:4 » ; rien si le texte n'est pas une durée.
static std::optional<float> waitBeats(const std::string& action) {
    const char* const text = action.c_str() + 5;
    char* end = nullptr;
    const float beats = std::strtof(text, &end);
    const bool read = end != text;
    while (std::isspace(static_cast<unsigned char>(*end))) ++end;
    if (!read || *end || !std::isfinite(beats) || beats < 0.0f) return std::nullopt;
    return beats;
}

void PerformanceModePanel::advanceMacro(float played) {
    auto& run = mMacroRunner;
    if (!run.running) return;
    const LightRig::Acting acting(run.by);
    run.left -= played;
    if (run.currentIndex < static_cast<int>(run.pendingActions.size()) && run.left <= 0.0f) {
        // Le rang avance d'abord : une ligne qui échoue n'est pas rejouée à l'image suivante.
        const std::string action = run.pendingActions[run.currentIndex++];
        if (action.starts_with("wait:")) {
            const auto beats = waitBeats(action);
            if (!beats) ToastSystem::instance().toast(trWith("Macro: '{}' is not a number of beats", action), ToastSeverity::Warning, 5.0f);
            run.left += beats.value_or(0.0f);
        } else {
            const int page = run.page, slot = run.slot;
            if (const int preset = executeTriggerAction(action); preset && page >= 0 && page < static_cast<int>(mTriggerPages.size()) && slot >= 0)
                mTriggerPages[page][slot].presetInstances.push_back(preset);
        }
    }
    if (run.currentIndex >= static_cast<int>(run.pendingActions.size())) run.running = false;
}

void PerformanceModePanel::renderTriggerGrid() {
    if (mTriggerPages.empty()) return;

    // Page indicator
    ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, tr("TRIGGER  Page %d/%d"),
                       mCurrentTriggerPage + 1, static_cast<int>(mTriggerPages.size()));
    ImGui::SameLine();
    if (ImGui::SmallButton("+##addPage")) {
        mTriggerPages.push_back(std::array<TriggerSlot, 16>{});
    }

    // Le calage n'a de sens que si le projet a des scènes.
    if (!Animator::instance()->nodesOf<SceneNode>().empty()) {
        static constexpr std::pair<const char*, int> kGrids[] = {{trLater("now"), 0}, {trLater("on the beat"), 1}, {trLater("on the bar"), 4}, {trLater("every 4 bars"), 16}};
        const auto* chosen = std::find_if(std::begin(kGrids), std::end(kGrids), [&](const auto& g) { return g.second == mSceneGrid; });
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::BeginCombo("##sceneGrid", chosen == std::end(kGrids) ? tr("scenes") : trWith("Scenes: {}", tr(chosen->first)).c_str())) {
            for (const auto& [label, beats] : kGrids)
                if (ImGui::Selectable(trLabel(label), beats == mSceneGrid)) mSceneGrid = beats;
            ImGui::EndCombo();
        }
        noteItem("scene_grid");
    }

    auto& page = mTriggerPages[mCurrentTriggerPage];
    const float cell = cellWidth();

    for (int i = 0; i < 16; ++i) {
        if (i % 4 != 0) ImGui::SameLine();

        auto& trig = page[i];

        // Color: use hue with saturation/value based on active state
        float r, g, b;
        if (trig.active) {
            float glow = 0.9f;
            auto* rootTime = RootTimeNode::instance();
            if (rootTime) {
                auto& outs = rootTime->getOutputs();
                auto bfIt = outs.find("beatFrac");
                if (bfIt != outs.end()) {
                    float bf = bfIt->second->getValue();
                    glow = 0.7f + 0.3f * (1.0f - bf);
                }
            }
            ImGui::ColorConvertHSVtoRGB(trig.hue, 0.5f, glow, r, g, b);
        } else {
            ImGui::ColorConvertHSVtoRGB(trig.hue, 0.6f, 0.3f, r, g, b);
        }
        ImGui::PushStyleColor(ImGuiCol_Button, {r, g, b, 0.95f});

        // Node activity indicator
        auto* animator = Animator::instance();
        std::string prefix;
        if (!trig.action.empty()) {
            auto cp = trig.action.find(':');
            if (cp != std::string::npos) prefix = trig.action.substr(0, cp);
        }
        // Chord snapshot indicator (cyan dot top-right)
        if (prefix == "chord") {
            auto chordTarget = trig.action.substr(trig.action.find(':') + 1);
            if (hasChordSnapshot(chordTarget)) {
                ImGui::GetWindowDrawList()->AddCircleFilled(
                    {ImGui::GetCursorScreenPos().x + cell - 6, ImGui::GetCursorScreenPos().y + 4}, 4.0f,
                    IM_COL32(0, 220, 220, 255));
            }
        }
        if (prefix == "enable" || prefix == "disable") {
            auto target = trig.action.substr(trig.action.find(':') + 1);
            if (animator) {
                auto* node = animator->getRegisteredNode(target);
                if (node) {
                    ImU32 dotCol = node->isEnabled() ? IM_COL32(0, 200, 0, 255) : IM_COL32(120, 120, 120, 255);
                    ImGui::GetWindowDrawList()->AddCircleFilled(
                        {ImGui::GetCursorScreenPos().x + cell - 6, ImGui::GetCursorScreenPos().y + 4}, 4.0f, dotCol);
                } else {
                    ImGui::GetWindowDrawList()->AddCircleFilled(
                        {ImGui::GetCursorScreenPos().x + cell - 6, ImGui::GetCursorScreenPos().y + 4}, 4.0f,
                        IM_COL32(255, 140, 0, 255));
                }
            }
        }

        // Les gestes du pupitre portent le mot de leur bouton ; les autres, celui d'une partie ou d'un nom à soi.
        const bool named = isLight(trig) && trig.action.find(':') == std::string::npos && trig.label == autoLabel(trig.action);
        std::string lbl = fitText(named ? tr(trig.label.c_str()) : Language::instance().partName(trig.label), cell - 6.0f) + "###tg" + std::to_string(i);
        const bool look = isLight(trig) && trig.action.starts_with("look:");
        if (look) ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, {0.5f, 1.0f});        // le nom sous la vignette
        ImGui::Button(lbl.c_str(), {cell, 48});
        noteItem("pad");
        if (look) {
            ImGui::PopStyleVar();
            const ImVec2 from = ImGui::GetItemRectMin(), to = ImGui::GetItemRectMax();
            LightDeskBar::drawLook(*ImGui::GetWindowDrawList(), {from.x + 3.0f, from.y + 3.0f}, {to.x - 3.0f, to.y - ImGui::GetTextLineHeight() - 4.0f}, LightRig::lookOf(trig.action));
        }
        // Tooltip with full action description
        if (ImGui::IsItemHovered() && !(trig.action.empty() && trig.macroActions.empty())) {
            std::string does = trig.macroActions.empty() ? trig.action : std::string();
            for (const auto& line : trig.macroActions) does += (does.empty() ? "" : "\n") + line;
            ImGui::SetTooltip("%s", does.c_str());
        }
        if (trig.momentary) {
            // Momentary: active while button held
            trig.drawn = ImGui::GetFrameCount();
            press(trig, ImGui::IsItemActive() || trig.held);
        } else {
            // Toggle: flip on click
            if (ImGui::IsItemClicked()) strike(trig);
        }
        ImGui::PopStyleColor();

        // Right-click context menu for trigger assignment
        std::string ctxTrig = "##trigCtx" + std::to_string(i);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            ImGui::OpenPopup(ctxTrig.c_str());
        }
        if (ImGui::BeginPopup(ctxTrig.c_str())) {
            ImGui::TextDisabled(tr("Assign Action"));
            if (animator) {
                if (ImGui::BeginMenu(trLabel("Enable Node"))) {
                    for (auto& name : animator->getVisibleNodeNames()) {
                        if (ImGui::MenuItem(name.c_str())) {
                            const std::string action = "enable:" + name;
                            give(trig, action, autoLabel(action));
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(trLabel("Disable Node"))) {
                    for (auto& name : animator->getVisibleNodeNames()) {
                        if (ImGui::MenuItem(name.c_str())) {
                            const std::string action = "disable:" + name;
                            give(trig, action, autoLabel(action));
                        }
                    }
                    ImGui::EndMenu();
                }
                // Toggle Compositor sub-menu
                if (ImGui::BeginMenu(trLabel("Toggle Compositor"))) {
                    for (auto& name : animator->getVisibleNodeNames()) {
                        auto* node = animator->getRegisteredNode(name);
                        if (dynamic_cast<PostProcessNode*>(node)) {
                            if (ImGui::MenuItem(name.c_str())) {
                                const std::string action = "compositor:" + name;
                                give(trig, action, autoLabel(action));
                            }
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(trLabel("Go to Scene"))) {
                    bool any = false;
                    for (const auto& name : animator->getVisibleNodeNames()) {
                        if (!SceneNode::find(name)) continue;
                        any = true;
                        if (ImGui::MenuItem(name.c_str())) {
                            give(trig, "scene:" + name, name);
                        }
                    }
                    if (!any) ImGui::TextDisabled(tr("(this project has no scene)"));
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(trLabel("Go to Section"))) {
                    for (const auto& section : Score::instance().sections)
                        if (ImGui::MenuItem(Language::instance().partLabel(section.name).c_str())) {
                            give(trig, "section:" + section.name, section.name);
                        }
                    if (Score::instance().sections.empty()) ImGui::TextDisabled(tr("(the score is empty)"));
                    ImGui::EndMenu();
                }
                // Set Param sub-menu
                if (ImGui::BeginMenu(trLabel("Set Param"))) {
                    for (auto& nodeName : animator->getVisibleNodeNames()) {
                        auto* node = animator->getRegisteredNode(nodeName);
                        if (!node) continue;
                        if (ImGui::BeginMenu(nodeName.c_str())) {
                            for (auto& [portName, port] : node->getInputs()) {
                                ImGui::PushID((nodeName + "." + portName).c_str());
                                const auto shown = Language::instance().portName(node->getTypeName(), portName);
                                if (ImGui::BeginMenu(std::format("{} = {:.2f}###{}", shown, port->getValue(), portName).c_str())) {
                                    static float edited = 0.0f;
                                    if (ImGui::IsWindowAppearing()) edited = port->getValue();
                                    ImGui::SetNextItemWidth(100);
                                    ImGui::InputFloat(trLabel("Value"), &edited);
                                    if (ImGui::Button(trLabel("Assign"))) {
                                        const std::string action = "set_param:" + nodeName + "." + portName + "=" + std::format("{}", edited);     // en entier
                                        give(trig, action, autoLabel(action));
                                        ImGui::CloseCurrentPopup();
                                    }
                                    ImGui::SameLine();
                                    if (ImGui::Button(trLabel("Reset"))) {
                                        edited = port->getValue();
                                    }
                                    ImGui::EndMenu();
                                }
                                ImGui::PopID();
                            }
                            ImGui::EndMenu();
                        }
                    }
                    ImGui::EndMenu();
                }
            }
            chordMenu(trig);
            lightMenu(trig);
            // Load Preset sub-menu
            if (ImGui::BeginMenu(trLabel("Load Preset"))) {
                for (const auto& name : ResourceEnumerator::listPresets()) {
                    if (ImGui::MenuItem(name.c_str())) {
                        const std::string action = "preset:" + name;
                        give(trig, action, autoLabel(action));
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();

            // Macro editor (v3.2.5)
            if (ImGui::BeginMenu(trLabel("Edit Macro"))) {
                ImGui::TextDisabled(tr("Actions sequence (one per line):"));
                for (int mi = 0; mi < static_cast<int>(trig.macroActions.size()); ++mi) {
                    ImGui::PushID(mi);
                    char buf[128] = {};
                    std::strncpy(buf, trig.macroActions[mi].c_str(), sizeof(buf) - 1);
                    ImGui::SetNextItemWidth(200);
                    if (ImGui::InputText("##macroAction", buf, sizeof(buf))) {
                        trig.macroActions[mi] = buf;
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("X##del")) {
                        trig.macroActions.erase(trig.macroActions.begin() + mi);
                        mi--;
                        if (trig.macroActions.empty()) trig.label = autoLabel(trig.action);
                    }
                    ImGui::PopID();
                }
                if (ImGui::SmallButton(trLabel("+ Add Action"))) {
                    if (trig.macroActions.empty()) give(trig, trig.action, trig.label);      // le pad rend d'abord ce qu'il tenait
                    trig.macroActions.push_back("enable:");
                }
                ImGui::Separator();
                ImGui::TextDisabled(tr("Types: scene: section: chord: enable: disable: preset: reset: compositor: set_param: look: blackout freeze flash wait:"));
                if (!trig.macroActions.empty()) {
                    trig.label = "M:" + std::to_string(trig.macroActions.size());
                }
                ImGui::EndMenu();
            }

            // Chord snapshot capture/clear (only for chord: triggers)
            if (trig.action.rfind("chord:", 0) == 0) {
                std::string chordName = trig.action.substr(6);
                ImGui::Separator();
                if (hasChordSnapshot(chordName)) {
                    ImGui::TextDisabled(tr("Snapshot: captured"));
                    if (ImGui::MenuItem(trLabel("Clear Snapshot"))) {
                        removeChordSnapshot(chordName);
                    }
                } else {
                    if (ImGui::MenuItem(trLabel("Capture Current as Snapshot"))) {
                        captureChordSnapshot(chordName);
                    }
                }
                // Zone snapshot (Scene) capture/clear (v3.4 Lot O)
                if (hasChordZoneSnapshot(chordName)) {
                    ImGui::TextDisabled(tr("Scene: captured (%d zones)"), mChordZoneSnapshots[chordName].zoneCount());
                    if (ImGui::MenuItem(trLabel("Clear Scene"))) {
                        removeChordZoneSnapshot(chordName);
                    }
                } else {
                    if (ImGui::MenuItem(trLabel("Capture Scene"))) {
                        if (mCurrentEngine && mCurrentEngine->getOutputManager() &&
                            mCurrentEngine->getOutputManager()->getSurfaceMap()) {
                            Ogre::Camera* cam = mCurrentEngine->getShownCamera();
                            captureChordZoneSnapshot(chordName,
                                *mCurrentEngine->getOutputManager()->getSurfaceMap(), cam);
                        }
                    }
                }
            }

            ImGui::Separator();
            // MIDI Learn for trigger
            {
                auto& mlm = MidiLearnManager::instance();
                const auto target = midiTarget("trigger", i);
                if (mlm.isLearning(target)) {
                    if (ImGui::MenuItem(trLabel("Cancel MIDI Learn"))) mlm.cancelLearn();
                } else if (ImGui::MenuItem(trLabel("MIDI Learn"))) {
                    mlm.startLearn(target);
                }
                if (const auto source = midiSource(target); !source.empty()) {
                    ImGui::TextDisabled(tr("MIDI: %s"), source.c_str());
                    if (ImGui::MenuItem(trLabel("Clear MIDI"))) mlm.removeBindings(target);
                }
            }
            ImGui::Separator();
            ImGui::SliderFloat(trLabel("Hue"), &trig.hue, 0.0f, 1.0f);
            ImGui::Checkbox(trLabel("Momentary"), &trig.momentary);
            if (ImGui::MenuItem(trLabel("Clear"))) {
                give(trig, "", "+");
            }
            ImGui::EndPopup();
        }
    }
}

void PerformanceModePanel::renderFaders() {
    ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, tr("FADERS"));
    ImGui::SameLine();
    if (ImGui::SmallButton(trLabel("Auto-assign"))) autoAssignAllFaders();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Give the free faders to the scene's main settings"));

    auto* animator = Animator::instance();
    const float cell = cellWidth();
    mHoveredFader = -1;
    for (int i = 0; i < 8; ++i) {
        if (i % 4 != 0) ImGui::SameLine();

        auto& slot = mFaders[i];
        std::string lbl = "##fader" + std::to_string(i);

        if (const auto* port = findInput({slot.nodeName, slot.portName})) slot.value = port->getValue();

        ImGui::BeginGroup();
        if (i == mChosenFader) ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
        ImGui::VSliderFloat(lbl.c_str(), {cell, 100}, &slot.value, slot.minVal, slot.maxVal, "");
        if (i == mChosenFader) ImGui::PopStyleColor();
        if (ImGui::IsItemActive()) mChosenFader = i;
        noteItem("fader");
        if (ImGui::IsItemHovered()) mHoveredFader = i;

        writeFader(slot, ImGui::IsItemActive());

        ImGui::Text("%.2f", slot.value);
        noteItem("fader");
        ImGui::SameLine(cell - 22.0f);
        {
            const auto target = midiTarget("fader", i);
            const bool midiLearning = MidiLearnManager::instance().isLearning(target);
            if (midiLearning) ImGui::PushStyleColor(ImGuiCol_Button, {1.0f, 0.0f, 1.0f, 1.0f});
            if (ImGui::SmallButton(("M##midi" + std::to_string(i)).c_str())) toggleFaderLearn(i);
            if (midiLearning) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered()) {
                const auto source = midiSource(target);
                ImGui::SetTooltip("%s", source.empty() ? tr("MIDI Learn") : ("MIDI " + source).c_str());
            }
            noteItem("fader");
        }
        // Nœud, puis entrée ; les noms entiers au survol.
        const bool assigned = !slot.portName.empty();
        ImGui::TextDisabled("%s", !assigned ? "---" : fitText(slot.lent.empty() ? slot.nodeName : Language::instance().knobName(slot.portName, slot.lent), cell).c_str());
        noteItem("fader");
        if (assigned && ImGui::IsItemHovered()) ImGui::SetTooltip("%s / %s", slot.nodeName.c_str(), shownPort(slot.nodeName, slot.portName).c_str());
        ImGui::TextColored(assigned ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "%s",
                           assigned && slot.lent.empty() ? fitText(shownPort(slot.nodeName, slot.portName), cell).c_str() : "");
        noteItem("fader");
        ImGui::EndGroup();

        // Right-click context menu for port assignment
        std::string ctxId = "##faderCtx" + std::to_string(i);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            ImGui::OpenPopup(ctxId.c_str());
        }
        if (ImGui::BeginPopup(ctxId.c_str())) {
            if (animator && ImGui::BeginMenu(trLabel("Quick Assign"))) {
                for (const auto& nodeName : animator->getVisibleNodeNames()) {
                    for (const auto& input : mainInputs(*animator->getRegisteredNode(nodeName))) {
                        const auto shown = std::format("{} / {} ({:.1f}-{:.1f})###{}.{}", nodeName, shownPort(nodeName, input.port), input.min, input.max, nodeName, input.port);
                        if (ImGui::MenuItem(shown.c_str())) assign(slot, nodeName, input);
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
            ImGui::TextDisabled(tr("Assign Port"));
            if (animator) {
                for (auto& name : animator->getVisibleNodeNames()) {
                    auto* node = animator->getRegisteredNode(name);
                    if (!node) continue;
                    if (ImGui::BeginMenu(name.c_str())) {
                        for (auto& [portName, port] : node->getInputs()) {
                            if (ImGui::MenuItem((Language::instance().portName(node->getTypeName(), portName) + "###" + portName).c_str())) {
                                assign(slot, name, faderInput(*node, portName, port->getValue()));
                            }
                        }
                        ImGui::EndMenu();
                    }
                }
            }
            ImGui::Separator();
            if (ImGui::MenuItem(trLabel("Clear"))) {
                slot = {};
            }
            ImGui::EndPopup();
        }
    }
}

void PerformanceModePanel::renderVUMeters() {
    // Les huit bandes de l'analyse en cinq barres : les deux du bout seules, les autres deux par deux. Sans nœud d'analyse, elles sont vides.
    auto* animator = Animator::instance();
    const bool foundAnalyzer = animator && !animator->nodesOf<AudioAnalyzerNode>().empty();
    mBands = {};
    if (foundAnalyzer) {
        const auto* heard = animator->nodesOf<AudioAnalyzerNode>().front();
        mBands[0] = heard->getBand(0);
        for (int i = 1; i < 4; ++i) mBands[static_cast<std::size_t>(i)] = (heard->getBand(2 * i - 1) + heard->getBand(2 * i)) / 2.0f;
        mBands[4] = heard->getBand(7);
    }

    if (!foundAnalyzer) {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec2 pos2 = ImGui::GetWindowPos();
        ImVec2 sz2  = ImGui::GetWindowSize();
        draw->AddText({pos2.x + 10.0f, pos2.y + sz2.y - 80.0f},
                      IM_COL32(120, 120, 120, 200), tr("No Audio"));
        note(tr("no audio"), {pos2.x + 10.0f, pos2.y + sz2.y - 80.0f},
             {pos2.x + 10.0f + ImGui::CalcTextSize(tr("No Audio")).x, pos2.y + sz2.y - 80.0f + ImGui::GetTextLineHeight()});
    }

    // VU meters shown as colored bars in the bottom-left of the viewport window
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos       = ImGui::GetWindowPos();
    ImVec2 sz        = ImGui::GetWindowSize();

    static const ImU32 cols[5] = {
        IM_COL32(200,50,50,200),   // Sub: red
        IM_COL32(0,200,255,200),   // Low: cyan
        IM_COL32(200,0,255,200),   // Mid: magenta
        IM_COL32(255,200,0,200),   // High: yellow
        IM_COL32(200,200,200,200), // Air: white
    };

    const float barW = 24.0f, maxH = 45.0f, step = levelStep();
    float x0 = pos.x + 10.0f;
    float yBase = pos.y + sz.y - 20.0f;

    for (int b = 0; b < 5; ++b) {
        const float h = std::min(1.0f, mBands[static_cast<std::size_t>(b)]) * maxH, x = x0 + b * step;
        draw->AddRectFilled({x, yBase - h}, {x + barW, yBase}, cols[b], 2.0f);
        draw->AddText({x, yBase + 2}, IM_COL32(180,180,180,200), tr(kBandNames[b]));
        note(tr("level"), {x, yBase + 2}, {x + ImGui::CalcTextSize(tr(kBandNames[b])).x, yBase + 2 + ImGui::GetTextLineHeight()});
    }
}

void PerformanceModePanel::renderBPMOverlay() {
    // BPM displayed large in the bottom center of the viewport
    ImVec2 pos = ImGui::GetWindowPos();
    ImVec2 sz  = ImGui::GetWindowSize();
    ImDrawList* draw = ImGui::GetWindowDrawList();

    const std::string shown = shownTempo();
    const char* bpmStr = shown.c_str();

    // Large text: use two passes (shadow then text) for readability
    const ImVec2 textPos = {pos.x + tempoStart(), pos.y + sz.y - 50.0f};
    const ImVec2 size = ImGui::GetFont()->CalcTextSizeA(36.0f, FLT_MAX, 0.0f, bpmStr);
    note(tr("bpm"), textPos, {textPos.x + size.x, textPos.y + size.y});
    draw->AddText(ImGui::GetFont(), 36.0f,
                  {textPos.x + 2, textPos.y + 2},
                  IM_COL32(0, 0, 0, 180), bpmStr);
    draw->AddText(ImGui::GetFont(), 36.0f,
                  textPos,
                  IM_COL32(0, 220, 220, 255), bpmStr);
}

// ── État de repos et PANIC ───────────────────────────────────────────────────

void PerformanceModePanel::captureRest() {
    mRestSnapshot.capture(*Animator::instance());
    mFadeAtRest = mCrossfadeActive;
    mRestFade = mCrossfadePos;
}

/// Copie attendue, ou encore dans la scène : Ctrl+Z la retire sans prévenir ce panneau.
static bool isThere(int id) {
    const auto* copy = PresetLoader::find(id);
    if (!copy || copy->state == PresetLoader::State::Failed) return false;
    return copy->state == PresetLoader::State::Pending || std::ranges::any_of(copy->nodes, [id](const std::string& node) {
        const auto* owner = PresetLoader::ownerOf(node);
        return owner && owner->id == id && Animator::instance()->getRegisteredNode(node);
    });
}

bool PerformanceModePanel::isLive() const {
    for (const auto& page : mTriggerPages)
        for (const auto& trig : page)
            if (trig.active && !shownState(trig)) return true;  // une scène ou une lampe à l'image n'est pas un effet en cours
    return mMacroRunner.running || !mRestZones.empty() || std::ranges::any_of(mWheelInstances, isThere)
        || (mCrossfadeActive && (!mFadeAtRest || mAutoFading || mCrossfadePos != mRestFade)) || !activeChords(mLua).empty();
}

std::vector<int> PerformanceModePanel::livePresets() const {
    std::vector<int> ids;
    for (const auto& page : mTriggerPages)
        for (const auto& trig : page) ids.insert(ids.end(), trig.presetInstances.begin(), trig.presetInstances.end());
    for (const auto& side : mSides)
        if (side.preset) ids.push_back(side.preset);
    ids.insert(ids.end(), mWheelInstances.begin(), mWheelInstances.end());
    return ids;
}

/// La scène dont ce relevé tient la caméra ; dans un projet d'avant, celle que voit le public.
static std::string sceneOf(const ZoneSnapshot& zones) { return zones.scene() ? *zones.scene() : SceneNode::shownName(); }

PerformanceModePanel::LiveState PerformanceModePanel::liveState() const {
    LiveState state;
    state.dag.capture(*Animator::instance());
    for (const auto& rest : mRestZones) {
        const std::string scene = sceneOf(rest);
        if (const auto s = stage(scene)) state.zones.emplace_back().capture(*s.map, s.camera, scene);
    }
    state.restZones = mRestZones;
    for (const auto& page : mTriggerPages) {
        auto& triggers = state.triggers.emplace_back();
        for (std::size_t i = 0; i < page.size(); ++i) triggers[i] = {page[i].active, page[i].presetInstances};
    }
    state.chords = activeChords(mLua);
    state.chordOrder = mChordOrder;
    state.wheel = mWheelInstances;
    std::copy(std::begin(mSides), std::end(mSides), std::begin(state.sides));
    state.crossfade = mCrossfadePos;
    state.crossfadeActive = mCrossfadeActive;
    state.fadeAtRest = mFadeAtRest;
    return state;
}

void PerformanceModePanel::backToRest() {
    mMacroRunner.cancel();
    mAwaitedPresets.clear();
    mAutoFading = mCrossfadeActive = false;
    mCrossfadePos = 0.0f;
    for (auto& side : mSides)
        if (side.preset) side = {};
    mWheelInstances.clear();
    for (auto& page : mTriggerPages)
        for (auto& trig : page) {
            trig.active = false;
            trig.presetInstances.clear();
        }
    setActiveChords(mLua, {});
    mChordOrder.clear();
    applyValues(mRestSnapshot.getData());   // vide tant qu'aucune scène n'est chargée : rien ne bouge
    restZones();
}

void PerformanceModePanel::restore(const LiveState& before) {
    applyValues(before.dag.getData());
    for (const auto& zones : before.zones)
        if (const auto s = stage(sceneOf(zones))) ZoneSnapshot::apply(zones, zones, 0.0f, *s.map, *s.outputs, s.camera);
    mRestZones = before.restZones;
    for (std::size_t p = 0; p < std::min(mTriggerPages.size(), before.triggers.size()); ++p)
        for (std::size_t i = 0; i < mTriggerPages[p].size(); ++i)
            std::tie(mTriggerPages[p][i].active, mTriggerPages[p][i].presetInstances) = before.triggers[p][i];
    setActiveChords(mLua, before.chords);
    mChordOrder = before.chordOrder;
    mWheelInstances = before.wheel;
    std::copy(std::begin(before.sides), std::end(before.sides), std::begin(mSides));
    mCrossfadePos = mAppliedPos = before.crossfade;
    mCrossfadeActive = before.crossfadeActive;
    mFadeAtRest = before.fadeAtRest;
}

std::unique_ptr<CompoundCommand> PerformanceModePanel::panicCommand(const std::string& title) {
    auto command = std::make_unique<CompoundCommand>(title);
    auto before = std::make_shared<LiveState>();
    const auto presets = livePresets();
    command->add(std::make_unique<LambdaCommand>(title,
        [this, before] { *before = liveState(); backToRest(); },
        [this, before] { restore(*before); }));
    for (const int id : presets) {
        PresetLoader::cancel(id);   // demandé mais pas encore chargé
        if (auto unload = PresetLoader::unloadCommand(id, mLua)) command->add(std::move(unload));
    }
    return command;
}

void PerformanceModePanel::renderPanicButton() {
    ImGui::PushStyleColor(ImGuiCol_Button,        {0.7f, 0.0f, 0.0f, 1.0f});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {1.0f, 0.0f, 0.0f, 1.0f});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  {1.0f, 0.3f, 0.3f, 1.0f});

    if (wideButton(trLabel("PANIC"), 120.0f, 36.0f) && mPanicFn) mPanicFn();

    ImGui::PopStyleColor(3);
}

// ── Surfaces déplacées par le spectacle ──────────────────────────────────────

PerformanceModePanel::Stage PerformanceModePanel::stage(const std::string& scene) const {
    auto* outputs = mCurrentEngine ? mCurrentEngine->getOutputManager() : nullptr;
    if (!outputs || !outputs->getSurfaceMap()) return {};
    if (scene.empty()) return {outputs->getSurfaceMap(), outputs, mCurrentEngine->getSceneManager()->getCamera("MainCamera")};
    const auto* node = SceneNode::find(scene);      // partie depuis : les zones bougent encore, pas de caméra
    return {outputs->getSurfaceMap(), outputs, node && node->getScenery() ? node->getScenery()->getCamera() : nullptr};
}

const ZoneSnapshot& PerformanceModePanel::restOf(const std::string& scene) {
    for (const auto& rest : mRestZones)
        if (rest.scene() == scene) return rest;
    auto& rest = mRestZones.emplace_back();
    if (const auto s = stage(scene)) rest.capture(*s.map, s.camera, scene);
    return rest;
}

void PerformanceModePanel::moveZones(const ZoneSnapshot& a, const ZoneSnapshot& b, float t) {
    const std::string from = sceneOf(a), to = sceneOf(b);
    const auto s = stage(to);
    if (!s) return;
    restOf(to);
    if (from == to || t >= 1.0f) return ZoneSnapshot::apply(a, b, t, *s.map, *s.outputs, s.camera);
    // Deux scènes : chaque caméra prend la place relevée pour elle, seules les zones se mélangent.
    restOf(from);
    ZoneSnapshot::apply(a, a, 0.0f, *s.map, *s.outputs, stage(from).camera);
    ZoneSnapshot::apply(b, b, 1.0f, *s.map, *s.outputs, s.camera);
    ZoneSnapshot::apply(a, b, t, *s.map, *s.outputs, nullptr);
}

void PerformanceModePanel::restZones() {
    // Le premier relevé est le vrai repos des zones : il passe en dernier.
    for (auto rest = mRestZones.rbegin(); rest != mRestZones.rend(); ++rest)
        if (const auto s = stage(sceneOf(*rest))) ZoneSnapshot::apply(*rest, *rest, 0.0f, *s.map, *s.outputs, s.camera);
    mRestZones.clear();
}

// ── Fondu A/B ────────────────────────────────────────────────────────────────

/// Nœuds de la copie de preset d'un côté du fondu.
static std::set<std::string> presetNodes(int id) {
    const auto* inst = PresetLoader::find(id);
    return inst ? std::set<std::string>(inst->nodes.begin(), inst->nodes.end()) : std::set<std::string>();
}

void PerformanceModePanel::captureSide(FadeSide& side, const FadeSide& other) {
    side.dag.capture(*Animator::instance());
    // Les nœuds du preset d'en face suivent leur propre poids, pas ce cliché.
    auto values = side.dag.getData();
    const auto foreign = presetNodes(other.preset);
    std::erase_if(values, [&](const auto& v) { return foreign.count(v.first.node) > 0; });
    side.dag.setData(std::move(values));
    const std::string shown = SceneNode::shownName();
    if (const auto s = stage(shown)) side.zones.capture(*s.map, s.camera, shown);
    mAppliedPos = -1.0f;
}

void PerformanceModePanel::captureCrossfade(bool sideB) {
    auto& side = mSides[sideB];
    if (side.preset) Debugger::queuePresetUnload(side.preset);
    side = {};
    side.name = trLater("Current");
    captureSide(side, mSides[!sideB]);
}

void PerformanceModePanel::loadPresetOnSide(bool sideB, const std::string& preset) {
    if (mSides[!sideB].empty() && !mSides[!sideB].preset) captureCrossfade(!sideB);
    auto& side = mSides[sideB];
    if (side.preset) Debugger::queuePresetUnload(side.preset);
    side = {};
    side.name = preset;
    side.preset = Debugger::queuePresetForSelection(preset);
    mCrossfadeActive = true;
}

void PerformanceModePanel::advanceCrossfade(float played) {
    if (!mCrossfadeActive) mFadeAtRest = false;     // rallumé, il déplace de nouveau la scène
    for (int s = 0; s < 2; ++s) {
        auto& side = mSides[s];
        if (!side.preset || !side.empty()) continue;
        const auto* inst = PresetLoader::find(side.preset);
        if (inst && inst->state == PresetLoader::State::Pending) continue;
        if (inst && inst->state == PresetLoader::State::Loaded) captureSide(side, mSides[1 - s]);
        else side = {};     // le preset n'a pas pu se charger, un message l'a dit
    }
    if (!mCrossfadeActive || mSides[0].empty() || mSides[1].empty()) return;
    if (mAutoFading && played > 0.0f) {
        mAutoDone += played;
        const float progress = std::min(1.0f, mAutoDone / std::max(0.01f, mAutoDurationBeats));
        mCrossfadePos = mAutoStartPos + (mAutoTargetPos - mAutoStartPos) * progress;
        if (progress >= 1.0f) mAutoFading = false;
    }
    // Curseur immobile : faders, pads et MIDI gardent la main.
    if (mCrossfadePos != mAppliedPos) applyCrossfade();
}

void PerformanceModePanel::applyCrossfade() {
    const float t = mAppliedPos = mCrossfadePos;
    DagSnapshot::apply(mSides[0].dag, mSides[1].dag, t, *Animator::instance(), isDriven);
    // Un preset d'un seul côté : ses nœuds s'allument en quittant l'autre bout, et ce qui se
    // dose (taille, transparence, lumière, débit) suit le curseur.
    static const std::set<std::string> kLevels{"scale.x", "scale.y", "scale.z", "alpha", "power", "emission_rate"};
    for (int s = 0; s < 2; ++s) {
        const float weight = s ? t : 1.0f - t;
        const auto nodes = presetNodes(mSides[s].preset);
        PortValues values;
        for (const auto& [ref, value] : mSides[s].dag.getData()) {
            if (!nodes.count(ref.node) || (isDriven && isDriven(ref.node, ref.port))) continue;
            if (ref.port == "enabled") values[ref] = weight > 0.0f ? value : 0.0f;
            else if (value > 0.0f && kLevels.count(ref.port)) values[ref] = value * weight;
        }
        applyValues(values);
    }
    const auto &a = mSides[0].zones, &b = mSides[1].zones;
    if (!a.empty() || !b.empty()) moveZones(a.empty() ? restOf(sceneOf(b)) : a, b.empty() ? restOf(sceneOf(a)) : b, t);
}

void PerformanceModePanel::clickTrigger(int page, int slot) {
    if (page < 0 || page >= static_cast<int>(mTriggerPages.size()) || slot < 0
        || slot >= static_cast<int>(mTriggerPages[page].size())) return;
    strike(mTriggerPages[page][slot]);
}

void PerformanceModePanel::strike(TriggerSlot& trig) {
    trig.active = launches(trig) || !shownState(trig).value_or(trig.active);
    if (trig.active) activateTrigger(trig);
    else deactivateTrigger(trig);
}

bool PerformanceModePanel::launches(const TriggerSlot& trig) {
    return trig.macroActions.empty() && (trig.action.starts_with("scene:") || trig.action.starts_with("section:"));
}

std::optional<bool> PerformanceModePanel::shownState(const TriggerSlot& trig) const {
    if (!trig.macroActions.empty()) return std::nullopt;
    if (LightRig::isAction(trig.action)) return LightRig::instance().isOn(trig.action);
    const auto colon = trig.action.find(':');
    if (colon == std::string::npos) return std::nullopt;
    const std::string kind = trig.action.substr(0, colon), target = trig.action.substr(colon + 1);
    if (kind == "chord") return isChordActive(chordCalled(target));
    if (kind == "scene") {
        const auto& shown = Stages::instance().getMix().to;
        return shown && shown->getName() == target;
    }
    if (kind == "section") {
        const auto& score = Score::instance();
        const int playing = score.sectionAt(mCurrentBeat);
        return playing >= 0 && score.sections[playing].name == target;
    }
    return std::nullopt;
}

void PerformanceModePanel::followStates() {
    for (auto& page : mTriggerPages)
        for (auto& trig : page)
            if (const auto on = shownState(trig)) trig.active = *on;
}

void PerformanceModePanel::give(TriggerSlot& trig, const std::string& action, const std::string& label) {
    const bool stays = isLight(trig) || launches(trig);
    if (trig.active && !stays) deactivateTrigger(trig);
    trig.active = trig.held = trig.mine = false;
    trig.before.clear();
    trig.macroActions.clear();
    trig.action = action;
    trig.label = label;
}

/// Entrée et valeur écrites par une action « set_param:nœud.entrée=valeur ».
static std::pair<PortRef, float> splitSetParam(const std::string& action) {
    static constexpr std::string_view kKind = "set_param:";
    const auto equal = action.rfind('=');
    if (!action.starts_with(kKind) || equal == std::string::npos) return {};
    return {PortRef::split(action.substr(kKind.size(), equal - kKind.size())), std::strtof(action.c_str() + equal + 1, nullptr)};
}

/// Ce qu'un pad demande au pupitre quand on l'allume, et quand on l'éteint. Un look à l'image se rappelle d'un second clic, pas
/// quand on lâche le pad.
static std::string lightAsked(const std::string& action, bool momentary, bool on) {
    if (action == "blackout" || action == "freeze") return action + (on ? ":on" : ":off");
    if (action == "flash" && momentary) return on ? "flash:on" : "flash:off";
    return on || (!momentary && action.starts_with("look:")) ? action : std::string();
}

bool PerformanceModePanel::isLight(const TriggerSlot& trig) { return trig.macroActions.empty() && LightRig::isAction(trig.action); }

int PerformanceModePanel::putOnFreePads(const std::vector<std::string>& actions) {
    struct Place { std::size_t page, slot; std::string action; };
    std::vector<Place> places;
    const std::size_t from = static_cast<std::size_t>(mCurrentTriggerPage), before = mTriggerPages.size();
    for (std::size_t p = from; places.size() < actions.size(); ++p)
        for (std::size_t i = 0; i < 16 && places.size() < actions.size(); ++i)
            if (p >= before || (mTriggerPages[p][i].action.empty() && mTriggerPages[p][i].macroActions.empty())) places.push_back({p, i, actions[places.size()]});
    if (places.empty()) return mCurrentTriggerPage + 1;
    const int shown = static_cast<int>(places.front().page);
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Actions on pads"), [this, places, shown] {
        for (const auto& [page, slot, action] : places) {
            if (page >= mTriggerPages.size()) mTriggerPages.resize(page + 1);
            auto& pad = mTriggerPages[page][slot] = {};
            pad.action = action;
            pad.label = autoLabel(action);
            pad.momentary = action == "flash";
            pad.hue = action.starts_with("look:") ? 0.12f : 0.0f;
        }
        mCurrentTriggerPage = shown;
    }, [this, places, from, before] {
        for (const auto& [page, slot, action] : places)
            if (page < mTriggerPages.size() && mTriggerPages[page][slot].action == action) mTriggerPages[page][slot] = {};      // un pad refait depuis garde son action
        const auto isFree = [](const auto& page) { return std::ranges::all_of(page, [](const TriggerSlot& pad) { return pad.action.empty() && pad.macroActions.empty(); }); };
        while (mTriggerPages.size() > std::max<std::size_t>(before, 1) && isFree(mTriggerPages.back())) mTriggerPages.pop_back();
        mCurrentTriggerPage = static_cast<int>(std::min(from, mTriggerPages.size() - 1));
    }));
    return shown + 1;
}

bool PerformanceModePanel::isOnPad(const std::string& action) const {
    return std::ranges::any_of(mTriggerPages, [&](const auto& page) {
        return std::ranges::any_of(page, [&](const TriggerSlot& trig) { return trig.action == action || std::ranges::find(trig.macroActions, action) != trig.macroActions.end(); });
    });
}

void PerformanceModePanel::lightMenu(TriggerSlot& trig) {
    if (!ImGui::BeginMenu(trLabel("Lights"))) return;
    const auto choose = [&](const std::string& action) {
        give(trig, action, autoLabel(action));
        trig.momentary = action == "flash";         // l'éclat dure le temps de l'appui
    };
    for (const auto& name : LightLooks::instance().names())
        if (ImGui::MenuItem((trWith("Look {}", Language::instance().partName(name)) + "###look:" + name).c_str())) choose("look:" + name);
    if (LightLooks::instance().names().empty()) ImGui::TextDisabled("%s", tr("(no look kept yet)"));
    ImGui::Separator();
    if (ImGui::MenuItem(trLabel("Blackout"))) choose("blackout");
    if (ImGui::MenuItem(trLabel("Freeze"))) choose("freeze");
    if (ImGui::MenuItem(trLabel("Flash"))) choose("flash");
    ImGui::EndMenu();
}

void PerformanceModePanel::activateTrigger(TriggerSlot& trig) {
    if (!trig.macroActions.empty()) {
        int page = -1, slot = -1;
        for (std::size_t p = 0; p < mTriggerPages.size() && page < 0; ++p) {
            for (std::size_t s = 0; s < mTriggerPages[p].size(); ++s) {
                if (&mTriggerPages[p][s] == &trig) { page = static_cast<int>(p); slot = static_cast<int>(s); break; }
            }
        }
        mMacroRunner.start(trig.macroActions, page, slot);
        return;
    }
    if (LightRig::isAction(trig.action)) {
        LightRig::instance().byHand(lightAsked(trig.action, trig.momentary, true));
        return;
    }
    if (const auto [ref, value] = splitSetParam(trig.action); const auto* port = findInput(ref))
        trig.before = {{ref, port->getValue()}};
    if (const int presetId = executeTriggerAction(trig.action)) trig.presetInstances.push_back(presetId);
}

void PerformanceModePanel::deactivateTrigger(TriggerSlot& trig) {
    // Seulement les copies chargées par ce déclencheur, macro comprise : une copie du
    // même preset posée ailleurs reste en place.
    for (int id : trig.presetInstances) Debugger::queuePresetUnload(id);
    trig.presetInstances.clear();
    applyValues(std::exchange(trig.before, {}));
    if (!trig.macroActions.empty()) {
        // L'action d'avant la macro ne la regarde pas ; ce qu'il reste de la macro ne part plus.
        const auto& run = mMacroRunner;
        if (run.running && run.page >= 0 && run.page < static_cast<int>(mTriggerPages.size()) && &mTriggerPages[run.page][run.slot] == &trig) mMacroRunner.cancel();
        return;
    }

    if (isLight(trig)) {
        if (const auto asked = lightAsked(trig.action, trig.momentary, false); !asked.empty()) LightRig::instance().byHand(asked);
        return;
    }

    std::string prefix, target;
    auto cp = trig.action.find(':');
    if (cp != std::string::npos) {
        prefix = trig.action.substr(0, cp);
        target = trig.action.substr(cp + 1);
    }

    if (prefix == "enable") {
        executeTriggerAction("disable:" + target);
    } else if (prefix == "disable") {
        executeTriggerAction("enable:" + target);
    } else if (prefix == "chord") {
        executeTriggerAction(trig.action);
    } else if (prefix == "compositor") {
        executeTriggerAction(trig.action);
    }
}

void PerformanceModePanel::followAwaitedPresets() {
    std::erase_if(mAwaitedPresets, [this](int id) {
        const auto* inst = PresetLoader::find(id);
        if (inst && inst->state == PresetLoader::State::Pending) return false;
        // Un preset qui apporte ses commandes les prête lui-même (`lendControls`).
        const auto ready = [](const std::string& n) { return dynamic_cast<ControlsNode*>(Animator::instance()->getRegisteredNode(n)) != nullptr; };
        if (inst && inst->state == PresetLoader::State::Loaded && std::ranges::none_of(inst->nodes, ready)) autoAssignFaders(inst->nodes);
        return true;
    });
}

bool PerformanceModePanel::isChordActive(const std::string& name) const {
    sol::optional<sol::table> chords = mLua["ChordSystem"];
    sol::optional<sol::function> isActive = chords ? (*chords)["isActive"] : sol::optional<sol::function>();
    return isActive && (*isActive)(*chords, name).get<bool>();
}

void PerformanceModePanel::renameChord(const std::string& from, const std::string& to) {
    const auto move = [&](auto& snapshots) {
        const auto it = snapshots.find(from);
        if (it == snapshots.end() || snapshots.count(to)) return;
        snapshots[to] = std::move(it->second);
        snapshots.erase(from);
    };
    move(mChordSnapshots);
    move(mChordZoneSnapshots);
    // Une macro peut employer le nom lu à l'écran.
    const auto follow = [&](std::string& action) {
        if (!action.starts_with("chord:")) return false;
        const auto called = action.substr(6);
        if (called != from && chordCalled(called) != from) return false;
        action = "chord:" + to;
        return true;
    };
    for (auto& page : mTriggerPages)
        for (auto& trigger : page) {
            const auto before = trigger.action, shown = trigger.label;
            if (follow(trigger.action) && (shown == from || shown == autoLabel(before) || Language::instance().partCalled(shown) == from)) trigger.label = to;
            for (auto& action : trigger.macroActions) follow(action);
        }
    for (auto& action : mMacroRunner.pendingActions) follow(action);
    std::ranges::replace(mChordOrder, from, to);
    if (auto lit = activeChords(mLua); std::ranges::find(lit, from) != lit.end()) {
        std::ranges::replace(lit, from, to);
        setActiveChords(mLua, lit);
    }
}

void PerformanceModePanel::renameSection(const std::string& from, const std::string& to) {
    const auto follow = [&](std::string& action) {
        if (action != "section:" + from) return false;
        action = "section:" + to;
        return true;
    };
    for (auto& page : mTriggerPages)
        for (auto& trigger : page) {
            if (follow(trigger.action) && trigger.label == from) trigger.label = to;
            for (auto& action : trigger.macroActions) follow(action);
        }
    for (auto& action : mMacroRunner.pendingActions) follow(action);
}

void PerformanceModePanel::renameLook(const std::string& from, const std::string& to) {
    for (auto& page : mTriggerPages)
        for (auto& trigger : page) {
            const auto before = trigger.action;
            LightRig::renameInAction(trigger.action, from, to);
            if (trigger.action != before && trigger.label == autoLabel(before)) trigger.label = autoLabel(trigger.action);
            for (auto& action : trigger.macroActions) LightRig::renameInAction(action, from, to);
        }
}

void PerformanceModePanel::renameNode(const std::string& from, const std::string& to) {
    for (auto& fader : mFaders)
        if (fader.nodeName == from) fader.nodeName = to;
    const auto follow = [&](std::string& action) { renameNodeInAction(action, from, to); };
    for (auto& page : mTriggerPages)
        for (auto& trigger : page) {
            const auto before = trigger.action, shown = trigger.label;
            follow(trigger.action);
            if (trigger.action != before && shown == from) trigger.label = to;
            else if (trigger.action != before && shown == autoLabel(before)) trigger.label = autoLabel(trigger.action);
            bbfx::renameNode(trigger.before, from, to);
            for (auto& action : trigger.macroActions) follow(action);
        }
    for (auto& action : mMacroRunner.pendingActions) follow(action);
    mRestSnapshot.renameNode(from, to);
    for (auto& [chord, snapshot] : mChordSnapshots) snapshot.renameNode(from, to);
    for (auto& side : mSides) {
        side.dag.renameNode(from, to);
        side.zones.renameScene(from, to);
    }
    for (auto& [chord, zones] : mChordZoneSnapshots) zones.renameScene(from, to);
    for (auto& rest : mRestZones) rest.renameScene(from, to);
}

/// Un accord s'éteint : ce qu'il tenait va au repos, puis les accords encore allumés reprennent, dans l'ordre où ils sont venus.
void PerformanceModePanel::leaveChord(const std::string& name) {
    const bool values = hasChordSnapshot(name), zones = hasChordZoneSnapshot(name);
    if (values && !mRestSnapshot.empty()) DagSnapshot::apply(mRestSnapshot, mRestSnapshot, 0.0f, *Animator::instance());
    if (zones) restZones();
    for (const auto& other : mChordOrder) {
        if (!isChordActive(other)) continue;
        if (values) applyChordSnapshot(other);
        if (zones) applyChordZoneSnapshot(other);
    }
}

int PerformanceModePanel::executeTriggerAction(const std::string& action) {
    if (action.empty()) return 0;
    if (LightRig::isAction(action)) {       // une étape de macro : les autres PC et une prise la reçoivent comme un pad simple
        LightRig::instance().byHand(action);
        return 0;
    }
    auto colonPos = action.find(':');
    if (colonPos == std::string::npos) return 0;
    std::string prefix = action.substr(0, colonPos);
    std::string target = action.substr(colonPos + 1);

    if (prefix == "chord") {
        target = chordCalled(target);       // une macro peut employer le nom lu à l'écran
        try {
            if (sol::optional<sol::table> chords = mLua["ChordSystem"]) {
                (*chords)["toggle"](*chords, target);
                std::erase(mChordOrder, target);
                if (isChordActive(target)) {
                    mChordOrder.push_back(target);
                    applyChordSnapshot(target);
                    applyChordZoneSnapshot(target);
                } else {
                    leaveChord(target);
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "[PerfMode] Chord toggle error: " << e.what() << std::endl;
        }
    } else if (prefix == "enable" || prefix == "disable") {
        auto* animator = Animator::instance();
        if (animator) {
            auto* node = animator->getRegisteredNode(target);
            if (node) node->setEnabled(prefix == "enable");
        }
    } else if (prefix == "compositor") {
        if (auto* node = Animator::instance()->getRegisteredNode(target)) node->setEnabled(!node->isEnabled());
    } else if (prefix == "scene") {
        if (const auto* scene = SceneNode::find(target)) scene->show(mSceneGrid);
    } else if (prefix == "section") {
        const auto& score = Score::instance();
        if (const int index = score.find(target); index >= 0) Transport::instance().jump(score.sections[index].start());
        else ToastSystem::instance().toast(trWith("There is no section called {}", target), ToastSeverity::Warning);
    } else if (prefix == "preset") {
        const int id = Debugger::queuePresetForSelection(target);
        mAwaitedPresets.push_back(id);
        return id;
    } else if (prefix == "reset") {
        // Remet une entrée comme avant le spectacle, sinon comme à la création de son nœud.
        const auto ref = PortRef::split(target);
        const auto rest = mRestSnapshot.getData().find(ref);
        if (auto* port = findInput(ref)) port->setValue(rest == mRestSnapshot.getData().end() ? port->getStartValue() : rest->second);
    } else if (prefix == "set_param") {
        const auto [ref, value] = splitSetParam(action);
        if (auto* port = findInput(ref)) port->setValue(value);
    }
    return 0;
}


void PerformanceModePanel::captureChordSnapshot(const std::string& chordName) {
    auto* animator = Animator::instance();
    if (!animator) return;
    mChordSnapshots[chordName].capture(*animator);
    std::cout << "[PerfMode] Captured chord snapshot '" << chordName
              << "' (" << mChordSnapshots[chordName].getData().size() << " ports)" << std::endl;
}

void PerformanceModePanel::applyChordSnapshot(const std::string& chordName) {
    auto* animator = Animator::instance();
    if (!animator) return;
    auto it = mChordSnapshots.find(chordName);
    if (it == mChordSnapshots.end() || it->second.empty()) return;
    DagSnapshot::apply(mRestSnapshot, it->second, 1.0f, *animator);
}

void PerformanceModePanel::removeChordSnapshot(const std::string& chordName) {
    auto* animator = Animator::instance();
    if (animator && !mRestSnapshot.empty()) {
        DagSnapshot::apply(mRestSnapshot, mRestSnapshot, 0.0f, *animator);
    }
    mChordSnapshots.erase(chordName);
    std::cout << "[PerfMode] Removed chord snapshot '" << chordName << "'" << std::endl;
}

// ── Zone Snapshot management (v3.4 Lot O — Scene Switcher) ───────────────────

void PerformanceModePanel::captureChordZoneSnapshot(const std::string& chordName,
                                                     const SurfaceMap& map, const Ogre::Camera* cam) {
    mChordZoneSnapshots[chordName].capture(map, cam, SceneNode::shownName());        // la caméra donnée est celle que voit le public
    std::cout << "[PerfMode] Captured zone snapshot '" << chordName
              << "' (" << mChordZoneSnapshots[chordName].zoneCount() << " zones)" << std::endl;
}

void PerformanceModePanel::applyChordZoneSnapshot(const std::string& chordName) {
    const auto kept = mChordZoneSnapshots.find(chordName);
    // Une zone ajoutée depuis la prise reste au repos.
    if (kept != mChordZoneSnapshots.end()) moveZones(restOf(sceneOf(kept->second)), kept->second, 1.0f);
}

void PerformanceModePanel::removeChordZoneSnapshot(const std::string& chordName) {
    mChordZoneSnapshots.erase(chordName);
    std::cout << "[PerfMode] Removed zone snapshot '" << chordName << "'" << std::endl;
}

void PerformanceModePanel::autoAssignAllFaders() {
    auto* animator = Animator::instance();
    if (!animator) return;
    autoAssignFaders(animator->getVisibleNodeNames());
}

void PerformanceModePanel::autoAssignFaders(const std::vector<std::string>& nodeNames) {
    auto* animator = Animator::instance();
    int assigned = 0;
    for (const auto& name : nodeNames) {
        auto* node = animator->getRegisteredNode(name);
        if (!node) continue;
        for (const auto& input : mainInputs(*node)) {
            if (assigned == 4) return;
            const bool taken = std::any_of(std::begin(mFaders), std::end(mFaders),
                [&](const auto& f) { return f.nodeName == name && f.portName == input.port; });
            const auto free = std::find_if(std::begin(mFaders), std::end(mFaders), [](const auto& f) { return f.nodeName.empty() || !f.lent.empty(); });
            if (taken || free == std::end(mFaders)) continue;
            assign(*free, name, input);
            ++assigned;
        }
    }
}

void PerformanceModePanel::renderPresetWheel() {
    if (mWheelPresets.empty()) return;

    ImVec2 center = ImGui::GetCursorScreenPos();
    center.x += 60; center.y += 60;
    float radius = 50.0f;
    int n = static_cast<int>(mWheelPresets.size());

    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Une part par preset, la première en haut. Seule, elle est tout le disque.
    constexpr float kWhole = 2.0f * 3.14159265f;
    const auto edge = [n](int part) { return kWhole * (static_cast<float>(part) / static_cast<float>(n) - 0.25f); };
    for (int i = 0; i < n; ++i) {
        const ImU32 col = ImColor::HSV(static_cast<float>(i) / static_cast<float>(n), 0.6f, i == mWheelSelection ? 0.9f : 0.5f);
        if (n == 1) {
            dl->AddCircleFilled(center, radius, col);
            continue;
        }
        dl->PathLineTo(center);
        dl->PathArcTo(center, radius, edge(i), edge(i + 1));
        dl->PathFillConvex(col);
    }

    // Center text
    if (mWheelSelection >= 0 && mWheelSelection < n) {
        auto& name = mWheelPresets[mWheelSelection];
        ImVec2 sz = ImGui::CalcTextSize(name.c_str());
        dl->AddText({center.x - sz.x / 2, center.y - sz.y / 2}, IM_COL32_WHITE, name.c_str());
    }

    // Invisible button for interaction
    ImGui::SetCursorScreenPos({center.x - radius, center.y - radius});
    ImGui::InvisibleButton("##wheel", {radius * 2, radius * 2});

    if (ImGui::IsItemHovered()) {
        float scroll = ImGui::GetIO().MouseWheel;
        if (scroll > 0) mWheelSelection = mWheelSelection + 1 < n ? mWheelSelection + 1 : 0;
        if (scroll < 0) mWheelSelection = mWheelSelection > 0 ? mWheelSelection - 1 : n - 1;

        if (ImGui::IsMouseClicked(0) && mWheelSelection >= 0 && mWheelSelection < n) {
            fireWheel(mWheelSelection);
        }
    }
}

void PerformanceModePanel::fireWheel(int index) {
    if (index < 0 || index >= static_cast<int>(mWheelPresets.size())) return;
    mWheelInstances.push_back(executeTriggerAction("preset:" + mWheelPresets[index]));
}

nlohmann::json PerformanceModePanel::crossfaderToJson() const {
    if (mSides[0].empty() && mSides[1].empty()) return nullptr;
    nlohmann::json saved = {{"active", mCrossfadeActive}, {"position", mCrossfadePos}, {"sides", nlohmann::json::array()}};
    for (const auto& side : mSides) {
        nlohmann::json one = nlohmann::json::object();
        if (!side.empty()) {
            one = {{"name", side.name}, {"values", bbfx::toJson(side.dag.getData())}};
            if (!side.zones.empty()) one["zones"] = side.zones.toJson();
            if (const auto* copy = PresetLoader::find(side.preset)) one["preset"] = {{"name", copy->presetName}, {"nodes", copy->nodes}};
        }
        saved["sides"].push_back(std::move(one));
    }
    return saved;
}

void PerformanceModePanel::crossfaderFromJson(const nlohmann::json& saved) {
    mSides[0] = mSides[1] = {};
    mCrossfadeActive = mAutoFading = false;
    mCrossfadePos = 0.0f;
    mAppliedPos = -1.0f;
    if (!saved.is_object()) return;
    const auto& sides = saved.at("sides");
    for (std::size_t i = 0; i < std::min<std::size_t>(2, sides.size()); ++i) {
        if (!sides[i].contains("values")) continue;
        auto& side = mSides[i];
        side.name = sides[i].value("name", "Current");
        side.dag.setData(portValuesFromJson(sides[i]["values"]));
        if (sides[i].contains("zones")) side.zones.fromJson(sides[i]["zones"]);
        if (const auto copy = sides[i].find("preset"); copy != sides[i].end())
            side.preset = PresetLoader::adopt(copy->value("name", ""), copy->value("nodes", std::vector<std::string>()));
    }
    mCrossfadeActive = saved.value("active", false);
    mCrossfadePos = mAppliedPos = std::clamp(saved.value("position", 0.0f), 0.0f, 1.0f);    // la scène enregistrée est déjà à cette place
}

std::vector<std::string> PerformanceModePanel::knownChords() const {
    std::set<std::string> names;
    if (onListChords)
        for (const auto& name : onListChords()) names.insert(name);
    for (const auto& [name, snapshot] : mChordSnapshots) names.insert(name);
    for (const auto& [name, zones] : mChordZoneSnapshots) names.insert(name);
    for (const auto& page : mTriggerPages)
        for (const auto& trig : page)
            if (trig.action.starts_with("chord:")) names.insert(trig.action.substr(6));
    return {names.begin(), names.end()};
}

std::string PerformanceModePanel::chordCalled(const std::string& typed) const {
    const auto listed = onListChords ? onListChords() : std::vector<std::string>();
    const bool known = mChordSnapshots.count(typed) || mChordZoneSnapshots.count(typed) || std::find(listed.begin(), listed.end(), typed) != listed.end();
    return known ? typed : Language::instance().partCalled(typed);
}

void PerformanceModePanel::chordMenu(TriggerSlot& trig) {
    if (!ImGui::BeginMenu(trLabel("Chord"))) return;
    static char name[64] = "";
    std::string chosen;
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::InputTextWithHint("##newChord", tr("New chord, then Enter"), name, sizeof(name), ImGuiInputTextFlags_EnterReturnsTrue)) chosen = chordCalled(name);
    ImGui::Separator();
    for (const auto& known : knownChords())
        if (ImGui::MenuItem(Language::instance().partLabel(known).c_str())) chosen = known;
    if (!chosen.empty()) {
        give(trig, "chord:" + chosen, chosen);
        name[0] = 0;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndMenu();
}

void PerformanceModePanel::renderCrossfader() {
    ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, tr("CROSSFADER"));

    float availW = ImGui::GetContentRegionAvail().x;
    if (availW < 80) availW = 80;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {4, 4});

    // Enable toggle + labels row
    if (ImGui::Checkbox("##cfActive", &mCrossfadeActive)) mAppliedPos = -1.0f;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Enable crossfader"));
    ImGui::SameLine();

    // A label (blue, clickable)
    ImGui::TextColored({0.3f, 0.5f, 1.0f, 1.0f}, "A");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Right-click to assign A\n%s"), tr(mSides[0].name).c_str());
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("AssignA");
    ImGui::SameLine();

    // Le curseur prend ce que laissent les deux lettres et le bouton.
    const float letters = ImGui::CalcTextSize("B").x + ImGui::CalcTextSize(trLabel("Auto"), nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
    ImGui::SetNextItemWidth(std::max(40.0f, ImGui::GetContentRegionAvail().x - letters));
    float percent = mCrossfadePos * 100.0f;
    if (ImGui::SliderFloat("##crossfade", &percent, 0.0f, 100.0f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoRoundToFormat)) {
        mCrossfadePos = percent / 100.0f;
        mAutoFading = false;
    }
    noteItem("crossfader");
    ImGui::SameLine();

    // B label (orange, clickable)
    ImGui::TextColored({1.0f, 0.5f, 0.2f, 1.0f}, "B");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Right-click to assign B\n%s"), tr(mSides[1].name).c_str());
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("AssignB");
    ImGui::SameLine();

    // Auto button
    if (ImGui::SmallButton(trLabel("Auto"))) {
        if (!mSides[0].empty() && !mSides[1].empty()) startAutoCrossfade(mAutoDurationBeats);
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Auto-crossfade over %.0f beats"), mAutoDurationBeats);

    const auto assignPopup = [this](const char* popupId, bool sideB) {
        if (!ImGui::BeginPopup(popupId)) return;
        if (ImGui::MenuItem(trLabel("Capture Current"))) captureCrossfade(sideB);
        ImGui::Separator();
        if (ImGui::BeginMenu(trLabel("Presets"))) {
            for (const auto& name : ResourceEnumerator::listPresets())
                if (ImGui::MenuItem(name.c_str())) loadPresetOnSide(sideB, name);
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    };
    assignPopup("AssignA", false);
    assignPopup("AssignB", true);

    // Snapshot names below slider
    const float half = std::floor(availW * 0.5f);
    ImGui::TextColored({0.3f, 0.5f, 1.0f, 0.8f}, "%s", fitText("A: " + tr(mSides[0].name), half - 6.0f).c_str());
    noteItem("side");
    ImGui::SameLine(half);
    ImGui::TextColored({1.0f, 0.5f, 0.2f, 0.8f}, "%s", fitText("B: " + tr(mSides[1].name), half - 6.0f).c_str());
    noteItem("side");

    ImGui::PopStyleVar();
}

} // namespace bbfx
