#include "LightPatterns.h"
#include "../../light/FixtureProfile.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace bbfx::pattern {

using Names = std::vector<std::string>;
const Names& kinds() {
    static const Names all = {"run", "wave", "sparkle", "spectrum", "meter", "river", "drops", "fill", "lighthouse", "bounce", "clouds", "fire", "checks", "discs", "bars", "morse", "drawing"};
    return all;
}
const Names& grains() { static const Names all = {"cell", "fixture", "row", "column"}; return all; }
const Names& directions() { static const Names all = {"natural", "width", "height", "depth", "from a point", "from an axis", "around", "along the fixture", "one after the other"}; return all; }
int naturalOf(int kind) {
    if (kind == Meter || kind == Drops || kind == Bounce || kind == Fire) return Height;
    return kind == Wave || kind == Clouds ? Point : Width;
}
const Names& planes() { static const Names all = {"front", "top", "side", "each"}; return all; }
const Names& drives() { static const Names all = {"time", "sound", "hit", "notes", "section"}; return all; }
const Names& colorings() { static const Names all = {"first", "place", "level", "pass", "note"}; return all; }
const Names& fills() { static const Names all = {"shutter", "snake", "random", "stacked"}; return all; }
const Names& matters() { static const Names all = {"soft", "veins", "cells", "sheets"}; return all; }

const Names& orders() { static const Names all = {"forward", "backward", "outward", "inward", "random"}; return all; }

namespace {

constexpr float kTurn = 6.2831853f;
constexpr int kBatch = 256;
constexpr double kRepeat = 2048.0;      // cases après lesquelles la matière se répète : son chemin y est replié sans que rien ne saute
/// La fréquence la plus proche dont un sinus retombe juste après `kRepeat`.
constexpr float folded(float frequency) {
    constexpr double step = 6.283185307179586 / kRepeat;
    return static_cast<float>(static_cast<double>(static_cast<long long>(static_cast<double>(frequency) / step + 0.5)) * step);
}

// ── Hasard et bruit ──

std::uint32_t scramble(std::uint32_t a, std::uint32_t b) {
    std::uint32_t h = a * 0x9E3779B1u ^ (b * 0x85EBCA77u + 0x27D4EB2Fu);
    h = (h ^ h >> 15) * 0xC2B2AE3Du;
    h = (h ^ h >> 13) * 0x27D4EB2Fu;
    return h ^ h >> 16;
}
/// Un tirage de 0 à 1 qui ne dépend que de ces deux numéros.
float chance(std::uint32_t a, std::uint32_t b) { return static_cast<float>(scramble(a, b) >> 8) * (1.0f / 16777216.0f); }

/// Bruit doux en trois dimensions, de 0 à 1 : une valeur tirée à chaque nœud d'une grille de 256 de côté.
class Lattice {
public:
    Lattice() {
        for (std::uint32_t i = 0; i < 256; ++i) mOrder[i] = static_cast<std::uint8_t>(i);
        for (std::uint32_t i = 255; i > 0; --i) std::swap(mOrder[i], mOrder[scramble(i, 77) % (i + 1)]);
        for (std::uint32_t i = 0; i < 256; ++i) { mOrder[i + 256] = mOrder[i]; mValue[i] = chance(i, 5); mValue[i + 256] = mValue[i]; }
    }
    static int down(float v) { const int i = static_cast<int>(v); return i - (v < static_cast<float>(i)); }
    float at(float x, float y, float z) const {
        const int ix = down(x), iy = down(y), iz = down(z);
        const float fx = ease(x - static_cast<float>(ix)), fy = ease(y - static_cast<float>(iy)), fz = ease(z - static_cast<float>(iz));
        const int X = ix & 255, Y = iy & 255, Z = iz & 255;
        const int a = mOrder[X] + Y, b = mOrder[X + 1] + Y;
        const int aa = mOrder[a] + Z, ab = mOrder[a + 1] + Z, ba = mOrder[b] + Z, bb = mOrder[b + 1] + Z;
        const auto mix = [](float p, float q, float t) { return p + (q - p) * t; };
        const float here = mix(mix(mValue[aa], mValue[ba], fx), mix(mValue[ab], mValue[bb], fx), fy);
        const float there = mix(mix(mValue[aa + 1], mValue[ba + 1], fx), mix(mValue[ab + 1], mValue[bb + 1], fx), fy);
        return mix(here, there, fz);
    }
    /// Deux échelles l'une sur l'autre. 2,125 : après 2 048 pas, toutes deux se retrouvent au même point de la grille.
    float cloud(float x, float y, float z) const { return at(x, y, z) * 0.68f + at(x * 2.125f + 17.3f, y * 2.125f + 5.1f, z * 2.125f + 9.7f) * 0.32f; }
    /// Cellules : distance à la frontière la plus proche, 0 dessus, vers 1 au cœur.
    float cell(float x, float y, float z) const {
        const int ix = down(x - 0.5f), iy = down(y - 0.5f), iz = down(z - 0.5f);
        float first = 9.0f, second = 9.0f;
        for (int k = 0; k < 2; ++k)
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i) {
                    const int X = ix + i, Y = iy + j, Z = iz + k;
                    const int n = mOrder[(mOrder[(mOrder[X & 255] + Y) & 255] + Z) & 255];
                    // Le cœur reste au milieu de sa case : huit cases voisines suffisent.
                    const float dx = static_cast<float>(X) + 0.25f + 0.5f * mValue[n] - x, dy = static_cast<float>(Y) + 0.25f + 0.5f * mValue[n + 85] - y,
                                dz = static_cast<float>(Z) + 0.25f + 0.5f * mValue[n + 170] - z;
                    const float d = dx * dx + dy * dy + dz * dz;
                    if (d < first) { second = first; first = d; }
                    else if (d < second) second = d;
                }
        return std::sqrt(second) - std::sqrt(first);
    }

private:
    static float ease(float t) { return t * t * (3.0f - 2.0f * t); }
    std::array<std::uint8_t, 512> mOrder{};
    std::array<float, 512> mValue{};
};
const Lattice& lattice() { static const Lattice one; return one; }

// ── Formes le long d'une direction ──

