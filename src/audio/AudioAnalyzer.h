#pragma once

#include "../core/AnimationNode.h"
#include "AudioCapture.h"
#include <vector>
#include <cstdint>

namespace bbfx {

/// Analyzes audio samples from AudioCaptureNode using FFT.
/// La capture analysée est celle reliée à l'entrée `audio`, retrouvée dans le graphe
/// à chaque image : aucun pointeur n'est conservé (OBJ-353-120).
/// Sorties : rms, peak, et huit bandes de fréquences de 0 à 1, des sous-graves (band_0) à l'air
/// (band_7). Chacune couvre un peu plus d'une octave, comme on entend.
class AudioAnalyzerNode : public AnimationNode {
public:
    explicit AudioAnalyzerNode(const string& name);
    /// API Lua : crée le nœud et le relie à cette capture.
    AudioAnalyzerNode(const string& name, AudioCaptureNode* captureNode);
    ~AudioAnalyzerNode() override = default;

    void update() override;
    std::string getTypeName() const override { return "AudioAnalyzerNode"; }

    static constexpr int NUM_BANDS = 8;

    float getRMS() const { return mRMS; }
    float getPeak() const { return mPeak; }
    float getBand(int i) const { return (i >= 0 && i < NUM_BANDS) ? mBands[i] : 0.0f; }

    /// La capture reliée à l'entrée `audio`, nulle s'il n'y en a pas.
    AudioCaptureNode* findCapture() const;

    /// Numéro du dernier bloc analysé.
    uint64_t getSerial() const { return mSerial; }

private:
    void prepareWindow(int size);
    void publish();
    void silence();

    std::vector<float> mWindow; // Hann window coefficients
    std::string mCaptureName;   // capture suivie : changer de source repart de zéro
    uint64_t mSourceSerial = 0;
    uint64_t mSerial = 0;
    float mRMS = 0.0f;
    float mPeak = 0.0f;
    float mBands[NUM_BANDS] = {};
    float mPeakRMSSinceLog = 0.0f;
    uint64_t mLastLogTick = 0;
};

} // namespace bbfx
