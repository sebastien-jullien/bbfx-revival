#include "StageState.h"
#include "nodes/SceneNode.h"
#include "panels/PerformanceModePanel.h"
#include "../core/Stage.h"

namespace bbfx {

StageState StageState::look(const PerformanceModePanel& stage) {
    StageState state;
    if (const auto& scene = Stages::instance().getMix().to) state.scene = scene->getName();
    for (const auto& chord : stage.knownChords())
        if (stage.isChordActive(chord)) state.chords.push_back(chord);
    const auto& pages = stage.getTriggerPages();
    for (std::size_t page = 0; page < pages.size(); ++page)
        for (std::size_t slot = 0; slot < pages[page].size(); ++slot)
            // Un pad d'accord, de scène, de section ou de lumière montre un état, relevé à part.
            if (pages[page][slot].active && !stage.shownState(pages[page][slot])) state.pads.emplace_back(static_cast<int>(page), static_cast<int>(slot));
    for (std::size_t i = 0; i < state.faders.size(); ++i) {
        const auto& fader = stage.getFaders()[i];
        if (fader.maxVal > fader.minVal) state.faders[i] = (fader.value - fader.minVal) / (fader.maxVal - fader.minVal);
    }
    state.crossfading = stage.isCrossfaderOn();
    state.crossfader = stage.getCrossfadePos();
    return state;
}

void StageState::showScene(const std::string& name, double late) {
    const auto* scene = SceneNode::find(name);
    if (name.empty() || scene) Stages::instance().show(name, scene ? scene->getTransition() : StageTransition{}, late);
}

void StageState::setChord(PerformanceModePanel& stage, const std::string& name, bool on) {
    if (stage.isChordActive(name) != on) stage.executeTriggerAction("chord:" + name);
}

void StageState::setPad(PerformanceModePanel& stage, int page, int slot, bool on) {
    const auto& pages = stage.getTriggerPages();
    if (page < 0 || page >= static_cast<int>(pages.size()) || slot < 0 || slot >= static_cast<int>(pages[page].size())) return;
    const auto& pad = pages[page][slot];
    if (PerformanceModePanel::launches(pad) ? on : stage.shownState(pad).value_or(pad.active) != on) stage.clickTrigger(page, slot);
}

} // namespace bbfx