/// Bien plus rapide que std::hypot, dont les garde-fous ne servent pas ici.
float far(float x, float y) { return std::sqrt(x * x + y * y); }
float clamped(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
float floored(float v) { return static_cast<float>(Lattice::down(v)); }
float fraction(float v) { return v - static_cast<float>(Lattice::down(v)); }
float smooth(float low, float high, float v) { const float t = clamped((v - low) / (high - low)); return t * t * (3.0f - 2.0f * t); }
/// Un sixième de tour près de la vérité au millième : bien assez pour une cellule.
float turnOf(float x, float y) {
    const float ax = std::abs(x), ay = std::abs(y), most = std::max(ax, ay);
    if (most < 1e-9f) return 0.0f;
    const float r = std::min(ax, ay) / most, s = r * r;
    float a = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * r + r;
    if (ay > ax) a = 1.57079637f - a;
    if (x < 0.0f) a = 3.14159274f - a;
    return (y < 0.0f ? -a : a) / kTurn;
}

/// Une tête pleine et sa traîne. `behind` : place derrière le front, négative devant lui.
float comet(float behind, float body, float tail, float edge) {
    if (behind < 0.0f) return std::max(0.0f, 1.0f + behind / edge);
    if (behind <= body) return 1.0f;
    const float left = 1.0f - (behind - body) / std::max(tail, edge);
    return left <= 0.0f ? 0.0f : tail > edge ? left * left : left;
}
/// Un front doux des deux côtés, avec ce qu'il laisse derrière lui.
float front(float behind, float half, float tail) {
    const float d = std::abs(behind) / half, core = d < 1.0f ? (1.0f - d * d) * (1.0f - d * d) : 0.0f;
    if (behind <= 0.0f || tail <= 0.0f) return core;
    const float left = 1.0f - behind / (half + tail);
    return left > 0.0f ? std::max(core, 0.9f * left * left) : core;
}
/// Un coup, ou une note tenue puis relâchée.
float envelope(const LightCue& cue, float fall) {
    const float left = 1.0f - cue.since / std::max(fall, 1e-3f);
    return left > 0.0f ? cue.strength * left * left : 0.0f;
}

/// Une cellule éclairée : clarté, et part de la seconde couleur quand le motif en décide (passage, note).
struct Lit { float value = 0.0f, hue = 0.0f; };

/// Le repère de l'ensemble, et le pas d'une cellule dans chacune de ses mesures.
struct Frame {
    Ogre::Vector3 low, real, span, centre, right, up, out;      // `real` : l'étendue ; `span` : la même, un parc plat ayant quand même une épaisseur
    float unit = 1.0f, high = 1.0f;         // 1 du plan, en unités de la scène ; demi-profondeur le long de l'axe
    float side = 1.0f, corner = 1.0f;       // dans le plan : la demi-largeur, et le point le plus loin du milieu
    float nearest = 0.0f, reach = 1.0f;     // distances au départ : la plus courte, et l'étendue
    float stepU = 0.1f, stepW = 0.1f, step = 0.1f;      // dans la direction, en travers, dans le plan
    Ogre::Vector3 cell = Ogre::Vector3(1.0f), lane = Ogre::Vector3(1.0f);       // écart entre voisines, axe par axe : celui d'un bord, celui d'une file
    int lamps = 1;
    std::vector<int> rank;                  // tour de chaque appareil
    int ranks = 1;                          // tours différents : deux appareils partent ensemble quand on part du milieu
};

float along(const Ogre::Vector3& axis, const Ogre::Vector3& v) { return axis.dotProduct(v); }

Frame frameOf(const Now& now, const LitGroup& group, const LitGroup::Share& share) {
    Frame f;
    f.lamps = share.lamps;
    f.ranks = now.order == Outward || now.order == Inward ? (f.lamps + 1) / 2 : f.lamps;
    f.rank.resize(static_cast<std::size_t>(f.lamps));
    for (int l = 0; l < f.lamps; ++l) {
        const int out = std::abs(2 * l - (f.lamps - 1)) / 2;
        f.rank[static_cast<std::size_t>(l)] = now.order == Backward ? f.lamps - 1 - l : now.order == Outward ? out : now.order == Inward ? f.ranks - 1 - out : l;
    }
    if (now.order == Anyhow) std::ranges::sort(f.rank, {}, [](int l) { return scramble(static_cast<std::uint32_t>(l), 91); });
    f.low = group.low();
    f.real = f.span = group.high() - group.low();
    // Un parc plat, ou une lampe seule, a au moins un mètre d'épaisseur : le milieu du motif peut bouger sans tout traverser d'un coup.
    const float widest = std::max({f.real.x, f.real.y, f.real.z});
    for (int i = 0; i < 3; ++i) if (f.real[i] <= std::max(1e-3f, 1e-4f * widest)) f.span[i] = std::max(0.1f * widest, light::kMetre);
    f.centre = now.from ? *now.from + now.shift : (group.low() + group.high()) * 0.5f + now.shift;
    f.right = now.plane == Side ? Ogre::Vector3::NEGATIVE_UNIT_Z : Ogre::Vector3::UNIT_X;
    f.up = now.plane == Top ? Ogre::Vector3::NEGATIVE_UNIT_Z : Ogre::Vector3::UNIT_Y;
    f.out = f.right.crossProduct(f.up);

    // Le grain réunit des cellules : l'écart entre voisines est alors celui des groupes.
    std::vector<LitGroup::Gap> gaps = {share.gaps.lamp};
    if (now.grain == Cell || now.grain == Column) gaps.push_back(share.gaps.column);
    if (now.grain == Cell || now.grain == Row) gaps.push_back(share.gaps.row);
    float nearest = std::numeric_limits<float>::max();
    for (const auto& gap : gaps) if (gap.length > 1e-4f) nearest = std::min(nearest, gap.length);
    if (nearest > 1e30f) nearest = std::max({f.span.x, f.span.y, f.span.z}) * 0.5f;
    for (int i = 0; i < 3; ++i) {
        const auto smallest = [&](Ogre::Vector3 LitGroup::Gap::* which) {
            float least = f.span[i];
            for (const auto& gap : gaps) if (const float one = (gap.*which)[i]; one > 1e-3f * f.span[i]) least = std::min(least, one);
            return std::max(least, 1e-3f);
        };
        f.cell[i] = smallest(&LitGroup::Gap::usual);
        f.lane[i] = smallest(&LitGroup::Gap::least);
    }

    const float wide = std::abs(along(f.right, f.real)), tall = std::abs(along(f.up, f.real)), plane = std::min(wide, tall) > 0.08f * std::max(wide, tall) ? std::min(wide, tall) : std::max(wide, tall);
    f.unit = (plane > 1e-3f ? plane : light::kMetre) * 0.5f;
    f.high = std::max(std::abs(along(f.out, f.real)) * 0.5f, 1e-3f);
    f.side = wide * 0.5f / f.unit;
    Ogre::Vector3 farthest;
    for (int i = 0; i < 3; ++i) farthest[i] = std::max(std::abs(group.low()[i] - f.centre[i]), std::abs(group.high()[i] - f.centre[i]));
    f.corner = far(along(f.right, farthest), along(f.up, farthest)) / f.unit;
    f.step = std::min(nearest / f.unit, 1.0f);

    // De la boîte au point de départ : au plus près et au plus loin.
    const bool flat = now.direction == Axis || now.direction == Around;
    float least = 0.0f, most = 0.0f;
    for (int i = 0; i < 3; ++i) {
        if (flat && std::abs(f.out[i]) > 0.5f) continue;
        const float a = group.low()[i] - f.centre[i], b = group.high()[i] - f.centre[i];
        const float close = a > 0.0f ? a : b < 0.0f ? b : 0.0f, away = std::max(std::abs(a), std::abs(b));
        least += close * close;
        most += away * away;
    }
    f.nearest = std::sqrt(least);
    f.reach = std::max(std::sqrt(most) - f.nearest, 1e-3f);
    switch (now.direction) {
        case Width: f.stepU = f.cell.x / f.span.x; f.stepW = f.cell.y / f.span.y; break;
        case Height: f.stepU = f.cell.y / f.span.y; f.stepW = f.cell.x / f.span.x; break;
        case Depth: f.stepU = f.cell.z / f.span.z; f.stepW = f.cell.x / f.span.x; break;
        case Point: case Axis: f.stepU = nearest / f.reach; f.stepW = nearest / (kTurn * std::max(f.nearest + f.reach * 0.5f, 1e-3f)); break;
        case Around: f.stepU = nearest / (kTurn * std::max(f.nearest + f.reach * 0.6f, 1e-3f)); f.stepW = nearest / f.reach; break;
        case Along: f.stepU = 0.0f; f.stepW = 1.0f / static_cast<float>(f.lamps); break;
        default: f.stepU = 1.0f / static_cast<float>(f.ranks); f.stepW = 0.0f; break;
    }
    return f;
}

/// Les mesures d'un lot de cellules.
struct Batch {
    int count = 0;
    std::array<float, kBatch> u, w, x, y, a, b, c;      // direction, travers, plan ; place dans la matière
    std::array<std::uint32_t, kBatch> id, lane;
    std::array<int, kBatch> lamp;                       // tour de l'appareil
    std::array<Lit, kBatch> lit;
};

/// Un motif qui se lit dans l'espace, dans un plan ou le long de sa direction.
bool isFlat(int kind) { return kind == Checks || kind == Discs || kind == Bars || kind == Drawing; }
bool isMatter(int kind) { return kind == Clouds; }
bool usesLanes(int kind) { return kind == Drops || kind == Fill || kind == Bounce || kind == Fire; }

} // namespace

// ── Une cellule, motif par motif ──

namespace {

class Shapes {
public:
    /// `many` : assez de cellules pour que préparer des tables soit rentable.
    Shapes(const Now& now, const Frame& frame, bool many) : n(now), f(frame), mDrawing(now.drawing), mShrunk(1.0f / std::max(now.size * 3.0f, 0.05f)), mHued(now.colors == Pass || now.colors == Note) {
        mEdge = std::max(f.stepU, 1e-3f);
        mWhole = static_cast<long long>(std::floor(n.moment));
        mPart = static_cast<float>(n.moment - std::floor(n.moment));
        mCos = std::cos(n.turn);
        mSin = std::sin(n.turn);
        if (n.kind == Wave)
            for (int i = 0; i < n.starts; ++i) {
                const auto k = static_cast<std::uint32_t>(i);
                mStarts[k] = i ? chance(k, 31) : 0.0f;
                mShifts[k] = i ? chance(k, 51) : 0.0f;
                const Ogre::Vector3 any(chance(k, 41), chance(k, 42), chance(k, 43));
                if (n.plane == Each) mPlaces[k] = i ? Ogre::Vector3(any.x * 2.0f - 1.0f, any.y * 2.0f - 1.0f, 0.0f) : Ogre::Vector3::ZERO;
                else mPlaces[k] = i ? f.low + f.real * any : f.centre;
            }
        // Demi-largeur d'un front : jamais moins qu'une cellule, jamais plus que l'écart entre deux.
        mFront = std::max(std::min(std::max(n.size * 0.5f, mEdge * 0.75f), 0.5f), mEdge * n.number * 0.75f);
        for (std::size_t i = 0; i < n.cues.size(); ++i) mPulse = std::max(mPulse, envelope(n.cues[i], n.fall));
        mReach = 1.0f / f.reach;
        mBurnt = static_cast<float>(std::fmod(n.moment * 4.0, kRepeat));
        float high = 0.25f + 1.1f * n.size;
        if (n.drive == Heard) high *= 0.25f + 1.1f * n.heard;
        if (isCued()) high *= 0.3f + 0.9f * mPulse;
        mCooling = 1.0f / std::max(high, 0.05f);
        mFlames = 4.0f / std::max(n.size, 0.05f);
        if (n.direction == Axis && n.plane != Each) for (int i = 0; i < 3; ++i) mAcross[i] = 1.0f - std::abs(f.out[i]);
        mRows = std::max(std::round(1.0f / std::max(f.stepW, 1e-3f)), 1.0f);
        mSteps = n.number >= 2.0f ? n.number : std::max(std::round(1.0f / mEdge), 1.0f);
        if (n.kind == Bounce && !isCued()) mBars.resize(kTracks * barCount());
        if (many && !isCued() && (n.kind == Run || n.kind == Lighthouse || n.kind == Wave)) {
            mRound.resize(kRound + 1);
            for (int i = 0; i <= kRound; ++i) mRound[static_cast<std::size_t>(i)] = n.kind == Wave ? crest(static_cast<float>(i) / kRound) : passing(static_cast<float>(i) / kRound);
        }
    }

    /// Le même calcul pour tous les appareils : une table suffit.
    bool isLine() const {
        if (n.spread != 0.0f || n.variety != 0.0f) return false;
        if (n.kind == Meter) return !n.eachBand;
        if (n.kind == Fill) return n.fillBy == Shutter;
        if (n.kind == Spectrum) return !n.upright;
        if (n.kind == Wave) return n.direction != Point && n.direction != Axis || n.starts == 1;
        return n.kind == Run || n.kind == River || n.kind == Lighthouse || n.kind == Bounce || n.kind == Morse;
    }

