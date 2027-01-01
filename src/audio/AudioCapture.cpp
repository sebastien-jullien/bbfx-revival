#include "AudioCapture.h"
#include "../core/Language.h"
#include "../core/PrimitiveNodes.h"
#include "../core/SdlSystems.h"
#include "Music.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <cstring>
#include <algorithm>
#include <bit>
#include <utility>

namespace bbfx {

// ── AudioCapture ────────────────────────────────────────────────────────────

AudioCapture::AudioCapture(int sampleRate, int bufferSize)
    : mSampleRate(std::clamp(sampleRate, 8000, 192000)),
      mBufferSize(static_cast<int>(std::bit_ceil(static_cast<unsigned>(std::clamp(bufferSize, 256, 8192))))),
      mCapacity(mBufferSize * kBlocksKept), mRing(std::make_unique<std::atomic<float>[]>(mCapacity)) {}

AudioCapture::~AudioCapture() {
    stop();
}

static std::weak_ptr<AudioCapture> sShared;

std::shared_ptr<AudioCapture> AudioCapture::open() { return sShared.lock(); }

std::shared_ptr<AudioCapture> AudioCapture::shared() {
    static bool sWarned = false;
    auto capture = sShared.lock();
    if (!capture) {
        capture = std::make_shared<AudioCapture>(44100, 2048);
        sShared = capture;
    }
    if (!capture->isRunning()) {
        if (capture->start()) {
            sWarned = false;
        } else if (!sWarned) {
            sWarned = true;
            std::cerr << "[Audio] No usable audio input (" << capture->getError()
                      << "): the audio nodes stay at zero." << std::endl;
        }
    }
    return capture;
}

void AudioCapture::noteEvent(const SDL_Event& event) {
    if (event.type != SDL_EVENT_AUDIO_DEVICE_ADDED || !event.adevice.recording) return;
    if (const auto capture = sShared.lock(); capture && !capture->isRunning()) capture->start();
}

// Fil du micro : ni verrou, ni allocation, ni affichage.
void SDLCALL AudioCapture::audioCallback(void* userdata, SDL_AudioStream* stream,
                                         int /*additional_amount*/, int /*total_amount*/) {
    auto* self = static_cast<AudioCapture*>(userdata);
    float block[512];
    int got = 0;
    while ((got = SDL_GetAudioStreamData(stream, block, sizeof(block))) > 0)
        self->write(block, got / static_cast<int>(sizeof(float)));
}

void AudioCapture::write(const float* samples, int count) {
    if (count <= 0) return;
    const std::uint64_t written = mWritten.load(std::memory_order_relaxed);
    for (int i = 0; i < count; ++i)
        mRing[(written + i) % mCapacity].store(samples[i], std::memory_order_relaxed);
    mWritten.store(written + count, std::memory_order_release);
}

bool AudioCapture::start() {
    if (mRunning.load()) return true;

    // Check if SDL audio subsystem is initialized
    if (!startSdl(SDL_INIT_AUDIO)) {
        mError = SDL_GetError();
        return false;
    }

    // Check for recording devices
    int count = 0;
    SDL_AudioDeviceID* devices = SDL_GetAudioRecordingDevices(&count);
    if (!devices || count == 0) {
        if (devices) SDL_free(devices);
        mError = tr("no microphone connected");
        return false;
    }
    SDL_free(devices);

    // Open default recording device with our spec
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = mSampleRate;

    mStream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_RECORDING,
        &spec,
        audioCallback,
        this
    );

    if (!mStream) {
        mError = SDL_GetError();
        return false;
    }

    // Log the actual device name
    SDL_AudioDeviceID devId = SDL_GetAudioStreamDevice(mStream);
    const char* devName = SDL_GetAudioDeviceName(devId);
    std::cout << "[AudioCapture] Device: " << (devName ? devName : "unknown") << std::endl;

    // Resume the device (SDL3 opens paused)
    SDL_ResumeAudioStreamDevice(mStream);

    mRunning.store(true);
    mError.clear();
    std::cout << "[AudioCapture] Started (" << mSampleRate << " Hz, buffer " << mBufferSize << ")" << std::endl;
    return true;
}

