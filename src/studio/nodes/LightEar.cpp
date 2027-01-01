#include "LightEar.h"
#include "../../audio/Music.h"
#include "../../audio/Sound.h"
#include "../../core/Animator.h"
#include "../../core/Chance.h"
#include "../../core/PrimitiveNodes.h"
#include "../../midi/MidiDeviceManager.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace bbfx {

static constexpr double kNever = std::numeric_limits<double>::max();
static constexpr float kTogether = 0.06f;           // secondes : à moins, deux coups n'en font qu'un

static double beatsPerSecond() {
    const auto* time = RootTimeNode::instance();
    return time ? std::max(time->getBPM(), 1.0f) / 60.0 : 2.0;
}

/// Un morceau analysé, sauf si c'est autre chose qu'on entend : le micro, ou une prise relue.
bool LightEar::readsTrack() const {
    const auto& music = Music::instance();
    return music.isReady() && music.isAnalyzed() && (music.isSounding() || !Sound::instance().isHeard());
}

void LightEar::restart() {
    mPast.clear();
    mStruck.clear();
    mKeys.clear();
    mAges = {1e6f, 1e6f, 1e6f};
    mCount = mAny = 0;
    mCounts = {};
    mLast = -1e9;
    mHit = mGate = 0.0f;
    mNote = -1;
    mPlayed = false;
}

void LightEar::followTrack() {
    const auto& map = Music::instance().getMap();
    const std::vector<TrackHit>* const lists[3] = {&map.kicks, &map.snares, &map.hats};
    auto track = Music::instance().getPath();
    for (const auto* list : lists) track += ' ' + std::to_string(list->size());
    if (track == mTrack) return;
    mTrack = std::move(track);
    std::vector<float> times;
    for (const auto* list : lists) for (const auto& one : *list) times.push_back(one.time);
    std::ranges::sort(times);
    mInstants.clear();
    for (const float at : times) if (mInstants.empty() || at - mInstants.back() >= kTogether) mInstants.push_back(at);
}

void LightEar::press(int note, float strength) {
    release(note);
    mPlayed = true;
    mKeys.push_back({mClock, kNever, note, std::clamp(strength, 0.0f, 1.0f), ++mCount});
}

void LightEar::release(int note) {
    for (auto& key : mKeys)
        if (key.note == note && key.off == kNever) key.off = mClock;
}

void LightEar::listen(double beat, float hit, float note, float gate, bool linked) {
    const auto* time = RootTimeNode::instance();
    const bool fixed = time && time->getFixedStep() > 0.0f;
    // Scène endormie ou nœud éteint : ce qui s'est passé entre-temps n'a pas été entendu, une note relâchée comprise.
    if (const auto frame = Animator::instance() ? Animator::instance()->getFrame() : 0ul; std::exchange(mFrame, frame) + 1 < frame) {
        const float held = mHit;
        const bool played = mPlayed;
        restart();
        mHit = held;
        mPlayed = played;
    }
    // En pause, ou après un saut dans la partition, l'oreille avance du temps de l'image.
    const double gone = beat - std::exchange(mBeat, beat);
    if (fixed) mClock = beat;
    else mClock += gone > 0.0 && gone < 1.0 ? gone : time ? time->getOutputs().at("dt")->getValue() * beatsPerSecond() : 0.0;
    while (!mPast.empty() && mPast.front().beat < mClock - kKept) mPast.pop_front();
    while (!mStruck.empty() && mStruck.front().beat < mClock - kKept) mStruck.pop_front();
    while (!mKeys.empty() && mKeys.front().off < mClock - kKept) mKeys.pop_front();

    const auto& sound = Sound::instance();
    const bool track = readsTrack();
    if (track) followTrack();
    if (sound.isHeard() && !track) {
        if (!mPast.empty() && mPast.back().beat >= mClock) mPast.pop_back();
        mPast.push_back({mClock, {sound.low(), sound.mid(), sound.high()}});
        const Sound::Hit* const now[3] = {&sound.kick(), &sound.snare(), &sound.hat()};
        for (int i = 0; i < 3; ++i)
            if (const float age = now[i]->age; std::exchange(mAges[static_cast<std::size_t>(i)], age) > age && age < 0.5f)
            {
                const double at = mClock - age * beatsPerSecond();
                if (std::abs(at - mLast) >= kTogether * beatsPerSecond()) { ++mAny; mLast = at; }
                mStruck.push_back({at, now[i]->strength, i, ++mCounts[static_cast<std::size_t>(i)], mAny});
            }
    }
    if (hit >= 0.5f && mHit < 0.5f) {
        const auto number = ++mCounts[Input];
        mStruck.push_back({mClock, std::clamp(hit, 0.0f, 1.0f), Input, number, number});
    }
    mHit = hit;

    // Une note reliée : l'entrée `gate` dit qu'elle est tenue, et sa force.
    const int wanted = gate > 0.0f ? static_cast<int>(std::lround(note)) : -1;
    if (wanted != mNote) {
        if (mNote >= 0) release(mNote);
        if (wanted >= 0) press(wanted, gate);
        mNote = wanted;
    }
    mGate = gate;
    // Un clavier. Un export ne l'écoute pas : deux exports de la même partie doivent se ressembler.
    if (const auto* midi = fixed ? nullptr : MidiDeviceManager::instance())
        for (const auto& message : midi->messages()) {
            if (message.isNoteOn()) press(message.data1, static_cast<float>(message.data2) / 127.0f);
            else if (message.isNoteOff()) release(message.data1);
        }
    mHasKeys = linked || mPlayed;       // un pupitre branché dont on n'a joué aucune note laisse la batterie tenir le clavier
}

