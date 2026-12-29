#include "PerformanceModePanel.h"
#include "../../core/Language.h"
#include "PanelText.h"
#include "../ShownNames.h"
#include <format>
#include "../ResourceEnumerator.h"
#include "../Debugger.h"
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
#include <cstring>
#include <tuple>
#include <utility>

namespace bbfx {

/// Generate a human-readable auto-label for a trigger action (max ~10 chars)
static std::string autoLabel(const std::string& action) {
    if (action.empty()) return "+";
    auto cp = action.find(':');
    if (cp == std::string::npos) return action.substr(0, 10);
    std::string prefix = action.substr(0, cp);
    std::string target = action.substr(cp + 1);
    if (prefix == "enable") {
        std::string l = trWith("En {}", target);
        return l.size() > 10 ? l.substr(0, 9) + "." : l;
    }
    if (prefix == "disable") {
        std::string l = trWith("Di {}", target);
        return l.size() > 10 ? l.substr(0, 9) + "." : l;
    }
    if (prefix == "chord") return target.size() > 10 ? target.substr(0, 9) + "." : target;
    if (prefix == "preset") {
        std::string l = "P:" + target;
        return l.size() > 10 ? l.substr(0, 9) + "." : l;
    }
    if (prefix == "compositor") {
        std::string l = "C:" + target;
        return l.size() > 10 ? l.substr(0, 9) + "." : l;
    }
    if (prefix == "set_param") {
        const auto eqPos = target.rfind('=');
        const auto ref = PortRef::split(target.substr(0, eqPos));
        if (!ref.port.empty()) {
            const std::string l = "S:" + ref.port + (eqPos == std::string::npos ? "" : target.substr(eqPos));
            return l.size() > 10 ? l.substr(0, 9) + "." : l;
        }
        return "S:" + target.substr(0, 8);
    }
    return action.substr(0, 10);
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
    mSides[0] = mSides[1] = {};
    mRestSnapshot = {};
    mRestZoneSnapshot = {};
    mZonesMoved = false;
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
        if (!trig.held || !trig.active) clickTrigger(mCurrentTriggerPage, slot);
        return;
    }
    // Le pad tenu peut être sur une page quittée depuis.
    for (size_t page = 0; page < mTriggerPages.size(); ++page) {
        auto& trig = mTriggerPages[page][slot];
        if (!std::exchange(trig.held, false)) continue;
        if (trig.active) clickTrigger(static_cast<int>(page), slot);
    }
}

void PerformanceModePanel::noteItem(const char* name) { note(name, ImGui::GetItemRectMin(), ImGui::GetItemRectMax()); }