void AudioCapture::stop() {
    if (!mRunning.load()) return;
    mRunning.store(false);

    if (mStream) {
        SDL_DestroyAudioStream(mStream);
        mStream = nullptr;
    }
    std::cout << "[AudioCapture] Stopped" << std::endl;
}

bool AudioCapture::poll(std::vector<float>& out, std::uint64_t& seen) {
    const std::uint64_t written = mWritten.load(std::memory_order_acquire);
    if (written == seen) return false;
    seen = written;
    out.assign(mBufferSize, 0.0f);
    const auto count = std::min<std::uint64_t>(mBufferSize, written);
    for (std::uint64_t i = 0; i < count; ++i)      // les plus récents à la fin
        out[mBufferSize - count + i] = mRing[(written - count + i) % mCapacity].load(std::memory_order_relaxed);
    return true;
}

// ── AudioCaptureNode ────────────────────────────────────────────────────────

AudioCaptureNode::AudioCaptureNode(const string& name, std::shared_ptr<AudioCapture> capture)
    : AnimationNode(name), mCapture(std::move(capture))
{
    mSamples.resize(mCapture ? mCapture->getBufferSize() : 2048, 0.0f);
    addOutput(new AnimationPort("audio"));
    addOutput(new AnimationPort("samples_ready"));
    setPortTooltip("audio", "Audio stream. Link it to an AudioAnalyzerNode or a SpectrogramTextureNode.");
    setPortTooltip("samples_ready", "1.0 on the frames where new samples arrived.");
    ParamDef source;
    source.name = "source"; source.label = "Listen to"; source.type = ParamType::ENUM;
    source.stringVal = "microphone"; source.choices = {"microphone", "music"};
    source.tooltip = "microphone: what the PC hears. music: the project's track, exactly as it plays.";
    mSpec.addParam(source);
    setParamSpec(&mSpec);
}

AudioCaptureNode::AudioCaptureNode(const string& name) : AudioCaptureNode(name, std::shared_ptr<AudioCapture>()) { mShared = true; }

bool AudioCaptureNode::isReceiving() const {
    // Le micro livre un bloc toutes les 10 à 50 ms : une demi-seconde de silence
    // complet signifie qu'il n'y en a plus.
    return mSerial > 0 && SDL_GetTicks() - mLastDataTick < 500;
}

bool AudioCaptureNode::readMusic() {
    const auto& music = Music::instance();
    if (!music.isSounding()) {
        // Le silence s'entend une fois : l'analyseur retombe à zéro.
        if (mHeard < 0.0) return false;
        mHeard = -1.0;
        std::fill(mSamples.begin(), mSamples.end(), 0.0f);
        return true;
    }
    if (music.getSeconds() == mHeard) return false;
    mHeard = music.getSeconds();
    mRate = music.getClip()->sampleRate;
    mSamples = music.getClip()->monoBefore(mHeard, static_cast<int>(mSamples.size()));
    return true;
}

bool AudioCaptureNode::readMicrophone() {
    // Un export n'écoute pas le micro. Le silence s'entend une fois : l'analyseur retombe à zéro.
    if (const auto* time = RootTimeNode::instance(); time && time->getFixedStep() > 0.0f) {
        if (std::exchange(mSilent, true)) return false;
        std::fill(mSamples.begin(), mSamples.end(), 0.0f);
        return true;
    }
    mSilent = false;
    if (!mCapture) return false;
    mRate = mCapture->getSampleRate();
    return mCapture->poll(mSamples, mSeen);
}

void AudioCaptureNode::update() {
    const bool music = mSpec.getParam("source")->stringVal == "music";
    if (mShared && music) mCapture.reset();         // personne d'autre ne l'écoute : le micro se referme
    else if (mShared && !mCapture) {
        mCapture = AudioCapture::shared();
        mSeen = 0;
    }
    mFreshData = music ? readMusic() : readMicrophone();
    if (mFreshData) {
        ++mSerial;
        mLastDataTick = SDL_GetTicks();
    }
    mOutputs["samples_ready"]->setValue(mFreshData ? 1.0f : 0.0f);
}

} // namespace bbfx
