#include "TunnelWay.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

static constexpr double kTwoPi = 6.283185307179586;
static constexpr float kForkAngle = 0.55f;          // 31° de chaque côté
static constexpr long long kAllDivide = 5;         // embranchements vus où toutes les branches se divisent ; au-delà, la voie suivie seule

static double smooth(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3.0 - 2.0 * x); }
/// Aire sous `smooth` de 0 à x.
static double smoothArea(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * x * (1.0 - 0.5 * x); }
static Ogre::Quaternion aroundY(float angle) { return Ogre::Quaternion(Ogre::Radian(angle), Ogre::Vector3::UNIT_Y); }

/// Bruit doux de -1 à 1 : la même graine rend toujours le même.
static double wander(int seed, int channel, double x) {
    const auto at = [seed, channel](long long i) {
        auto n = static_cast<unsigned long long>(i) * 0x9E3779B97F4A7C15ull + static_cast<unsigned long long>(seed) * 0xBF58476D1CE4E5B9ull
            + static_cast<unsigned long long>(channel) * 0x94D049BB133111EBull;
        n ^= n >> 31; n *= 0x94D049BB133111EBull; n ^= n >> 29; n *= 0xBF58476D1CE4E5B9ull; n ^= n >> 32;
        return static_cast<double>(n & 0xFFFFFF) / 8388607.5 - 1.0;
    };
    const double whole = std::floor(x), t = x - whole;
    const auto i = static_cast<long long>(whole);
    return at(i) + (at(i + 1) - at(i)) * t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

void TunnelWay::set(const Settings& settings) {
    const bool same = settings.reach == mSettings.reach && mWidth > 0.0;
    mSettings = settings;
    const double reach = std::max(settings.reach, 1e-3f);
    if (!same) {
        // Une branche s'ouvre en douceur ; dès que les deux parois ne se touchent plus, ses anneaux se remettent d'équerre.
        mOpening = 3.0 * reach;
        double aside = 0.0, at = 0.0;
        const double part = reach / 64.0;
        while (aside < reach * 1.05) { aside += std::sin(kForkAngle * smooth((at + 0.5 * part) / mOpening)) * part; at += part; }
        mApart = at;
        mWidth = mApart + 2.0 * reach;
        mEase = 2.0 * reach;
        mBranch[0] = Ogre::Vector2::ZERO;
        const double piece = mWidth / kSamples;
        double x = 0.0, z = 0.0;
        for (int i = 1; i <= kSamples; ++i) {
            const double angle = kForkAngle * smooth((i - 0.5) * piece / mOpening);
            x += std::sin(angle) * piece;
            z += std::cos(angle) * piece;
            mBranch[static_cast<std::size_t>(i)] = Ogre::Vector2(static_cast<float>(x), static_cast<float>(z));
        }
    }
    const double unit = std::max(settings.unit, 1e-3);
    mEvery = settings.forkEvery > 0.0 ? std::ceil(std::max(settings.forkEvery, mWidth + 2.0 * mEase + unit) / unit - 1e-6) * unit : 0.0;
}

long long TunnelWay::periodOf(double at) const { return mEvery > 0.0 ? static_cast<long long>(std::floor(at / mEvery)) : 0; }

double TunnelWay::bent(double at) const {
    if (mEvery <= 0.0) return at;
    const auto n = periodOf(at);
    // Ce qu'une période ajoute aux virages : rien dans l'embranchement qui l'ouvre, de moins en moins avant le suivant.
    const auto before = [this](bool open, bool close) { return mEvery - (open ? mWidth + 0.5 * mEase : 0.0) - (close ? 0.5 * mEase : 0.0); };
    double base = 0.0;
    if (n > 0) base = before(false, true) + static_cast<double>(n - 1) * before(true, true);
    else if (n < 0) base = -before(true, false) - static_cast<double>(-1 - n) * before(true, true);
    double u = at - static_cast<double>(n) * mEvery;
    const double down = std::max(u - (mEvery - mEase), 0.0);
    if (n != 0) u = u <= mWidth ? 0.0 : u - mWidth < mEase ? mEase * smoothArea((u - mWidth) / mEase) : u - mWidth - 0.5 * mEase;
    if (n != -1 && down > 0.0) u -= mEase * smoothArea(down / mEase);
    return base + u;
}

Ogre::Quaternion TunnelWay::facing(double at) const {
    if (mSettings.path == "straight" || mSettings.bend <= 0.0f) return Ogre::Quaternion::IDENTITY;
    const double length = std::max(mSettings.bendLength, 1.0), p = bent(at) / length, turn = kTwoPi * p;
    // Un virage trop serré pour la grosseur du conduit le replierait sur lui-même : il s'ouvre.
    const auto most = [&](double quick) { return std::min(0.95 * static_cast<double>(mSettings.bend), length / (kTwoPi * quick * 1.5 * mSettings.reach)); };
    double yaw = 0.0, pitch = 0.0;
    if (mSettings.path == "curve") {
        const double a = most(1.0);
        yaw = a * std::sin(turn);
        pitch = 0.25 * a * std::sin(turn * 0.37 + 1.0);
    } else if (mSettings.path == "helix") {
        const double a = 0.8 * most(1.0);
        yaw = a * std::cos(turn);
        pitch = a * std::sin(turn);
    } else if (mSettings.path == "coaster") {
        const double a = most(1.5);
        pitch = a * (0.7 * std::sin(turn) + 0.3 * std::sin(turn * 2.3));
        yaw = 0.5 * a * std::sin(turn * 0.41);
    } else {
        const double a = most(1.3);
        yaw = a * wander(mSettings.seed, 0, 2.0 * p);
        pitch = 0.7 * a * wander(mSettings.seed, 1, 2.0 * p);
    }
    return aroundY(static_cast<float>(yaw)) * Ogre::Quaternion(Ogre::Radian(static_cast<float>(pitch)), Ogre::Vector3::UNIT_X);
}

/// Chemin fait sur la voie entre deux places d'un même tronçon.
Ogre::Vector3 TunnelWay::along(double from, double to) const {
    if (from == to) return Ogre::Vector3::ZERO;
    const auto way = [this](double at) { return facing(at) * Ogre::Vector3::NEGATIVE_UNIT_Z; };
    const int pieces = std::clamp(static_cast<int>(std::ceil(std::abs(to - from) / std::max<double>(mSettings.reach, 1.0) * 2.0)), 1, 512);
    const double piece = (to - from) / pieces;
    Ogre::Vector3 sum = Ogre::Vector3::ZERO, first = way(from);
    for (int i = 0; i < pieces; ++i) {
        const auto middle = way(from + (i + 0.5) * piece), last = way(from + (i + 1) * piece);
        sum += (first + middle * 4.0f + last) * static_cast<float>(piece / 6.0);
        first = last;
    }
    return sum;
}

float TunnelWay::angleAt(double inside) const { return kForkAngle * static_cast<float>(smooth(inside / mOpening)); }
float TunnelWay::planeAt(double inside) const { return angleAt(inside) * static_cast<float>(smooth((inside - mApart) / (mWidth - mApart))); }

Ogre::Vector3 TunnelWay::branchAt(double inside, int side) const {
    const double x = std::clamp(inside / mWidth, 0.0, 1.0) * kSamples;
    const auto i = std::min(static_cast<std::size_t>(x), static_cast<std::size_t>(kSamples - 1));
    const auto p = mBranch[i] + (mBranch[i + 1] - mBranch[i]) * static_cast<float>(x - static_cast<double>(i));
    return {static_cast<float>(side) * p.x, 0.0f, -p.y};
}

TunnelWay::Walker TunnelWay::through(const Walker& start, int side) const {
    const auto front = facing(start.at), turn = start.turn * front;
    return {start.at + mWidth, start.place + turn * branchAt(mWidth, side), turn * aroundY(-static_cast<float>(side) * kForkAngle) * front.Inverse()};
}

/// Recule de la vue jusqu'à `from` ; un embranchement se reprend à son entrée.
TunnelWay::Walker TunnelWay::begin(double here, double from, const Side& side) const {
    Walker walker{here, Ogre::Vector3::ZERO, facing(here).Inverse()};
    auto n = periodOf(here);
    if (forksAt(n) && here - static_cast<double>(n) * mEvery < mWidth) {
        const double entry = static_cast<double>(n) * mEvery, inside = here - entry;
        const int c = side(n);
        const auto turn = aroundY(static_cast<float>(c) * angleAt(inside));
        walker = {entry, -(turn * branchAt(inside, c)), turn * facing(entry).Inverse()};
    }
    while (walker.at > from) {
        // À l'entrée d'une période, on est aussi à la sortie de la précédente.
        n = periodOf(walker.at);
        if (mEvery > 0.0 && walker.at <= static_cast<double>(n) * mEvery) --n;
        const double exit = static_cast<double>(n) * mEvery + mWidth;
        const double to = forksAt(n) ? std::max(from, exit) : mEvery > 0.0 ? std::max(from, static_cast<double>(n) * mEvery) : from;
        walker.place -= walker.turn * along(to, walker.at);
        walker.at = to;
        if (!forksAt(n) || to > exit || from >= exit) continue;
        const double entry = static_cast<double>(n) * mEvery;
        const int c = side(n);
        const auto front = facing(entry), turn = walker.turn * front * aroundY(static_cast<float>(c) * kForkAngle);
        walker = {entry, walker.place - turn * branchAt(mWidth, c), turn * front.Inverse()};
    }
    return walker;
}

/// Un anneau dans l'embranchement dont `start` est l'entrée.
TunnelWay::Ring TunnelWay::ringIn(const Walker& start, double at, int side) const {
    const double inside = at - start.at;
    const auto turn = start.turn * facing(start.at);
    const auto away = branchAt(inside, side);
    Ring ring;
    ring.at = at;
    ring.place = start.place + turn * away;
    ring.turn = turn * aroundY(-static_cast<float>(side) * planeAt(inside));
    ring.wide = 1.0f / std::cos(angleAt(inside) - planeAt(inside));
    ring.apart = 2.0f * away.x / ring.wide;
    ring.forking = true;
    return ring;
}

void TunnelWay::follow(Walker walker, double end, double step, int firstSide, long long allDivide, const Side& side, std::vector<Conduit>& out) const {
    const auto mine = out.size();
    out.emplace_back();
    struct Other { Walker from; int side; };
    std::vector<Other> others;
    const auto divides = [this, mine, allDivide](long long n) { return forksAt(n) && (mine == 0 || n < allDivide); };
    // Les anneaux sont à des places fixes du trajet : la paroi ne glisse pas sous l'image quand la vue avance.
    auto next = static_cast<long long>(std::floor(walker.at / step + 1e-9)) + 1;
    const auto put = [&out, mine](const Ring& ring) { out[mine].push_back(ring); };
    if (firstSide == 0) put({walker.at, walker.place, walker.turn * facing(walker.at)});
    while (walker.at < end) {
        const auto n = periodOf(walker.at + step * 1e-6);
        const double entry = static_cast<double>(n) * mEvery;
        if (divides(n) && walker.at <= entry + step * 1e-6) {
            const int c = firstSide ? firstSide : side(n);
            if (!firstSide) others.push_back({walker, -c});
            put(ringIn(walker, walker.at, c));
            for (; static_cast<double>(next) * step < std::min(end, walker.at + mWidth); ++next)
                if (static_cast<double>(next) * step > walker.at + step * 1e-6) put(ringIn(walker, static_cast<double>(next) * step, c));
            if (walker.at + mWidth >= end) { put(ringIn(walker, end, c)); break; }
            put(ringIn(walker, walker.at + mWidth, c));
            walker = through(walker, c);
        } else {
            const double stop = mEvery > 0.0 ? std::min(end, static_cast<double>(n + 1) * mEvery) : end;
            for (; static_cast<double>(next) * step < stop; ++next) {
                const double to = static_cast<double>(next) * step;
                if (to <= walker.at + step * 1e-6) continue;
                walker.place += walker.turn * along(walker.at, to);
                walker.at = to;
                put({walker.at, walker.place, walker.turn * facing(walker.at)});
            }
            walker.place += walker.turn * along(walker.at, stop);
            walker.at = stop;
            put({walker.at, walker.place, walker.turn * facing(walker.at)});
        }
        firstSide = 0;
    }
    for (const auto& other : others) follow(other.from, end, step, other.side, allDivide, side, out);
}

std::vector<TunnelWay::Conduit> TunnelWay::trace(double here, double behind, double ahead, double step, const Side& side) const {
    // La branche laissée au dernier embranchement reste là jusqu'au suivant : elle se voit par les dalles retirées.
    const auto n = periodOf(here);
    const double from = forksAt(n) ? std::min(here - behind, static_cast<double>(n) * mEvery) : here - behind;
    std::vector<Conduit> out;
    follow(begin(here, from, side), here + ahead, step, 0, n + kAllDivide, side, out);
    return out;
}

TunnelWay::Ring TunnelWay::ahead(double here, double lead, const Side& side) const {
    const double to = here + lead;
    auto walker = begin(here, std::min(here, to), side);
    for (;;) {
        const auto n = periodOf(walker.at + 1e-9 * std::max(mEvery, 1.0));
        const double entry = static_cast<double>(n) * mEvery;
        if (forksAt(n) && walker.at <= entry + 1e-6 * mEvery) {
            const int c = side(n);
            if (to < walker.at + mWidth) {
                auto ring = ringIn(walker, to, c);
                ring.turn = walker.turn * facing(walker.at) * aroundY(-static_cast<float>(c) * angleAt(to - walker.at));
                return ring;
            }
            walker = through(walker, c);
        } else {
            const double stop = mEvery > 0.0 ? std::min(to, static_cast<double>(n + 1) * mEvery) : to;
            walker.place += walker.turn * along(walker.at, stop);
            walker.at = stop;
        }
        if (walker.at >= to) return {to, walker.place, walker.turn * facing(to)};
    }
}

float TunnelWay::forking(double here) const {
    const auto n = periodOf(here);
    const double inside = here - static_cast<double>(n) * mEvery;
    return forksAt(n) && inside < mWidth ? static_cast<float>(inside / mWidth) : 0.0f;
}

} // namespace bbfx
