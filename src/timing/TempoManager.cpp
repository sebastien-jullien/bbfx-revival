#include "TempoManager.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "../core/PrimitiveNodes.h"

namespace bbfx {

const char* TempoManager::sourceName(Source s) {
    switch (s) {
        case Source::AUDIO:       return "audio";
        case Source::MIDI_CLOCK:  return "midi_clock";
        case Source::MANUAL:      return "manual";
    }
    return "manual";
}

TempoManager::Source TempoManager::sourceFromString(const std::string& s) {
    if (s == "audio")       return Source::AUDIO;
    if (s == "midi_clock")  return Source::MIDI_CLOCK;
    return Source::MANUAL;
}

TempoManager& TempoManager::instance() {
    static TempoManager sInst;
    return sInst;
}

void TempoManager::setSource(Source s) {
    std::lock_guard<std::mutex> lock(mMutex);
    mSource = s;
}

TempoManager::Source TempoManager::getSource() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mSource;
}

void TempoManager::setManualBPM(float bpm) {
    if (auto* time = RootTimeNode::instance()) time->setBPM(bpm);
}

float TempoManager::getBPM() const {
    const auto* time = RootTimeNode::instance();
    return time ? time->getBPM() : 120.0f;
}

float TempoManager::getBeat() const {
    const auto* time = RootTimeNode::instance();
    return time ? time->getBeat() : 0.0f;
}

float TempoManager::getBeatPhase() const {
    float b = getBeat();
    return b - std::floor(b);
}

void TempoManager::update() {
    float beat = getBeat();
    std::vector<Callback> toFire;
    {
        std::lock_guard<std::mutex> lock(mMutex);
        float prev = mLastBeat;
        mLastBeat = beat;
        if (beat < prev) {
            // Reset detected (seek backwards or reset) — clear pending
            // one-shots but keep periodic subdivisions.
            mPending.erase(std::remove_if(mPending.begin(), mPending.end(),
                [](const Pending& p) { return p.subdivision == 0; }),
                mPending.end());
            return;
        }
        // Fire one-shots whose `fireAtBeat` is in (prev, beat].
        auto it = mPending.begin();
        while (it != mPending.end()) {
            bool fire = false;
            if (it->subdivision == 0) {
                if (it->fireAtBeat > prev && it->fireAtBeat <= beat) {
                    fire = true;
                }
            } else {
                // Periodic: fire each time an integer multiple of
                // (1 / subdivision) is crossed.
                float step = 1.0f / it->subdivision;
                float pStep = std::floor(prev / step);
                float cStep = std::floor(beat / step);
                if (cStep > pStep) fire = true;
            }
            if (fire) {
                toFire.push_back(it->cb);
                if (it->subdivision == 0) {
                    it = mPending.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }
    // Dispatch outside the lock so callbacks can register new handles.
    for (auto& cb : toFire) {
        try { cb(); }
        catch (const std::exception& e) {
            std::cerr << "[TempoManager] callback error: " << e.what() << std::endl;
        }
    }
}

int TempoManager::onNextBeat(Callback cb) {
    std::lock_guard<std::mutex> lock(mMutex);
    int h = mNextHandle++;
    float target = std::floor(mLastBeat) + 1.0f;
    mPending.push_back({ h, target, 0, std::move(cb) });
    return h;
}

int TempoManager::onNextBar(Callback cb) {
    std::lock_guard<std::mutex> lock(mMutex);
    int h = mNextHandle++;
    // Next multiple of 4 strictly greater than current beat.
    float target = std::floor(mLastBeat / 4.0f + 1.0f) * 4.0f;
    mPending.push_back({ h, target, 0, std::move(cb) });
    return h;
}

int TempoManager::onSubdivision(int n, Callback cb) {
    if (n < 1) n = 1;
    std::lock_guard<std::mutex> lock(mMutex);
    int h = mNextHandle++;
    mPending.push_back({ h, -1.0f, n, std::move(cb) });
    return h;
}

void TempoManager::off(int handle) {
    std::lock_guard<std::mutex> lock(mMutex);
    mPending.erase(std::remove_if(mPending.begin(), mPending.end(),
        [handle](const Pending& p) { return p.handle == handle; }),
        mPending.end());
}

} // namespace bbfx