    /// Une cellule d'après sa place le long de la direction. `late` : retard de son appareil, en tours.
    Lit line(float u, float w, float late, int lamp, std::uint32_t lane) {
        switch (n.kind) {
            case Run: case Lighthouse: return run(u, late, lamp);
            case Wave: return wave(u, late, lamp);
            case Spectrum: return spectrum(u, w);
            case Meter: return meter(u, lamp);
            case River: return river(u, late);
            case Fill: return fill(u, w, lane, lane, lamp);
            case Bounce: return bounce(u, late, lane, lamp);
            default: return morse(u, late);
        }
    }

    // Une tête, ou une bande, et ce qui la suit.
    Lit run(float u, float late, int lamp) {
        if (isCued() && n.kind == Run) {
            Lit best;
            const float edge = edgeOf(n.number), at = fraction(u * n.number);
            float after = -1.0f, newer = 0.0f;          // le coup suivant : sa place derrière le front, le chemin qu'il a fait
            for (const auto& cue : n.cues) {            // du plus récent au plus ancien
                const float start = n.drive == Notes ? cue.place : 0.0f, held = (cue.age - cue.since) * n.pace, way = cue.age * n.pace - late;
                const float gone = way - (n.drive == Notes ? u - start : at);
                if (n.drive == Notes && u < start - mEdge) continue;
                float v = comet(gone, n.size + (n.drive == Notes ? held : 0.0f), n.tail, edge) * (0.35f + 0.65f * cue.strength);
                // Des coups serrés ne se rejoignent pas : le noir s'ouvre devant chaque nouvelle tête à mesure qu'elle avance.
                if (n.drive == Hit && newer > 0.0f) v *= clamped(-after / std::max(std::min(std::max(0.35f * (gone - after), 2.0f * edge), newer), 1e-3f));
                if (v > best.value) best = {v, hueOf(cue)};
                after = gone;
                newer = way;
            }
            return best;
        }
        if (n.variety > 0.0f && std::exchange(mRunOf, lamp) != lamp) {      // chaque appareil a son allure
            const auto key = static_cast<std::uint32_t>(lamp);
            const double moment = n.moment + n.apart * (chance(key, 3) - 0.5f) + n.variety * chance(key, 4), whole = std::floor(moment);
            mRunWhole = static_cast<long long>(whole);
            mRunPart = static_cast<float>(moment - whole);
        }
        const long long whole = n.variety > 0.0f ? mRunWhole : mWhole;
        const float c = (n.variety > 0.0f ? mRunPart : mPart) - u * n.number - late;
        const int k = Lattice::down(c);
        const float behind = c - static_cast<float>(k);
        float v = mRound.empty() ? passing(behind).value : rounded(behind).value;
        if (n.drive == Heard) v *= n.kind == Run ? traceAt(u) : n.heard;
        return {v, hueOf(whole + k)};
    }
    /// La lumière à cette part du tour, tête et traîne du passage d'avant comprises.
    Lit passing(float behind) const {
        const float edge = edgeOf(n.number);
        return {std::max(comet(behind, n.size, n.tail, edge), comet(behind - 1.0f, n.size, n.tail, edge)), 0.0f};
    }
    /// Le bord doux d'une tête : une cellule, sans jamais couvrir tout le tour quand il y en a peu.
    float edgeOf(float number) const { return std::min(mEdge * number, 1.0f / 3.0f); }
    /// L'onde à cette part du tour ; `hue` vaut 1 quand c'est la suivante qu'on voit.
    Lit crest(float behind) const {
        const float after = front(behind, mFront, n.tail);
        if (behind <= 1.0f - mFront) return {after, 0.0f};
        const float before = front(behind - 1.0f, mFront, 0.0f);
        return after >= before ? Lit{after, 0.0f} : Lit{before, 1.0f};
    }
    Lit rounded(float behind) const {
        const float at = behind * kRound;
        const auto i = std::min(static_cast<std::size_t>(at), static_cast<std::size_t>(kRound - 1));
        const Lit &low = mRound[i], &high = mRound[i + 1];
        const float t = at - static_cast<float>(i);
        return {low.value + (high.value - low.value) * t, t < 0.5f ? low.hue : high.hue};
    }

    Lit wave(float u, float late, int lamp) const {
        if (n.starts == 1) return ripple(u, late, 0, lamp);
        Lit all;
        const float at = n.backwards ? 1.0f - u : u;        // à l'envers, `u` est déjà retourné : les départs ne changent pas de place
        for (int i = 0; i < n.starts; ++i) {
            const float gone = std::abs(at - mStarts[static_cast<std::size_t>(i)]);
            all = joined(all, ripple(n.backwards ? 1.0f - gone : gone, late, i, lamp));
        }
        return all;
    }
    /// Une onde qui part de plusieurs endroits de l'espace.
    Lit waveAt(float x, float y, float z, float late, int lamp) const {
        Lit all;
        const bool plain = !mRound.empty() && n.drive != Heard && !n.rebound;
        const float own = plain ? mPart - late + (n.variety > 0.0f ? n.variety * chance(static_cast<std::uint32_t>(lamp), 6) : 0.0f) : 0.0f;
        for (std::size_t i = 0; i < static_cast<std::size_t>(n.starts); ++i) {
            const float dx = (x - mPlaces[i].x) * mAcross[0], dy = (y - mPlaces[i].y) * mAcross[1], dz = (z - mPlaces[i].z) * mAcross[2];
            const float gone = (std::sqrt(dx * dx + dy * dy + dz * dz) - (i ? 0.0f : f.nearest)) * mReach, outward = gone > 0.0f ? gone : 0.0f;
            const float distance = n.backwards ? 1.0f - outward : outward;      // à l'envers, l'onde revient vers son départ
            if (!plain) {
                all = joined(all, ripple(distance, late, static_cast<int>(i), lamp));
                continue;
            }
            // Le même calcul que `ripple`, réduit à ce qui sert ici.
            const float c = own + mShifts[i] - distance * n.number;
            const int k = Lattice::down(c);
            const Lit lit = rounded(c - static_cast<float>(k));
            if (mHued && lit.value > all.value) all.hue = hueOf(mWhole + k + (lit.hue > 0.5f));
            all.value += lit.value - all.value * lit.value;
        }
        return all;
    }
    Lit ripple(float distance, float late, int start, int lamp) const {
        const float half = std::max(n.size * 0.5f, mEdge * 0.75f);
        if (isCued()) {
            Lit best;
            const float life = (n.rebound ? 2.0f : 1.0f) + n.fall * n.pace;
            for (const auto& cue : n.cues) {
                // Plusieurs départs : chaque coup choisit le sien.
                if (n.starts > 1 && static_cast<int>(scramble(cue.number, 9) % static_cast<std::uint32_t>(n.starts)) != start) continue;
                const float gone = cue.age * n.pace - late, left = 1.0f - gone / std::max(life, 1e-3f);
                if (gone < 0.0f || left <= 0.0f) continue;
                const float d = n.drive == Notes ? std::abs(distance - cue.place) : distance;
                float v = front(gone - d, half, n.tail);
                for (int k = 1; k < static_cast<int>(n.number); ++k) v = std::max(v, front(gone - d - static_cast<float>(k) * (n.size + 0.06f), half, n.tail) * (1.0f - 0.2f * static_cast<float>(k)));
                if (n.rebound) v = std::max(v, 0.6f * front(gone - 2.0f + d, half, n.tail));
                v *= left * (0.35f + 0.65f * cue.strength);
                if (v > best.value) best = {v, hueOf(cue)};
            }
            return best;
        }
        const float own = n.variety > 0.0f ? n.variety * chance(static_cast<std::uint32_t>(lamp), 6) : 0.0f, first = mPart + mShifts[static_cast<std::size_t>(start)] + own - late;
        const auto one = [&](float d) -> Lit {
            const float c = first - d * n.number;
            const int k = Lattice::down(c);
            const float behind = c - static_cast<float>(k);
            const Lit lit = mRound.empty() ? crest(behind) : rounded(behind);
            return {lit.value, mHued ? hueOf(mWhole + k + (lit.hue > 0.5f)) : 0.0f};
        };
        Lit lit = one(distance);
        if (n.rebound) { auto back = one(2.0f - distance); back.value *= 0.6f; if (back.value > lit.value) lit = back; }
        if (n.drive == Heard) lit.value *= traceAt(distance);
        return lit;
    }

    // Des cellules, ou des appareils entiers, qui s'allument au hasard et retombent.
    Lit sparkle(float u, std::uint32_t id, float late) const {
        const float fall = std::max(n.fall, 1e-3f);
        if (isCued()) {
            Lit best;
            for (const auto& cue : n.cues) {
                float v = envelope(cue, fall);
                if (v <= best.value) continue;
                if (n.drive == Notes) v *= beside(u, cue.place);
                if (v > best.value && chance(id, cue.number) < n.amount) best = {v, hueOf(cue)};
            }
            return best;
        }
        // Douze tirages en arrière au plus : une chute plus longue est écourtée, jamais coupée net.
        constexpr int kBack = 12;
        const float life = std::min(n.fall * std::max(n.pace, 1e-4f), static_cast<float>(kBack - 1));
        const float x = mPart - late + (n.variety > 0.0f ? n.variety * chance(id, 7) : 0.0f);
        const int k = Lattice::down(x);
        const float age = x - static_cast<float>(k), hold = std::min(n.size, 1.0f);
        const bool heard = n.drive == Heard;
        const int before = std::min(static_cast<int>(hold + life), kBack);
        for (int j = 0; j <= before; ++j) {
            const long long step = mWhole + k - j;
            const float since = age + static_cast<float>(j) - hold;
            const float left = since < 0.0f ? 1.0f : life > 0.0f ? 1.0f - since / life : 0.0f;
            if (left <= 0.0f) break;
            const float level = heard ? startedAt(age + static_cast<float>(j)) : 1.0f, many = n.amount * level * level;      // le son de son départ
            if (chance(id, static_cast<std::uint32_t>(step)) < many) return {left * left, mHued && n.variety > 0.0f ? chance(id ^ 0x5bd1u, static_cast<std::uint32_t>(step)) : hueOf(step)};
        }
        return {};
    }

