#include "Takes.h"
#include "../core/Language.h"
#include "ShowCamera.h"
#include "nodes/ShotNode.h"
#include "panels/PerformanceModePanel.h"
#include "panels/TimelinePanel.h"
#include "../audio/Music.h"
#include "../audio/Sound.h"
#include "../core/Animator.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Stage.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace bbfx {

using Kind = Take::Kind;

/// Nœuds dont les sorties viennent d'un appareil ou d'un autre logiciel : à la relecture, la prise les donne.
static bool hearsOutside(const AnimationNode& node) {
    static const std::set<std::string> kTypes{"MidiInputNode", "OscInputNode", "ArtnetInputNode", "GamepadNode",
                                              "AudioCaptureNode", "AudioAnalyzerNode", "BeatDetectorNode"};
    return kTypes.contains(node.getTypeName());
}

static double beatsPerSecond() { return RootTimeNode::instance()->getBPM() / 60.0; }

bool Takes::isAutomated(const PortRef& port) const {
    const auto& lanes = mTimeline.getAutomation().lanes;
    return std::any_of(lanes.begin(), lanes.end(), [&](const AutomationLane& lane) {
        return !lane.muted && !lane.keyframes.empty() && lane.nodeName == port.node && lane.portName == port.port;
    });
}

// ── Enregistrer ──────────────────────────────────────────────────────────────

bool Takes::record(const std::string& file) {
    stop();
    auto* time = RootTimeNode::instance();
    const auto stage = StageState::look(mStage, mTimeline);
    Take start;
    start.file = file;
    start.beat = mBeat = time->getExactBeat();
    start.bpm = time->getBPM();
    start.playing = mRuns = !Transport::instance().isPaused();
    start.faders = stage.faders;
    start.pads = stage.pads;
    start.chords = stage.chords;
    start.crossfading = stage.crossfading;
    start.crossfader = stage.crossfader;
    start.scene = stage.scene;
    if (const auto shot = ShowCamera::instance().getShown()) {
        start.shot = shot->first;
        start.shotBeat = shot->second;
    }
    auto* animator = Animator::instance();
    for (const auto& name : animator->getVisibleNodeNames()) {
        auto* node = animator->getRegisteredNode(name);
        if (!node || node == time) continue;
        for (const auto& [port, input] : node->getInputs())
            if (!input->isLinkOnly() && animator->getSourceNodes(input).empty() && !isAutomated({name, port})) start.values[{name, port}] = input->getValue();
        if (hearsOutside(*node))
            for (const auto& [port, output] : node->getOutputs()) start.heard[{name, port}] = output->getValue();
    }
    mClock = mNextSound = 0.0;
    if (!mWriter.open(start)) return mWriter.close(), false;
    mKnown.clear();
    absorb();
    return true;
}

void Takes::finishRecording() {
    if (!isRecording()) return;
    write({}, mBeat);
    mWriter.close();
}

void Takes::write(Take::Gesture gesture, double beat) {
    gesture.beat = beat;
    if (gesture.time == 0.0) gesture.time = mClock;
    mWriter.write(gesture);
}

void Takes::notePanic(bool all) {
    if (!isRecording()) return;
    Take::Gesture gesture{Kind::Panic};
    gesture.on = all;
    write(gesture, mBeat);
}

void Takes::listen(const std::optional<Transport::Step>& step, bool moved, double seconds) {
    if (!isRecording()) return;
    const double now = RootTimeNode::instance()->getExactBeat(), rate = beatsPerSecond();
    // La lecture elle-même, d'abord : ce qui a changé a changé à la fin de l'image précédente.
    if (moved) {
        Take::Gesture jump{Kind::Jump};
        jump.land = step ? step->before : now;
        write(jump, mBeat);
        mBeat = jump.land;
    }
    if (step.has_value() != mRuns) {
        Take::Gesture play{Kind::Play};
        play.on = mRuns = step.has_value();
        write(play, mBeat);
    }
    if (step && step->jumped) {
        Take::Gesture jump{Kind::Jump};
        jump.time = mClock + std::max(0.0, step->leave - step->before) / rate;
        jump.land = step->land;
        write(jump, step->leave);
    }
    mClock += step ? step->travelled / rate : seconds;
    mBeat = now;
    compare(now);
}

