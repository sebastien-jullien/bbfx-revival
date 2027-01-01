#include "TrussNode.h"
#include "../../core/Meter.h"
#include "../../light/FixtureProfile.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"

#include <OgreHardwareBufferManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace bbfx {

namespace {

using Ogre::Vector3;
constexpr float kPi = 3.14159265f;

/// Un maillage en cours, en mètres.
class Tubes {
public:
    struct Point { float place[3], normal[3], uv[2], tube[4]; };       ///< `tube` : le milieu de son tube et le rayon ; 0 pour une plaque
    std::vector<Point> points;
    std::vector<std::uint32_t> indexes;

    /// Une peau tendue sur des anneaux de même axe : `rings` donne la distance le long de l'axe et le rayon.
    /// Une pente franche entre deux anneaux garde son arête.
    void turned(const Vector3& from, const Vector3& way, const std::vector<std::pair<float, float>>& rings, int sides, bool caps) {
        const auto x = sideOf(way), y = way.crossProduct(x);
        for (std::size_t i = 0; i + 1 < rings.size(); ++i) {
            const auto [a, ra] = rings[i];
            const auto [b, rb] = rings[i + 1];
            const float slope = std::atan2(ra - rb, std::max(b - a, 1e-6f));
            ring(from + way * a, x, y, way, ra, slope, sides);
            const auto second = ring(from + way * b, x, y, way, rb, slope, sides);
            stitch(second - static_cast<std::uint32_t>(sides + 1), second, sides);
        }
        if (caps) {
            disc(from + way * rings.front().first, x, y, -way, rings.front().second, sides);
            disc(from + way * rings.back().first, x, y, way, rings.back().second, sides);
        }
    }
    void rod(const Vector3& from, const Vector3& to, float radius, int sides, bool caps = false) {
        const float length = from.distance(to);
        if (length > 1e-4f) turned(from, (to - from) / length, {{0.0f, radius}, {length, radius}}, sides, caps);
    }
    /// Un tube continu le long d'un chemin, aux coudes lissés.
    void along(const std::vector<Vector3>& path, bool closed, float radius, int sides) {
        const std::size_t n = path.size();
        if (n < 2) return;
        Vector3 x = sideOf((path[1] - path[0]).normalisedCopy());
        std::uint32_t before = 0;
        float run = 0.0f;
        const std::size_t last = closed ? n : n - 1;
        for (std::size_t i = 0; i <= last; ++i) {
            const auto& here = path[i % n];
            const auto ahead = closed || i + 1 < n ? path[(i + 1) % n] - here : here - path[i - 1];
            const auto back = closed || i > 0 ? here - path[(i + n - 1) % n] : ahead;
            const auto way = (ahead.normalisedCopy() + back.normalisedCopy()).normalisedCopy();
            x = (x - way * way.dotProduct(x)).normalisedCopy();
            // Au coude, la coupe est en biais : le tube garde son épaisseur. Un angle franc garde son arête.
            const auto in = back.normalisedCopy(), on = ahead.normalisedCopy(), turn = in.crossProduct(on);
            const bool bent = turn.length() > 1e-3f, sharp = in.dotProduct(on) < 0.9f;
            const auto across = bent ? turn.normalisedCopy() : Vector3::ZERO;
            const float stretch = 1.0f / std::max(way.dotProduct(on), 0.35f);
            if (i > 0) run += here.distance(path[(i - 1) % n]);
            const auto now = ring(here, x, way.crossProduct(x), sharp ? in : way, radius, 0.0f, sides, run, across, stretch, way);
            if (i > 0) stitch(before, now, sides);
            before = sharp && i < last ? ring(here, x, way.crossProduct(x), on, radius, 0.0f, sides, run, across, stretch, way) : now;
        }
        if (!closed) {
            const auto first = (path[1] - path[0]).normalisedCopy(), end = (path[n - 1] - path[n - 2]).normalisedCopy();
            disc(path.front(), sideOf(first), first.crossProduct(sideOf(first)), -first, radius, sides);
            disc(path.back(), sideOf(end), end.crossProduct(sideOf(end)), end, radius, sides);
        }
    }
    /// Une plaque aux arêtes vives : centre, demi-côtés.
    void box(const Vector3& centre, const Vector3& x, const Vector3& y, const Vector3& z) {
        const Vector3 axes[3] = {x, y, z};
        for (int a = 0; a < 3; ++a)
            for (const float s : {-1.0f, 1.0f}) {
                const auto n = axes[a] * s, u = axes[(a + 1) % 3] * s, v = axes[(a + 2) % 3];
                const auto first = static_cast<std::uint32_t>(points.size());
                for (int c = 0; c < 4; ++c) add(centre + n + u * (c == 1 || c == 2 ? 1.0f : -1.0f) + v * (c > 1 ? 1.0f : -1.0f), n.normalisedCopy(), c & 1 ? 1.0f : 0.0f, c > 1 ? 1.0f : 0.0f);
                for (const std::uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u}) indexes.push_back(first + i);
            }
    }

private:
    static Vector3 sideOf(const Vector3& way) {
        return way.crossProduct(std::abs(way.y) < 0.9f ? Vector3::UNIT_Y : Vector3::UNIT_X).normalisedCopy();
    }
    void add(const Vector3& place, const Vector3& normal, float u, float v, const Vector3& middle = Vector3::ZERO, float radius = 0.0f) {
        points.push_back({{place.x, place.y, place.z}, {normal.x, normal.y, normal.z}, {u, v}, {middle.x, middle.y, middle.z, radius}});
    }
    /// Un anneau autour de `way`. `across`, `stretch` : l'axe d'un coude et ce que sa coupe en biais ajoute à l'épaisseur ;
    /// `cut` : la perpendiculaire à cette coupe.
    std::uint32_t ring(const Vector3& centre, const Vector3& x, const Vector3& y, const Vector3& way, float radius, float slope, int sides,
                       float run = 0.0f, const Vector3& across = Vector3::ZERO, float stretch = 1.0f, const Vector3& cut = Vector3::ZERO) {
        const auto first = static_cast<std::uint32_t>(points.size());
        const auto wide = across.crossProduct(cut);
        for (int i = 0; i <= sides; ++i) {
            const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(sides);
            const auto out = x * std::cos(a) + y * std::sin(a);
            const auto normal = (out - way * way.dotProduct(out)).normalisedCopy();
            add(centre + (out + wide * (wide.dotProduct(out) * (stretch - 1.0f))) * radius, normal * std::cos(slope) + way * std::sin(slope), static_cast<float>(i) / static_cast<float>(sides), run, centre, radius);
        }
        return first;
    }
    void stitch(std::uint32_t a, std::uint32_t b, int sides) {
        for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(sides); ++i)
            for (const auto k : {a + i, a + i + 1, b + i + 1, a + i, b + i + 1, b + i}) indexes.push_back(k);
    }
    void disc(const Vector3& centre, const Vector3& x, const Vector3& y, const Vector3& way, float radius, int sides) {
        const auto first = static_cast<std::uint32_t>(points.size());
        const bool turned = x.crossProduct(y).dotProduct(way) < 0.0f;
        for (int i = 0; i < sides; ++i) {
            const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(sides);
            add(centre + (x * std::cos(a) + y * std::sin(a)) * radius, way, 0.5f + 0.5f * std::cos(a), 0.5f + 0.5f * std::sin(a), centre, radius);
        }
        for (std::uint32_t i = 1; i + 1 < static_cast<std::uint32_t>(sides); ++i)
            for (const auto k : {first, first + (turned ? i + 1 : i), first + (turned ? i : i + 1)}) indexes.push_back(k);
    }
};