    // Chaque place joue sa note.
    Lit spectrum(float u, float w) const {
        const float at = n.number >= 2.0f ? (floored(clamped(u) * 0.9999f * n.number) + 0.5f) / n.number : clamped(u);
        float level = 0.0f, hue = at;
        if (n.drive == Notes) {
            for (const auto& cue : n.cues)
                if (const float v = envelope(cue, n.fall) * beside(at, cue.place); v > level) { level = v; hue = hueOf(cue); }
        } else {
            const float band = at * 63.0f;
            const int low = std::min(static_cast<int>(band), 62);
            const auto k = static_cast<std::size_t>(low);
            const float heard = n.bands[k] + (n.bands[k + 1] - n.bands[k]) * (band - static_cast<float>(low));
            level = smooth(0.95f - 0.75f * n.amount, 1.0f, heard);
            if (n.drive == Hit) level *= mPulse;
        }
        if (!n.upright) return {level, hue};
        const float edge = std::max(f.stepW, 1e-3f);
        return {clamped((level - w) / edge + 0.5f), hue};
    }

    // Un tube qui se remplit avec le niveau, et le point qui retombe.
    Lit meter(float u, int lamp) const {
        std::size_t band = 0;
        if (n.eachBand && f.ranks > 1) band = static_cast<std::size_t>(std::lround(static_cast<float>(lamp) / static_cast<float>(f.ranks - 1) * Now::kPeaks));
        float at = u;
        if (n.number >= 2.0f) at = (floored(u * n.number) + 0.5f) / n.number;
        const float edge = n.number >= 2.0f ? 0.02f : mEdge;
        Lit lit{clamped((n.level[band] - at) / edge + 0.5f), 0.0f};
        const float thick = std::max(n.size * 0.08f, mEdge * 0.6f);
        if (n.fall > 0.0f && n.peak[band] > 0.02f && mEdge <= 0.2f)      // sur moins de cinq cellules, elle ne se distinguerait pas du niveau
            if (const float top = clamped(1.5f - std::abs(u - std::min(n.peak[band], 1.0f - thick)) / thick); top > lit.value * 0.5f) lit = {std::max(top, lit.value), top};
        return lit;
    }

    // Le son de l'instant entre par un bout et parcourt les appareils.
    Lit river(float u, float late) const {
        const float gone = u + late;
        if (gone < 0.0f) return {};
        if (isCued()) {
            const float ago = gone / std::max(n.pace, 1e-4f), soft = 0.75f * mEdge / std::max(n.pace, 1e-4f);
            Lit best;
            for (const auto& cue : n.cues) {
                const float age = cue.age - ago;
                if (age < -soft) continue;
                const float rise = clamped(age / soft + 1.0f), rest = cue.since - ago;
                float v = 0.0f;
                if (n.drive == Notes && cue.since < cue.age) v = rest <= 0.0f ? cue.strength : cue.strength * clamped(1.0f - rest / std::max(soft, n.fall * 0.25f));
                else { const float left = 1.0f - std::max(age, 0.0f) / std::max(n.fall, 1e-3f); v = left > 0.0f ? cue.strength * left * left : 0.0f; }
                v *= rise;
                if (v > best.value) best = {v, hueOf(cue)};
            }
            return best;
        }
        const float level = traceAt(gone);
        return {smooth(0.55f - 0.5f * n.amount, 1.0f, level), 0.0f};
    }

    // Des traits qui tombent, chacun dans sa file et à son allure.
    Lit drops(float u, float w, std::uint32_t lane, float late) {
        Lit best;
        if (isCued()) {
            const float edge = edgeOf(1.0f);
            for (const auto& cue : n.cues) {
                const float gone = cue.age * n.pace * (n.variety > 0.0f ? 1.0f + n.variety * (chance(lane, cue.number + 1u) - 0.5f) : 1.0f) - late;
                if (gone - u < -edge || gone - u > n.size + n.tail + 1.0f + mEdge && !n.rebound) continue;
                if (n.drive == Notes ? beside(w, cue.place) < 0.5f : chance(lane, cue.number) >= n.amount) continue;
                const float held = n.drive == Notes ? (cue.age - cue.since) * n.pace : 0.0f;
                const float v = std::max(comet(gone - u, n.size + held, n.tail, edge), splash(gone, u)) * (0.35f + 0.65f * cue.strength);
                if (v > best.value) best = {v, hueOf(cue)};
            }
            return best;
        }
        const float edge = edgeOf(n.number);
        // Le niveau décide des gouttes qui partent : une goutte partie finit sa chute. `age` : ses tours, à l'allure de sa file.
        const auto falls = [&](long long pass, float age) {
            const float many = n.drive == Heard ? n.amount * startedAt(age / (1.0f + n.variety * 1.4f * (chance(lane, 11) - 0.5f))) : n.amount;
            return many >= 1.0f || chance(lane, static_cast<std::uint32_t>(pass)) < many;
        };
        Track& track = mTracks[(lane ^ lane >> 7) % kTracks];
        if (track.lane != lane || !track.known) {
            const double own = n.moment + n.apart * 1.4 * (chance(lane, 11) - 0.5f) + chance(lane, 12), whole = std::floor(own);
            track = {lane, true, static_cast<float>(own - whole), static_cast<long long>(whole)};
        }
        const long long whole = track.whole;
        const float c = track.part - u * n.number - late;
        const int k = Lattice::down(c);
        for (int j = 0; j <= 1; ++j) {
            const long long pass = whole + k + 1 - j;
            const float behind = c - static_cast<float>(k) - 1.0f + static_cast<float>(j);
            if (const float v = comet(behind, n.size, n.tail, edge); v > best.value && falls(pass, behind + u * n.number)) best = {v, hueOf(pass)};
        }
        if (n.rebound) {
            const float end = track.part - n.number - late;
            const int e = Lattice::down(end);
            const long long pass = whole + e;
            if (const float v = splash(1.0f + (end - static_cast<float>(e)) / std::max(n.number, 1.0f), u); v > best.value && falls(pass, end - static_cast<float>(e) + n.number)) best = {v, hueOf(pass)};
        }
        return best;
    }
    /// L'éclat d'une goutte arrivée en bas : il remonte un peu, puis s'éteint.
    float splash(float gone, float u) const {
        if (!n.rebound || gone < 1.0f) return 0.0f;
        const float t = (gone - 1.0f) * 3.0f;
        if (t > 1.0f) return 0.0f;
        const float high = std::max(0.16f * 4.0f * t * (1.0f - t) + 0.05f, mEdge);
        return clamped((high - (1.0f - u)) / mEdge + 1.0f) * (1.0f - t) * (1.0f - t);
    }

    // Tout se remplit, d'une façon ou d'une autre.
    Lit fill(float u, float w, std::uint32_t id, std::uint32_t lane, int lamp) const {
        float f1 = n.progress;
        if (n.spread != 0.0f) f1 = clamped(f1 * (1.0f + std::abs(n.spread) * static_cast<float>(this->f.ranks - 1)) - std::abs(n.spread) * static_cast<float>(n.spread > 0.0f ? lamp : this->f.ranks - 1 - lamp));
        if (n.variety > 0.0f) f1 = clamped(f1 * (1.0f + n.variety) - n.variety * chance(lane, 21));
        float edge = std::max(mEdge, n.tail * 0.5f), order = u;
        const auto pass = static_cast<std::uint32_t>(n.passage);
        if (n.fillBy == Random) {
            order = chance(id, pass + 101u);
            edge = std::max(n.tail * 0.5f, 0.01f);
        } else if (n.fillBy == Snake && n.direction == Fixtures) {      // un appareil après l'autre, un sur deux à rebours
            const float rows = static_cast<float>(this->f.ranks);
            order = (static_cast<float>(lamp) + (lamp % 2 ? 1.0f - w : w)) / rows;
            edge = std::max(0.05f / rows, n.tail * 0.2f);
        } else if (n.fillBy == Snake) {
            const float rows = mRows, row = std::min(floored(clamped(w) * rows), rows - 1.0f);
            order = (row + (static_cast<int>(row) % 2 ? 1.0f - u : u)) / rows;
            edge = std::max(mEdge / rows, n.tail * 0.2f);
        } else if (n.fillBy == Stacked) {
            const float steps = mSteps, all = f1 * steps, done = floored(all + 1e-4f), part = all - done;
            const float base = done / steps, falling = 1.0f - part * part * (1.0f - base);      // il tombe de plus en plus vite
            const float lit = std::max(clamped((base - u) / mEdge + 0.5f), done < steps && part > 0.0f ? clamped((0.5f / steps + mEdge * 0.5f - std::abs(u - falling - 0.5f / steps)) / mEdge + 0.5f) : 0.0f);
            return filled(lit);
        }
        // Rien à zéro, tout à un, quelle que soit la largeur du bord.
        return filled(clamped((f1 * (1.0f + edge) - order) / edge));
    }
    /// Une couleur par passage : la nouvelle recouvre l'ancienne ; sinon, du noir au plein.
    Lit filled(float lit) const {
        if (n.colors != Pass) return {lit, 0.0f};
        const float old = hueOf(n.passage - 1), fresh = hueOf(n.passage);
        return {1.0f, old + (fresh - old) * lit};
    }

