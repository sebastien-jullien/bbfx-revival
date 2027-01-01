#include "Transport.h"
#include "PrimitiveNodes.h"
#include "../audio/Music.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

// Préavis d'un saut, en plus de l'avance avec laquelle le son part : plus tard, celui de la mesure suivante est déjà envoyé.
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
        if (mLoop && beat >= mLoop->leave) mLoopWish = false;
        time->seekToBeat(static_cast<float>(beat));
        return;
    }
    const double now = time->getExactBeat(), notice = kShortestNotice + Music::instance().getLead();
    double leave = (std::floor(now / beatsPerBar) + 1.0) * beatsPerBar;
    while ((leave - now) * 60.0 / time->getBPM() < notice) leave += beatsPerBar;
    ask({leave, beat, false});
}

void Transport::ask(const Jump& jump) {
    mPending = jump;
    if (const auto* time = RootTimeNode::instance()) mPlaces = time->getSeeks();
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

std::optional<Transport::Step> Transport::play(RootTimeNode& time) {
    // Un export garde son pas exact : aucune horloge du dehors ne le presse.
    if (mOutside && time.getFixedStep() <= 0.0f) {
        if (const auto told = mOutside->now(); told && told->bpm > 0.0) return advanceWith(time, *told);
    }
    mFollowing = false;
    mLast = std::chrono::steady_clock::now();
    // Une place choisie à la main depuis la demande annule l'attente.
    if (mPending && time.getSeeks() != mPlaces) mPending.reset();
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
        // La lecture était avant le départ et le son a déjà fait ce saut. Sinon, elle s'y place, et le son avec elle.
        if (step.before < step.leave && !music.missedJump()) time.continueAt(step.now);
        else time.seekToBeat(static_cast<float>(step.now));
        if (jump->repeat) {
            // Le saut demandé attend toujours autant de battements joués.
            if (mPending) mPending->leave += step.land - step.leave;
        } else {
            mPending.reset();
            // Placée avant la section demandée, la boucle y ramènerait aussitôt.
            if (mLoop && step.land >= mLoop->leave) mLoopWish = false;
        }
    }
    mPlaces = time.getSeeks();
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
