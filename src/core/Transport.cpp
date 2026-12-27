#include "Transport.h"
#include "PrimitiveNodes.h"
#include "../audio/Music.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

// En deçà, le son de la mesure suivante est déjà parti vers la carte son.
static constexpr double kShortestNotice = 0.15;     // secondes
// Horloge d'ailleurs : au-delà de cet écart la lecture s'y place, en deçà elle la rejoint sans saut.
static constexpr double kJumpBeyond = 0.25, kCatchUp = 0.2;     // secondes

Transport& Transport::instance() {
    static Transport transport;
    return transport;
}

void Transport::rewind() {
    mPending.reset();
    if (auto* time = RootTimeNode::instance()) time->reset();
}

void Transport::setLoop(double from, double to) {
    if (to > from) mLoop = Jump{to, from, true};
    else mLoop.reset();
}

void Transport::jump(double beat, int beatsPerBar) {
    auto* time = RootTimeNode::instance();
    if (!time) return;
    if (mPaused) {
        mPending.reset();
        time->seekToBeat(static_cast<float>(beat));
        return;
    }
    const double now = time->getExactBeat();
    double leave = (std::floor(now / beatsPerBar) + 1.0) * beatsPerBar;
    if ((leave - now) * 60.0 / time->getBPM() < kShortestNotice) leave += beatsPerBar;
    mPending = Jump{leave, beat, false};
}

std::optional<Transport::Step> Transport::advanceWith(RootTimeNode& time, const OutsideClock::Now& told) {
    const auto instant = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(instant - std::exchange(mLast, instant)).count();
    const double perSecond = told.bpm / 60.0, now = time.getExactBeat();
    const bool entering = !std::exchange(mFollowing, true) || (mPaused && told.playing);
    mPending.reset();                   // celui qui mène choisit aussi les sauts
    mPaused = !told.playing;
    time.setBPM(static_cast<float>(told.bpm));

    const double expected = told.playing ? now + seconds * perSecond : now;
    mError = (told.beat - expected) / perSecond;
    if (entering || std::abs(mError) > kJumpBeyond || (mPaused && std::abs(mError) > 0.001)) {
        if (told.beat != now) time.seekToBeat(static_cast<float>(told.beat)), mPlaced = true;
        mError = 0.0;
    }
    if (mPaused) {
        time.idle();
        Music::instance().mirror(time, false);
        return std::nullopt;
    }
    if (time.getExactBeat() == now) time.follow(std::max(now, expected + mError * perSecond * (1.0 - std::exp(-seconds / kCatchUp))));
    else time.follow(told.beat);        // vient de s'y placer
    Music::instance().mirror(time, true);
    Step step{time.getExactPreviousBeat(), time.getExactBeat()};
    step.travelled = std::max(0.0, step.now - step.before);
    return step;
}

std::optional<Transport::Step> Transport::advance(RootTimeNode& time) {
    // Un export garde son pas exact : aucune horloge du dehors ne le presse.
    if (mOutside && time.getFixedStep() <= 0.0f) {
        if (const auto told = mOutside->now(); told && told->bpm > 0.0) return advanceWith(time, *told);
    }
    mFollowing = false;
    mLast = std::chrono::steady_clock::now();
    // Un saut demandé passe avant la boucle, sauf si celle-ci revient au début plus tôt.
    const Jump* jump = mLoop ? &*mLoop : nullptr;
    if (mPending && (!jump || mPending->leave <= jump->leave)) jump = &*mPending;
    auto& music = Music::instance();
    if (jump && time.getExactBeat() < jump->leave) music.setJump(jump->leave, jump->land);
    else music.setJump(-1.0, 0.0);

    music.drive(time, !mPaused);
    if (mPaused) return std::nullopt;

    Step step{time.getExactPreviousBeat(), time.getExactBeat()};
    step.travelled = step.now - step.before;
    if (jump && step.now >= jump->leave) {
        step.jumped = true;
        step.leave = jump->leave;
        step.land = jump->land;
        double over = step.now - step.leave;
        if (jump->repeat) over = std::fmod(over, step.leave - step.land);
        step.now = step.land + over;
        // La lecture était dans la boucle : le son a déjà fait ce retour. Sinon, elle s'y place.
        if (step.before < step.leave) time.continueAt(step.now);
        else time.seekToBeat(static_cast<float>(step.now));
        if (!jump->repeat) mPending.reset();
    }
    // Une position choisie à la main au-delà du départ prévu annule l'attente.
    if (mPending && step.now > mPending->leave) mPending.reset();
    return step;
}

bool Transport::Step::played(double beat) const {
    if (!jumped) return before < beat && beat <= now;
    return (before < beat && beat < leave) || (land <= beat && beat <= now);
}

double Transport::Step::since(double beat) const {
    if (jumped && !(land <= beat && beat <= now)) return (leave - beat) + (now - land);
    return std::max(0.0, now - beat);
}

} // namespace bbfx
