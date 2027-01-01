#include "AudioAnalyzer.h"
#include "kiss_fft.h"
#include "../core/Animator.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <SDL3/SDL_timer.h>

namespace bbfx {

namespace {

/// Limites des bandes, en hertz.
constexpr float kEdges[AudioAnalyzerNode::NUM_BANDS + 1] = {20, 60, 150, 400, 1000, 2400, 6000, 12000, 22050};
/// La musique porte de moins en moins d'énergie vers l'aigu : relevé pour que les huit bandes vivent.
constexpr float kLift[AudioAnalyzerNode::NUM_BANDS] = {1.0f, 1.0f, 1.25f, 1.6f, 2.0f, 2.5f, 3.2f, 4.0f};

} // namespace

AudioAnalyzerNode::AudioAnalyzerNode(const string& name)
    : AnimationNode(name)
{
    addInput(new AnimationPort("audio", 0.0f, true)); // lien vers la capture

    // Create output ports
    addOutput(new AnimationPort("audio")); // vers un BeatDetectorNode
    addOutput(new AnimationPort("rms"));
    addOutput(new AnimationPort("peak"));
    for (int i = 0; i < NUM_BANDS; ++i) {
        const std::string band = "band_" + std::to_string(i);
        addOutput(new AnimationPort(band));
        setPortTooltip(band, std::to_string(static_cast<int>(kEdges[i])) + " to " + std::to_string(static_cast<int>(kEdges[i + 1])) + " Hz");
    }
    setPortTooltip("audio", "Audio link: in from an AudioCaptureNode, out to a BeatDetectorNode.");
}

AudioAnalyzerNode::AudioAnalyzerNode(const string& name, AudioCaptureNode* captureNode)
    : AudioAnalyzerNode(name)
{
    if (auto* animator = Animator::instance(); animator && captureNode)
        animator->link(captureNode->getOutputs().at("audio"), mInputs.at("audio"));
}

AudioCaptureNode* AudioAnalyzerNode::findCapture() const {
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    for (auto* source : animator->getSourceNodes(mInputs.at("audio")))
        if (auto* capture = dynamic_cast<AudioCaptureNode*>(source)) return capture;
    return nullptr;
}

void AudioAnalyzerNode::prepareWindow(int size) {
    if (static_cast<int>(mWindow.size()) == size) return;
    // Precompute Hann window
    mWindow.resize(size);
    // Garde div/0 : si size<=1, le dénominateur (size-1) serait 0 → NaN.
    const float denom = (size > 1) ? static_cast<float>(size - 1) : 1.0f;
    for (int i = 0; i < size; ++i) {
        mWindow[i] = 0.5f * (1.0f - std::cos(2.0f * 3.14159265f * i / denom));
    }
}

void AudioAnalyzerNode::publish() {
    mOutputs["rms"]->setValue(mRMS);
    mOutputs["peak"]->setValue(mPeak);
    for (int i = 0; i < NUM_BANDS; ++i) {
        mOutputs["band_" + std::to_string(i)]->setValue(mBands[i]);
    }
}

void AudioAnalyzerNode::silence() {
    if (mRMS == 0.0f && mPeak == 0.0f) return;
    mRMS = mPeak = 0.0f;
    for (float& band : mBands) band = 0.0f;
    ++mSerial;
    publish();
}

void AudioAnalyzerNode::update() {
    AudioCaptureNode* capture = findCapture();
    if (!capture || !capture->isReceiving()) {
        // Pas de source, pas de micro, ou micro débranché : on ne garde pas les
        // dernières valeurs affichées.
        silence();
        return;
    }
    if (capture->getName() != mCaptureName) {
        mCaptureName = capture->getName();
        mSourceSerial = 0;
    }
    if (capture->getSerial() == mSourceSerial) return; // bloc déjà analysé
    mSourceSerial = capture->getSerial();
    ++mSerial;

    const auto& samples = capture->getSamples();
    const int N = static_cast<int>(samples.size());
    if (N == 0) return;
    prepareWindow(N);

    // Compute RMS and peak
    float sumSq = 0.0f;
    float maxAbs = 0.0f;
    float mean = 0.0f;
    for (int i = 0; i < N; ++i) {
        float s = samples[i];
        mean += s / N;
        sumSq += s * s;
        float a = std::abs(s);
        if (a > maxAbs) maxAbs = a;
    }
    mRMS = std::sqrt(sumSq / N);
    mPeak = maxAbs;

    // Clamp to 0..1
    mRMS = std::min(mRMS, 1.0f);
    mPeak = std::min(mPeak, 1.0f);

    // Apply Hann window and compute FFT
    std::vector<float> windowed(N);
    for (int i = 0; i < N; ++i) {
        windowed[i] = (samples[i] - mean) * mWindow[i];   // un décalage continu passerait pour des sous-graves
    }
    auto spectrum = kiss_fft::magnitude_spectrum(windowed);

    const int specSize = static_cast<int>(spectrum.size());
    const float hertz = static_cast<float>(capture->getSampleRate()) / N;    // largeur d'une raie
    for (int b = 0; b < NUM_BANDS; ++b) {
        const int first = std::min(std::max(1, static_cast<int>(std::ceil(kEdges[b] / hertz))), specSize);
        const int last = std::clamp(static_cast<int>(std::ceil(kEdges[b + 1] / hertz)), std::min(first + 1, specSize), specSize);
        float energy = 0.0f;
        for (int i = first; i < last; ++i) energy += spectrum[i] * spectrum[i];
        // 2,31 rend la valeur efficace d'un son pur, que la fenêtre et la moitié du spectre réduisent.
        mBands[b] = std::min(std::sqrt(energy) * 2.31f * kLift[b], 1.0f);
    }

    publish();

    // Log peak RMS once per second
    if (mRMS > mPeakRMSSinceLog) mPeakRMSSinceLog = mRMS;
    uint64_t now = SDL_GetTicks();
    if (now - mLastLogTick >= 1000) {
        std::cout << "[Audio] RMS peak=" << mPeakRMSSinceLog
                  << " amp=" << (10.0f + mPeakRMSSinceLog * 80.0f) << std::endl;
        mPeakRMSSinceLog = 0.0f;
        mLastLogTick = now;
    }
}

} // namespace bbfx