void Takes::compare(double beat) {
    const auto stage = StageState::look(mStage, mTimeline);
    const auto say = [&](Kind kind, auto&& fill) {
        Take::Gesture gesture{kind};
        fill(gesture);
        write(gesture, beat);
    };
    const auto differ = [](const auto& before, const auto& after, auto&& each) {
        for (const auto& one : before)
            if (std::find(after.begin(), after.end(), one) == after.end()) each(one, false);
        for (const auto& one : after)
            if (std::find(before.begin(), before.end(), one) == before.end()) each(one, true);
    };
    differ(mKnownStage.pads, stage.pads, [&](const std::pair<int, int>& pad, bool on) {
        say(Kind::Pad, [&](auto& g) { g.page = pad.first; g.slot = pad.second; g.on = on; });
    });
    differ(mKnownStage.chords, stage.chords, [&](const std::string& chord, bool on) {
        say(Kind::Chord, [&](auto& g) { g.name = chord; g.on = on; });
    });
    for (int i = 0; i < 8; ++i)
        if (stage.faders[i] != mKnownStage.faders[i]) say(Kind::Fader, [&](auto& g) { g.slot = i; g.value = stage.faders[i]; });
    if (stage.crossfading != mKnownStage.crossfading || stage.crossfader != mKnownStage.crossfader)
        say(Kind::Crossfader, [&](auto& g) { g.on = stage.crossfading; g.value = stage.crossfader; });
    if (stage.scene != mKnownStage.scene) say(Kind::Scene, [&](auto& g) { g.name = stage.scene; });
    if (const auto& camera = ShowCamera::instance(); camera.getLaunches() != mKnownShot && camera.getShown())
        say(Kind::Shot, [&](auto& g) { g.name = camera.getShown()->first; });
    // Avec un morceau, le tempo est le sien.
    if (const float bpm = RootTimeNode::instance()->getBPM(); bpm != mKnownTempo && !Music::instance().isReady()) say(Kind::Tempo, [&](auto& g) { g.value = bpm; });

    auto* animator = Animator::instance();
    for (const auto& name : animator->getVisibleNodeNames()) {
        auto* node = animator->getRegisteredNode(name);
        if (!node || node == RootTimeNode::instance()) continue;
        const auto look = [&](const AnimationNode::Ports& ports, Kind kind) {
            for (const auto& entry : ports) {
                const std::string& port = entry.first;
                auto* one = entry.second;
                const float value = one->getValue();
                const auto known = mKnown.find(one);
                if (known == mKnown.end() || known->second == value) continue;
                if (kind == Kind::Value && (one->isLinkOnly() || !animator->getSourceNodes(one).empty() || isAutomated({name, port}))) continue;
                say(kind, [&](auto& g) { g.port = {name, port}; g.value = value; });
            }
        };
        look(node->getInputs(), Kind::Value);
        if (hearsOutside(*node)) look(node->getOutputs(), Kind::Heard);
    }
    // Ce que le micro entend fait bouger tout ce qui écoute : trente fois par seconde suffisent.
    if (const auto& sound = Sound::instance(); sound.isLive() && mClock >= mNextSound) {
        mNextSound = mClock + 1.0 / 30.0;
        if (auto heard = sound.toText(); heard != mKnownSound) {
            say(Kind::Sound, [&](auto& g) { g.name = heard; });
            mKnownSound = std::move(heard);
        }
    }
}

void Takes::absorb() {
    if (!isRecording()) return;
    mKnownStage = StageState::look(mStage, mTimeline);
    mKnownShot = ShowCamera::instance().getLaunches();
    mKnownTempo = RootTimeNode::instance()->getBPM();
    auto* animator = Animator::instance();
    for (const auto& name : animator->getVisibleNodeNames()) {
        auto* node = animator->getRegisteredNode(name);
        if (!node) continue;
        for (const auto& [port, input] : node->getInputs()) mKnown[input] = input->getValue();
        if (hearsOutside(*node))
            for (const auto& [port, output] : node->getOutputs()) mKnown[output] = output->getValue();
    }
}