void PerformanceModePanel::update(float beat) {
    mCurrentBeat = beat;
    lendControls();
    followAwaitedPresets();
    advanceMacro();
    advanceCrossfade();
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
    renderTriggerGrid();
    ImGui::Separator();
    renderFaders();
    ImGui::Separator();
    renderCrossfader();
    ImGui::Separator();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled(tr("1 to 9, then the row below: pads. Left, Right: choose a fader. Up, Down: move it. Tab: next pads. Space: pause."));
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

void PerformanceModePanel::advanceMacro() {
    if (mMacroRunner.running && mMacroRunner.currentIndex < static_cast<int>(mMacroRunner.pendingActions.size())) {
        if (mCurrentBeat >= mMacroRunner.targetBeat) {
            auto& action = mMacroRunner.pendingActions[mMacroRunner.currentIndex];
            if (action.rfind("wait:", 0) == 0) {
                float beats = std::stof(action.substr(5));
                mMacroRunner.targetBeat = mCurrentBeat + beats;
                mMacroRunner.currentIndex++;
            } else {
                const int presetId = executeTriggerAction(action);
                const int page = mMacroRunner.page, slot = mMacroRunner.slot;
                if (presetId && page >= 0 && page < static_cast<int>(mTriggerPages.size()) && slot >= 0)
                    mTriggerPages[page][slot].presetInstances.push_back(presetId);
                mMacroRunner.currentIndex++;
            }
        }
        if (mMacroRunner.currentIndex >= static_cast<int>(mMacroRunner.pendingActions.size())) {
            mMacroRunner.running = false;
        }
    }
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

        std::string lbl = fitText(Language::instance().partName(trig.label), cell - 6.0f) + "###tg" + std::to_string(i);
        ImGui::Button(lbl.c_str(), {cell, 48});
        noteItem("pad");
        // Tooltip with full action description
        if (ImGui::IsItemHovered() && !trig.action.empty()) {
            ImGui::SetTooltip("%s", trig.action.c_str());
        }
        if (trig.momentary) {
            // Momentary: active while button held
            bool pressed = ImGui::IsItemActive() || trig.held;
            if (pressed && !trig.active) {
                trig.active = true;
                activateTrigger(trig);
            } else if (!pressed && trig.active) {
                trig.active = false;
                deactivateTrigger(trig);
            }
        } else {
            // Toggle: flip on click
            if (ImGui::IsItemClicked()) {
                trig.active = !trig.active;
                if (trig.active) {
                    activateTrigger(trig);
                } else {
                    deactivateTrigger(trig);
                }
            }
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
                            trig.action = "enable:" + name;
                            trig.label = autoLabel(trig.action);
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(trLabel("Disable Node"))) {
                    for (auto& name : animator->getVisibleNodeNames()) {
                        if (ImGui::MenuItem(name.c_str())) {
                            trig.action = "disable:" + name;
                            trig.label = autoLabel(trig.action);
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
                                trig.action = "compositor:" + name;
                                trig.label = autoLabel(trig.action);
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
                            trig.action = "scene:" + name;
                            trig.label = name;
                        }
                    }
                    if (!any) ImGui::TextDisabled(tr("(this project has no scene)"));
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(trLabel("Go to Section"))) {
                    for (const auto& section : Score::instance().sections)
                        if (ImGui::MenuItem(Language::instance().partLabel(section.name).c_str())) {
                            trig.action = "section:" + section.name;
                            trig.label = section.name;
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
                                    // Use per-port static map to retain user edits across frames
                                    static PortValues editValues;
                                    // Safety cap: clear stale entries if map grows too large
                                    if (editValues.size() > 64) editValues.clear();
                                    const PortRef key{nodeName, portName};
                                    if (editValues.find(key) == editValues.end()) {
                                        editValues[key] = port->getValue();
                                    }
                                    ImGui::SetNextItemWidth(100);
                                    ImGui::InputFloat(trLabel("Value"), &editValues[key]);
                                    if (ImGui::Button(trLabel("Assign"))) {
                                        char valBuf[32];
                                        snprintf(valBuf, sizeof(valBuf), "%.4g", editValues[key]);
                                        trig.action = "set_param:" + nodeName + "." + portName + "=" + valBuf;
                                        trig.label = autoLabel(trig.action);
                                        editValues.erase(key);
                                        ImGui::CloseCurrentPopup();
                                    }
                                    ImGui::SameLine();
                                    if (ImGui::Button(trLabel("Reset"))) {
                                        editValues[key] = port->getValue();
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
            // Load Preset sub-menu
            if (ImGui::BeginMenu(trLabel("Load Preset"))) {
                for (const auto& name : ResourceEnumerator::listPresets()) {
                    if (ImGui::MenuItem(name.c_str())) {
                        trig.action = "preset:" + name;
                        trig.label = autoLabel(trig.action);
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
                    }
                    ImGui::PopID();
                }
                if (ImGui::SmallButton(trLabel("+ Add Action"))) {
                    trig.macroActions.push_back("enable:");
                }
                ImGui::Separator();
                ImGui::TextDisabled(tr("Types: scene: section: chord: enable: disable: preset: reset: compositor: set_param: wait:"));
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
                trig.action.clear();
                trig.macroActions.clear();
                trig.label = "+";
                trig.active = false;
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
                        char menuLabel[160];
                        std::snprintf(menuLabel, sizeof(menuLabel), "%s / %s (%.1f-%.1f)",
                                      nodeName.c_str(), input.port.c_str(), input.min, input.max);
                        if (ImGui::MenuItem(menuLabel)) assign(slot, nodeName, input);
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
    // Try to read bands from AudioAnalyzerNode in DAG
    auto* animator = Animator::instance();
    bool foundAnalyzer = false;
    if (animator && !animator->nodesOf<AudioAnalyzerNode>().empty()) {
        const auto* analyzerNode = animator->nodesOf<AudioAnalyzerNode>().front();
        // Average bands into low (0-2), mid (3-5), high (6-7)
        mBands[0] = (analyzerNode->getBand(0) + analyzerNode->getBand(1) + analyzerNode->getBand(2)) / 3.0f;
        mBands[1] = (analyzerNode->getBand(3) + analyzerNode->getBand(4) + analyzerNode->getBand(5)) / 3.0f;
        mBands[2] = (analyzerNode->getBand(6) + analyzerNode->getBand(7)) / 2.0f;
        mRMS = analyzerNode->getRMS();
        foundAnalyzer = true;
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

    // Distribute 8 bands into 5 VU groups
    float vuBands[5] = {0};
    if (mBands[0] > 0 || mBands[1] > 0 || mBands[2] > 0) {
        vuBands[0] = mBands[0] * 0.7f;  // Sub (low freq emphasis)
        vuBands[1] = mBands[0];          // Low
        vuBands[2] = mBands[1];          // Mid
        vuBands[3] = mBands[2];          // High
        vuBands[4] = mBands[2] * 0.5f;  // Air (high freq tail)
    }

    const float barW = 24.0f, maxH = 45.0f, step = levelStep();
    float x0 = pos.x + 10.0f;
    float yBase = pos.y + sz.y - 20.0f;

    for (int b = 0; b < 5; ++b) {
        const float h = std::min(1.0f, vuBands[b]) * maxH, x = x0 + b * step;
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

void PerformanceModePanel::captureRest() { mRestSnapshot.capture(*Animator::instance()); }

bool PerformanceModePanel::isLive() const {
    for (const auto& page : mTriggerPages)
        for (const auto& trig : page)
            if (trig.active) return true;
    return mMacroRunner.running || mZonesMoved || mCrossfadeActive || !mWheelInstances.empty() || !activeChords(mLua).empty();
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

PerformanceModePanel::LiveState PerformanceModePanel::liveState() const {
    LiveState state;
    state.dag.capture(*Animator::instance());
    if (const auto s = stage()) state.zones.capture(*s.map, s.camera);
    state.restZones = mRestZoneSnapshot;
    state.zonesMoved = mZonesMoved;
    for (const auto& page : mTriggerPages) {
        auto& triggers = state.triggers.emplace_back();
        for (std::size_t i = 0; i < page.size(); ++i) triggers[i] = {page[i].active, page[i].presetInstances};
    }
    state.chords = activeChords(mLua);
    state.wheel = mWheelInstances;
    std::copy(std::begin(mSides), std::end(mSides), std::begin(state.sides));
    state.crossfade = mCrossfadePos;
    state.crossfadeActive = mCrossfadeActive;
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
    applyValues(mRestSnapshot.getData());   // vide tant qu'aucune scène n'est chargée : rien ne bouge
    restZones();
}

void PerformanceModePanel::restore(const LiveState& before) {
    applyValues(before.dag.getData());
    if (before.zonesMoved)
        if (const auto s = stage()) ZoneSnapshot::apply(before.zones, before.zones, 0.0f, *s.map, *s.outputs, s.camera);
    mRestZoneSnapshot = before.restZones;
    mZonesMoved = before.zonesMoved;
    for (std::size_t p = 0; p < std::min(mTriggerPages.size(), before.triggers.size()); ++p)
        for (std::size_t i = 0; i < mTriggerPages[p].size(); ++i)
            std::tie(mTriggerPages[p][i].active, mTriggerPages[p][i].presetInstances) = before.triggers[p][i];
    setActiveChords(mLua, before.chords);
    mWheelInstances = before.wheel;
    std::copy(std::begin(before.sides), std::end(before.sides), std::begin(mSides));
    mCrossfadePos = mAppliedPos = before.crossfade;
    mCrossfadeActive = before.crossfadeActive;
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

PerformanceModePanel::Stage PerformanceModePanel::stage() const {
    auto* outputs = mCurrentEngine ? mCurrentEngine->getOutputManager() : nullptr;
    if (!outputs || !outputs->getSurfaceMap()) return {};
    auto* scene = mCurrentEngine->getSceneManager();
    return {outputs->getSurfaceMap(), outputs, scene->hasCamera("MainCamera") ? scene->getCamera("MainCamera") : nullptr};
}

void PerformanceModePanel::moveZones(const ZoneSnapshot& a, const ZoneSnapshot& b, float t) {
    const auto s = stage();
    if (!s) return;
    if (!mZonesMoved) mRestZoneSnapshot.capture(*s.map, s.camera);
    mZonesMoved = true;
    ZoneSnapshot::apply(a, b, t, *s.map, *s.outputs, s.camera);
}

void PerformanceModePanel::restZones() {
    if (!mZonesMoved) return;
    if (const auto s = stage()) ZoneSnapshot::apply(mRestZoneSnapshot, mRestZoneSnapshot, 0.0f, *s.map, *s.outputs, s.camera);
    mZonesMoved = false;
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
    if (const auto s = stage()) side.zones.capture(*s.map, s.camera);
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
    side.preset = Debugger::queuePreset(preset);
    mCrossfadeActive = true;
}

void PerformanceModePanel::advanceCrossfade() {
    for (int s = 0; s < 2; ++s) {
        auto& side = mSides[s];
        if (!side.preset || !side.empty()) continue;
        const auto* inst = PresetLoader::find(side.preset);
        if (inst && inst->state == PresetLoader::State::Pending) continue;
        if (inst && inst->state == PresetLoader::State::Loaded) captureSide(side, mSides[1 - s]);
        else side = {};     // le preset n'a pas pu se charger, un message l'a dit
    }
    if (!mCrossfadeActive || mSides[0].empty() || mSides[1].empty()) return;
    if (mAutoFading && mCurrentBeat > mAutoStartBeat) {
        const float progress = std::min(1.0f, (mCurrentBeat - mAutoStartBeat) / std::max(0.01f, mAutoDurationBeats));
        mCrossfadePos = mAutoStartPos + (mAutoTargetPos - mAutoStartPos) * progress;
        if (progress >= 1.0f) mAutoFading = false;
    }
    // Curseur immobile : faders, pads et MIDI gardent la main.
    if (mCrossfadePos != mAppliedPos) applyCrossfade();
}

void PerformanceModePanel::applyCrossfade() {
    const float t = mAppliedPos = mCrossfadePos;
    DagSnapshot::apply(mSides[0].dag, mSides[1].dag, t, *Animator::instance());
    // Un preset d'un seul côté : ses nœuds s'allument en quittant l'autre bout, et ce qui se
    // dose (taille, transparence, lumière, débit) suit le curseur.
    static const std::set<std::string> kLevels{"scale.x", "scale.y", "scale.z", "alpha", "power", "emission_rate"};
    for (int s = 0; s < 2; ++s) {
        const float weight = s ? t : 1.0f - t;
        const auto nodes = presetNodes(mSides[s].preset);
        PortValues values;
        for (const auto& [ref, value] : mSides[s].dag.getData()) {
            if (!nodes.count(ref.node)) continue;
            if (ref.port == "enabled") values[ref] = weight > 0.0f ? value : 0.0f;
            else if (value > 0.0f && kLevels.count(ref.port)) values[ref] = value * weight;
        }
        applyValues(values);
    }
    if (!mSides[0].zones.empty() || !mSides[1].zones.empty())
        moveZones(mSides[0].zones.empty() ? mRestZoneSnapshot : mSides[0].zones,
                  mSides[1].zones.empty() ? mRestZoneSnapshot : mSides[1].zones, t);
}

void PerformanceModePanel::clickTrigger(int page, int slot) {
    if (page < 0 || page >= static_cast<int>(mTriggerPages.size()) || slot < 0
        || slot >= static_cast<int>(mTriggerPages[page].size())) return;
    auto& trig = mTriggerPages[page][slot];
    trig.active = !trig.active;
    if (trig.active) activateTrigger(trig);
    else deactivateTrigger(trig);
}

/// Entrée et valeur écrites par une action « set_param:nœud.entrée=valeur ».
static std::pair<PortRef, float> splitSetParam(const std::string& action) {
    static constexpr std::string_view kKind = "set_param:";
    const auto equal = action.rfind('=');
    if (!action.starts_with(kKind) || equal == std::string::npos) return {};
    return {PortRef::split(action.substr(kKind.size(), equal - kKind.size())), std::strtof(action.c_str() + equal + 1, nullptr)};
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
    for (auto& page : mTriggerPages)
        for (auto& trigger : page)
            if (trigger.action == "chord:" + from) trigger.action = "chord:" + to;
}

void PerformanceModePanel::renameNode(const std::string& from, const std::string& to) {
    for (auto& fader : mFaders)
        if (fader.nodeName == from) fader.nodeName = to;
    const auto follow = [&](std::string& action) { renameNodeInAction(action, from, to); };
    for (auto& page : mTriggerPages)
        for (auto& trigger : page) {
            follow(trigger.action);
            bbfx::renameNode(trigger.before, from, to);
            for (auto& action : trigger.macroActions) follow(action);
        }
    for (auto& action : mMacroRunner.pendingActions) follow(action);
    mRestSnapshot.renameNode(from, to);
    for (auto& [chord, snapshot] : mChordSnapshots) snapshot.renameNode(from, to);
    for (auto& side : mSides) side.dag.renameNode(from, to);
}

int PerformanceModePanel::executeTriggerAction(const std::string& action) {
    if (action.empty()) return 0;
    auto colonPos = action.find(':');
    if (colonPos == std::string::npos) return 0;
    std::string prefix = action.substr(0, colonPos);
    std::string target = action.substr(colonPos + 1);

    if (prefix == "chord") {
        target = chordCalled(target);       // une macro peut employer le nom lu à l'écran
        try {
            sol::object obj = mLua["ChordSystem"];
            if (obj.valid()) {
                sol::table cs = obj.as<sol::table>();
                sol::function toggleFn = cs["toggle"];
                if (toggleFn.valid()) toggleFn(cs, target);

                // Apply or restore chord snapshot if one exists
                const bool chordActive = isChordActive(target);
                if (hasChordSnapshot(target)) {
                    if (chordActive) {
                        applyChordSnapshot(target);
                    } else {
                        // Restore rest state
                        auto* animator = Animator::instance();
                        if (animator && !mRestSnapshot.empty()) {
                            DagSnapshot::apply(mRestSnapshot, mRestSnapshot, 0.0f, *animator);
                        }
                    }
                }
                if (chordActive) applyChordZoneSnapshot(target);
                else restZones();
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
    mChordZoneSnapshots[chordName].capture(map, cam);
    std::cout << "[PerfMode] Captured zone snapshot '" << chordName
              << "' (" << mChordZoneSnapshots[chordName].zoneCount() << " zones)" << std::endl;
}

void PerformanceModePanel::applyChordZoneSnapshot(const std::string& chordName) {
    if (hasChordZoneSnapshot(chordName)) moveZones(mRestZoneSnapshot, mChordZoneSnapshots[chordName], 1.0f);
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

    // Draw segments
    for (int i = 0; i < n; ++i) {
        float angle = (2.0f * 3.14159f * i) / n - 3.14159f / 2;
        float nextAngle = (2.0f * 3.14159f * (i + 1)) / n - 3.14159f / 2;

        ImVec2 p1 = {center.x + radius * cosf(angle), center.y + radius * sinf(angle)};
        ImVec2 p2 = {center.x + radius * cosf(nextAngle), center.y + radius * sinf(nextAngle)};

        float hue = static_cast<float>(i) / n;
        ImVec4 col = ImColor::HSV(hue, 0.6f, (i == mWheelSelection) ? 0.9f : 0.5f);

        dl->AddTriangleFilled(center, p1, p2, ImGui::ColorConvertFloat4ToU32(col));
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
    mCrossfadePos = mAppliedPos = saved.value("position", 0.0f);    // la scène enregistrée est déjà à cette place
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
        trig.action = "chord:" + chosen;
        trig.label = chosen;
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
    char percent[16];
    std::snprintf(percent, sizeof(percent), "%.0f%%%%", mCrossfadePos * 100.0f);
    if (ImGui::SliderFloat("##crossfade", &mCrossfadePos, 0.0f, 1.0f, percent)) mAutoFading = false;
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
