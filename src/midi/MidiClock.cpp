#include "MidiClock.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace bbfx {

static constexpr double kTicksPerBeat = 24.0;
static constexpr std::size_t kWindow = 96, kEnough = 6;     // tops retenus (quatre temps), et de quoi conclure

static double seconds() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

MidiClock& MidiClock::instance() {
    static MidiClock clock;
    return clock;
}

void MidiClock::reset() {
    *this = MidiClock();
}

bool MidiClock::isHeard() const {
    return seconds() - mHeard < 1.0;
}

double MidiClock::getBPM() const {
    return mStep > 0.0 ? 60.0 / (mStep * kTicksPerBeat) : 0.0;
}

double MidiClock::beatAt(double at) const {
    return mBase + (at - mDelay - mFirst) / mStep / kTicksPerBeat;
}

void MidiClock::read(const std::vector<MidiMessage>& messages, double beat) {
    for (const auto& message : messages) {
        const auto type = message.type();
        if (type != MidiMessage::Clock && type != MidiMessage::Start && type != MidiMessage::Continue &&
            type != MidiMessage::Stop && type != MidiMessage::SongPosition) continue;
        // Un seul appareil bat la mesure ; un autre prend sa place quand il se tait.
        if (message.deviceId != mDevice) {
            if (isHeard()) continue;
            reset();
            mDevice = message.deviceId;
        }
        if (type == MidiMessage::Clock) {
            tick(message, beat);
        } else if (type == MidiMessage::SongPosition) {
            mBase = (message.data1 | message.data2 << 7) / 4.0;
            mPlaced = true;
            mWaiting = mRunning;            // en marche, le top suivant est à cette place
        } else if (type == MidiMessage::Stop) {
            if (mRunning && !mWaiting && mStep > 0.0) mBase = mBase + mIndex / kTicksPerBeat;
            mCommanded = true;
            mRunning = mWaiting = false;
        } else {
            if (type == MidiMessage::Start) mBase = 0.0;
            else if (!mCommanded && !mPlaced) mBase = beat;
            mCommanded = mRunning = mWaiting = true;
        }
    }
}

void MidiClock::tick(const MidiMessage& message, double beat) {
    const double arrived = message.arrived > 0.0 ? message.arrived : seconds();
    const double at = message.timestamp, delay = arrived - at;
    // Interrompue, à son heure à elle : une image très longue de BBFx ne fait que retarder l'arrivée des tops.
    // Une heure qui recule : l'appareil a été rebranché, son compte repart de zéro.
    if (!mTicks.empty() && (at < mTicks.back().time || at - mTicks.back().time > 0.5)) {        // elle reprend là où la lecture en est
        if (mRunning && !mWaiting && mStep > 0.0) mBase = beatAt(arrived);
        mIndex = 0.0;
        mFirst = at;
        mTicks.clear();
    }
    mHeard = arrived;
    if (!mCommanded && !mRunning) {         // ni départ ni arrêt chez cet appareil : il tourne
        mRunning = mWaiting = true;
        if (!mPlaced) mBase = beat;
    }
    if (mWaiting) {
        // Les tops d'avant le départ donnent déjà le tempo : seul leur rang change.
        for (auto& known : mTicks) known.index -= mIndex;
        mFirst += mIndex * mStep;
        mIndex = 0.0;
        mWaiting = false;
    }
    if (mTicks.size() >= kEnough && std::abs(at - (mFirst + mIndex * mStep)) > mStep * 0.35) {
        // Le tempo a changé : la droite repart des derniers tops.
        if (++mSurprises >= 3) {
            while (mTicks.size() > 3) mTicks.pop_front();
            mSurprises = 0;
        }
    } else {
        mSurprises = 0;
    }
    mTicks.push_back({mIndex, at, delay});
    if (mTicks.size() > kWindow) mTicks.pop_front();
    mDelay = delay;
    for (const auto& known : mTicks) mDelay = std::min(mDelay, known.delay);
    mIndex += 1.0;
    fit();
}

void MidiClock::fit() {
    if (mTicks.size() < 2) return;
    double index = 0.0, time = 0.0, both = 0.0, square = 0.0;
    for (const auto& t : mTicks) index += t.index, time += t.time;
    index /= static_cast<double>(mTicks.size());
    time /= static_cast<double>(mTicks.size());
    for (const auto& t : mTicks) both += (t.index - index) * (t.time - time), square += (t.index - index) * (t.index - index);
    if (both <= 0.0 || square <= 0.0) return;
    mStep = both / square;
    mFirst = time - index * mStep;
}

std::optional<OutsideClock::Now> MidiClock::now() {
    if (mDevice < 0 && mHeard < 0.0) return std::nullopt;
    if (!mRunning || mWaiting) {
        const double bpm = getBPM();
        if (bpm <= 0.0) return std::nullopt;
        return Now{mBase, bpm, false};
    }
    // Tops perdus en route ou câble débranché : la lecture continue au dernier tempo.
    if (mStep <= 0.0) return std::nullopt;
    return Now{std::max(mBase, beatAt(seconds())), getBPM(), true};
}

} // namespace bbfx
