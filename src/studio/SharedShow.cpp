#include "SharedShow.h"
#include "panels/PerformanceModePanel.h"
#include "panels/TimelinePanel.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Transport.h"

#include <algorithm>

namespace bbfx {

SharedShow::SharedShow(PerformanceModePanel& stage, TimelinePanel& timeline) : mStage(stage), mTimeline(timeline) {
    mLink.onSection = [](const std::string& name) -> std::optional<double> {
        const auto& score = Score::instance();
        const int index = score.find(name);
        return index < 0 ? std::nullopt : std::optional(score.sections[index].start());
    };
    mLink.onOrder = [this](const nlohmann::json& order) { obey(order); };
    mLink.onWelcome = [this] {
        const auto now = StageState::look(mStage, mTimeline);
        std::vector<nlohmann::json> lines{{{"scene", now.scene}}, {{"chords", now.chords}}};
        for (int i = 0; i < 8; ++i)
            if (faders[i]) lines.push_back(faderLine(i, now.faders[i]));
        return lines;
    };
}

void SharedShow::tellClock() {
    const auto* time = RootTimeNode::instance();
    if (!time || mLink.getRole() != ShowLink::Role::Leader || time->getFixedStep() > 0.0f) return;
    ShowLink::Section section;
    const auto& score = Score::instance();
    if (const int index = score.sectionAt(time->getExactBeat()); index >= 0) section = {score.sections[index].name, score.sections[index].start()};
    mLink.tellClock(time->getExactBeat(), time->getBPM(), !Transport::instance().isPaused(), section);
}

void SharedShow::update() {
    mLink.reportError(Transport::instance().getError());
    mLink.poll();
    if (mLink.getRole() != ShowLink::Role::Leader) return;
    const auto now = StageState::look(mStage, mTimeline);
    if (now.scene != mTold.scene) mLink.tell({{"scene", now.scene}});
    if (now.chords != mTold.chords) mLink.tell({{"chords", now.chords}});
    for (int i = 0; i < 8; ++i)
        if (faders[i] && now.faders[i] != mTold.faders[i]) mLink.tell(faderLine(i, now.faders[i]));
    mTold = now;
}

void SharedShow::obey(const nlohmann::json& order) {
    if (const auto scene = order.find("scene"); scene != order.end() && scene->is_string()) {
        StageState::showScene(scene->get<std::string>());
    }
    if (const auto chords = order.find("chords"); chords != order.end() && chords->is_array()) {
        for (const auto& chord : std::vector(mTimeline.getChordBlocks()))
            StageState::setChord(mStage, chord.name, std::find(chords->begin(), chords->end(), chord.name) != chords->end());
    }
    if (const auto fader = order.find("fader"); fader != order.end() && fader->is_array() && fader->size() == 2 && (*fader)[0].is_number_integer() && (*fader)[1].is_number())
        mStage.moveFader((*fader)[0].get<int>(), std::clamp((*fader)[1].get<float>(), 0.0f, 1.0f));
    if (const auto panic = order.find("panic"); panic != order.end() && panic->is_boolean() && onPanic) onPanic(panic->get<bool>());
}

nlohmann::json SharedShow::toJson() const {
    nlohmann::json shared = nlohmann::json::array();
    for (int i = 0; i < 8; ++i)
        if (faders[i]) shared.push_back(i + 1);
    return {{"sharedFaders", shared}};
}

void SharedShow::fromJson(const nlohmann::json& j) {
    faders = {};
    const auto shared = j.is_object() ? j.find("sharedFaders") : j.end();
    if (!j.is_object() || shared == j.end() || !shared->is_array()) return;
    for (const auto& one : *shared)
        if (one.is_number_integer() && one.get<int>() >= 1 && one.get<int>() <= 8) faders[static_cast<std::size_t>(one.get<int>() - 1)] = true;
}

} // namespace bbfx
