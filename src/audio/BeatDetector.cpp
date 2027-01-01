#include "BeatDetector.h"
#include "../core/Animator.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace bbfx {

BeatDetectorNode::BeatDetectorNode(const string& name)
    : AnimationNode(name)
{
    addInput(new AnimationPort("audio", 0.0f, true)); // lien vers l'analyseur
    setPortTooltip("audio", "Audio link from an AudioAnalyzerNode.");
    addInput(new AnimationPort("sensitivity"));
    setPortTooltip("sensitivity", "0 only reacts to the strongest hits, 1 to the slightest rise in level.");
    addInput(new AnimationPort("dt"));
    addOutput(new AnimationPort("beat"));
    addOutput(new AnimationPort("bpm"));

    // Default sensitivity
    mInputs["sensitivity"]->setValue(0.5f);
}

BeatDetectorNode::BeatDetectorNode(const string& name, AudioAnalyzerNode* analyzer)
    : BeatDetectorNode(name)
{
    if (auto* animator = Animator::instance(); animator && analyzer)
        animator->link(analyzer->getOutputs().at("audio"), mInputs.at("audio"));
}

AudioAnalyzerNode* BeatDetectorNode::findAnalyzer() const {
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    for (auto* source : animator->getSourceNodes(mInputs.at("audio")))
        if (auto* analyzer = dynamic_cast<AudioAnalyzerNode*>(source)) return analyzer;
    return nullptr;
}

void BeatDetectorNode::update() {
    // Advance time
    float dt = 0.0f;
    if (mInputs["dt"]) {
        dt = mInputs["dt"]->getValue();
    }
    mTime += dt;

    float sensitivity = mInputs["sensitivity"]->getValue();
    const AudioAnalyzerNode* analyzer = findAnalyzer();
    float energy = analyzer ? analyzer->getRMS() : 0.0f;

    if (dt > 0.0f) {
        mEnergyHistory.emplace_back(energy, dt);
        mSpan += dt;
    }
    while (mEnergyHistory.size() > 1 && mSpan - mEnergyHistory.front().second >= HISTORY_SECONDS) {
        mSpan -= mEnergyHistory.front().second;
        mEnergyHistory.pop_front();
    }
    double sum = 0.0;
    for (const auto& [level, length] : mEnergyHistory) sum += static_cast<double>(level) * length;
    const float avg = mSpan > 0.0 ? static_cast<float>(sum / mSpan) : energy;

    // Onset detection: current energy > average * threshold
    const float threshold = 3.0f - std::clamp(sensitivity, 0.0f, 1.0f) * 2.0f;   // de 3 fois la moyenne à 1
    bool isBeat = (energy > avg * threshold) && (energy > 0.01f);

    // Anti-bounce: minimum interval between beats
    if (isBeat && (mTime - mLastBeatTime) < MIN_BEAT_INTERVAL) {
        isBeat = false;
    }

    if (isBeat) {
        // Un silence n'est pas un intervalle, et un temps manqué ne tire pas la moyenne : seuls comptent
        // les intervalles proches du plus courant.
        if (const double gap = mTime - mLastBeatTime; mLastBeatTime > 0.0 && gap <= MAX_BEAT_INTERVAL) {
            mBeatTimes.push_back(static_cast<float>(gap));
            while (mBeatTimes.size() > 16) mBeatTimes.pop_front();
            std::vector<float> sorted(mBeatTimes.begin(), mBeatTimes.end());
            const auto middle = sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2);
            std::nth_element(sorted.begin(), middle, sorted.end());
            const float usual = *middle;
            float total = 0.0f;
            int count = 0;
            for (const float one : mBeatTimes)
                if (std::abs(one - usual) <= 0.25f * usual) { total += one; ++count; }
            mCurrentBPM = std::clamp(60.0f * static_cast<float>(count) / total, 40.0f, 300.0f);
        }
        mLastBeatTime = mTime;
    }

    // Write outputs
    mOutputs["beat"]->setValue(isBeat ? 1.0f : 0.0f);
    mOutputs["bpm"]->setValue(mCurrentBPM);
}

} // namespace bbfx