    // Des barres qui vont et viennent.
    Lit bounce(float u, float late, std::uint32_t lane, int lamp) {
        const float half = std::max(n.size * 0.25f, mEdge * 0.75f);
        Lit best;
        if (isCued()) {
            for (const auto& cue : n.cues) {
                const float t = cue.age / std::max(n.fall, 1e-3f);
                const float at = n.drive == Notes ? cue.place : cue.strength * 4.0f * t * (1.0f - t);
                const float v = n.drive == Notes ? envelope(cue, n.fall) * front(u - at, half, 0.0f) : t < 1.0f ? front(u - std::max(at, half * 0.5f), half, n.tail * 0.5f) : 0.0f;
                if (v > best.value) best = {v, hueOf(cue)};
            }
            // Entre deux coups, la barre attend en bas.
            if (n.drive == Hit) if (const float v = front(u - half * 0.5f, half, 0.0f); best.value < v && std::ranges::none_of(n.cues, [&](const LightCue& one) { return one.age < n.fall; })) best.value = v;
            return best;
        }
        const std::uint32_t own = n.variety > 0.0f ? lane + static_cast<std::uint32_t>(lamp) : 0u, line = own ^ static_cast<std::uint32_t>(lamp) * 0x9E3779B1u;
        const std::size_t slot = (line ^ line >> 7) % kTracks, bars = barCount();
        Track& track = mTracks[slot];
        Bar* const all = &mBars[slot * bars];
        if (track.lane != line || !track.known) {
            track = {line, true};
            placeBars(all, late, own);
        }
        for (std::size_t i = 0; i < bars; ++i) {
            const float v = front(all[i].rising ? all[i].at - u : u - all[i].at, half, n.tail * 0.5f);
            if (v > best.value) best = {v, all[i].hue};
        }
        if (n.drive == Heard) best.value *= n.heard;
        return best;
    }
    struct Bar { float at = 0.0f, hue = 0.0f; bool rising = true; };
    std::size_t barCount() const { return static_cast<std::size_t>(std::max(n.number, 1.0f)); }
    void placeBars(Bar* into, float late, std::uint32_t line) const {
        const auto bars = static_cast<int>(barCount());
        for (int i = 0; i < bars; ++i) {
            const auto key = scramble(static_cast<std::uint32_t>(i), line);
            const double own = n.moment + n.apart * (chance(key, 13) - 0.5f) + static_cast<double>(i) / bars + n.variety * chance(key, 14) - late;
            const double whole = std::floor(own);
            const float part = static_cast<float>(own - whole);
            const auto pass = static_cast<long long>(whole);
            const bool back = !n.rebound && (pass & 1);
            // Une balle retombe toujours du même côté ; une barre va d'un bord à l'autre.
            const float at = n.rebound ? 4.0f * part * (1.0f - part) : back ? 1.0f - part : part;
            into[i] = {at, hueOf(pass), n.rebound ? part < 0.5f : !back};
        }
    }

    Lit morse(float u, float late) const {
        if (n.code.empty()) return {};
        const auto count = static_cast<long long>(n.code.size());
        const float c = mPart - late - (n.number >= 2.0f ? u * n.number : 0.0f);
        const int k = Lattice::down(c);
        const auto at = [&](long long i) { return n.code[static_cast<std::size_t>(((i % count) + count) % count)] ? 1.0f : 0.0f; };
        // Le fondu d'une lampe : bref, et jamais plus long qu'un point.
        const float now = at(mWhole + k), before = at(mWhole + k - 1), t = clamped((c - static_cast<float>(k)) / 0.25f);
        return {before + (now - before) * t, 0.0f};
    }

    // De la matière qui passe dans l'espace.
    Lit clouds(float a, float b, float c) const {
        const auto& noise = lattice();
        const float open = 1.0f - n.amount;
        switch (n.matter) {
            case Veins: {
                const float v = 1.0f - std::abs(2.0f * noise.cloud(a, b, c) - 1.0f) * 3.2f;
                return {v > 0.0f ? v * v * smooth(open * 0.9f, open * 0.9f + 0.4f, v) : 0.0f, mHued ? noise.at(b + 31.0f, c, a) : 0.0f};
            }
            case Cells: {
                const float v = noise.cell(a, b, c);
                return {smooth(0.03f + open * 0.3f, 0.35f + open * 0.3f, v), mHued ? noise.at(a * 0.75f + 31.0f, b * 0.75f, c * 0.75f) : 0.0f};
            }
            case Sheets: {
                constexpr float qa = folded(2.1f), qb = folded(1.3f), qc = folded(1.0f), rb = folded(1.7f), rc = folded(1.9f), ra = folded(0.6f);
                const float s = std::sin(a * qa + 1.3f * std::sin(b * qb + c * qc)) + std::sin(b * rb + 1.1f * std::sin(c * rc + a * ra) + 1.0f);
                const float v = 0.5f + 0.25f * s;
                return {smooth(0.3f + open * 0.5f, 0.8f + open * 0.2f, v), v};
            }
            default: {
                const float v = noise.cloud(a, b, c);
                return {smooth(0.32f + open * 0.4f, 0.68f + open * 0.25f, v), mHued ? smooth(0.25f, 0.75f, noise.at(b + 31.0f, c, a)) : 0.0f};
            }
        }
    }

    // Des flammes qui montent dans chaque file.
    Lit fire(float u, float w, std::uint32_t lane, float late) const {
        const float time = mBurnt - late, own = static_cast<float>(lane & 63u) * 3.7f;
        const float side = w * mFlames;
        const auto& noise = lattice();
        const float tongue = noise.at(side + own * n.variety, u * 2.2f - time, time * 0.375f), spark = noise.at(side * 2.3f + 11.0f, u * 5.5f - time * 2.125f, time * 0.625f + own);
        const float heat = (tongue * 0.65f + spark * 0.35f) * 1.5f + 0.35f - u * mCooling;
        return {smooth(0.0f, 0.75f, heat) * n.amount, 1.0f - smooth(0.35f, 1.1f, heat)};
    }

    // ── Dans un plan ──
    Lit flat(float x, float y, float late, int lamp) {
        const float px = x * mCos + y * mSin, py = y * mCos - x * mSin;
        switch (n.kind) {
            case Checks: return checks(px, py, late, lamp);
            case Discs: return discs(px, py, late, lamp);
            case Bars: return bars(px, py, late);
            default:
                if (n.spread != 0.0f && std::exchange(mDrawnOf, lamp) != lamp) {    // chaque appareil en est à son propre moment
                    mDrawing.moment = n.moment - late;
                    mDrawing.prepare();
                }
                return {mDrawing.at(px * mShrunk, py * mShrunk), 0.0f};
        }
    }

    Lit checks(float x, float y, float late, int lamp) const {
        long long step = mWhole;
        float part = mPart - late;
        if (isCued()) {
            step = n.cues.empty() ? 0 : static_cast<long long>(n.cues.front().number / 4u);
            part = n.cues.empty() ? 1.0f : n.cues.front().age * std::max(n.pace, 0.01f);
        } else { const int k = Lattice::down(part); step += k; part -= static_cast<float>(k); }
        float even = 0.0f;
        if (n.direction == Fixtures) even = static_cast<float>(lamp & 1);
        else {
            const float cells = std::max(n.number, 1.0f) * 0.5f;
            // Le bord d'une case s'adoucit sur une cellule.
            const auto side = [&](float v) {
                const float at = (v + 1.0f) * cells, k = floored(at + 0.5f), d = at - k, soft = std::max(f.step * cells * 0.5f, 1e-3f);
                const float to = clamped(0.5f + d / soft * 0.5f);
                const float before = static_cast<float>((static_cast<int>(k) - 1) & 1), after = 1.0f - before;
                return before + (after - before) * to;
            };
            const float a = side(x), b = side(y);
            even = a + b - 2.0f * a * b;
        }
        // Le passage d'une case à l'autre dure la part `tail` du pas.
        const float blend = n.tail > 0.0f ? clamped(part / std::min(n.tail, 1.0f)) : 1.0f;
        const float now = step & 1 ? 1.0f - even : even, v = now * blend + (1.0f - now) * (1.0f - blend);
        const float dark = 1.0f - n.amount;
        return {dark + (1.0f - dark) * v, 1.0f - v};
    }

    Lit discs(float x, float y, float late, int lamp) {
        if (std::exchange(mDiscsOf, lamp) != lamp) placeDiscs(late, lamp);
        const float edge = std::max(f.step, 1e-3f), sharp = 1.0f / edge, thick = std::max(n.tail * 0.35f, edge * 0.6f);
        Lit best;
        for (const auto& disc : mDiscs) {
            const float dx = x - disc.x, dy = y - disc.y, square = dx * dx + dy * dy, out = disc.radius + (n.ring ? thick + edge : (edge + n.tail * disc.radius) * 0.5f);
            if (square > out * out) continue;
            const float d = std::sqrt(square);
            const float v = disc.bright * clamped(n.ring ? (thick - std::abs(d - disc.radius)) * sharp + 0.5f : (disc.radius - d) / (edge + n.tail * disc.radius) + 0.5f);
            if (v > best.value) best = {v, disc.hue};
        }
        return best;
    }
    void placeDiscs(float late, int lamp) {
        mDiscs.clear();
        if (n.drive == Notes) {
            for (const auto& cue : n.cues) mDiscs.push_back({(cue.place * 2.0f - 1.0f) * f.side, 0.0f, n.size * (0.6f + 0.4f * envelope(cue, n.fall)), std::min(1.0f, envelope(cue, n.fall) * 1.5f), hueOf(cue)});
            return;
        }
        if (n.drive == Hit && n.ring) {         // chaque coup lance un anneau
            for (const auto& cue : n.cues)
                if (const float gone = cue.age - late / std::max(n.pace, 0.05f); gone >= 0.0f)
                    mDiscs.push_back({0.0f, 0.0f, gone * n.pace * 1.5f, 1.0f - clamped(gone / std::max(n.fall + 1.0f / std::max(n.pace, 0.05f), 0.01f)), hueOf(cue)});
            return;
        }
        const int count = std::max(static_cast<int>(n.number), 1);
        const float turn = (mPart - late) * kTurn;
        float grown = 1.0f;
        if (n.drive == Heard) grown = 1.0f - n.amount * (1.0f - n.heard);
        else if (n.drive == Hit) grown = 1.0f - n.amount * (1.0f - mPulse);
        else if (n.orbit <= 0.0f) grown = 1.0f - n.amount * (0.5f + 0.5f * std::cos(turn));      // il respire, une fois par tour
        for (int i = 0; i < count; ++i) {
            const float a = turn + kTurn * static_cast<float>(i) / static_cast<float>(count);
            const float own = n.variety > 0.0f ? 1.0f - n.variety * chance(static_cast<std::uint32_t>(i * 7 + lamp), 17) : 1.0f;
            if (n.orbit > 0.0f) mDiscs.push_back({std::sin(a) * n.orbit, std::cos(a) * n.orbit, n.size * own * grown, 1.0f, hueOf(i)});
            else mDiscs.push_back({0.0f, 0.0f, n.size * own * grown * static_cast<float>(i + 1) / static_cast<float>(count), 1.0f, hueOf(i)});
        }
    }

