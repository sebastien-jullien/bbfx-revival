#include "MusicPlayer.h"
#include "../core/SdlSystems.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <iostream>

namespace bbfx {

namespace {

constexpr float kFade = 0.003f;              // secondes : montée et descente du volume
constexpr double kCatchUp = 0.05;            // au-delà, la position saute au lieu de glisser

/// Tient le fil du son à l'écart le temps de changer ce qu'il lit.
struct StreamLock {
    explicit StreamLock(SDL_AudioStream* stream) : stream(stream) { if (stream) SDL_LockAudioStream(stream); }
    ~StreamLock() { if (stream) SDL_UnlockAudioStream(stream); }
    SDL_AudioStream* stream;
};

} // namespace

MusicPlayer::Span::Place MusicPlayer::Span::at(double sent, double end) const {
    if (!playing) return {frame, -1.0, false};
    const double position = frame + std::max(0.0, sent - static_cast<double>(sentAt));
    // Un retour prévu après la fin du morceau : la lecture continue jusqu'à lui, en silence.
    const auto place = [end](double where, double passed, bool goesOn) {
        return Place{goesOn ? where : std::min(where, end), passed, !goesOn && where >= end};
    };
    const bool planned = frame < leave;
    if (!planned || position < leave) return place(position, -1.0, planned);
    const bool back = land < leave;
    const double since = back ? std::fmod(position - leave, leave - land) : position - leave;
    return place(land + since, since, back);
}

MusicPlayer::~MusicPlayer() { close(); }

// ── Sortie ──────────────────────────────────────────────────────────────────

std::vector<std::string> MusicPlayer::devices() {
    std::vector<std::string> names;
    if (!startSdl(SDL_INIT_AUDIO)) return names;
    int count = 0;
    if (auto* ids = SDL_GetAudioPlaybackDevices(&count)) {
        for (int i = 0; i < count; ++i)
            if (const char* name = SDL_GetAudioDeviceName(ids[i])) names.emplace_back(name);
        SDL_free(ids);
    }
    return names;
}

void MusicPlayer::open() {
    close();
    mError.clear();
    mOpened.clear();
    mOpenedId = 0;
    if (!mClip) return;
    if (!startSdl(SDL_INIT_AUDIO)) {
        mError = SDL_GetError();
        return;
    }
    SDL_AudioDeviceID device = SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK;
    if (!mDevice.empty()) {
        int count = 0;
        if (auto* ids = SDL_GetAudioPlaybackDevices(&count)) {
            for (int i = 0; i < count; ++i)
                if (const char* name = SDL_GetAudioDeviceName(ids[i]); name && mDevice == name) {
                    device = mOpenedId = ids[i];
                    mOpened = mDevice;
                }
            SDL_free(ids);
        }
    }
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, mClip->sampleRate};
    mSent = 0;
    mNow = mBefore = {};
    mStream = SDL_OpenAudioDeviceStream(device, &spec, &MusicPlayer::feed, this);
    if (!mStream) {
        mError = SDL_GetError();
        std::cerr << "[music] No audio output: " << mError << std::endl;
        return;
    }
    SDL_AudioSpec hardware{};
    int frames = 0;
    if (SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(mStream), &hardware, &frames) && hardware.freq > 0)
        mOutputLatency = 2.0 * frames / hardware.freq;      // un bloc joué, un bloc en attente
    SDL_ResumeAudioStreamDevice(mStream);
}

void MusicPlayer::close() {
    // À la sortie du programme, SDL s'est arrêté avant nous et a déjà détruit ses flux.
    if (mStream && SDL_WasInit(SDL_INIT_AUDIO)) SDL_DestroyAudioStream(mStream);
    mStream = nullptr;
    // Les échantillons se recomptent depuis zéro, avec ou sans sortie.
    mSettled = false;
    mSmoothed = mOutputLatency = 0.0;
    mSmoothedTime = 0;
}

void MusicPlayer::setDevice(const std::string& name) {
    if (name == mDevice && (mStream || !mClip)) return;
    mDevice = name;
    reopen();
}

