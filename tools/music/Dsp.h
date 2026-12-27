#pragma once
// Traitement du son de l'atelier musical : oscillateurs, enveloppes, filtres, effets, niveaux.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace music {

constexpr double kRate = 48000.0;
constexpr double kPi = 3.14159265358979323846;

/// Tirage reproductible : un même morceau est toujours identique.
class Random {
public:
    explicit Random(std::uint32_t seed = 1) : mState(seed ? seed : 1) {}
    std::uint32_t next() { mState ^= mState << 13; mState ^= mState >> 17; mState ^= mState << 5; return mState; }
    float unit() { return static_cast<float>(next() >> 8) / 16777216.0f; }          // 0 à 1
    float bipolar() { return unit() * 2.0f - 1.0f; }
private:
    std::uint32_t mState;
};

struct Stereo {
    std::vector<float> l, r;
    explicit Stereo(std::size_t n = 0) : l(n, 0.0f), r(n, 0.0f) {}
    std::size_t size() const { return l.size(); }
};

/// Une valeur qui dépend du temps, en battements. Une constante, ou une courbe donnée par le morceau.
using Curve = std::function<double(double beat)>;

inline double noteFrequency(double midi) { return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0); }
inline double decibels(double db) { return std::pow(10.0, db / 20.0); }
inline float softClip(float x) { return std::tanh(x); }

/// Filtre à variable d'état : stable quand la fréquence bouge vite.
class StateFilter {
public:
    enum class Kind { Low, High, Band, Notch };
    void set(double hz, double resonance) {
        hz = std::clamp(hz, 16.0, kRate * 0.46);
        mG = std::tan(kPi * hz / kRate);
        mK = 2.0 - 1.96 * std::clamp(resonance, 0.0, 1.0);
        mA1 = 1.0 / (1.0 + mG * (mG + mK));
    }
    float run(float x, Kind kind) {
        const double v3 = x - mS2;
        const double v1 = mA1 * mS1 + mA1 * mG * v3;
        const double v2 = mS2 + mG * v1;
        mS1 = 2.0 * v1 - mS1;
        mS2 = 2.0 * v2 - mS2;
        switch (kind) {
            case Kind::Low:  return static_cast<float>(v2);
            case Kind::High: return static_cast<float>(x - mK * v1 - v2);
            case Kind::Band: return static_cast<float>(v1);
            default:         return static_cast<float>(x - mK * v1);
        }
    }
private:
    double mG = 0.1, mK = 1.0, mA1 = 0.5, mS1 = 0.0, mS2 = 0.0;
};

/// Filtre d'égalisation (cloche, plateaux, coupe-bas).
class Biquad {
public:
    void peak(double hz, double q, double db);
    void lowShelf(double hz, double db);
    void highShelf(double hz, double db);
    void highPass(double hz, double q = 0.7071);
    void lowPass(double hz, double q = 0.7071);
    float run(float x) {
        const double y = mB0 * x + mZ1;
        mZ1 = mB1 * x - mA1 * y + mZ2;
        mZ2 = mB2 * x - mA2 * y;
        return static_cast<float>(y);
    }
    void coefficients(double b0, double b1, double b2, double a1, double a2) { mB0 = b0; mB1 = b1; mB2 = b2; mA1 = a1; mA2 = a2; }
private:
    double mB0 = 1, mB1 = 0, mB2 = 0, mA1 = 0, mA2 = 0, mZ1 = 0, mZ2 = 0;
};

/// Attaque, chute, tenue, relâchement. Durées en secondes.
struct Envelope {
    double attack = 0.005, decay = 0.1, sustain = 0.7, release = 0.1;
    double value(double t, double held) const {
        const auto body = [this](double at) {
            if (at < attack) return attack > 0 ? at / attack : 1.0;
            return sustain + (1.0 - sustain) * std::exp(-(at - attack) * 4.6 / std::max(decay, 1e-4));
        };
        if (t < held) return body(t);
        return body(held) * std::exp(-(t - held) * 6.9 / std::max(release, 1e-4));
    }
    double tail() const { return release * 1.05 + 0.002; }
};

// ── Effets sur tout un canal ─────────────────────────────────────────────────
void sweepFilter(Stereo& s, StateFilter::Kind kind, const Curve& hz, const Curve& resonance, int poles, double beatsPerSecond);
void equalize(Stereo& s, Biquad filter);
void drive(Stereo& s, double amount, double mix, double bias);
void crush(Stereo& s, double bits, double hold, double mix);
void chorus(Stereo& s, double rateHz, double depthMs, double mix);
void phaser(Stereo& s, double rateHz, double depth, double feedback, double mix);
/// Écho ping-pong ; `tone` coupe les aigus à chaque renvoi.
void echo(Stereo& s, double seconds, double feedback, double mix, double toneHz, bool pingPong);
/// Réverbération à seize lignes de retard modulées. `keepDry` = 0 : que la salle.
void reverb(Stereo& s, double seconds, double size, double dampHz, double preDelay, double mix, double lowCut);
void gain(Stereo& s, const Curve& level, double beatsPerSecond);
void width(Stereo& s, double amount, double monoBelowHz);
/// Le canal s'efface à chaque instant donné (secondes) puis revient en `release` secondes.
void duck(Stereo& s, const std::vector<double>& at, double depth, double release);
void compress(Stereo& s, double thresholdDb, double ratio, double attack, double release, double makeUpDb);
/// Voyelle qui se déplace : 0 = a, 1 = e, 2 = i, 3 = o, 4 = ou.
void vowel(Stereo& s, const Curve& position, double mix, double beatsPerSecond);

// ── Niveaux ──────────────────────────────────────────────────────────────────
/// Niveau perçu (ITU-R BS.1770), en LUFS.
double loudness(const Stereo& s);
/// Gain à appliquer à chaque instant pour ne jamais dépasser `ceiling`.
std::vector<float> limiterGain(const Stereo& s, double ceiling, double lookAhead, double release);

} // namespace music
