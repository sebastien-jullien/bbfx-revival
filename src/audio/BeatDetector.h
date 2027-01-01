#pragma once

#include "../core/AnimationNode.h"
#include "AudioAnalyzer.h"
#include <deque>
#include <utility>

namespace bbfx {

/// Detects musical beats via onset detection and estimates BPM.
/// Uses energy threshold against a moving average.
/// L'analyseur suivi est celui relié à l'entrée `audio`, retrouvé dans le graphe à
/// chaque image : aucun pointeur n'est conservé (OBJ-353-120).
/// Outputs: beat (1.0 on onset frame, 0.0 otherwise), bpm (estimated BPM).
class BeatDetectorNode : public AnimationNode {
public:
    explicit BeatDetectorNode(const string& name);
    /// API Lua : crée le nœud et le relie à cet analyseur.
    BeatDetectorNode(const string& name, AudioAnalyzerNode* analyzer);
    ~BeatDetectorNode() override = default;

    void update() override;
    std::string getTypeName() const override { return "BeatDetectorNode"; }

private:
    AudioAnalyzerNode* findAnalyzer() const;

    // Niveaux des 0,7 dernières secondes, avec la durée de chacun : la moyenne ne dépend pas du nombre d'images.
    std::deque<std::pair<float, float>> mEnergyHistory;
    double mSpan = 0.0;
    static constexpr double HISTORY_SECONDS = 0.7;

    std::deque<float> mBeatTimes;                       // secondes entre deux battements
    double mTime = 0.0, mLastBeatTime = -1.0;           // en simple précision, l'heure se dégrade après quelques heures
    static constexpr double MIN_BEAT_INTERVAL = 0.2;    // 300 battements par minute
    static constexpr double MAX_BEAT_INTERVAL = 1.5;    // 40 : au-delà, c'est un silence

    float mCurrentBPM = 0.0f;
};

} // namespace bbfx
