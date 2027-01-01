#include "ScoreRunner.h"
#include "ShowCamera.h"
#include "nodes/ShotNode.h"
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
    mStage.reset();
    mPatterns.clear();
    mAired.clear();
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

void ScoreRunner::enter(int index, double beat, Way way) {
    mSection = index;
    // Dans un vide, ou après la dernière section, ce que la partition montrait juste avant continue.
    int last = index;
    if (last < 0)
        for (int i = 0; i < static_cast<int>(mScore.sections.size()) && mScore.sections[i].start() <= beat; ++i) last = i;
    showScene(last, index, beat, way);
    setPatterns(last, index, way);
}

void ScoreRunner::showScene(int last, int index, double beat, Way way) {
    auto& stages = Stages::instance();
    const auto& sections = mScore.sections;
    const auto naming = [&](int from) { while (from >= 0 && sections[from].scene.empty()) --from; return from; };
    const auto onScreen = [&] { const auto& now = stages.getMix().to; return now ? now->getName() : std::string(); };
    const std::string shown = onScreen();
    const bool byHand = mStage && mStage->given != shown;
    // La scène est celle de la dernière section qui en nomme une.
    const int named = naming(last);
    if (named < 0) {        // avant la première : ce qu'on voyait avant que la partition ne montre la sienne
        if (way == Way::Flowing || !mStage || byHand) return;
        stages.place({}, mStage->before, {}, 0.0);
        mStage.reset();
        return;
    }
    if (way != Way::Exact && named != index && (way == Way::Flowing || byHand)) return;
    const auto& section = sections[named];
    const int former = naming(named - 1);
    if (!mStage || (byHand && former < 0)) mStage = Given{shown, {}};
    const StageTransition how{section.transition, section.transition == "cut" ? 0.0 : section.transitionBeats, {}};
    const double elapsed = beat - section.start();
    if (way == Way::Exact) stages.place(former >= 0 ? sections[former].scene : std::string(), section.scene, how, elapsed);
    else stages.show(section.scene, how, elapsed);
    mStage->given = onScreen();
}

void ScoreRunner::setPatterns(int last, int index, Way way) {
    const auto find = [](const std::string& name) { return dynamic_cast<StepSequencerNode*>(Animator::instance()->getRegisteredNode(name)); };
    const bool flowing = way == Way::Flowing;
    std::map<std::string, std::pair<std::string, int>> wanted;      // le dernier motif demandé, et par quelle section
    for (int i = flowing ? std::max(index, 0) : 0; i <= (flowing ? index : last); ++i)
        for (const auto& p : mScore.sections[i].patterns) wanted[p.node] = {p.pattern, i};
    for (const auto& [name, what] : wanted) {
        auto* sequencer = find(name);
        if (!sequencer) continue;
        const auto now = sequencer->getPattern();
        const auto known = mPatterns.find(name);
        if (way == Way::Jumped && what.second != index && known != mPatterns.end() && known->second.given != now) continue;    // choisi à la main depuis
        auto& kept = known != mPatterns.end() ? known->second : (mPatterns[name] = Given{now, {}});
        sequencer->setPattern(what.first);
        kept.given = sequencer->getPattern();
    }
    if (flowing) return;
    // Revenu avant la première section qui le règle : un séquenceur retrouve le motif qu'il avait.
    std::erase_if(mPatterns, [&](const auto& one) {
        if (wanted.contains(one.first)) return false;
        if (auto* sequencer = find(one.first); sequencer && sequencer->getPattern() == one.second.given) sequencer->setPattern(one.second.before);
        return true;
    });
}

void ScoreRunner::placeShots(double beat, Way way) {
    auto* animator = Animator::instance();
    auto& camera = ShowCamera::instance();
    // Chaque décor a son plan, chaque animation sa place : le dernier lancement passé de chacun.
    std::map<const void*, const Shot*> last;
    for (const auto& s : mShots) {
        if (s.beat > beat) continue;
        auto* node = animator->getRegisteredNode(s.node);
        const void* place = nullptr;
        if (const auto* shot = dynamic_cast<ShotNode*>(node)) place = shot->getScene();
        else if (dynamic_cast<Cued*>(node)) place = node;
        if (!place) continue;
        if (auto*& kept = last[place]; !kept || kept->beat <= s.beat) kept = &s;
    }
    // Un décor dont aucun plan n'est encore passé oublie celui que la partition lui a donné plus loin dans le morceau.
    for (const auto& name : mAired)
        if (const auto* shot = dynamic_cast<ShotNode*>(animator->getRegisteredNode(name)); shot && !last.contains(shot->getScene())) camera.unlaunch(*shot, beat);
    std::vector<const Shot*> order;
    for (const auto& [place, s] : last) order.push_back(s);
    std::stable_sort(order.begin(), order.end(), [](const Shot* a, const Shot* b) { return a->beat < b->beat; });
    for (const auto* s : order) {
        const auto* shot = dynamic_cast<ShotNode*>(animator->getRegisteredNode(s->node));
        // Un saut en lecture ne reprend pas un plan qui tourne déjà : le mouvement continue.
        if (way == Way::Jumped && (!shot || camera.getShot(shot->getScene()) == shot)) continue;
        launch(s->node, beat - s->beat);
        if (!shot) continue;
        mAired.insert(s->node);
        if (way == Way::Exact) camera.hold();
    }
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
    if (section != mSection || step.jumped) enter(section, step.now, step.jumped ? Way::Jumped : Way::Flowing);
    // Un seul plan est à l'image, le dernier lancé ; les animations partent toutes.
    const Shot* shot = nullptr;
    for (const auto& s : mShots) {
        if (!step.played(s.beat)) continue;
        if (dynamic_cast<ShotNode*>(Animator::instance()->getRegisteredNode(s.node))) shot = &s;
        else launch(s.node, step.since(s.beat));
    }
    if (shot) {
        mAired.insert(shot->node);
        launch(shot->node, step.since(shot->beat));
    }
    if (step.jumped) placeShots(step.now, Way::Jumped);
    for (const auto& top : mTops)
        if (step.played(top.beat)) run(top.action, step.since(top.beat));
}

void ScoreRunner::place(double beat) {
    refresh();
    if (mScore.empty()) { mSection = -1; return; }
    enter(mScore.sectionAt(beat), beat, Way::Exact);
    placeShots(beat, Way::Exact);
}

} // namespace bbfx
