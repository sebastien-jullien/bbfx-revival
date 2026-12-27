#pragma once

#include "../../core/AnimationNode.h"

#include <array>

namespace bbfx {

/// Séquenceur à pas : huit pistes, 16 ou 32 pas, huit motifs (OBJ-360-122).
///
/// Les sorties se calculent à partir du battement seul : revenir en arrière, exporter ou rejouer
/// donne la même chose. Un motif s'écrit avec un caractère par pas (`.` silence, `1` à `9` force)
/// et une barre oblique entre deux pistes : « 9...9.../..5...5. ».
class StepSequencerNode : public AnimationNode {
public:
    static constexpr int kTracks = 8, kMaxSteps = 32, kStepsPerBeat = 4;

    explicit StepSequencerNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "StepSequencerNode"; }

    static const std::vector<std::string>& patternNames();
    std::string getPattern() const;
    void setPattern(const std::string& name);
    int getSteps() const;
    /// Force d'un pas du motif, de 0 (silence) à 9.
    int getStep(const std::string& pattern, int track, int step) const;
    void setStep(const std::string& pattern, int track, int step, int force);
    /// Texte entier d'un motif, remis en forme.
    std::string getText(const std::string& pattern) const;
    void setText(const std::string& pattern, const std::string& text);
    /// Pas joué en ce moment, ou -1.
    int getPlayedStep() const { return mPlayed; }

private:
    ParamSpec mSpec;
    int mPlayed = -1;
    using Grid = std::array<std::array<int, kMaxSteps>, kTracks>;
    struct Parsed { std::string text; Grid grid{}; };
    mutable std::map<std::string, Parsed> mParsed;      // relu quand le texte change
    const Grid& grid(const std::string& pattern) const;
    /// Battement où un pas se joue, décalage rythmique compris.
    double stepBeat(long long step, double swing) const;
};

} // namespace bbfx