    Lit bars(float x, float, float late) const {
        const float count = std::max(n.number, 1.0f);
        const float c = (x + 1.0f) * 0.5f * count - (mPart - late) + (isCued() ? mPart : 0.0f);
        const int k = Lattice::down(c);
        const float d = std::abs(c - static_cast<float>(k) - 0.5f), edge = std::max(f.step * 0.5f * count, 1e-3f);
        float v = clamped((std::max(n.size * 0.5f, edge * 0.25f) - d) / edge + 0.5f);
        if (n.tail > 0.0f) if (const float left = 1.0f - (d - n.size * 0.5f) / std::max(n.tail * 0.5f, edge); left > 0.0f && left < 1.0f) v = std::max(v, left * left);
        return {v, hueOf(isCued() ? k : k - mWhole)};         // une barre garde sa couleur en avançant
    }

    /// La force commune d'un motif qui ne sait pas suivre lui-même ce qui le commande.
    float shared(float u) const {
        const bool own = n.kind == Run || n.kind == Wave || n.kind == Sparkle || n.kind == Spectrum || n.kind == Meter || n.kind == River || n.kind == Drops || n.kind == Fill || n.kind == Bounce || n.kind == Discs || n.kind == Fire;
        if (own || n.drive == Time || n.drive == Section) return 1.0f;
        if (n.drive == Heard) return n.heard;
        if (n.drive == Hit) return n.kind == Checks ? 1.0f : mPulse;
        if (n.kind == Drawing || n.kind == Checks || n.kind == Bars) return mPulse;
        float most = 0.0f;
        for (const auto& cue : n.cues) most = std::max(most, envelope(cue, n.fall) * beside(u, cue.place));
        return most;
    }

private:
    bool isCued() const { return n.drive == Hit || n.drive == Notes; }
    /// La place d'une note, sur la cellule qu'elle désigne.
    float beside(float u, float place) const {
        const float cell = (floored(place * 0.9999f / mEdge) + 0.5f) * mEdge, wide = std::max(n.size * 0.12f, mEdge * 0.5f);
        return clamped((wide - std::abs(u - cell)) / (mEdge * 0.5f) + 0.5f);
    }
    float traceAt(float gone) const {
        const float at = gone / n.traced * Now::kTrace;
        if (at >= Now::kTrace) return n.trace[Now::kTrace];
        if (at <= 0.0f) return n.trace[0];
        const auto k = static_cast<std::size_t>(at);
        return n.trace[k] + (n.trace[k + 1] - n.trace[k]) * (at - static_cast<float>(k));
    }
    /// Le niveau qu'on entendait quand est parti ce qui a cet âge, en tours : le relevé le plus proche de son départ, le même à chaque image.
    float startedAt(float age) const {
        const auto k = std::lround(age / n.traced * Now::kTrace - n.lag);
        return n.trace[static_cast<std::size_t>(std::clamp(k, 0l, static_cast<long>(Now::kTrace)))];
    }
    float hueOf(long long pass) const { return !mHued ? 0.0f : n.variety > 0.0f ? chance(static_cast<std::uint32_t>(pass), 61) : pass & 1 ? 1.0f : 0.0f; }
    float hueOf(const LightCue& cue) const { return !mHued ? 0.0f : n.colors == Note && cue.place >= 0.0f ? cue.place : hueOf(static_cast<long long>(cue.number / 4u)); }
    /// Deux ondes qui se croisent s'ajoutent sans dépasser le plein.
    static Lit joined(const Lit& a, const Lit& b) { return {a.value + b.value - a.value * b.value, b.value > a.value ? b.hue : a.hue}; }

    const Now& n;
    const Frame& f;
    float mBurnt = 0.0f, mCooling = 1.0f, mFlames = 1.0f;       // le feu : son moment, sa hauteur, la finesse de ses flammes
    float mEdge = 0.1f, mPart = 0.0f, mPulse = 0.0f, mCos = 1.0f, mSin = 0.0f;
    LightDrawing mDrawing;
    float mShrunk = 1.0f;
    int mDrawnOf = -1;
    const bool mHued;                       // la seconde couleur vient du motif
    long long mWhole = 0, mRunWhole = 0;
    float mRunPart = 0.0f;
    int mRunOf = -1;                        // appareil dont l'allure est calculée
    static constexpr int kRound = 1024;
    std::vector<Lit> mRound;                // un tour du motif, quand toutes les cellules y lisent le même
    /// Ce qu'une file de cellules garde pour toutes les siennes.
    struct Track { std::uint32_t lane = 0; bool known = false; float part = 0.0f; long long whole = 0; };
    static constexpr std::size_t kTracks = 256;
    std::array<Track, kTracks> mTracks{};
    std::vector<Bar> mBars;
    float mRows = 1.0f, mSteps = 1.0f, mReach = 1.0f;
    float mAcross[3] = {1.0f, 1.0f, 1.0f};  // depuis un axe, la distance ne se compte pas le long de lui
    std::array<float, 8> mStarts{}, mShifts{};
    float mFront = 0.1f;
    struct Disc { float x, y, radius, bright, hue; };
    std::vector<Disc> mDiscs;               // ceux de l'appareil en cours
    int mDiscsOf = -1;
    std::array<Ogre::Vector3, 8> mPlaces;
};

} // namespace