// ── Rejouer ──────────────────────────────────────────────────────────────────

void Takes::play(Take take) {
    finishRecording();
    stop();
    mTake = std::move(take);
    mNext = 0;
    mClock = 0.0;
    mMissing.clear();
    mReplaying = mAtStart = true;
    auto* time = RootTimeNode::instance();
    if (!mTake.gestures.empty() && std::isnan(mTake.gestures.front().beat)) {    // une prise de la 3.5 : des touches, sur la scène telle qu'elle est
        mTake.beat = time->getExactBeat();
        mTake.playing = !Transport::instance().isPaused();
        mTake.bpm = time->getBPM();
    }
    if (!Music::instance().isReady()) time->setBPM(mTake.bpm);
    Transport::instance().cancelJump();
    time->startAt(mTake.beat);
}

void Takes::stop() {
    if (!mReplaying) return;
    mReplaying = false;
    Transport::instance().cancelJump();
    release();
}

void Takes::release() {
    auto* animator = Animator::instance();
    for (const auto& name : mGiven)
        if (auto* node = animator ? animator->getRegisteredNode(name) : nullptr) node->setGiven(false);
    mGiven.clear();
    Sound::instance().recall({});
}

AnimationNode* Takes::give(const PortRef& output, float value) {
    auto* node = Animator::instance()->getRegisteredNode(output.node);
    if (!node) return nullptr;
    const auto it = node->getOutputs().find(output.port);
    if (it == node->getOutputs().end()) return nullptr;
    node->setGiven(true);
    mGiven.insert(output.node);
    it->second->setValue(value);
    return node;
}

void Takes::restage() {
    if (!mReplaying || !mAtStart || std::isnan(mTake.gestures.front().beat)) return;
    const auto now = StageState::look(mStage, mTimeline);
    for (const auto& pad : now.pads)
        if (std::find(mTake.pads.begin(), mTake.pads.end(), pad) == mTake.pads.end()) StageState::setPad(mStage, pad.first, pad.second, false);
    for (const auto& pad : mTake.pads) StageState::setPad(mStage, pad.first, pad.second, true);
    for (const auto& chord : now.chords)
        if (std::find(mTake.chords.begin(), mTake.chords.end(), chord) == mTake.chords.end()) StageState::setChord(mStage, chord, false);
    for (const auto& chord : mTake.chords) StageState::setChord(mStage, chord, true);
    mStage.setCrossfader(mTake.crossfading, mTake.crossfader);
    for (int i = 0; i < 8; ++i)
        if (now.faders[i] != mTake.faders[i]) mStage.moveFader(i, mTake.faders[i]);
    for (const auto& [port, value] : mTake.values) {
        if (auto* input = findInput(port)) input->setValue(value);
        else mMissing.insert(port.node);
    }
    for (const auto& [port, value] : mTake.heard) give(port, value);
    StageState::showScene(mTake.scene);
    auto& camera = ShowCamera::instance();
    camera.rest();
    if (auto* shot = dynamic_cast<ShotNode*>(Animator::instance()->getRegisteredNode(mTake.shot))) camera.launch(*shot, mTake.shotBeat);
}

void Takes::prepare() {
    if (!mReplaying) return;
    auto* time = RootTimeNode::instance();
    auto& transport = Transport::instance();
    if (mAtStart) {
        transport.setPaused(!mTake.playing);
        mRuns = mTake.playing;
    } else if (mSeeks != time->getSeeks()) {
        // Une autre position choisie à la main : la main reprend le show.
        return stop();
    }
    if (transport.isPaused() || !mRuns) return;
    // Le prochain saut est annoncé d'avance : le son et l'image partent au même échantillon.
    for (std::size_t i = mNext; i < mTake.gestures.size(); ++i) {
        const auto& g = mTake.gestures[i];
        if (g.kind == Kind::Play) break;
        if (g.kind != Kind::Jump) continue;
        transport.plan(g.beat, g.land);
        break;
    }
}