/// Les cotes d'un pont : écart des membrures, rayons. Celles d'un treillis courant de 290 mm, mises à l'échelle.
struct Gauge {
    std::vector<Ogre::Vector2> chords;          // places des membrures autour de l'axe : vers le dehors, puis de côté
    float width, chord, lace, bay;
};
Gauge gaugeOf(const std::string& section, float width, float roll) {
    Gauge out;
    out.width = width;
    out.chord = std::clamp(width * 0.083f, 0.010f, 0.032f);
    out.lace = out.chord * 0.36f;
    const float half = width * 0.5f - out.chord;
    out.bay = std::max(half * 1.9f, 0.08f);
    if (section == "triangle") {
        const float high = half * 1.7320508f;
        out.chords = {{high * 2.0f / 3.0f, 0.0f}, {-high / 3.0f, -half}, {-high / 3.0f, half}};
    } else if (section == "ladder") {
        out.chords = {{half, 0.0f}, {-half, 0.0f}};
    } else {
        out.chords = {{half, -half}, {half, half}, {-half, half}, {-half, -half}};
    }
    const float c = std::cos(roll * kPi / 180.0f), s = std::sin(roll * kPi / 180.0f);
    for (auto& at : out.chords) at = {at.x * c - at.y * s, at.x * s + at.y * c};
    return out;
}

