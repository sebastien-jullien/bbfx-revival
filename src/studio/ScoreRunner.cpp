#include "ScoreRunner.h"
#include "ShowCamera.h"
#include "nodes/StepSequencerNode.h"
#include "../audio/Music.h"
#include "../core/Animator.h"
#include "../core/Cued.h"
#include "../core/Stage.h"

#include <algorithm>

namespace bbfx {

static constexpr int kUnknown = -2;

void ScoreRunner::reset() {
    mKnown = false;
    mSection = -1;
    mPulsed.clear();
}

void ScoreRunner::refresh() {
    const auto& score = Score::instance();
    const unsigned music = Music::instance().getRevision();
    if (mKnown && music == mMusic && score == mScore) return;
    if (!mKnown || score != mScore) mSection = kUnknown;    // la section en cours a pu changer de scène
    mScore = score;
    mMusic = music;
    mKnown = true;
    mShots.clear();
    mTops.clear();
    for (const auto& section : mScore.sections)
        for (const auto& shot : section.shots)
            if (shot.beat < section.length()) mShots.push_back({section.start() + shot.beat, shot.node});
    for (const auto& cue : mScore.cues)
        for (const double beat : mScore.instants(cue)) mTops.push_back({beat, cue.action});
    std::stable_sort(mTops.begin(), mTops.end(), [](const Top& a, const Top& b) { return a.beat < b.beat; });
}

void ScoreRunner::launch(const std::string& name, double late) {
    auto* node = Animator::instance()->getRegisteredNode(name);
    if (!node) return;
    if (auto* cued = dynamic_cast<Cued*>(node)) { cued->cue(late); return; }
    for (const char* input : {"trigger", "activate"})
        if (const auto it = node->getInputs().find(input); it != node->getInputs().end()) {
            it->second->setValue(1.0f);
            mPulsed.push_back(name);
            return;
        }
}

void ScoreRunner::enter(int index, double beat, bool exact) {
    mSection = index;
    if (index < 0) return;
    const auto& sections = mScore.sections;
    // La scène est celle de la dernière section qui en nomme une.
    int named = index;
    while (named >= 0 && sections[named].scene.empty()) --named;
    if (named >= 0) {
        const auto& section = sections[named];
        const StageTransition how{section.transition, section.transition == "cut" ? 0.0 : section.transitionBeats, {}};
        const double elapsed = beat - section.start();
        if (!exact) {
            if (named == index) Stages::instance().show(section.scene, how, elapsed);
        } else {
            int before = named - 1;
            while (before >= 0 && sections[before].scene.empty()) --before;
            Stages::instance().place(before >= 0 ? sections[before].scene : std::string(), section.scene, how, elapsed);
        }
    }
    for (int i = exact ? 0 : index; i <= index; ++i)
        for (const auto& p : sections[i].patterns)
            if (auto* sequencer = dynamic_cast<StepSequencerNode*>(Animator::instance()->getRegisteredNode(p.node)))
                sequencer->setPattern(p.pattern);
}

void ScoreRunner::play(const Transport::Step& step, const Action& run) {
    for (const auto& name : mPulsed)
        if (auto* node = Animator::instance()->getRegisteredNode(name))
            for (const char* input : {"trigger", "activate"})
                if (const auto it = node->getInputs().find(input); it != node->getInputs().end()) { it->second->setValue(0.0f); break; }
    mPulsed.clear();
    refresh();
    if (mScore.empty()) { mSection = -1; return; }

    const int section = mScore.sectionAt(step.now);
    if (section != mSection || step.jumped) enter(section, step.now, false);
    // Un seul plan est à l'image : le dernier lancé.
    const Shot* shot = nullptr;
    for (const auto& s : mShots)
        if (step.played(s.beat)) shot = &s;
    if (shot) launch(shot->node, step.since(shot->beat));
    for (const auto& top : mTops)
        if (step.played(top.beat)) run(top.action, step.since(top.beat));
}

void ScoreRunner::place(double beat) {
    refresh();
    if (mScore.empty()) { mSection = -1; return; }
    enter(mScore.sectionAt(beat), beat, true);
    const Shot* shot = nullptr;
    for (const auto& s : mShots)
        if (s.beat <= beat) shot = &s;
    if (shot && dynamic_cast<Cued*>(Animator::instance()->getRegisteredNode(shot->node))) {
        launch(shot->node, beat - shot->beat);
        ShowCamera::instance().hold();
    }
}

} // namespace bbfx