void MusicPlayer::reopen() {
    const double at = getPosition();
    open();
    seek(at);
}

void MusicPlayer::noteEvent(const SDL_Event& event) {
    const bool added = event.type == SDL_EVENT_AUDIO_DEVICE_ADDED;
    if ((!added && event.type != SDL_EVENT_AUDIO_DEVICE_REMOVED) || event.adevice.recording || !mClip) return;
    if (!added) {
        // La sortie choisie est partie : celle du PC prend la suite. SDL déplace déjà de lui-même la sortie d'office.
        if (mOpenedId && event.adevice.which == mOpenedId) reopen();
        return;
    }
    const char* name = SDL_GetAudioDeviceName(event.adevice.which);
    if (!mStream || (!mDevice.empty() && mOpened != mDevice && name && mDevice == name)) reopen();
}

// ── Fil du son ──────────────────────────────────────────────────────────────

void SDLCALL MusicPlayer::feed(void* self, SDL_AudioStream* stream, int additional, int /*total*/) {
    float block[1024];
    constexpr int kFrames = static_cast<int>(std::size(block)) / 2;
    for (int left = additional / static_cast<int>(2 * sizeof(float)); left > 0;) {
        const int frames = std::min(left, kFrames);
        static_cast<MusicPlayer*>(self)->write(block, frames);
        SDL_PutAudioStreamData(stream, block, frames * static_cast<int>(2 * sizeof(float)));
        left -= frames;
    }
}

void MusicPlayer::write(float* out, int frames) {
    mBlockStart = mSent;
    mBlockTime = SDL_GetTicksNS();
    const auto& clip = *mClip;
    const float step = 1.0f / (kFade * static_cast<float>(clip.sampleRate));
    const double end = static_cast<double>(clip.frames());
    for (int i = 0; i < frames; ++i, ++mSent) {
        const float target = mNow.playing ? mTargetGain : 0.0f;
        mGain += std::clamp(target - mGain, -step, step);
        const Span::Place place = mNow.playing ? mNow.at(static_cast<double>(mSent), end)
                                               : Span::Place{mNow.tail + static_cast<double>(mSent - mNow.sentAt), -1.0, false};
        // Autour d'un saut, l'avant s'efface pendant que l'après arrive.
        const double mix = place.since < 0.0 ? 1.0 : std::min(1.0, place.since * step);
        const auto sample = [&](double at, int side) {
            const auto frame = static_cast<std::int64_t>(at);
            return frame >= 0 && frame < clip.frames() ? clip.samples[static_cast<std::size_t>(frame) * 2 + side] / 32768.0 : 0.0;
        };
        for (int side = 0; side < 2; ++side) {
            double value = mGain > 0.0f ? sample(place.frame, side) : 0.0;
            if (mix < 1.0) value = value * mix + sample(mNow.leave + place.since, side) * (1.0 - mix);
            out[i * 2 + side] = static_cast<float>(value) * mGain;
        }
    }
}

// ── Commandes ───────────────────────────────────────────────────────────────

void MusicPlayer::begin(double frame, bool playing) {
    const StreamLock lock(mStream);
    const double tail = mNow.playing ? mNow.at(static_cast<double>(mSent), static_cast<double>(mClip->frames())).frame : mNow.tail;
    mBefore = mNow;
    mNow = {mSent, std::max(0.0, frame), playing, mLeave, mLand, tail};
}

void MusicPlayer::setClip(std::shared_ptr<const AudioClip> clip) {
    close();
    mClip = std::move(clip);
    mPlaying = false;
    mLeave = -1.0;
    mJumped = false;
    mGain = 0.0f;
    open();
}

void MusicPlayer::play() {
    if (!mClip || mPlaying) return;
    const double at = getPosition() * mClip->sampleRate;
    mPlaying = true;
    begin(at, true);
}

void MusicPlayer::pause() {
    if (!mClip || !mPlaying) return;
    const double at = getPosition() * mClip->sampleRate;
    mPlaying = false;
    begin(at, false);
    mBefore = mNow;             // l'image s'arrête tout de suite
}