/// Un pont le long d'un chemin plat. `side` : la perpendiculaire au plan du chemin.
/// Les membrures suivent le chemin d'un seul tenant ; les diagonales zigzaguent d'une membrure à l'autre, face par face ;
/// tous les deux ou trois mètres, un raccord et son cadre.
void truss(Tubes& out, const std::vector<Vector3>& corners, bool closed, const Vector3& side, const Gauge& gauge) {
    struct Station { Vector3 place, out; float stretch; bool joint; };
    std::vector<Station> stations;
    const std::size_t n = corners.size(), spans = closed ? n : n - 1;
    float since = 0.0f;
    constexpr float kPiece = 2.0f;              // longueur d'un élément
    for (std::size_t i = 0; i < spans; ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % n];
        const float length = from.distance(to);
        const auto way = (to - from) / std::max(length, 1e-6f);
        // Au coude, la coupe suit la bissectrice.
        const auto before = closed || i > 0 ? (from - corners[(i + n - 1) % n]).normalisedCopy() : way;
        const auto middle = (before + way).normalisedCopy();
        const float bent = way.dotProduct(before);
        const int bays = std::max(1, static_cast<int>(std::lround(length / gauge.bay)));
        const int per = std::max(1, static_cast<int>(std::lround(kPiece / gauge.bay)));
        for (int b = 0; b < bays; ++b) {
            const bool corner = b == 0;
            const auto along = corner ? middle : way;
            const bool sharp = corner && (bent < 0.9f || (!closed && i == 0));
            const bool joint = sharp || (bays > 1 ? b > 0 && b % per == 0 && bays - b >= std::max(per / 2, 1) : since >= kPiece);
            if (joint) since = 0.0f;
            stations.push_back({from + way * (length * static_cast<float>(b) / static_cast<float>(bays)), side.crossProduct(along), corner ? 1.0f / std::max(way.dotProduct(middle), 0.35f) : 1.0f, joint});
            since += length / static_cast<float>(bays);
        }
    }
    if (!closed) {
        const auto way = (corners[n - 1] - corners[n - 2]).normalisedCopy();
        stations.push_back({corners[n - 1], side.crossProduct(way), 1.0f, true});
    }
    const std::size_t count = stations.size(), chords = gauge.chords.size();
    const auto at = [&](std::size_t station, std::size_t chord) {
        const auto& s = stations[station % count];
        return s.place + s.out * (gauge.chords[chord].x * s.stretch) + side * gauge.chords[chord].y;
    };
    const std::size_t faces = chords == 2 ? 1 : chords, bays = closed ? count : count - 1;
    // Le sens de chaque membrure en arrivant à une station et en la quittant : le même, sauf à un angle franc.
    std::vector<std::vector<Vector3>> arriving(chords, std::vector<Vector3>(count)), leaving = arriving;
    for (std::size_t c = 0; c < chords; ++c) {
        std::vector<Vector3> bay(bays);
        for (std::size_t b = 0; b < bays; ++b) bay[b] = (at(b + 1, c) - at(b, c)).normalisedCopy();
        const auto turnAt = [&](std::size_t s) { return !closed && (s == 0 || s + 1 == count) ? 1.0f : bay[(s + bays - 1) % bays].dotProduct(bay[s % bays]); };
        const auto isStraight = [&](std::size_t s) { return turnAt(s) > 0.99999f; };
        for (std::size_t s = 0; s < count; ++s) {
            const bool first = !closed && s == 0, last = !closed && s + 1 == count;
            const auto in = first ? bay.front() : bay[(s + bays - 1) % bays], on = last ? bay.back() : bay[s % bays];
            arriving[c][s] = in;
            leaving[c][s] = on;
            if (first || last || isStraight(s) || turnAt(s) < 0.9f) continue;
            // Au départ d'une courbe, la partie droite donne le sens ; dans la courbe, le milieu des deux.
            const bool fromLine = isStraight((s + count - 1) % count), toLine = isStraight((s + 1) % count);
            arriving[c][s] = leaving[c][s] = fromLine && !toLine ? in : toLine && !fromLine ? on : (in + on).normalisedCopy();
        }
        if (!closed && bays > 1) {          // les bouts prolongent la courbe
            const auto mirrored = [](const Vector3& way, const Vector3& along) { return along * (2.0f * along.dotProduct(way)) - way; };
            leaving[c].front() = arriving[c].front() = mirrored(arriving[c][1], bay.front());
            leaving[c].back() = arriving[c].back() = mirrored(leaving[c][count - 2], bay.back());
        }
    }
    for (std::size_t c = 0; c < chords; ++c) {
        std::vector<Vector3> path;
        for (std::size_t s = 0; s < count; ++s) {
            const auto from = at(s, c);
            // Un point de plus sur une ligne droite n'ajoute que des triangles.
            const bool inside = closed || (s > 0 && s + 1 < count);
            if (!inside || arriving[c][s].dotProduct(leaving[c][s]) < 0.99999f || leaving[c][s].dotProduct((at(s + 1, c) - from).normalisedCopy()) < 0.99999f
                || arriving[c][s].dotProduct((from - at(s + count - 1, c)).normalisedCopy()) < 0.99999f) path.push_back(from);
            if (s >= bays) continue;
            const auto to = at(s + 1, c), a = leaving[c][s], b = arriving[c][(s + 1) % count];
            const float length = from.distance(to), bend = a.dotProduct(b);
            if (bend > 0.99999f) continue;
            const int steps = std::clamp(static_cast<int>(std::ceil(std::acos(std::clamp(bend, -1.0f, 1.0f)) / 0.07f)), 2, 6);
            for (int i = 1; i < steps; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(steps), u = 1.0f - t;
                path.push_back(from * (u * u * (1.0f + 2.0f * t)) + a * (u * u * t * length) + to * (t * t * (3.0f - 2.0f * t)) - b * (t * t * u * length));
            }
        }
        out.along(path, closed, gauge.chord, 12);
    }
    for (std::size_t f = 0; f < faces; ++f)
        for (std::size_t s = 0; s < bays; ++s) {
            const std::size_t a = f, b = (f + 1) % chords;
            const bool up = (s + f) % 2 == 0;
            out.rod(at(s, up ? a : b), at(s + 1, up ? b : a), gauge.lace, 6);
        }
    for (std::size_t s = 0; s < count; ++s) {
        if (!stations[s].joint) continue;
        const bool first = !closed && s == 0, last = !closed && s + 1 == count;
        for (std::size_t f = 0; f < faces; ++f) out.rod(at(s, f), at(s, (f + 1) % chords), gauge.lace * 1.15f, 6);
        // Le raccord conique : un renflement de part et d'autre du joint.
        const float r = gauge.chord, wide = r * 2.4f;
        for (std::size_t c = 0; c < chords; ++c) {
            if (!last) out.turned(at(s, c), leaving[c][s], {{0.0f, r * 1.22f}, {wide * 0.75f, r * 1.22f}, {wide, r * 0.99f}}, 12, true);
            if (!first) out.turned(at(s, c), -arriving[c][s], {{0.0f, r * 1.22f}, {wide * 0.75f, r * 1.22f}, {wide, r * 0.99f}}, 12, true);
        }
    }
}

