#include "LampLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace bbfx::light {

namespace {
enum Layout { kLine, kCircle, kGrid, kArch, kColumn, kFan, kWall };
enum Facing { kDown, kFront, kUp, kInward, kOutward };
enum Figure { kNone, kSweep, kCircleFigure, kEight, kWave, kRandom };
constexpr float kFanOpening = 120.0f;                   ///< degrés, du premier appareil au dernier
constexpr float kQuickStart = 0.18f;                    ///< secondes qu'un moteur met à prendre sa vitesse

Ogre::Quaternion about(const Ogre::Vector3& axis, float degrees) { return Ogre::Quaternion(Ogre::Degree(degrees), axis); }
/// L'orientation qui envoie -Y vers `way` et -Z vers `up`.
Ogre::Quaternion turnedTo(const Ogre::Vector3& way, const Ogre::Vector3& up) { return Ogre::Quaternion(way.crossProduct(up), -way, -up); }
float degrees(float radians) { return radians * 180.0f / Ogre::Math::PI; }

/// Un tirage qui ne dépend que de ses deux nombres, de -1 à 1.
float drawn(std::uint64_t a, std::uint64_t b) {
    std::uint64_t x = a * 0x9E3779B97F4A7C15ull ^ (b + 0x7F4A7C15ull) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    x ^= x >> 31;
    return static_cast<float>(static_cast<double>(x >> 11) / 9007199254740992.0) * 2.0f - 1.0f;
}
} // namespace

const std::vector<std::string>& layoutNames() {
    static const std::vector<std::string> names = {"line", "circle", "grid", "arch", "column", "fan", "wall"};
    return names;
}
const std::vector<std::string>& facingNames() {
    static const std::vector<std::string> names = {"down", "front", "up", "inward", "outward"};
    return names;
}
const std::vector<std::string>& figureNames() {
    static const std::vector<std::string> names = {"none", "sweep", "circle", "eight", "wave", "random"};
    return names;
}

const std::vector<std::string>& orderNames() {
    static const std::vector<std::string> names = {"forward", "backward", "mirror", "center", "random"};
    return names;
}

std::vector<int> ranked(int order, int count) {
    std::vector<int> ranks(static_cast<std::size_t>(std::max(count, 0)));
    for (int i = 0; i < count; ++i) {
        const int mirrored = count - 1 - i;
        ranks[static_cast<std::size_t>(i)] = order == 1 ? mirrored : order == 2 ? 2 * std::min(i, mirrored) : order == 3 ? std::abs(i - mirrored) - (count % 2 ? 0 : 1) : i;
    }
    if (order == 4)     // un mélange toujours le même
        for (int i = count - 1; i > 0; --i) std::swap(ranks[static_cast<std::size_t>(i)], ranks[static_cast<std::size_t>((drawn(77u, static_cast<std::uint64_t>(i)) * 0.5f + 0.5f) * static_cast<float>(i) + 0.5f)]);
    return ranks;
}

std::vector<int> withoutGaps(const std::vector<int>& ranks, int& count) {
    std::vector<int> known = ranks, out;
    std::sort(known.begin(), known.end());
    known.erase(std::unique(known.begin(), known.end()), known.end());
    count = static_cast<int>(known.size());
    out.reserve(ranks.size());
    for (const int rank : ranks) out.push_back(static_cast<int>(std::lower_bound(known.begin(), known.end(), rank) - known.begin()));
    return out;
}

