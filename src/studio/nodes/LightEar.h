#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace bbfx {

/// Ce qui lance une lumière, vu de l'instant présent : un coup de batterie ou une note.
struct LightCue {
    float age = 0.0f;               ///< battements depuis son départ
    float since = 0.0f;             ///< battements depuis qu'il est relâché ; 0 tant qu'il est tenu ; pour un coup, son âge
    float strength = 1.0f;          ///< de 0 à 1
    float place = -1.0f;            ///< de 0 (grave) à 1 (aigu) ; -1 : sans place
    std::uint32_t number = 0;       ///< le même à chaque relecture : le hasard en part
};

/// L'oreille d'une couche de lumière : les niveaux et les coups du morceau, passé compris.
///
/// Avec un morceau analysé, tout se relit dans sa carte : le même battement rend la même lumière. Au micro, au clavier ou
/// par une entrée, ce qui vient d'arriver est gardé quelques dizaines de battements, et s'éteint même en pause.
class LightEar {
public:
    enum Family { Kick, Snare, Hat, Any, Input };

    /// Une image : retient ce qui ne se relit pas. `hit`, `note`, `gate` : les entrées de la couche.
    void listen(double beat, float hit, float note, float gate, bool linked);
    /// Une partie rejouée part d'ici : rien d'avant ne compte.
    void restart();

    /// Le battement de ce que l'oreille relit : celui de la partition pour un morceau, le sien au micro. `beat` : celui de l'image.
    double getBeat(double beat) const { return readsTrack() ? beat : mClock; }

    /// Niveau d'il y a `ago` battements. `band` : 0 grave, 1 médium, 2 aigu, et entre les deux.
    float levelAt(float band, double ago) const;
    /// Les trois familles ensemble.
    float loudnessAt(double ago) const;
    /// Les derniers coups, du plus récent au plus ancien, sur `life` battements.
    void hits(Family family, float life, std::size_t most, std::vector<LightCue>& into) const;
    /// Les dernières notes, de `low` à `high`. Sans clavier, la batterie du morceau joue : grosse caisse à gauche, charleston à droite.
    void notes(int low, int high, float life, std::size_t most, std::vector<LightCue>& into) const;

private:
    struct Heard { double beat; std::array<float, 3> levels; };
    struct Struck { double beat; float strength; int family; std::uint32_t number, any; };       // `any` : son numéro toutes familles réunies
    struct Key { double on, off; int note; float strength; std::uint32_t number; };
    static constexpr double kKept = 64.0;       // battements gardés

    bool readsTrack() const;
    /// Refait `mInstants` quand le morceau change.
    void followTrack();
    void press(int note, float strength);
    void release(int note);

    double mBeat = 0.0;                         // battement de la dernière image
    double mClock = 0.0;                        // battements de l'oreille : ils passent aussi quand la lecture est en pause
    std::deque<Heard> mPast;
    std::deque<Struck> mStruck;
    std::deque<Key> mKeys;
    std::array<float, 3> mAges{1e6f, 1e6f, 1e6f};
    std::uint32_t mCount = 0, mAny = 0;
    std::array<std::uint32_t, 5> mCounts{};     // coups entendus, famille par famille
    double mLast = -1e9;                        // battement du dernier, toutes familles réunies
    std::vector<float> mInstants;               // secondes où le morceau frappe : deux coups presque ensemble n'en font qu'un
    std::string mTrack;                         // morceau et nombre de coups d'où ils viennent
    unsigned long mFrame = 0;                   // dernière image écoutée
    float mHit = 0.0f, mGate = 0.0f;
    int mNote = -1;
    bool mHasKeys = false, mPlayed = false;     // un clavier joue ; une note en est venue
};

} // namespace bbfx
