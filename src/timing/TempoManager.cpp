#include "TempoManager.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "../core/PrimitiveNodes.h"
#include "../core/Transport.h"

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

/// Un multiple de 1 / `rate` battement est passé pendant l'image, par le chemin joué : avant le saut, puis après.
static bool crosses(const Transport::Step& step, double rate) {
    const double before = std::floor(step.before * rate), now = std::floor(step.now * rate);
    if (!step.jumped) return now > before;
    return std::ceil(step.leave * rate) - 1.0 > before || now >= std::ceil(step.land * rate);
}

void TempoManager::update() {
    const auto& step = Transport::instance().getStep();
    if (!step) return;
    std::vector<Callback> due;
    {
        const std::lock_guard<std::mutex> lock(mMutex);
        for (auto it = mPending.begin(); it != mPending.end();) {
            const bool now = crosses(*step, it->rate);
            if (now) due.push_back(it->cb);
            it = now && it->once ? mPending.erase(it) : std::next(it);
        }
    }
    // Hors du verrou : une fonction peut en inscrire une autre.
    for (const auto& cb : due) cb();
}

int TempoManager::add(double rate, bool once, Callback cb) {
    const std::lock_guard<std::mutex> lock(mMutex);
    mPending.push_back({mNextHandle, rate, once, std::move(cb)});
    return mNextHandle++;
}

void TempoManager::clear() {
    std::vector<Pending> former;        // détruites hors du verrou
    std::lock_guard<std::mutex> lock(mMutex);
    former.swap(mPending);
}

void TempoManager::off(int handle) {
    std::lock_guard<std::mutex> lock(mMutex);
    mPending.erase(std::remove_if(mPending.begin(), mPending.end(),
        [handle](const Pending& p) { return p.handle == handle; }),
        mPending.end());
}

} // namespace bbfx