std::vector<Mount> hang(const FixtureProfile& profile, const Arrangement& how) {
    const auto X = Ogre::Vector3::UNIT_X, Y = Ogre::Vector3::UNIT_Y, Z = Ogre::Vector3::UNIT_Z;
    const int count = std::max(how.count, 1);
    const bool hasYoke = !profile.body.yoke.empty() || profile.isMoving();
    // Bord à bord : la place que prend un appareil. Une barre s'empile dans son épaisseur, un panneau dans sa hauteur.
    const auto& cells = profile.cells;
    float wide = std::max(profile.size.x, static_cast<float>(cells.columns) * cells.across);
    const bool isLong = cells.rows <= 1 && wide > 0.4f && wide > 2.0f * profile.size.y;
    const bool standing = how.layout == kWall || how.layout == kColumn;
    float high = cells.rows > 1 ? std::max(profile.size.y, static_cast<float>(cells.rows) * cells.down)
                     : cells.count() > 1 ? std::min(profile.size.y, profile.size.z) : standing ? profile.size.y : profile.size.z;
    if (profile.joined > 0.0f) high = profile.joined;                  // leurs pièces d'accroche s'emboîtent
    if (how.onEnd) std::swap(wide, high);
    const float step = (how.spacing != 0.0f ? how.spacing : how.layout == kColumn ? high : wide) * kMetre;
    const float rowStep = (how.rows > 0.0f ? how.rows : how.spacing != 0.0f ? std::abs(how.spacing) : high) * kMetre;
    const int columns = how.columns > 0 ? std::min(how.columns, count) : std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count)))));
    const int rows = (count + columns - 1) / columns;

    std::vector<Mount> mounts(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        auto& mount = mounts[static_cast<std::size_t>(i)];
        const float along = count > 1 ? static_cast<float>(i) / static_cast<float>(count - 1) : 0.5f, centered = static_cast<float>(i) - static_cast<float>(count - 1) * 0.5f;
        mount.across = along;
        Ogre::Vector3 out = Ogre::Vector3::ZERO;        // vers le dehors de la disposition ; nul : elle n'en a pas ici
        bool radial = false;                            // `out` est dans le plan debout, comme un pont cintré
        switch (how.layout) {
            case kCircle: {
                const float angle = static_cast<float>(i) / static_cast<float>(count) * Ogre::Math::TWO_PI;
                const float radius = count > 1 ? step * 0.5f / std::sin(Ogre::Math::PI / static_cast<float>(count)) : 0.0f;
                out = {std::sin(angle), 0.0f, std::cos(angle)};
                mount.place = out * radius;
                mount.across = 1.0f;
                break;
            }
            case kArch: {
                const float angle = (along - 0.5f) * Ogre::Math::PI;
                const float radius = count > 1 ? step * static_cast<float>(count - 1) / Ogre::Math::PI : 0.0f;
                out = {std::sin(angle), std::cos(angle), 0.0f};
                mount.place = out * radius;
                radial = how.facing != kFront;          // vers le public, chacun regarde droit devant lui
                break;
            }
            case kFan: {
                const float angle = (along - 0.5f) * kFanOpening * Ogre::Math::PI / 180.0f;
                const float radius = count > 1 ? step * static_cast<float>(count - 1) / (kFanOpening * Ogre::Math::PI / 180.0f) : 0.0f;
                radial = how.facing == kDown || how.facing == kUp;
                out = how.facing == kUp ? Ogre::Vector3(std::sin(angle), std::cos(angle), 0.0f)
                    : how.facing == kDown ? Ogre::Vector3(std::sin(angle), -std::cos(angle), 0.0f) : Ogre::Vector3(std::sin(angle), 0.0f, std::cos(angle));
                mount.place = out * radius;
                break;
            }
            case kGrid: case kWall: {
                const int column = i % columns, row = i / columns, inRow = std::min(columns, count - row * columns);
                const float x = (static_cast<float>(column) - static_cast<float>(inRow - 1) * 0.5f) * step;
                const float y = (static_cast<float>(row) - static_cast<float>(rows - 1) * 0.5f) * rowStep;
                mount.place = how.layout == kGrid ? Ogre::Vector3(x, 0.0f, y) : Ogre::Vector3(x, -y, 0.0f);
                mount.across = columns > 1 ? static_cast<float>(column) / static_cast<float>(columns - 1) : 0.5f;
                if (how.layout == kGrid) out = mount.place.squaredLength() > 1e-4f ? mount.place.normalisedCopy() : Ogre::Vector3::ZERO;
                break;
            }
            case kColumn: mount.place = {0.0f, centered * step, 0.0f}; break;
            default:
                mount.place = {centered * step, 0.0f, 0.0f};
                if (std::abs(centered) > 1e-3f) out = {mount.place.x > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f};
                break;
        }

        const bool sideways = how.facing == kInward || how.facing == kOutward, fanned = how.layout == kFan;
        Ogre::Vector3 way = how.facing == kUp ? Y : how.facing == kDown ? -Y : Z;
        if (fanned) way = how.facing == kInward ? -out : out;
        else if (sideways) way = out == Ogre::Vector3::ZERO ? (how.facing == kInward && standing ? -Z : Z) : how.facing == kInward ? -out : out;
        const bool upright = std::abs(way.y) < 0.02f && !radial;            // il regarde devant lui : son haut est en haut
        if (upright && hasYoke) {
            // Accroché par le haut, la tête relevée vers l'horizon.
            mount.base = about(Y, degrees(std::atan2(way.x, way.z)) + 180.0f);
            mount.tilt = -90.0f;
            mount.tiltWay = -1.0f;
        } else if (upright) {
            mount.base = turnedTo(way, Y);
            mount.tiltWay = -1.0f;
        } else {
            mount.base = about(Z, degrees(std::atan2(way.x, -way.y)));
            // En cercle, un `tilt` ouvre vers le dehors.
            if (how.layout == kCircle) mount.base = about(Y, degrees(std::atan2(out.x, out.z))) * mount.base;
        }
        // Un tube ou une barre suit la courbe du pont ; une lyre y pend droit.
        if (how.layout == kArch && how.facing == kFront && isLong) mount.base = about(Z, (0.5f - along) * 180.0f) * mount.base;
        if (how.onEnd) mount.base = about(way, 90.0f) * mount.base;
        mount.line = out != Ogre::Vector3::ZERO && (how.layout == kCircle || how.layout == kArch || how.layout == kFan) ? out
                   : how.layout == kColumn || how.layout == kGrid ? Y : how.layout == kWall ? Z : X;
        const auto toward = how.layout == kCircle ? (upright ? Y : out) : how.layout == kColumn ? (upright ? Y : Z) : X;
        const auto axis = way.crossProduct(toward);
        mount.fanAxis = axis.squaredLength() > 1e-3f ? axis.normalisedCopy() : Ogre::Vector3::ZERO;
    }
    return mounts;
}

