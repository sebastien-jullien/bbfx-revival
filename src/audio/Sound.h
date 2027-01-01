#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Ce que BBFx entend en ce moment, pour tout ce qui bouge en musique sans être relié : le morceau du
/// projet quand il joue, sinon le micro s'il est ouvert. Relevé une fois par image, avant le graphe.
class Sound {
public:
    static Sound& instance();

    static constexpr int kBands = 64;           ///< du grave (40 Hz) à l'aigu (14 kHz), par pas égaux à l'oreille

    void update(float dt);
    /// Oublie ce qui a été entendu : une partie rejouée s'écoute comme la première fois.
    void restart();

    const std::array<float, kBands>& getBands() const { return mBands; }
    float low() const { return mLow; }
    float mid() const { return mMid; }
    float high() const { return mHigh; }
    /// Remplissage du moment, de 0 à 1.
    float energy() const { return mEnergy; }

    /// Force du dernier coup, et secondes écoulées depuis.
    struct Hit { float strength = 0.0f, age = 1e6f; };
    const Hit& kick() const { return mHits[0]; }
    const Hit& snare() const { return mHits[1]; }
    const Hit& hat() const { return mHits[2]; }
    /// Un coup qui retombe en `fall` secondes.
    static float pulse(const Hit& hit, float fall);

    bool isLive() const { return mLive; }       ///< c'est le micro qu'on entend
    bool isHeard() const { return mHeard; }     ///< quelque chose est écouté
    bool isRecalled() const { return mRecalled.size() == kBands; }      ///< c'est le micro d'une prise qu'on réentend

    /// Remplace l'écoute par un son donné ; vide : reprend l'écoute (essais).
    void imitate(std::vector<float> samples, int sampleRate);

    /// Ce que le micro entend, en un caractère par bande : une prise le garde.
    std::string toText() const;
    /// Entend de nouveau ce qu'une prise a gardé ; vide : reprend l'écoute.
    void recall(std::string text) { mRecalled = std::move(text); }

private:
    void listen(const std::vector<float>& samples, int sampleRate, float dt);
    void hear(float dt);                        // à partir de `mLevels`
    void findHits(float dt);
    void hush(float dt);

    std::array<float, kBands> mBands{}, mRaw{}, mLevels{};
    std::string mRecalled;
    std::array<float, 3> mSlow{}, mBefore{};    // moyenne et valeur précédente de chaque famille, pour le micro
    std::array<Hit, 3> mHits;
    float mLow = 0.0f, mMid = 0.0f, mHigh = 0.0f, mEnergy = 0.0f;
    float mTop = 0.0f;                          // niveau le plus fort récent : un son faible remplit aussi l'échelle
    bool mLive = false, mHeard = false;
    std::uint64_t mSeen = 0;
    std::vector<float> mLastSamples;
    std::vector<float> mImitated;
    int mImitatedRate = 0;
};

} // namespace bbfx