/// Une platine d'acier sous un mât, ses boulons.
void footing(Tubes& out, const Vector3& at, float width) {
    const float half = width * 0.95f, thick = 0.012f;
    out.box(at + Vector3(0.0f, thick * 0.5f, 0.0f), {half, 0.0f, 0.0f}, {0.0f, thick * 0.5f, 0.0f}, {0.0f, 0.0f, half});
    for (const float x : {-1.0f, 1.0f})
        for (const float z : {-1.0f, 1.0f}) out.turned(at + Vector3(x * half * 0.82f, thick, z * half * 0.82f), Vector3::UNIT_Y, {{0.0f, 0.014f}, {0.012f, 0.014f}}, 6, true);
}

/// Le contour d'un cadre, ou d'une arche ouverte en bas, ses angles arrondis de `rounded` (0 à 1). `bay` : une travée ;
/// une courbe a un point par travée, pour que ses membrures la suivent vraiment.
std::vector<Vector3> gate(float width, float low, float high, float rounded, bool closed, float bay) {
    const float half = width * 0.5f, radius = std::clamp(rounded, 0.0f, 1.0f) * std::min(half, closed ? (high - low) * 0.5f : high - low);
    std::vector<Vector3> path;
    const auto corner = [&](float x, float y, float from) {
        if (radius < 0.05f) { path.emplace_back(x, y, 0.0f); return; }
        const float cx = x - std::copysign(radius, x), cy = y - std::copysign(radius, y - (low + high) * 0.5f);
        const int steps = std::max(4, static_cast<int>(std::lround(radius * kPi * 0.5f / bay)));
        for (int i = 0; i <= steps; ++i) {
            const float a = from + kPi * 0.5f * static_cast<float>(i) / static_cast<float>(steps);
            const Vector3 at(cx + radius * std::cos(a), cy + radius * std::sin(a), 0.0f);
            if (path.empty() || path.back().distance(at) > 1e-3f) path.push_back(at);
        }
    };
    if (!closed && high - low - radius > 1e-3f) path.emplace_back(half, low, 0.0f);
    corner(half, high, 0.0f);
    corner(-half, high, kPi * 0.5f);
    if (closed) {
        corner(-half, low, kPi);
        corner(half, low, kPi * 1.5f);
        if (path.front().distance(path.back()) < 1e-3f) path.pop_back();
    } else if (high - low - radius > 1e-3f) path.emplace_back(-half, low, 0.0f);
    return path;
}
std::vector<Vector3> arc(float radius, float degrees, bool& closed, float bay) {
    closed = degrees > 359.5f;
    const float whole = degrees * kPi / 180.0f;
    const int steps = std::max(closed ? 12 : 2, static_cast<int>(std::lround(radius * whole / bay)) / 2 * 2);
    std::vector<Vector3> path;
    // L'ouverture d'un arc est tournée vers l'arrière.
    for (int i = 0; i < steps + (closed ? 0 : 1); ++i) {
        const float a = kPi * 0.5f - whole * 0.5f + whole * static_cast<float>(i) / static_cast<float>(steps);
        path.emplace_back(radius * std::cos(a), 0.0f, radius * std::sin(a));
    }
    return path;
}

} // namespace