Ogre::Vector3 wayOf(float pan, float tilt) {
    const float p = pan * Ogre::Math::PI / 180.0f, t = tilt * Ogre::Math::PI / 180.0f;
    return {std::sin(t) * std::sin(p), -std::cos(t), std::sin(t) * std::cos(p)};
}

std::pair<float, float> aimed(const Ogre::Vector3& way, float from, const Moves& moves) {
    // Un seul moteur, la bascule : au plus près de la visée, dans le plan où il tourne.
    if (moves.tilt > 0.0f && moves.pan <= 0.0f)
        return {0.0f, std::clamp(degrees(std::atan2(way.z, -way.y)), -moves.tilt * 0.5f, moves.tilt * 0.5f)};
    const float tilt = degrees(std::acos(std::clamp(-way.y, -1.0f, 1.0f)));
    if (tilt < 0.05f || tilt > 179.95f) return {from, tilt};        // droit dans l'axe : le panoramique ne compte pas
    const float pan = degrees(std::atan2(way.x, way.z));
    const float mostPan = moves.pan > 0.0f ? moves.pan * 0.5f : 180.0f, mostTilt = moves.tilt > 0.0f ? moves.tilt * 0.5f : 180.0f;
    std::pair<float, float> best{pan, tilt};
    float least = 1e9f;
    for (int half = 0; half < 2; ++half)
        for (int turn = -2; turn <= 2; ++turn) {
            const float p = pan + (half ? 180.0f : 0.0f) + static_cast<float>(turn) * 360.0f, t = half ? -tilt : tilt;
            const float beyond = std::max(std::abs(p) - mostPan, 0.0f) + std::max(std::abs(t) - mostTilt, 0.0f);
            // Au plus près d'où il est ; à égalité, du côté positif, pour que deux lyres jumelles fassent pareil.
            const float cost = std::abs(p - from) + beyond * 1000.0f + (t < 0.0f ? 0.01f : 0.0f);
            if (cost < least) { least = cost; best = {p, t}; }
        }
    return {std::clamp(best.first, -mostPan, mostPan), std::clamp(best.second, -mostTilt, mostTilt)};
}

std::pair<float, float> figureAt(int figure, double turn, int lamp, float size, float tilt) {
    if (figure <= kNone || size == 0.0f) return {0.0f, 0.0f};
    const double whole = std::floor(turn);
    const float part = static_cast<float>(turn - whole), angle = part * Ogre::Math::TWO_PI;
    const float open = size / std::max(std::abs(std::sin(tilt * Ogre::Math::PI / 180.0f)), 0.35f);
    switch (figure) {
        case kSweep: return {0.0f, size * std::sin(angle)};
        case kCircleFigure: return {open * std::sin(angle), size * std::cos(angle)};
        case kEight: return {open * std::sin(angle), size * 0.6f * std::sin(2.0f * angle)};
        case kWave: {                                   // un salut qui passe d'un appareil au suivant
            const float hump = part < 0.4f ? 0.5f - 0.5f * std::cos(part / 0.4f * Ogre::Math::TWO_PI) : 0.0f;
            return {0.0f, size * hump};
        }
        case kRandom: {
            const auto step = static_cast<std::uint64_t>(static_cast<std::int64_t>(whole)), who = static_cast<std::uint64_t>(lamp);
            return {open * drawn(step * 2u, who), size * drawn(step * 2u + 1u, who)};
        }
        default: return {0.0f, 0.0f};
    }
}

bool Flasher::isLit(double moment, double speed) {
    constexpr double kLit = 0.35, kJump = 4.0;          // part du tour où elle éclaire ; secondes au-delà desquelles on repart à neuf
    const double passed = moment - std::exchange(mMoment, moment), was = std::exchange(mSpeed, speed);
    if (passed < 0.0 || passed > kJump) mTurn = moment * speed;
    else {
        const double run = passed * speed;
        mTurn += run;
        if (was == speed && speed > 0.0) {
            const double ahead = mTurn - moment * speed - std::floor(mTurn - moment * speed);
            if (ahead < run * 0.5 || ahead > 1.0 - 1e-6) mTurn = moment * speed;
            else mTurn -= run * 0.5;
        }
    }
    return speed <= 0.0 || mTurn - std::floor(mTurn) < kLit;
}

void Motor::go(float target, float fastest, float seconds) {
    if (fastest <= 0.0f) { jump(target); return; }
    if (seconds <= 0.0f) return;
    const float left = target - at, push = fastest / kQuickStart, most = push * seconds;
    // La vitesse d'où il sait encore s'arrêter à temps, en freinant d'autant à chaque image.
    const float wanted = std::copysign(std::min(fastest, most * (std::sqrt(0.25f + 2.0f * std::abs(left) / (most * seconds)) - 0.5f)), left);
    speed += std::clamp(wanted - speed, -most, most);
    at += speed * seconds;
    if (std::abs(target - at) < 0.01f && std::abs(speed) <= most) jump(target);
}

} // namespace bbfx::light
