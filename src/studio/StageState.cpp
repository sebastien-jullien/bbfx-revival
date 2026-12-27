#include "StageState.h"
#include "nodes/SceneNode.h"
#include "panels/PerformanceModePanel.h"
#include "panels/TimelinePanel.h"
#include "../core/Stage.h"

namespace bbfx {

StageState StageState::look(const PerformanceModePanel& stage, const TimelinePanel& timeline) {
    StageState state;
    if (const auto& scene = Stages::instance().getMix().to) state.scene = scene->getName();
    for (const auto& chord : timeline.getChordBlocks())
        if (stage.isChordActive(chord.name)) state.chords.push_back(chord.name);
    const auto& pages = stage.getTriggerPages();
    for (std::size_t page = 0; page < pages.size(); ++page)
        for (std::size_t slot = 0; slot < pages[page].size(); ++slot)
            if (pages[page][slot].active) state.pads.emplace_back(static_cast<int>(page), static_cast<int>(slot));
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
    if (pages[page][slot].active != on) stage.clickTrigger(page, slot);
}

} // namespace bbfx