void Takes::replay(const std::optional<Transport::Step>& step, double seconds) {
    if (!mReplaying) return;
    auto& transport = Transport::instance();
    auto* time = RootTimeNode::instance();
    mAtStart = false;
    if (mRuns != step.has_value()) {    // pause demandée à la main : la prise attend
        mSeeks = time->getSeeks();
        return;
    }
    const double now = time->getExactBeat();
    mClock += step ? step->travelled / beatsPerSecond() : seconds;
    bool jumped = step && step->jumped;
    while (mReplaying && mNext < mTake.gestures.size()) {
        const auto& g = mTake.gestures[mNext];
        const bool byBeat = mRuns && !std::isnan(g.beat);
        if (g.kind == Kind::Jump && mRuns) {
            if (!std::exchange(jumped, false)) break;
            mClock = g.time + (now - g.land) / beatsPerSecond();
            ++mNext;
            continue;
        }
        if (!jumped && (byBeat ? now < g.beat : mClock < g.time)) break;
        ++mNext;
        apply(g, now);
    }
    mSeeks = time->getSeeks();
    if (mNext >= mTake.gestures.size() && mReplaying) {
        stop();
        transport.setPaused(true);
        if (onEnd) onEnd();
    }
}

void Takes::apply(const Take::Gesture& g, double now) {
    auto& transport = Transport::instance();
    auto* time = RootTimeNode::instance();
    const double late = std::isnan(g.beat) || !mRuns ? 0.0 : std::max(0.0, now - g.beat);
    switch (g.kind) {
        case Kind::Value:
            if (auto* input = findInput(g.port)) input->setValue(g.value);
            else mMissing.insert(g.port.node);
            break;
        case Kind::Heard:
            if (!give(g.port, g.value)) mMissing.insert(g.port.node);
            break;
        case Kind::Fader: mStage.moveFader(g.slot, g.value); break;
        case Kind::Pad: StageState::setPad(mStage, g.page, g.slot, g.on); break;
        case Kind::Crossfader: mStage.setCrossfader(g.on, g.value); break;
        case Kind::Chord: StageState::setChord(mStage, g.name, g.on); break;
        case Kind::Scene: StageState::showScene(g.name, late); break;
        case Kind::Shot:
            if (auto* shot = dynamic_cast<ShotNode*>(Animator::instance()->getRegisteredNode(g.name))) ShowCamera::instance().launch(*shot, late);
            break;
        case Kind::Tempo: if (!Music::instance().isReady()) time->setBPM(g.value); break;
        case Kind::Play:
            if (g.on) {     // repart de la place exacte, le retard de l'image compris
                transport.setPaused(false);
                time->startAt(g.beat + (mClock - g.time) * beatsPerSecond());
            } else {        // s'arrête à la place exacte, que l'image en cours a pu dépasser
                transport.setPaused(true);
                if (!std::isnan(g.beat)) time->startAt(g.beat);
                mClock = g.time + late / beatsPerSecond();
            }
            mRuns = g.on;
            break;
        case Kind::Jump: time->startAt(g.land); break;      // en pause
        case Kind::Panic: if (onPanic) onPanic(g.on); break;
        case Kind::Sound: Sound::instance().recall(g.name); break;
        case Kind::Key: if (g.on && onKey) onKey(g.page); break;
        case Kind::End: break;
    }
}

// ── Rendre modifiable ────────────────────────────────────────────────────────