void MusicPlayer::seek(double seconds) {
    if (!mClip) return;
    {
        const StreamLock lock(mStream);
        mGain = 0.0f;
    }
    // Avec un retour prévu après la fin, une place dans le silence se choisit aussi.
    const double last = std::max(mClip->duration(), mLeave / mClip->sampleRate);
    begin(std::clamp(seconds, 0.0, last) * mClip->sampleRate, mPlaying);
    mBefore = mNow;
}

void MusicPlayer::setJump(double leave, double land) {
    if (!mClip) return;
    const double rate = mClip->sampleRate, ear = heard() - mLatency * 0.001 * rate;
    mLeave = leave < 0.0 ? -1.0 : leave * rate;
    mLand = std::max(0.0, land) * rate;
    const StreamLock lock(mStream);
    const double at = mNow.playing ? mNow.at(static_cast<double>(mSent), static_cast<double>(mClip->frames())).frame : mNow.frame;
    // Deux changements rapprochés : tant que la dernière suite n'a pas atteint l'oreille, on entend encore celle d'avant.
    if (ear >= static_cast<double>(mNow.sentAt) || !mBefore.playing) mBefore = mNow;
    mNow = {mSent, at, mNow.playing, mLeave, mLand, mNow.tail};
}

void MusicPlayer::setLatency(float milliseconds) { mLatency = std::clamp(milliseconds, -200.0f, 200.0f); }

void MusicPlayer::setVolume(float volume) {
    mVolume = std::clamp(volume, 0.0f, 1.0f);
    const StreamLock lock(mStream);
    mTargetGain = mMuted ? 0.0f : mVolume;
}

void MusicPlayer::setMuted(bool muted) {
    mMuted = muted;
    setVolume(mVolume);
}

// ── Horloge ─────────────────────────────────────────────────────────────────

double MusicPlayer::heard() {
    const std::uint64_t now = SDL_GetTicksNS();
    const double rate = mClip->sampleRate;
    double measured;
    if (mStream) {
        const StreamLock lock(mStream);
        measured = mBlockTime ? static_cast<double>(mBlockStart) + static_cast<double>(now - mBlockTime) * 1e-9 * rate : 0.0;
        measured = std::min(measured, static_cast<double>(mSent)) - mOutputLatency * rate;
    } else {
        // Aucune sortie : l'horloge du PC tient lieu de carte son.
        if (!mSmoothedTime) mSmoothedTime = now;
        measured = mSmoothed + static_cast<double>(now - mSmoothedTime) * 1e-9 * rate;
        mSent = static_cast<std::int64_t>(measured);
    }
    const double predicted = mSmoothed + static_cast<double>(now - mSmoothedTime) * 1e-9 * rate;
    const double error = measured - predicted;
    const double elapsed = static_cast<double>(now - mSmoothedTime) * 1e-9;
    if (!mSettled || std::abs(error) > kCatchUp * rate) mSmoothed = measured;
    else mSmoothed = std::max(mSmoothed, predicted + error * std::min(1.0, elapsed * 2.0));
    mSettled = true;
    mSmoothedTime = now;
    return mSmoothed;
}

double MusicPlayer::getPosition() {
    if (!mClip) return 0.0;
    const double rate = mClip->sampleRate, end = static_cast<double>(mClip->frames());
    const double sent = heard() - mLatency * 0.001 * rate;
    const StreamLock lock(mStream);
    const auto& span = sent >= static_cast<double>(mNow.sentAt) || !mBefore.playing ? mNow : mBefore;
    const auto place = span.at(sent, end);
    mJumped = place.since >= 0.0;
    if (mPlaying && place.over) {
        mPlaying = false;
        mBefore = mNow;
        mNow = {mSent, end, false, -1.0, 0.0, end};
    }
    return place.frame / rate;
}

std::int64_t MusicPlayer::getSent() {
    const StreamLock lock(mStream);
    return mSent;
}

} // namespace bbfx