void Brush::paint(const Now& now, const LitGroup& group, const LitGroup::Share& share, const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) {
    if (sites.empty() || now.strength <= 0.0f || group.isEmpty()) return;
    Frame frame = frameOf(now, group, share);
    const auto& first = sites.front();

    // Chacun son motif entier, tous au même moment : un appareil calculé vaut pour les autres.
    const bool inside = now.direction == Width || now.direction == Height || now.direction == Point || now.direction == Axis || now.direction == Around;
    const bool drawn = now.kind == Run || now.kind == Wave || now.kind == Spectrum || now.kind == Meter && !now.eachBand || now.kind == River || now.kind == Lighthouse || now.kind == Morse
                       || now.kind == Bounce || now.kind == Fill && now.fillBy != Random || isFlat(now.kind);
    const bool alike = now.plane == Each && now.grain == Cell && inside && drawn && now.spread == 0.0f && now.variety == 0.0f && !now.cross && share.lamps > 1;

    // Le grain : les cellules d'un même appareil, d'une ligne ou d'une colonne n'en font qu'une.
    const bool whole = now.grain != Cell || alike;
    if (alike) {
        const int across = std::max(first.columns, 1), cells = across * std::max(first.rows, 1);
        mSpots.clear();
        mSpotOf.resize(sites.size());
        for (int c = 0; c < cells; ++c) mSpots.push_back({first.place, 0.0f, first.lamp, c, c % across, c / across, across, std::max(first.rows, 1)});
        for (std::size_t i = 0; i < sites.size(); ++i) mSpotOf[i] = std::clamp(sites[i].cell, 0, cells - 1);
        for (std::size_t i = 0; i < sites.size() && sites[i].lamp == first.lamp; ++i) mSpots[static_cast<std::size_t>(mSpotOf[i])].along = sites[i].along;
    } else if (whole) {
        mSpots.clear();
        mSpotOf.resize(sites.size());
        std::vector<int> counts;
        int base = 0;
        for (std::size_t i = 0; i < sites.size(); ++i) {
            const auto& site = sites[i];
            const int columns = std::max(site.columns, 1), rows = std::max(site.rows, 1);
            if (site.cell == 0 || i == 0) {         // deux appareils symétriques ont le même rang
                base = static_cast<int>(mSpots.size());
                const int parts = now.grain == Fixture ? 1 : now.grain == Row ? rows : columns;
                for (int k = 0; k < parts; ++k) {
                    mSpots.push_back({Ogre::Vector3::ZERO, 0.0f, site.lamp, k, now.grain == Column ? k : 0, now.grain == Row ? k : 0, now.grain == Column ? columns : 1, now.grain == Row ? rows : 1});
                    counts.push_back(0);
                }
            }
            const int k = base + (now.grain == Fixture ? 0 : now.grain == Row ? site.cell / columns : site.cell % columns);
            const auto at = static_cast<std::size_t>(std::min(k, static_cast<int>(mSpots.size()) - 1));
            mSpotOf[i] = static_cast<int>(at);
            mSpots[at].place += site.place;
            mSpots[at].along += site.along;
            ++counts[at];
        }
        for (std::size_t i = 0; i < mSpots.size(); ++i) {
            mSpots[i].place /= static_cast<float>(std::max(counts[i], 1));
            mSpots[i].along /= static_cast<float>(std::max(counts[i], 1));
        }
    }
    const int columns = whole ? mSpots.front().columns : std::max(first.columns, 1), rows = whole ? mSpots.front().rows : std::max(first.rows, 1);
    const bool each = now.plane == Each;
    // Dans son propre plan, un appareil se mesure en cellules.
    const float half = std::max(0.5f * static_cast<float>(std::min(columns, rows) > 1 ? std::min(columns, rows) : std::max(columns, rows)), 0.5f);
    const float corner = std::max(0.5f * std::hypot(static_cast<float>(columns), static_cast<float>(rows)), 0.5f);
    const float between = std::max(share.gaps.column.length, share.gaps.row.length), cellSize = between > 1e-3f ? between : 0.1f * light::kMetre;
    const Ogre::Vector2 middle(now.shift.x / cellSize, now.shift.y / cellSize);
    if (each) {
        frame.step = 1.0f / half;
        frame.side = 0.5f * static_cast<float>(columns) / half;
        frame.corner = far(0.5f * static_cast<float>(columns) + std::abs(middle.x), 0.5f * static_cast<float>(rows) + std::abs(middle.y)) / half;
        const float a = 1.0f / static_cast<float>(columns), b = 1.0f / static_cast<float>(rows);
        if (now.direction == Width || now.direction == Height) {
            const bool byColumns = columns > 1 && (now.direction == Width || rows == 1);
            frame.stepU = byColumns ? a : b;
            frame.stepW = byColumns ? b : a;
        } else if (now.direction == Point || now.direction == Axis) { frame.stepU = 1.0f / corner; frame.stepW = 0.05f; frame.nearest = 0.0f; frame.reach = corner / half; }
        else if (now.direction == Around) { frame.stepU = 1.0f / (kTurn * std::max(half * 0.6f, 0.5f)); frame.stepW = 1.0f / corner; }
        else if (now.direction == Depth) { frame.stepU = 1.0f / static_cast<float>(frame.lamps); frame.stepW = a; }
    }
    const float lineCells = static_cast<float>(std::max({columns, rows, 1}));        // cellules d'un bout à l'autre d'un appareil
    if (now.direction == Along) frame.stepU = 1.0f / lineCells;
    if (now.mirror) frame.stepU *= now.mirror == 2 ? 4.0f : 2.0f;
    frame.stepU = std::min(frame.stepU, 1.0f);

    Now set = now;
    set.drawing.edge = frame.step / std::max(now.size * 3.0f, 0.05f);
    set.drawing.prepare();
    const std::size_t count = whole ? mSpots.size() : sites.size();
    Shapes shapes(set, frame, count > 2048);
    const bool flat = isFlat(now.kind), matter = isMatter(now.kind), lanes = usesLanes(now.kind) && (now.kind != Bounce || now.variety > 0.0f), line = shapes.isLine();
    const bool around3d = now.kind == Wave && now.starts > 1 && (now.direction == Point || now.direction == Axis);
    const bool wantsPlane = flat || now.iris < 1.0f;
    // L'angle ne se calcule que pour les motifs qui s'en servent.
    const bool turning = lanes || now.kind == Drops || now.kind == Spectrum || now.kind == Fill || now.kind == Fire;

    // Un motif qui ne dépend que de la place le long de la direction se calcule une fois pour toutes les cellules.
    constexpr int kTable = 2048;
    std::vector<Lit> table;
    if (line && count > kTable && !now.from && now.shift == Ogre::Vector3::ZERO) {
        table.resize(kTable + 1);
        for (int i = 0; i <= kTable; ++i) table[static_cast<std::size_t>(i)] = shapes.line(static_cast<float>(i) / kTable, 0.0f, 0.0f, 0, 0);
    }

    // Matière : la même taille dans tous les sens, et un courant qui suit la direction.
    const float widest = std::max({frame.span.x, frame.span.y, frame.span.z}), grainSize = 1.0f / (std::max(now.size, 0.02f) * widest * 0.6f);
    const double drift = now.backwards ? -now.moment : now.moment;
    Ogre::Vector3 current(0.3f, 0.2f, 0.5f);
    if (now.direction == Width) current = {1.0f, 0.0f, 0.18f};
    else if (now.direction == Height) current = {0.0f, 1.0f, 0.18f};
    else if (now.direction == Depth) current = {0.12f, 0.0f, 1.0f};
    const float carry = 1.0f / std::max(now.size, 0.02f) / 0.6f;
    const auto wrapped = [&](float part) { return static_cast<float>(std::fmod(part == 1.0f ? now.flow : drift * part, kRepeat)); };
    const int foldAcross = now.plane == Side ? 2 : 0, foldUp = now.plane == Top ? 2 : 1;       // les axes de la symétrie
    // Deux cellules en miroir scintillent ensemble : elles se reconnaissent à leur place, à une demi-cellule près.
    const bool twins = now.kind == Sparkle && now.mirror;
    const Ogre::Vector3 perHalf(2.0f / frame.lane.x, 2.0f / frame.lane.y, 2.0f / frame.lane.z);
    const float flowX = wrapped(current.x), flowY = wrapped(current.y), flowZ = wrapped(current.z);

    // Ce que la boucle relit : des nombres seuls.
    const float midX = frame.centre.x, midY = frame.centre.y, midZ = frame.centre.z;
    const float rightX = frame.right.x / frame.unit, rightY = frame.right.y / frame.unit, rightZ = frame.right.z / frame.unit;
    const float upX = frame.up.x / frame.unit, upY = frame.up.y / frame.unit, upZ = frame.up.z / frame.unit;
    const int main = now.direction == Height ? 1 : now.direction == Depth ? 2 : 0, side = main == 0 ? 1 : 0;
    const float mainInverse = 1.0f / frame.span[main], sideInverse = 1.0f / frame.span[side], mainMid = frame.centre[main], sideMid = frame.centre[side];
    const int laneA = main == 0 ? 1 : 0, laneB = main == 2 ? 1 : 2;
    // Les files se comptent depuis le bord du parc : elles le suivent quand il se déplace, et chacune tombe au milieu de sa case.
    const float laneAScale = 1.0f / frame.lane[laneA], laneBScale = 1.0f / frame.lane[laneB], laneALow = frame.low[laneA], laneBLow = frame.low[laneB];
    const auto laneAt = [](float v) { return static_cast<std::uint32_t>(std::max(v, 0.0f)); };
    const float perLamp = 1.0f / static_cast<float>(frame.lamps), perRank = 1.0f / static_cast<float>(frame.ranks);
    // Une course passe sur chaque appareil pile sur le temps ; une jauge le remplit par son milieu.
    const float inStep = now.kind == Run || now.kind == Wave ? 0.0f : 0.5f, perHue = 1.0f / static_cast<float>(std::max(frame.ranks - 1, 1));
    const float perColumn = 1.0f / static_cast<float>(columns), perRow = 1.0f / static_cast<float>(rows);
    const bool wantsLanes = lanes || now.kind == Drops, byColumns = columns > 1 && (now.direction == Width || rows == 1);
    const bool crossed = now.cross && now.direction != Fixtures, flipped = now.backwards != (now.kind == Drops && now.direction == Height);     // les gouttes tombent
    // À l'envers, un dessin se voit en miroir ; un chiffre reste lisible et le décompte remonte.
    const bool turned = flat && now.backwards && (now.kind != Drawing || now.drawing.kind != 6);
    const float midColumn = 0.5f * static_cast<float>(columns - 1) + middle.x, midRow = 0.5f * static_cast<float>(rows - 1) - middle.y;
    const bool planar = each || wantsPlane || now.direction == Around || now.direction == Axis || now.direction == Point;
    mColumnOf.resize(static_cast<std::size_t>(columns * rows));
    mRowOf.resize(mColumnOf.size());
    for (int c = 0; c < columns * rows; ++c) {
        mColumnOf[static_cast<std::size_t>(c)] = static_cast<std::uint16_t>(c % columns);
        mRowOf[static_cast<std::size_t>(c)] = static_cast<std::uint16_t>(c / columns);
    }
    const float fromR = now.first.x, fromG = now.first.y, fromB = now.first.z, moreR = now.second.x - fromR, moreG = now.second.y - fromG, moreB = now.second.z - fromB, power = now.light;
    const auto colored = [=](const Lit& lit, light::CellPaint& into) {
        into.color.x = fromR + moreR * lit.hue;
        into.color.y = fromG + moreG * lit.hue;
        into.color.z = fromB + moreB * lit.hue;
        into.level = lit.value * power;
    };
    std::array<light::CellPaint, kBatch> above;
    Batch batch;
    std::vector<light::CellPaint> kept;
    if (whole) kept.resize(count);

    for (std::size_t start = 0; start < count; start += kBatch) {
        batch.count = static_cast<int>(std::min<std::size_t>(kBatch, count - start));
        for (int i = 0; i < batch.count; ++i) {
            const auto k = static_cast<std::size_t>(i);
            float px, py, pz, own;
            int lamp, cell, column, row;
            if (whole) {
                const auto& spot = mSpots[start + k];
                px = spot.place.x; py = spot.place.y; pz = spot.place.z;
                own = spot.along;
                lamp = spot.lamp; cell = spot.cell; column = spot.column; row = spot.row;
            } else {
                const auto& site = sites[start + k];
                px = site.place.x; py = site.place.y; pz = site.place.z;
                own = site.along;
                lamp = site.lamp; cell = std::min(site.cell, columns * rows - 1);
                column = mColumnOf[static_cast<std::size_t>(cell)];
                row = mRowOf[static_cast<std::size_t>(cell)];
            }
            lamp += share.first;
            const int rank = frame.rank[static_cast<std::size_t>(std::min(lamp, frame.lamps - 1))];
            const float ax = px - midX, ay = py - midY, az = pz - midZ;
            float u = 0.5f, w = 0.5f, x = 0.0f, y = 0.0f;
            const auto cellKey = static_cast<std::uint32_t>(lamp) * 4096u;
            std::uint32_t lane = cellKey;
            if (each) {
                x = static_cast<float>(column) - midColumn;
                y = midRow - static_cast<float>(row);
            } else if (planar) {
                x = ax * rightX + ay * rightY + az * rightZ;
                y = ax * upX + ay * upY + az * upZ;
            }
            switch (now.direction) {
                case Width: case Height: case Depth:
                    if (!each) {
                        const float at[3] = {px, py, pz};
                        u = (at[main] - mainMid) * mainInverse + 0.5f;
                        w = (at[side] - sideMid) * sideInverse + 0.5f;
                        if (wantsLanes) lane = scramble(laneAt((at[laneA] - laneALow) * laneAScale), laneAt((at[laneB] - laneBLow) * laneBScale) + 7919u);
                    } else if (now.direction == Depth) {
                        u = (static_cast<float>(lamp) + 0.5f) * perLamp;
                        w = (static_cast<float>(column) + 0.5f) * perColumn;
                        lane = static_cast<std::uint32_t>(cell);
                    } else {
                        const float a = (static_cast<float>(column) + 0.5f - middle.x) * perColumn, b = 1.0f - (static_cast<float>(row) + 0.5f + middle.y) * perRow;
                        u = byColumns ? a : b;
                        w = byColumns ? b : a;
                        lane += static_cast<std::uint32_t>(byColumns ? row : column);
                    }
                    break;
                case Point: case Axis:
                    if (each) u = far(x, y) / corner;
                    else if (now.direction == Axis) u = (far(x, y) * frame.unit - frame.nearest) / frame.reach;
                    else u = (std::sqrt(ax * ax + ay * ay + az * az) - frame.nearest) / frame.reach;
                    if (turning) {
                        w = turnOf(x, y) + 0.5f;
                        lane = each ? lane + static_cast<std::uint32_t>(w * 24.0f) : static_cast<std::uint32_t>(w * 48.0f);
                    }
                    break;
                case Around: {
                    const float deep = each || now.twist == 0.0f ? 0.0f : (ax * frame.out.x + ay * frame.out.y + az * frame.out.z) / frame.high * 0.5f;
                    u = fraction(turnOf(x, y) + 1.0f + now.twist * deep);
                    if (turning) {
                        w = each ? far(x, y) / corner : (far(x, y) * frame.unit - frame.nearest) / frame.reach;
                        lane = (each ? cellKey : 0u) + static_cast<std::uint32_t>(clamped(w) * 24.0f);
                    }
                    break;
                }
                case Along:
                    u = (own * (lineCells - 1.0f) + 0.5f) / lineCells;      // au milieu de sa case : le bout n'est pas le début
                    w = (static_cast<float>(lamp) + 0.5f) * perLamp;
                    lane += static_cast<std::uint32_t>(columns >= rows ? row : column);
                    break;
                default:
                    u = (static_cast<float>(rank) + inStep) * perRank;
                    w = (own * (lineCells - 1.0f) + 0.5f) / lineCells;
                    lane = static_cast<std::uint32_t>(cell);
                    break;
            }
            if (each) { x /= half; y /= half; }
            if (now.mirror) {
                u = std::abs(2.0f * u - 1.0f);
                x = std::abs(x);
                if (now.mirror == 2) { u = std::abs(2.0f * u - 1.0f); y = std::abs(y); }
            }
            if (crossed && (lamp & 1)) { u = 1.0f - u; x = -x; }
            if (flipped) u = 1.0f - u;
            if (turned) x = -x;
            batch.u[k] = u;
            batch.w[k] = w;
            batch.x[k] = x;
            batch.y[k] = y;
            batch.lane[k] = lane;
            batch.lamp[k] = rank;
            batch.id[k] = cellKey + static_cast<std::uint32_t>(cell);
            if (twins) {
                if (each) batch.id[k] = cellKey + static_cast<std::uint32_t>((now.mirror == 2 ? std::min(row, rows - 1 - row) : row) * columns + std::min(column, columns - 1 - column));
                else {
                    float at[3] = {ax, ay, az};
                    at[foldAcross] = std::abs(at[foldAcross]);
                    if (now.mirror == 2) at[foldUp] = std::abs(at[foldUp]);
                    const auto placed = [&](int axis) { return static_cast<std::uint32_t>(Lattice::down(at[axis] * perHalf[axis] + 0.5f)); };
                    batch.id[k] = scramble(scramble(placed(0), placed(1)), placed(2));
                }
            }
            if (matter) {
                float at[3] = {ax, ay, az};
                if (now.mirror) at[foldAcross] = std::abs(at[foldAcross]);
                if (now.mirror == 2) at[foldUp] = std::abs(at[foldUp]);
                if (crossed && (lamp & 1)) at[foldAcross] = -at[foldAcross];
                batch.a[k] = (each ? x * carry * 0.5f : at[0] * grainSize) - flowX;
                batch.b[k] = (each ? y * carry * 0.5f : at[1] * grainSize) - flowY;
                batch.c[k] = (each ? static_cast<float>(lamp) * 1.85f * now.variety * carry : at[2] * grainSize) - flowZ;
            } else if (around3d) {
                batch.a[k] = each ? x : px;
                batch.b[k] = each ? y : py;
                batch.c[k] = each ? 0.0f : pz;
            }
        }

        // Sous zéro, le dernier part le premier : un retard n'est jamais une avance, qu'un coup ne pourrait pas rattraper.
        const float firstRank = now.spread < 0.0f ? static_cast<float>(frame.ranks - 1) : 0.0f;
        const auto late = [&](std::size_t k) { return now.spread == 0.0f ? 0.0f : now.spread * (static_cast<float>(batch.lamp[k]) - firstRank); };
        const auto each1 = [&](auto&& one) { for (std::size_t k = 0; k < static_cast<std::size_t>(batch.count); ++k) batch.lit[k] = one(k); };
        if (!table.empty())
            each1([&](std::size_t k) {
                const float at = clamped(batch.u[k]) * kTable;
                const auto low = std::min(static_cast<std::size_t>(at), static_cast<std::size_t>(kTable - 1));
                const float t = at - static_cast<float>(low);
                return Lit{table[low].value + (table[low + 1].value - table[low].value) * t, table[t < 0.5f ? low : low + 1].hue};
            });
        else if (around3d) each1([&](std::size_t k) { return shapes.waveAt(batch.a[k], batch.b[k], batch.c[k], late(k), batch.lamp[k]); });
        else if (matter) each1([&](std::size_t k) { return shapes.clouds(batch.a[k], batch.b[k], batch.c[k]); });
        else if (flat) each1([&](std::size_t k) { return shapes.flat(batch.x[k], batch.y[k], late(k), batch.lamp[k]); });
        else if (now.kind == Sparkle) each1([&](std::size_t k) { return shapes.sparkle(batch.u[k], batch.id[k], late(k)); });
        else if (now.kind == Drops) each1([&](std::size_t k) { return shapes.drops(batch.u[k], batch.w[k], batch.lane[k], late(k)); });
        else if (now.kind == Fire) each1([&](std::size_t k) { return shapes.fire(batch.u[k], batch.w[k], batch.lane[k], late(k)); });
        else if (now.kind == Fill) each1([&](std::size_t k) { return shapes.fill(batch.u[k], batch.w[k], batch.id[k], batch.lane[k], batch.lamp[k]); });
        else each1([&](std::size_t k) { return shapes.line(batch.u[k], batch.w[k], late(k), batch.lamp[k], batch.lane[k]); });

        // Ce qui est commun à tous les motifs : commande, inverse, iris, couleurs.
        const bool byPlace = now.drive == Notes;
        const float common = byPlace ? 1.0f : shapes.shared(0.0f);
        const auto lots = static_cast<std::size_t>(batch.count);
        if (byPlace) for (std::size_t k = 0; k < lots; ++k) batch.lit[k].value *= shapes.shared(batch.u[k]);
        else if (common != 1.0f) for (std::size_t k = 0; k < lots; ++k) batch.lit[k].value *= common;
        if (now.invert) for (std::size_t k = 0; k < lots; ++k) batch.lit[k].value = 1.0f - batch.lit[k].value;
        if (now.iris < 1.0f) {
            const float open = now.iris * (frame.corner + frame.step), sharp = 1.0f / std::max(frame.step, 1e-3f);        // le coin le plus loin se ferme le premier
            for (std::size_t k = 0; k < lots; ++k) batch.lit[k].value *= clamped((open - far(batch.x[k], batch.y[k])) * sharp);
        }
        if (now.colors == One) { if (now.kind != Meter) for (std::size_t k = 0; k < lots; ++k) batch.lit[k].hue = 0.0f; }
        else if (now.colors == Place) for (std::size_t k = 0; k < lots; ++k) batch.lit[k].hue = now.direction == Fixtures ? static_cast<float>(batch.lamp[k]) * perHue : clamped(batch.u[k]);
        else if (now.colors == Level) for (std::size_t k = 0; k < lots; ++k) batch.lit[k].hue = 1.0f - batch.lit[k].value;
        if (whole) for (std::size_t k = 0; k < lots; ++k) colored(batch.lit[k], kept[start + k]);
        else {
            for (std::size_t k = 0; k < lots; ++k) colored(batch.lit[k], above[k]);
            light::blend(now.blend, now.strength, above.data(), &paint[start], lots);
        }
    }
    if (whole)
        for (std::size_t start = 0; start < sites.size(); start += kBatch) {
            const auto lots = std::min<std::size_t>(kBatch, sites.size() - start);
            for (std::size_t k = 0; k < lots; ++k) above[k] = kept[static_cast<std::size_t>(mSpotOf[start + k])];
            light::blend(now.blend, now.strength, above.data(), &paint[start], lots);
        }
}

} // namespace bbfx::pattern