TrussNode::TrussNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("shape", "Shape", "bridge", {"bridge", "arch", "circle", "mast", "grid", "frame"})
        .choice("section", "Section", "square", {"square", "triangle", "ladder"}, "How many tubes: four, three or two")
        .number("length", "Length", 8.0f, 0.5f, 60.0f, "Metres. Of a circle: its diameter")
        .number("height", "Height", 5.0f, 0.5f, 20.0f, "Metres, for an arch, a mast or a frame")
        .number("depth", "Depth", 6.0f, 0.5f, 40.0f, "Metres, from the front of a grid to its back")
        .count("inner", "Inner trusses", 1, 0, 12, "Those that cross a grid from front to back")
        .number("width", "Truss width", 0.29f, 0.10f, 1.0f, "Metres. 0.29 is the most common")
        .number("bend", "Bend", 0.0f, -1.0f, 1.0f, "Raises the middle of a bridge, or hollows it. Rounds the corners of an arch or a frame")
        .number("arc", "Part of circle", 360.0f, 20.0f, 360.0f, "Degrees. Below 360, the circle is open at the back")
        .number("roll", "Roll", 0.0f, -180.0f, 180.0f, "Turns the truss on itself, in degrees: a triangle with its point down")
        .choice("finish", "Finish", "aluminium", {"aluminium", "black"})
        .toggle("plates", "Base plates", true, "Steel plates under a mast and an arch")
        .place("position", Ogre::Vector3::ZERO)
        .place("rotation", Ogre::Vector3::ZERO)
        .toggle("shadow", "Shadow", true);
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    if (!mScene) return;
    static int sCount = 0;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    mNode->setScale(Ogre::Vector3(light::kMetre));
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/TrussMatter");
    mDrawn = std::make_unique<Drawable>("Truss_" + std::to_string(++sCount));
    mDrawn->setMaterial(mMatter->get());
    mNode->attachObject(mDrawn.get());
}

TrussNode::~TrussNode() { cleanup(); }

