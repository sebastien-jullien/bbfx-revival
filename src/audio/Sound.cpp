#include "Sound.h"
#include "AudioCapture.h"
#include "Music.h"
#include "kiss_fft.h"
#include "../core/PrimitiveNodes.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

static constexpr int kSamples = 2048;

Sound& Sound::instance() {
    static Sound sound;
    return sound;
}

float Sound::pulse(const Hit& hit, float fall) {
    const float left = 1.0f - hit.age / std::max(fall, 1e-3f);
    return left > 0.0f ? hit.strength * left * left : 0.0f;
}

void Sound::imitate(std::vector<float> samples, int sampleRate) {
    samples.resize(samples.empty() ? 0 : kSamples);
    mImitated = std::move(samples);
    mImitatedRate = sampleRate;
}

void Sound::listen(const std::vector<float>& samples, int sampleRate, float dt) {
    static const auto window = [] {
        std::array<float, kSamples> w;
        for (int i = 0; i < kSamples; ++i) w[i] = 0.5f - 0.5f * std::cos(6.2831853f * i / (kSamples - 1));
        return w;
    }();
    std::vector<float> shaped(kSamples);
    for (int i = 0; i < kSamples; ++i) shaped[i] = samples[i] * window[i];
    const auto spectrum = kiss_fft::magnitude_spectrum(shaped);

    // Entre deux raies du spectre, les graves passent par un fondu : sans lui, plusieurs bandes seraient jumelles.
    const float bin = static_cast<float>(sampleRate) / kSamples, step = std::pow(14000.0f / 40.0f, 1.0f / kBands);
    float loudest = 0.0f, from = 40.0f;
    for (int b = 0; b < kBands; ++b) {
        const float to = from * step, a = from / bin, z = to / bin;
        float level = 0.0f;
        if (z - a < 1.0f) {
            const float at = (a + z) * 0.5f;
            const int i = std::min(static_cast<int>(at), kSamples / 2 - 2);
            level = spectrum[i] + (spectrum[i + 1] - spectrum[i]) * (at - i);
        } else {
            for (int i = static_cast<int>(a); i <= std::min(static_cast<int>(z), kSamples / 2 - 1); ++i) level = std::max(level, spectrum[i]);
        }
        // L'oreille entend l'aigu plus fort que son niveau : 3 dB de plus par octave.
        mRaw[b] = level * std::sqrt(from / 40.0f);
        loudest = std::max(loudest, mRaw[b]);
        from = to;
    }
    // Un son faible remplit aussi l'échelle, mais pas un souffle.
    mTop = std::max({loudest, mTop * std::exp(-dt / 6.0f), 0.004f});
    for (int b = 0; b < kBands; ++b) {
        const float decibels = 20.0f * std::log10(std::max(mRaw[b] / mTop, 1e-5f));
        mLevels[b] = std::clamp(1.0f + decibels / 42.0f, 0.0f, 1.0f);
    }
    hear(dt);
}

void Sound::hear(float dt) {
    float sum = 0.0f, groups[3] = {};
    for (int b = 0; b < kBands; ++b) {
        mBands[b] = std::max(mLevels[b], mBands[b] - dt * 3.2f);
        sum += mBands[b];
        groups[b < 18 ? 0 : b < 44 ? 1 : 2] += mLevels[b];
    }
    mLow = groups[0] / 18.0f;
    mMid = groups[1] / 26.0f;
    mHigh = groups[2] / 20.0f;
    mEnergy += (sum / kBands - mEnergy) * std::min(1.0f, dt * 4.0f);
}

std::string Sound::toText() const {
    std::string text(kBands, '0');
    for (int b = 0; b < kBands; ++b) text[b] = static_cast<char>('0' + std::lround(mLevels[b] * 63.0f));
    return text;
}

void Sound::findHits(float dt) {
    // Un coup : un niveau qui dépasse nettement sa moyenne, en montant.
    const float now[3] = {mLow, mMid, mHigh};
    static constexpr float kOver[3] = {1.22f, 1.28f, 1.3f}, kRest[3] = {0.2f, 0.22f, 0.09f};
    for (int i = 0; i < 3; ++i) {
        const float rise = now[i] - mBefore[i];
        if (now[i] > 0.25f && rise > 0.05f && now[i] > mSlow[i] * kOver[i] && mHits[i].age > kRest[i])
            mHits[i] = {std::clamp(0.4f + rise * 2.5f, 0.0f, 1.0f), 0.0f};
        mBefore[i] = now[i];
        mSlow[i] += (now[i] - mSlow[i]) * std::min(1.0f, dt * 5.0f);
    }
}

void Sound::hush(float dt) {
    const float keep = std::max(0.0f, 1.0f - dt * 5.0f);
    for (auto& band : mBands) band *= keep;
    mLow *= keep; mMid *= keep; mHigh *= keep; mEnergy *= keep;
}

void Sound::restart() {
    mBands = mRaw = mLevels = {};
    mSlow = mBefore = {};
    mHits = {};
    mLow = mMid = mHigh = mEnergy = mTop = 0.0f;
}

void Sound::update(float dt) {
    dt = std::clamp(dt, 0.0f, 0.1f);
    for (auto& hit : mHits) hit.age += dt;
    auto& music = Music::instance();
    mLive = mHeard = false;

    if (isRecalled() && !(music.isSounding() && music.getClip())) {      // le morceau passe devant, comme à l'enregistrement
        mHeard = true;
        for (int b = 0; b < kBands; ++b) mLevels[b] = std::clamp(static_cast<float>(mRecalled[b] - '0') / 63.0f, 0.0f, 1.0f);
        hear(dt);
        findHits(dt);
        return;
    }
    if (!mImitated.empty()) {
        mHeard = true;
        listen(mImitated, mImitatedRate, dt);
        findHits(dt);
        return;
    }
    if (music.isSounding() && music.getClip()) {
        mHeard = true;
        const auto& clip = *music.getClip();
        const double at = music.getSeconds();
        listen(clip.monoBefore(at + 0.5 * kSamples / clip.sampleRate, kSamples), clip.sampleRate, dt);
        // La carte du morceau sait où sont les coups, à la milliseconde.
        const auto& map = music.getMap();
        const std::vector<TrackHit>* lists[3] = {&map.kicks, &map.snares, &map.hats};
        for (int i = 0; i < 3; ++i) {
            const auto next = std::upper_bound(lists[i]->begin(), lists[i]->end(), at, [](double t, const TrackHit& h) { return t < h.time; });
            if (next == lists[i]->begin()) mHits[i] = {};
            else mHits[i] = {std::prev(next)->strength, static_cast<float>(at - std::prev(next)->time)};
        }
        if (music.isAnalyzed()) mEnergy = map.energyAt(at);
        else findHits(dt);
        return;
    }
    // Un export n'écoute pas le micro : deux exports de la même partie doivent se ressembler.
    const auto* time = RootTimeNode::instance();
    const bool exporting = time && time->getFixedStep() > 0.0f;
    if (const auto capture = exporting ? nullptr : AudioCapture::open(); capture && capture->isRunning()) {
        mHeard = mLive = true;
        if (std::vector<float> fresh; capture->poll(fresh, mSeen)) {
            fresh.insert(fresh.begin(), kSamples > fresh.size() ? kSamples - fresh.size() : 0, 0.0f);
            mLastSamples.assign(fresh.end() - kSamples, fresh.end());
        }
        if (!mLastSamples.empty()) {
            listen(mLastSamples, capture->getSampleRate(), dt);
            findHits(dt);
            return;
        }
    }
    hush(dt);
}

} // namespace bbfx