/// Les images clés d'une courbe relevée image par image : assez pour s'en écarter de moins de `tolerance`.
static void simplify(const std::vector<Keyframe>& all, std::size_t from, std::size_t to, float tolerance, std::vector<Keyframe>& out) {
    // Le point le plus éloigné de la droite : la courbe se coupe là tant qu'il est trop loin.
    std::vector<std::pair<std::size_t, std::size_t>> left{{from, to}};
    std::vector<std::size_t> kept{from, to};
    while (!left.empty()) {
        const auto [a, b] = left.back();
        left.pop_back();
        float worst = tolerance;
        std::size_t at = a;
        for (std::size_t i = a + 1; i < b; ++i) {
            const float part = (all[i].beat - all[a].beat) / std::max(all[b].beat - all[a].beat, 1e-6f);
            const float off = std::abs(all[i].value - (all[a].value + (all[b].value - all[a].value) * part));
            if (off > worst) { worst = off; at = i; }
        }
        if (at == a) continue;
        kept.push_back(at);
        left.push_back({a, at});
        left.push_back({at, b});
    }
    std::sort(kept.begin(), kept.end());
    kept.erase(std::unique(kept.begin(), kept.end()), kept.end());
    for (const auto i : kept) out.push_back(all[i]);
}

/// Un geste continu change presque à chaque image ; entre deux gestes, la valeur ne bouge pas.
static std::vector<Keyframe> toKeyframes(const std::vector<Keyframe>& all, float stillBeats, float tolerance) {
    std::vector<Keyframe> out;
    for (std::size_t from = 0; from < all.size();) {
        std::size_t to = from;
        while (to + 1 < all.size() && all[to + 1].beat - all[to].beat <= stillBeats) ++to;
        simplify(all, from, to, tolerance, out);
        out.back().mode = InterpolationMode::Step;
        from = to + 1;
    }
    return out;
}

/// Remplace un morceau de piste, de `a` à `b` ; ce qui l'entoure garde ses valeurs.
static void replaceSpan(AutomationLane& lane, float a, float b, const std::vector<Keyframe>& keys) {
    const auto& points = lane.keyframes;
    const auto ends = [&](float beat) {     // la valeur d'avant, au bord du morceau
        const auto next = std::upper_bound(points.begin(), points.end(), beat, [](float at, const Keyframe& k) { return at < k.beat; });
        return Keyframe{beat, AutomationData{}.evaluate(lane, beat), next == points.begin() ? InterpolationMode::Step : std::prev(next)->mode};
    };
    std::vector<Keyframe> all = keys;
    if (!points.empty() && points.front().beat < a) {
        const auto edge = ends(std::nextafter(a, -1e9f));
        if (points.front().beat < edge.beat) all.push_back({edge.beat, edge.value, InterpolationMode::Step});
    }
    if (!points.empty() && points.back().beat > b) {
        const auto edge = ends(std::nextafter(b, 1e9f));
        if (points.back().beat > edge.beat) all.push_back(edge);
    }
    std::erase_if(lane.keyframes, [&](const Keyframe& k) {
        return (k.beat >= a && k.beat <= b) || std::any_of(all.begin(), all.end(), [&](const Keyframe& one) { return one.beat == k.beat; });
    });
    for (const auto& k : all) AutomationData::insertKeyframe(lane, k);
}

