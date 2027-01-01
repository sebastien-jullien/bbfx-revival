#pragma once

#include "OutsideClock.h"

#include <chrono>
#include <optional>
#include <utility>

namespace bbfx {

class RootTimeNode;

/// La lecture : pause, boucle et saut calé à la mesure. Un seul état, commandé par la timeline,
/// les nœuds, Lua et l'OSC.
class Transport {
public:
    static Transport& instance();

    bool isPaused() const { return mPaused; }
    void setPaused(bool paused) { mPaused = paused; }
    /// Retour au début, en lecture ou en pause selon l'état.
    void rewind();

    /// Partie répétée, en battements ; `to <= from` pour aucune.
    void setLoop(double from, double to);
    /// Un nœud ou un script allume ou éteint la boucle ; la timeline, qui la dessine, l'applique.
    void askLoop(bool on) { mLoopWish = on; }
    std::optional<bool> takeLoopWish() { return std::exchange(mLoopWish, std::nullopt); }
    /// Va à ce battement à la fin de la mesure en cours ; tout de suite en pause. Une boucle placée avant lui s'éteint.
    void jump(double beat, int beatsPerBar = 4);
    void cancelJump() { mPending.reset(); }
    /// Saut décidé d'avance, à l'échantillon près : du battement `leave` au battement `land`.
    void plan(double leave, double land) { ask({leave, land, false}); }
    /// Destination du saut demandé, tant qu'il n'a pas eu lieu.
    std::optional<double> getPendingJump() const { return mPending ? std::optional(mPending->land) : std::nullopt; }

    /// Suit une horloge venue d'ailleurs ; nul pour reprendre la sienne. Elle décide alors du tempo, de la
    /// place et de la pause ; le morceau se tait et l'image continue de l'écouter.
    /// Redemandé à chaque image : la même horloge continue d'être suivie sans s'y replacer.
    void follow(OutsideClock* clock) { if (std::exchange(mOutside, clock) != clock) mFollowing = false; }
    /// L'horloge d'ailleurs conduit en ce moment.
    bool isFollowing() const { return mFollowing; }
    /// Vrai une fois si la lecture vient de sauter pour la rejoindre : le show s'y remet en place.
    bool takePlaced() { return std::exchange(mPlaced, false); }
    /// Écart avec elle à la dernière image, en secondes.
    double getError() const { return mError; }
    /// Instant où le battement en cours a été calculé, en secondes de l'horloge du PC (essais).
    double getInstant() const { return std::chrono::duration<double>(mLast.time_since_epoch()).count(); }

    /// Ce que l'image vient de jouer.
    struct Step {
        double before = 0.0, now = 0.0;      ///< battement avant et après l'image
        bool jumped = false;                 ///< par une boucle ou un saut demandé
        double leave = 0.0, land = 0.0;
        double travelled = 0.0;              ///< battements parcourus, saut compris
        /// Vrai si ce battement est passé pendant l'image.
        bool played(double beat) const;
        /// Battements écoulés depuis son passage.
        double since(double beat) const;
    };
    /// Avance l'horloge d'une image, avec le morceau s'il y en a un. Vide en pause.
    std::optional<Step> advance(RootTimeNode& time) { return mStep = play(time); }
    /// Ce que la dernière image a joué ; vide en pause.
    const std::optional<Step>& getStep() const { return mStep; }

private:
    std::optional<Step> play(RootTimeNode& time);
    std::optional<Step> mStep;
    struct Jump { double leave, land; bool repeat; };
    void ask(const Jump& jump);
    bool mPaused = false;
    std::optional<Jump> mLoop, mPending;
    unsigned mPlaces = 0;           // places choisies quand le saut a été demandé : en choisir une autre l'annule
    std::optional<bool> mLoopWish;

    std::optional<Step> advanceWith(RootTimeNode& time, const OutsideClock::Now& told);
    OutsideClock* mOutside = nullptr;
    bool mFollowing = false, mPlaced = false;
    double mError = 0.0;
    std::chrono::steady_clock::time_point mLast;
};

} // namespace bbfx