TrussNode::Asked TrussNode::asked() const {
    Asked out;
    out.shape = mSpec.getParam("shape")->stringVal;
    out.section = mSpec.getParam("section")->stringVal;
    const float width = std::clamp(valueOf(*this, "width"), 0.05f, 2.0f);
    const auto metres = [&](const char* name) { return std::clamp(valueOf(*this, name), width * 1.5f, 100.0f); };
    out.sizes = {metres("length"), metres("height"), metres("depth"), width, std::clamp(valueOf(*this, "bend"), -1.0f, 1.0f), std::clamp(valueOf(*this, "arc"), 10.0f, 360.0f), valueOf(*this, "roll"), 0.0f};
    out.inner = std::clamp(mSpec.getParam("inner")->intVal, 0, 12);
    out.plates = mSpec.getParam("plates")->boolVal;
    // Ce dont la forme ne se sert pas ne refait pas le maillage.
    const auto& shape = out.shape;
    if (shape == "mast") out.sizes[0] = 0.0f;
    if (shape != "arch" && shape != "mast" && shape != "frame") out.sizes[1] = 0.0f;
    if (shape != "grid") { out.sizes[2] = 0.0f; out.inner = 0; }
    if (shape != "bridge" && shape != "arch" && shape != "frame") out.sizes[4] = 0.0f;
    if (shape != "circle") out.sizes[5] = 0.0f;
    if (shape != "mast" && shape != "arch") out.plates = false;
    return out;
}

void TrussNode::hideUseless(const std::string& shape) {
    const auto keep = [this](const char* name, bool useful) { mSpec.getParam(name)->hidden = !useful; };
    keep("length", shape != "mast");
    keep("height", shape == "arch" || shape == "mast" || shape == "frame");
    keep("depth", shape == "grid");
    keep("inner", shape == "grid");
    keep("bend", shape == "bridge" || shape == "arch" || shape == "frame");
    keep("arc", shape == "circle");
    keep("plates", shape == "mast" || shape == "arch");
}