Takes::Tracks Takes::toTracks(const Take& take, const AutomationData& project) {
    Tracks tracks{project.lanes, project.triggerEvents, {}};
    // Les passages lus d'affilée : quand la prise revient en arrière, le dernier passage reste.
    struct Run { double from, to; std::size_t first, last; };
    std::vector<Run> runs;
    double from = take.beat;
    bool runsNow = take.playing, tempo = false, crossed = false, twice = false;
    std::size_t first = 0;
    const auto close = [&](double to, std::size_t last) {
        for (const auto& run : runs) twice |= run.from < to && from < run.to;
        runs.push_back({from, to, first, last});
        first = last;
    };
    for (std::size_t i = 0; i < take.gestures.size(); ++i) {
        const auto& g = take.gestures[i];
        tempo |= g.kind == Kind::Tempo;
        crossed |= g.kind == Kind::Crossfader;
        if (g.kind == Kind::Jump) {
            close(runsNow ? g.beat : from, i);
            from = g.land;
        } else if (g.kind == Kind::Play) runsNow = g.on;
        else if (g.kind == Kind::End) close(g.beat, i);
    }

    const double rate = take.bpm / 60.0;
    std::set<PortRef> touched;
    std::set<std::string> missing;
    for (const auto& g : take.gestures)
        if (g.kind == Kind::Value) {
            if (findInput(g.port)) touched.insert(g.port);
            else missing.insert(g.port.node);
        }
    for (const auto& port : touched) {
        auto lane = std::find_if(tracks.lanes.begin(), tracks.lanes.end(), [&](const AutomationLane& l) { return l.nodeName == port.node && l.portName == port.port; });
        const auto range = Animator::instance()->getRegisteredNode(port.node)->inputRange(port.port);
        if (lane == tracks.lanes.end()) {
            AutomationLane fresh;
            fresh.id = port.label();
            fresh.nodeName = port.node;
            fresh.portName = port.port;
            fresh.displayName = port.node + " / " + port.port;
            fresh.hue = std::fmod(static_cast<float>(tracks.lanes.size()) * 0.125f, 1.0f);
            fresh.minVal = range.first;
            fresh.maxVal = range.second;
            tracks.lanes.push_back(std::move(fresh));
            lane = std::prev(tracks.lanes.end());
        }
        const auto start = take.values.find(port);
        float value = start != take.values.end() ? start->second : findInput(port)->getValue();
        for (const auto& run : runs) {
            const auto a = static_cast<float>(run.from), b = static_cast<float>(run.to);
            std::vector<Keyframe> all{{a, value, InterpolationMode::Linear}};
            for (std::size_t i = run.first; i < run.last; ++i) {
                const auto& g = take.gestures[i];
                if (g.kind != Kind::Value || g.port != port) continue;
                value = g.value;
                const auto beat = std::clamp(static_cast<float>(g.beat), a, b);
                if (all.back().beat == beat) all.back().value = value;
                else all.push_back({beat, value, InterpolationMode::Linear});
            }
            replaceSpan(*lane, a, b, toKeyframes(all, static_cast<float>(0.1 * rate), 0.004f * std::max(1e-4f, range.second - range.first)));
        }
    }

    for (const auto& run : runs) {
        // Un passage plus récent remplace les actions que la prise avait mises là.
        std::erase_if(tracks.events, [&](const TriggerEvent& e) {
            return e.beat >= run.from && e.beat < run.to && std::none_of(project.triggerEvents.begin(), project.triggerEvents.end(), [&](const TriggerEvent& p) {
                return p.beat == e.beat && p.action == e.action;
            });
        });
        for (std::size_t i = run.first; i < run.last; ++i) {
            const auto& g = take.gestures[i];
            std::string action;
            if (g.kind == Kind::Pad) action = std::string(g.on ? "pad_on:" : "pad_off:") + std::to_string(g.page + 1) + "." + std::to_string(g.slot + 1);
            else if (g.kind == Kind::Chord) action = (g.on ? "chord_on:" : "chord_off:") + g.name;
            else if (g.kind == Kind::Scene) action = "scene:" + g.name;
            else if (g.kind == Kind::Shot) action = "shot:" + g.name;
            else if (g.kind == Kind::Panic) action = g.on ? "panic:all" : "panic:";
            else continue;
            tracks.events.push_back({static_cast<float>(std::clamp(g.beat, run.from, run.to)), action});
        }
    }
    std::stable_sort(tracks.events.begin(), tracks.events.end(), [](const TriggerEvent& a, const TriggerEvent& b) { return a.beat < b.beat; });

    if (twice) tracks.notes.push_back(tr("The take plays some bars more than once: the last time is kept."));
    if (tempo) tracks.notes.push_back(tr("Tempo changes are left out: tracks follow the tempo of the project."));
    if (crossed) tracks.notes.push_back(tr("The A/B fader becomes the settings it moved."));
    for (const auto& node : missing) tracks.notes.push_back(trWith("\"{}\" is not in this project.", node));
    return tracks;
}

} // namespace bbfx