float LightEar::levelAt(float band, double ago) const {
    band = std::clamp(band, 0.0f, 2.0f);
    const int low = std::min(static_cast<int>(band), 1);
    const float part = band - static_cast<float>(low);
    if (readsTrack()) {
        const auto& music = Music::instance();
        const double at = music.getSeconds() - ago / beatsPerSecond();
        const auto& map = music.getMap();
        const float first = map.levelAt(low, at);
        return part > 0.0f ? first + (map.levelAt(low + 1, at) - first) * part : first;
    }
    if (mPast.empty()) return 0.0f;
    const auto of = [&](const Heard& one) { return one.levels[static_cast<std::size_t>(low)] + (one.levels[static_cast<std::size_t>(low) + 1] - one.levels[static_cast<std::size_t>(low)]) * part; };
    const double wanted = mClock - ago;
    const auto after = std::lower_bound(mPast.begin(), mPast.end(), wanted, [](const Heard& one, double at) { return one.beat < at; });
    if (after == mPast.end()) return mClock - mPast.back().beat > 1.0 ? 0.0f : of(mPast.back());
    if (after == mPast.begin()) return after->beat - wanted > 1e-6 ? 0.0f : of(*after);
    const auto before = std::prev(after);
    const float t = static_cast<float>((wanted - before->beat) / std::max(after->beat - before->beat, 1e-9));
    return of(*before) + (of(*after) - of(*before)) * t;
}

float LightEar::loudnessAt(double ago) const {
    return std::min(1.0f, (levelAt(0.0f, ago) + levelAt(1.0f, ago) + levelAt(2.0f, ago)) * 0.45f);
}

void LightEar::hits(Family family, float life, std::size_t most, std::vector<LightCue>& into) const {
    into.clear();
    const auto wanted = [family](int one) { return family == one || (family == Any && one < Any); };
    if (readsTrack()) {
        const auto& music = Music::instance();
        const auto& map = music.getMap();
        const double now = music.getSeconds(), rate = beatsPerSecond();
        const std::vector<TrackHit>* const lists[3] = {&map.kicks, &map.snares, &map.hats};
        for (int i = 0; i < 3; ++i) {
            if (!wanted(i)) continue;
            const auto& list = *lists[i];
            auto next = std::upper_bound(list.begin(), list.end(), now, [](double at, const TrackHit& one) { return at < one.time; });
            for (std::size_t taken = 0; next != list.begin() && taken < most; ++taken) {
                --next;
                const float age = static_cast<float>((now - next->time) * rate);
                if (age > life) break;
                // Son numéro : dans sa famille, ou parmi tous les instants où le morceau frappe quand toutes comptent.
                const auto number = family == Any ? std::upper_bound(mInstants.begin(), mInstants.end(), next->time) - mInstants.begin() : next - list.begin();
                into.push_back({age, age, next->strength, -1.0f, static_cast<std::uint32_t>(number) * 4u + static_cast<std::uint32_t>(i)});
            }
        }
    }
    for (const auto& one : mStruck)
        if (one.family == Input || wanted(one.family))
            if (const float age = static_cast<float>(mClock - one.beat); age <= life && age >= 0.0f) into.push_back({age, age, one.strength, -1.0f, (family == Any ? one.any : one.number) * 4u + 3u});
    std::ranges::stable_sort(into, {}, &LightCue::age);
    if (into.size() > most) into.resize(most);
}

void LightEar::notes(int low, int high, float life, std::size_t most, std::vector<LightCue>& into) const {
    if (!mHasKeys && mKeys.empty()) {
        // La batterie du morceau tient le clavier.
        hits(Any, life, most, into);
        static constexpr float kFrom[4] = {0.02f, 0.38f, 0.72f, 0.0f}, kWide[4] = {0.18f, 0.24f, 0.26f, 1.0f};
        for (auto& cue : into) {
            const auto family = cue.number % 4u;
            cue.place = kFrom[family] + kWide[family] * Chance(cue.number).next();
        }
        return;
    }
    into.clear();
    for (auto key = mKeys.rbegin(); key != mKeys.rend() && into.size() < most; ++key) {
        const float age = static_cast<float>(mClock - key->on), since = key->off == kNever ? 0.0f : static_cast<float>(mClock - key->off);
        if (since > life) continue;
        const float place = static_cast<float>(key->note - low) / static_cast<float>(std::max(high - low, 1));
        into.push_back({age, since, 0.3f + 0.7f * key->strength, std::clamp(place, 0.0f, 1.0f), key->number});
    }
}

} // namespace bbfx