void TrussNode::build(const Asked& what) {
    const auto& shape = what.shape;
    const float length = what.sizes[0], height = what.sizes[1], depth = what.sizes[2], width = what.sizes[3], bend = what.sizes[4];
    const auto gauge = gaugeOf(what.section, width, what.sizes[6]);
    Tubes tubes;
    if (shape == "arch") {
        const float foot = what.plates ? 0.012f : 0.0f, axis = length - width;
        truss(tubes, gate(axis, foot, height - width * 0.5f, std::max(bend, 0.0f), false, gauge.bay), false, Vector3::UNIT_Z, gauge);
        if (what.plates)
            for (const float x : {-0.5f, 0.5f}) footing(tubes, {x * axis, 0.0f, 0.0f}, width);
    } else if (shape == "frame") {
        truss(tubes, gate(length - width, (width - height) * 0.5f, (height - width) * 0.5f, std::max(bend, 0.0f), true, gauge.bay), true, Vector3::UNIT_Z, gauge);
    } else if (shape == "circle") {
        bool closed = true;
        const auto path = arc((length - width) * 0.5f, what.sizes[5], closed, gauge.bay);
        truss(tubes, path, closed, Vector3::NEGATIVE_UNIT_Y, gauge);
    } else if (shape == "mast") {
        truss(tubes, {{0.0f, what.plates ? 0.012f : 0.0f, 0.0f}, {0.0f, height, 0.0f}}, false, Vector3::UNIT_Z, gauge);
        if (what.plates) footing(tubes, Vector3::ZERO, width);
    } else if (shape == "grid") {
        const float x = (length - width) * 0.5f, z = (depth - width) * 0.5f;
        truss(tubes, {{x, 0.0f, z}, {x, 0.0f, -z}, {-x, 0.0f, -z}, {-x, 0.0f, z}}, true, Vector3::UNIT_Y, gauge);
        for (int i = 1; i <= what.inner; ++i) {
            const float at = x * (2.0f * static_cast<float>(i) / static_cast<float>(what.inner + 1) - 1.0f), end = z - width * 0.5f;
            truss(tubes, {{at, 0.0f, end}, {at, 0.0f, -end}}, false, Vector3::UNIT_Y, gauge);
        }
    } else {
        std::vector<Vector3> path;
        // Une flèche en arc de cercle : `bend` = 1 donne un quart de la longueur.
        const float rise = bend * length * 0.25f;
        const int steps = std::abs(rise) < 0.01f ? 1 : std::max(6, static_cast<int>(std::lround(length / gauge.bay)));
        const float radius = steps > 1 ? (length * length * 0.25f + rise * rise) / (2.0f * std::abs(rise)) : 0.0f;
        const float open = steps > 1 ? 2.0f * std::atan2(2.0f * std::abs(rise), length) : 0.0f;
        for (int i = 0; i <= steps; ++i) {
            const float t = 2.0f * static_cast<float>(i) / static_cast<float>(steps) - 1.0f;
            path.push_back(steps == 1 ? Vector3(t * length * 0.5f, 0.0f, 0.0f)
                                      : Vector3(radius * std::sin(t * open), std::copysign(radius * (std::cos(t * open) - std::cos(open)), rise), 0.0f));
        }
        truss(tubes, path, false, Vector3::UNIT_Z, gauge);
    }

    mDrawn->clearParts();
    auto& part = mDrawn->addPart();
    part.vertices = std::make_unique<Ogre::VertexData>();
    part.vertices->vertexCount = static_cast<Ogre::uint32>(tubes.points.size());
    auto* declaration = part.vertices->vertexDeclaration;
    declaration->addElement(0, 0, Ogre::VET_FLOAT3, Ogre::VES_POSITION);
    declaration->addElement(0, 12, Ogre::VET_FLOAT3, Ogre::VES_NORMAL);
    declaration->addElement(0, 24, Ogre::VET_FLOAT2, Ogre::VES_TEXTURE_COORDINATES, 0);
    declaration->addElement(0, 32, Ogre::VET_FLOAT4, Ogre::VES_TEXTURE_COORDINATES, 1);
    auto& buffers = Ogre::HardwareBufferManager::getSingleton();
    const auto places = buffers.createVertexBuffer(sizeof(Tubes::Point), tubes.points.size(), Ogre::HBU_GPU_ONLY);
    places->writeData(0, places->getSizeInBytes(), tubes.points.data(), true);
    part.vertices->vertexBufferBinding->setBinding(0, places);
    part.indexes = std::make_unique<Ogre::IndexData>();
    part.indexes->indexCount = static_cast<Ogre::uint32>(tubes.indexes.size());
    part.indexes->indexBuffer = buffers.createIndexBuffer(Ogre::HardwareIndexBuffer::IT_32BIT, tubes.indexes.size(), Ogre::HBU_GPU_ONLY);
    part.indexes->indexBuffer->writeData(0, part.indexes->indexBuffer->getSizeInBytes(), tubes.indexes.data(), true);
    part.operation.vertexData = part.vertices.get();
    part.operation.indexData = part.indexes.get();
    part.operation.operationType = Ogre::RenderOperation::OT_TRIANGLE_LIST;
    part.operation.useIndexes = true;
    Ogre::AxisAlignedBox box;
    for (const auto& point : tubes.points) box.merge(Vector3(point.place));
    mDrawn->setBounds(box);
}

void TrussNode::update() {
    if (!mScene) return;
    const auto what = asked();
    if (what != mBuilt) {
        hideUseless(what.shape);
        build(what);
        mBuilt = what;
    }
    mNode->setPosition(placeAt(*this, "position"));
    const auto degrees = placeAt(*this, "rotation");
    mNode->setOrientation(Ogre::Quaternion(Ogre::Degree(degrees.y), Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Vector3::UNIT_X)
                          * Ogre::Quaternion(Ogre::Degree(degrees.z), Vector3::UNIT_Z));
    mMatter->wear(mSpec.getParam("finish")->stringVal == "black" ? "Stage/Black" : "Stage/Aluminium", "", 0.0f);
    // De loin, un tube ne couvre qu'une partie d'un point : il laisse voir le reste, et garde sa place dans la profondeur.
    if (auto* pass = mMatter->pass(); !pass->isTransparent()) pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
    mDrawn->setCastShadows(mSpec.getParam("shadow")->boolVal);
    show(mEnabled && mUserVisible);
}

void TrussNode::show(bool shown) { if (mDrawn) mDrawn->setVisible(shown); }
void TrussNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void TrussNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void TrussNode::cleanup() {
    if (!mScene) return;
    if (mDrawn) mDrawn->detachFromParent();
    mDrawn.reset();
    mMatter.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
