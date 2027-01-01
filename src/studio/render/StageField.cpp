#include "StageField.h"

#include "../../core/Engine.h"
#include "../../core/KeptGlState.h"

#include <OgreBitwise.h>
#include <OgreSceneManager.h>

#include <emmintrin.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <execution>
#include <functional>
#include <numeric>

namespace bbfx {

using Ogre::Vector3;

static constexpr float kPi = 3.14159265f;
static constexpr int kDataWidth = 1024;             // comme fieldAt() dans field.glsl
static constexpr int kSheetWide = 2048, kSheetHigh = 4096, kGoboRows = 1136;      // SHEET dans field.glsl
static constexpr int kMostSide = 500;               // cellules d'un tube, colonnes ou rangées d'un panneau : l'image tient sur la planche

const std::vector<std::string>& StageField::goboNames() {
    static const std::vector<std::string> names = {
        "none", "dots", "bars", "grid", "foliage", "branches", "stained_glass", "shards", "star", "stars", "spiral", "triangles",
        "cloud", "lines", "rings", "rays", "honeycomb", "waves", "water", "crescent", "crosses", "cones", "petals", "window", "maze"};
    return names;
}

// ── Relevé des sources ──────────────────────────────────────────────────────

static float brightest(const Vector3& c) { return std::max({c.x, c.y, c.z, 0.0f}); }
static Vector3 positive(const Vector3& c) {
    const auto one = [](float x) { return std::isfinite(x) ? std::clamp(x, 0.0f, 1000.0f) : 0.0f; };
    return {one(c.x), one(c.y), one(c.z)};
}
static StageField::Vec4 four(const Vector3& v, float w) { return {v.x, v.y, v.z, w}; }
/// Deux axes unitaires perpendiculaires à `way`, le second au plus près de `up`.
static void frame(const Vector3& way, const Vector3& up, Vector3& right, Vector3& high) {
    high = up - way * up.dotProduct(way);
    if (high.squaredLength() < 1e-6f) high = way.perpendicular();
    high.normalise();
    right = high.crossProduct(way);
}

bool StageField::gather(Ogre::SceneManager& scene) {
    const auto began = std::chrono::steady_clock::now();
    mFixed.clear();
    mBounds.clear();
    mCasters.clear();
    mPanelCells.clear();
    mLamps = 0;
    mCount = {};
    const auto* engine = Engine::instance();
    if (!engine) return false;
    auto& setting = Engine::instance()->settingOf(&scene);
    const auto& lights = setting.lights;
    if (lights.empty()) return false;

    // Un faisceau à prisme en vaut plusieurs ; sa lentille n'est montrée qu'une fois : sur la première image, les autres ont 0 facette.
    struct One { Vector3 place, way, right, up, light; const light::BeamSource* source; float facets; std::size_t order; };
    std::vector<One> beams;
    struct Many { const light::PanelSource* source; const Vector3* cells; };
    struct Rod { const light::TubeSource* source; const Vector3* cells; };
    std::vector<Many> panels;
    std::vector<Rod> tubes;
    const auto shines = [](const Vector3* cells, int count, float power) {
        return power > 0.0f && std::any_of(cells, cells + count, [power](const Vector3& c) { return brightest(c) * power > 1e-4f; });
    };
    for (const auto* output : lights) {
        if (!output || !output->shown) continue;
        const int known = static_cast<int>(output->cells.size());
        for (const auto& beam : output->beams) {
            const auto light = positive(beam.color);
            if (brightest(light) < 1e-4f || beam.way.squaredLength() < 1e-6f) continue;
            One one{beam.place, beam.way.normalisedCopy(), {}, {}, light, &beam, 1.0f, beams.size()};
            frame(one.way, beam.up, one.right, one.up);
            const int facets = std::clamp(beam.facets, 1, 16);
            if (facets == 1) { beams.push_back(one); continue; }
            const float open = std::tan(std::clamp(beam.facetSpread, 0.0f, 1.2f));
            for (int i = 0; i < facets; ++i) {
                const float turn = beam.facetTurn + 2.0f * kPi * static_cast<float>(i) / static_cast<float>(facets);
                One part = one;
                part.way = (one.way + (one.right * std::cos(turn) + one.up * std::sin(turn)) * open).normalisedCopy();
                frame(part.way, one.up, part.right, part.up);
                part.light = light / static_cast<float>(facets);
                part.facets = i == 0 ? static_cast<float>(facets) : 0.0f;
                beams.push_back(part);
            }
        }
        for (const auto& panel : output->panels) {
            const int count = panel.columns * panel.rows;
            if (panel.columns < 1 || panel.rows < 1 || panel.first < 0 || panel.first + count > known || !shines(output->cells.data() + panel.first, count, panel.power)) continue;
            if (panel.columns > kMostSide || panel.rows > kMostSide) ++mCount.refused;
            else panels.push_back({&panel, output->cells.data() + panel.first});
        }
        for (const auto& tube : output->tubes) {
            if (tube.cells < 1 || tube.first < 0 || tube.first + tube.cells > known || !shines(output->cells.data() + tube.first, tube.cells, tube.power)) continue;
            if (tube.cells > kMostSide) ++mCount.refused;
            else tubes.push_back({&tube, output->cells.data() + tube.first});
        }
    }
    // Les plus forts d'abord : la liste d'une case a une fin.
    std::stable_sort(beams.begin(), beams.end(), [](const One& a, const One& b) { return brightest(a.light) > brightest(b.light); });
    constexpr std::size_t kLamps = 4000;                    // un rang tient sur douze bits
    const auto keep = [this](auto& list, std::size_t most) {
        if (list.size() <= most) return;
        mCount.refused += static_cast<int>(list.size() - most);
        list.erase(list.begin() + static_cast<std::ptrdiff_t>(most), list.end());
    };
    keep(panels, 1000);
    keep(tubes, 1000);
    keep(beams, kLamps - panels.size() - tubes.size());
    setting.refusedLights = mCount.refused;
    if (beams.empty() && panels.empty() && tubes.empty()) return false;

    // Les ombres : une classe de force par doublement, puis l'ordre des appareils, pour qu'un éclat ne les fasse pas changer de main.
    // Un prisme n'en demande qu'une, pour toutes ses images.
    struct Wish { float strength; const void* source; std::size_t order; };
    std::vector<Wish> wishes;
    for (std::size_t i = 0; i < panels.size(); ++i)
        if (panels[i].source->shadow) {
            const int count = panels[i].source->columns * panels[i].source->rows;
            float sum = 0.0f;
            for (int c = 0; c < count; ++c) sum += brightest(panels[i].cells[c]);
            wishes.push_back({sum / static_cast<float>(count) * panels[i].source->power * 2.0f, panels[i].source, i});
        }
    for (const auto& beam : beams)
        if (beam.source->shadow && beam.facets > 0.0f) wishes.push_back({brightest(beam.light) * beam.facets, beam.source, panels.size() + beam.order});
    std::sort(wishes.begin(), wishes.end(), [](const Wish& a, const Wish& b) {
        const int one = std::ilogb(a.strength + 1e-6f), two = std::ilogb(b.strength + 1e-6f);
        return one != two ? one > two : a.order < b.order;
    });
    if (wishes.size() > kShadows) wishes.resize(kShadows);
    const auto slotOf = [&](const void* source) {
        const auto found = std::find_if(wishes.begin(), wishes.end(), [&](const Wish& w) { return w.source == source; });
        return found == wishes.end() ? -1 : static_cast<int>(found - wishes.begin());
    };
    mCasters.resize(wishes.size());

    gl::load();
    if (!mSheet.id()) drawSheet();
    const std::size_t lamps = beams.size() + panels.size() + tubes.size();
    mFixed.resize(lamps * 8);
    mBounds.resize(lamps);
    mFirstPanel = static_cast<int>(beams.size());

    for (std::size_t i = 0; i < beams.size(); ++i) {
        const auto& [place, way, right, up, light, source, facets, order] = beams[i];
        const float half = std::clamp(source->half, 0.006f, 1.35f), tangent = std::tan(half), lens = std::max(source->lens, 0.02f), gap = lens / tangent;
        const float reach = std::max(source->reach, 1.0f), blur = std::clamp(source->blur, 0.0f, 1.0f);
        const int slot = slotOf(source);
        const int gobo = source->gobo > 0 && source->gobo < static_cast<int>(goboNames().size()) ? source->gobo : 0;
        const float c = std::cos(source->goboTurn), s = std::sin(source->goboTurn);
        const auto apex = place - way * gap;
        auto* at = &mFixed[i * 8];
        at[0] = four(apex, 0.0f);
        at[1] = four(way, std::cos(half));
        at[2] = four(light, reach);
        at[3] = {gap, std::clamp(source->softness + blur * (1.0f - source->softness), 0.02f, 1.0f), tangent, static_cast<float>(slot)};
        at[4] = four(right * c + up * s, static_cast<float>(gobo));
        at[5] = four(up * c - right * s, blur * 4.0f);
        at[6] = {std::max(source->air, 0.0f), lens, facets, lens + 60.0f * tangent};
        at[7] = {};
        mBounds[i] = {apex, way, std::sin(half), std::cos(half), gap, gap + reach * 0.96f, 0.0f, brightest(light), false};
        if (slot >= 0 && facets > 0.0f) {
            // Celle d'un prisme part du même verre, assez ouverte pour toutes ses images.
            const float open = std::min(half + (facets > 1.0f ? std::clamp(source->facetSpread, 0.0f, 1.2f) : 0.0f), 1.4f), back = lens / std::tan(open);
            const auto ahead = source->way.normalisedCopy();
            mCasters[static_cast<std::size_t>(slot)] = {place - ahead * back, ahead, up, 2.0f * open, back + 0.4f, back + reach};
        }
    }

    mShelfX = 0;
    mShelfY = kGoboRows;
    mShelfHigh = mDirtyEnd = mDirtyWide = 0;
    mDirtyTop = kSheetHigh;
    std::size_t rank = mFirstPanel;
    if (mTiles.size() < panels.size() + tubes.size()) mTiles.resize(panels.size() + tubes.size());
    for (std::size_t i = 0; i < panels.size(); ++i) {
        const auto& panel = *panels[i].source;
        // Une seule rangée, ou une seule colonne, n'a qu'un pas.
        const float step = std::max(panel.across, panel.downStep) > 1e-3f ? std::max(panel.across, panel.downStep) : 0.1f, wideStep = panel.across > 1e-3f ? panel.across : step,
                    highStep = panel.downStep > 1e-3f ? panel.downStep : step;
        const float across = panel.columns == 1 && panel.rows > 1 ? highStep : wideStep, down = panel.rows > 1 ? highStep : across;
        const float cell = std::sqrt(across * down), half = std::clamp(panel.half, 0.006f, 1.35f), tangent = std::tan(half), lens = std::max(panel.lens, 0.01f);
        const float wide = 0.5f * std::hypot(across * static_cast<float>(panel.columns - 1), down * static_cast<float>(panel.rows - 1)) + lens, gap = wide / tangent;
        const float reach = std::max(panel.reach, 1.0f);
        if (!layTiles(i, panels[i].cells, panel.columns, panel.rows, false, panel.power, across / cell)) { ++mCount.refused; continue; }
        const auto way = panel.way.normalisedCopy(), right = panel.right.normalisedCopy(), low = panel.down.normalisedCopy(), apex = panel.place - way * gap;
        const int slot = slotOf(&panel), first = static_cast<int>(mFixed.size());
        const auto& tiles = mTiles[i];
        auto* at = &mFixed[rank * 8];
        at[0] = four(apex, 1.0f);
        at[1] = four(way, std::cos(half));
        at[2] = {std::max(panel.air, 0.0f), lens / cell, tangent / cell, reach};
        at[3] = {gap, static_cast<float>(panel.columns), static_cast<float>(panel.rows), static_cast<float>(slot)};
        at[4] = four(right / across, 0.5f * static_cast<float>(panel.columns - 1) - panel.place.dotProduct(right) / across);
        at[5] = four(low / down, 0.5f * static_cast<float>(panel.rows - 1) - panel.place.dotProduct(low) / down);
        at[6] = {static_cast<float>(tiles.x[0]), static_cast<float>(tiles.x[1]), static_cast<float>(tiles.x[2]), static_cast<float>(tiles.x[3])};
        at[7] = {static_cast<float>(tiles.x[4]), static_cast<float>(tiles.x[5]), static_cast<float>(tiles.y), static_cast<float>(first)};
        mBounds[rank] = {apex, way, std::sin(half), std::cos(half), gap, gap + reach * 0.96f, 0.0f, tiles.force, false};
        if (slot >= 0) mCasters[static_cast<std::size_t>(slot)] = {apex, way, -low, 2.0f * half, gap + 0.4f, gap + reach};
        for (const auto& c : tiles.shown) mFixed.push_back(four(c * tiles.force, tiles.force));
        mPanelCells.push_back(panel.columns * panel.rows);
        mCount.cells += panel.columns * panel.rows;
        ++rank;
    }
    mFirstTube = static_cast<int>(rank);
    for (std::size_t i = 0; i < tubes.size(); ++i) {
        const auto& tube = *tubes[i].source;
        const std::size_t tile = panels.size() + i;
        const auto path = tube.to - tube.from;
        const float size = std::max(path.length(), 0.01f), reach = std::max(tube.reach, 1.0f), radius = std::max(tube.radius, 0.02f);
        if (!layTiles(tile, tubes[i].cells, tube.cells, 1, true, tube.power, 1.0f)) { ++mCount.refused; continue; }
        const bool faces = tube.facing.squaredLength() > 1e-6f;
        const int first = static_cast<int>(mFixed.size());
        const auto& tiles = mTiles[tile];
        auto* at = &mFixed[rank * 8];
        at[0] = four(tube.from, -1.0f / (reach * reach));
        at[1] = four(path / size, size);
        // De loin, un tube n'éclaire plus que de sa couleur moyenne (field_surface.glsl). Ce qu'il faut à chaque point éclairé
        // tient dans les quatre premières places : la carte les lit d'un coup.
        at[2] = four(std::accumulate(tiles.shown.begin(), tiles.shown.end(), Vector3(Vector3::ZERO)) * (tiles.force / static_cast<float>(tube.cells)), faces ? -radius : radius);
        at[3] = four(faces ? tube.facing.normalisedCopy() : Vector3::ZERO, faces ? 1.0f : 0.0f);
        at[4] = {std::max(tube.air, 0.0f), radius, reach, static_cast<float>(tube.cells)};
        at[5] = {};
        at[6] = {static_cast<float>(tiles.x[0]), static_cast<float>(tiles.x[1]), static_cast<float>(tiles.x[2]), static_cast<float>(tiles.x[3])};
        at[7] = {static_cast<float>(tiles.x[4]), static_cast<float>(tiles.x[5]), static_cast<float>(tiles.y), static_cast<float>(first)};
        mBounds[rank] = {tube.from, path / size, 0.0f, 1.0f, 0.0f, size, reach * 0.96f, tiles.force, true};
        for (const auto& c : tiles.shown) mFixed.push_back(four(c * tiles.force, tiles.force));
        mCount.cells += tube.cells;
        ++rank;
    }
    sendTiles();
    setting.refusedLights = mCount.refused;
    mBounds.resize(rank);
    mLamps = static_cast<int>(rank);
    mShadowAt = static_cast<int>(mFixed.size());
    mFixed.resize(mFixed.size() + mCasters.size() * 4);
    mCount.beams = mFirstPanel;
    mCount.panels = mFirstTube - mFirstPanel;
    mCount.tubes = mLamps - mFirstTube;
    mCount.shadows = static_cast<int>(mCasters.size());
    mCount.milliseconds = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - began).count();
    return mLamps > 0;
}

void StageField::castBy(std::size_t rank, const Ogre::Matrix4& toSheet) {
    for (int row = 0; row < 4; ++row)
        mFixed[static_cast<std::size_t>(mShadowAt) + rank * 4 + static_cast<std::size_t>(row)] =
            {static_cast<float>(toSheet[row][0]), static_cast<float>(toSheet[row][1]), static_cast<float>(toSheet[row][2]), static_cast<float>(toSheet[row][3])};
}

StageField::Vec4 StageField::getField(bool tallSheet) const {
    return {static_cast<float>(mLamps), 0.0f, tallSheet ? 0.5f : 1.0f, static_cast<float>(mShadowAt)};
}

// ── L'image d'un panneau, à six flous ───────────────────────────────────────

/// Le disque d'une cellule, deux points de rayon, posé à `shift` d'un point de la grille ; la somme vaut 1.
static std::array<float, 25> discOf(float shift, bool line, bool exact) {
    std::array<float, 25> disc{};
    float sum = 0.0f;
    const int fine = exact ? 1 : 4;
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 5; ++x) {
            if (line && y != 2) continue;
            float part = 0.0f;
            for (int j = 0; j < fine; ++j)
                for (int i = 0; i < fine; ++i) {
                    const float dx = static_cast<float>(x - 2) - shift + (static_cast<float>(i) + 0.5f) / static_cast<float>(fine) - 0.5f;
                    const float dy = line ? 0.0f : static_cast<float>(y - 2) - shift + (static_cast<float>(j) + 0.5f) / static_cast<float>(fine) - 0.5f;
                    part += std::sqrt(std::max(1.0f - (dx * dx + dy * dy) * 0.25f, 0.0f));
                }
            sum += disc[static_cast<std::size_t>(y * 5 + x)] = part;
        }
    for (float& part : disc) part /= sum;
    return disc;
}

/// Onze chiffres binaires : le dernier chiffre d'une division ne fait pas refaire l'image.
static Vector3 rounded(const Vector3& v) {
    const auto one = [](float x) { const float c = x * 8193.0f; return c - (c - x); };
    return {one(v.x), one(v.y), one(v.z)};
}

/// Le même disque posé n'importe où : dans une grille aux deux pas différents, une cellule tombe entre les points.
static void layDisc(std::vector<Vector3>& picture, int width, int left, int room, int high, float x, float y, const Vector3& light) {
    const int fromX = static_cast<int>(std::floor(x)) - 1, fromY = static_cast<int>(std::floor(y)) - 1;
    std::array<float, 16> disc{};
    float sum = 0.0f;
    for (int i = 0; i < 16; ++i) {
        const float dx = static_cast<float>(fromX + i % 4) - x, dy = static_cast<float>(fromY + i / 4) - y;
        sum += disc[static_cast<std::size_t>(i)] = std::sqrt(std::max(1.0f - (dx * dx + dy * dy) * 0.25f, 0.0f));
    }
    for (int i = 0; i < 16; ++i) {
        const int px = fromX + i % 4, py = fromY + i / 4;
        if (px >= 0 && px < room && py >= 0 && py < high) picture[static_cast<std::size_t>(py * width + left + px)] += light * (disc[static_cast<std::size_t>(i)] / sum);
    }
}

bool StageField::layTiles(std::size_t rank, const Vector3* cells, int columns, int rows, bool line, float power, float stretch) {
    // `stretch` : la largeur d'une cellule rapportée au pas moyen ; sa hauteur est l'inverse. L'image se compte en pas moyens.
    const bool uneven = std::abs(stretch - 1.0f) > 1e-3f;
    const auto widthOf = [](int count, int level, float step) { return static_cast<int>(std::ceil(static_cast<float>(count - 1) * step / (0.5f * static_cast<float>(1 << level)) - 1e-3f)) + 8; };
    const float wideStep = uneven ? stretch : 1.0f, highStep = uneven ? 1.0f / stretch : 1.0f;
    int width = 0;
    std::array<int, 6> x{};
    for (int level = 0; level < 6; ++level) { x[static_cast<std::size_t>(level)] = width; width += widthOf(columns, level, wideStep); }
    const int height = line ? 1 : widthOf(rows, 0, highStep);
    if (width > kSheetWide) return false;
    if (mShelfX + width > kSheetWide) { mShelfX = 0; mShelfY += mShelfHigh; mShelfHigh = 0; }
    if (mShelfY + height > kSheetHigh) return false;
    const int left = mShelfX, top = mShelfY;
    mShelfX += width;
    mShelfHigh = std::max(mShelfHigh, height);

    auto& tiles = mTiles[rank];
    const std::size_t count = static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows);
    for (int& one : x) one += left;
    // L'image à part de sa force : tant que toutes les cellules montent ou baissent ensemble, elle ne se refait pas.
    mWork.resize(count);
    tiles.force = 1e-6f;
    for (std::size_t i = 0; i < count; ++i) {
        mWork[i] = positive(cells[i] * power);
        tiles.force = std::max(tiles.force, brightest(mWork[i]));
    }
    for (auto& cell : mWork) cell = rounded(cell / tiles.force);
    if (tiles.x == x && tiles.y == top && tiles.columns == columns && tiles.rows == rows && tiles.width == width && tiles.height == height && tiles.stretch == wideStep) {
        if (tiles.shown == mWork) return true;
    } else for (std::size_t i = rank + 1; i < mTiles.size(); ++i) mTiles[i].width = 0;      // une autre disposition : celle-ci recouvre peut-être les suivantes
    tiles.x = x;
    tiles.y = top;
    tiles.columns = columns;
    tiles.rows = rows;
    tiles.width = width;
    tiles.height = height;
    tiles.stretch = wideStep;
    tiles.shown = mWork;

    static const auto kExact = [] { return std::array{discOf(0.0f, false, true), discOf(0.0f, true, true)}; }();
    static const auto kSoft = [] {
        std::array<std::array<std::array<float, 25>, 6>, 2> all{};
        for (int level = 1; level < 6; ++level)
            for (int flat = 0; flat < 2; ++flat)
                all[static_cast<std::size_t>(flat)][static_cast<std::size_t>(level)] = discOf(level < 2 ? 0.0f : 0.5f - 0.5f / static_cast<float>(1 << (level - 1)), flat == 1, false);
        return all;
    }();
    auto& picture = mPicture;
    picture.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Vector3::ZERO);
    // Un tube : la même image, toutes ses cellules à 1. La couleur vue en un point est le rapport des deux, juste jusqu'à ses bouts.
    mFilled.assign(picture.size(), 1.0f);
    if (line) std::fill(mFilled.begin(), mFilled.end(), 0.0f);
    int across = columns, down = rows;                      // de l'image de plus en plus petite
    for (int level = 0; level < 6; ++level) {
        if (level >= 2) {
            // Quatre cellules, ou deux d'un tube, en font une.
            const int fewer = (across + 1) / 2, lower = line ? 1 : (down + 1) / 2;
            mFewer.assign(static_cast<std::size_t>(fewer) * static_cast<std::size_t>(lower), Vector3::ZERO);
            for (int j = 0; j < down; ++j)
                for (int i = 0; i < across; ++i)
                    mFewer[static_cast<std::size_t>((line ? 0 : j / 2) * fewer + i / 2)] += mWork[static_cast<std::size_t>(j * across + i)];
            mWork.swap(mFewer);
            across = fewer;
            down = lower;
        }
        const auto& disc = level == 0 ? kExact[line ? 1 : 0] : kSoft[line ? 1 : 0][static_cast<std::size_t>(level)];
        const int each = level == 0 ? 2 : 1, room = widthOf(columns, level, wideStep), from = x[static_cast<std::size_t>(level)] - left, high = line ? 1 : widthOf(rows, level, highStep);
        const float size = 0.5f * static_cast<float>(1 << level), share = 1.0f / (line ? size : size * size);
        for (int j = 0; j < down; ++j)
            for (int i = 0; i < across; ++i) {
                const auto light = mWork[static_cast<std::size_t>(j * across + i)] * share;
                if (!line && light.x + light.y + light.z <= 0.0f) continue;
                const int merged = level < 2 ? 1 : 1 << (level - 1);
                const float filled = line ? static_cast<float>(std::min(merged, columns - i * merged)) * share : 0.0f;
                if (uneven) {
                    const auto place = [&](int rankOf, float step) { return (static_cast<float>(rankOf * merged) + 0.5f * static_cast<float>(merged - 1)) * step / size + 3.0f; };
                    layDisc(picture, width, from, room, high, place(i, wideStep), place(j, highStep), light);
                    continue;
                }
                for (int v = line ? 2 : 0; v < (line ? 3 : 5); ++v) {
                    const int py = line ? 0 : j * each + 3 + v - 2;
                    if (py < 0 || py >= high) continue;
                    for (int u = 0; u < 5; ++u) {
                        const int px = i * each + 3 + u - 2;
                        if (px < 0 || px >= room) continue;
                        const auto at = static_cast<std::size_t>(py * width + from + px);
                        picture[at] += light * disc[static_cast<std::size_t>(v * 5 + u)];
                        if (line) mFilled[at] += filled * disc[static_cast<std::size_t>(v * 5 + u)];
                    }
                }
            }
    }
    mSending.resize(std::max(mSending.size(), static_cast<std::size_t>(top + height - kGoboRows) * kSheetWide * 4));
    for (int row = 0; row < height; ++row) {
        auto* to = &mSending[(static_cast<std::size_t>(top + row - kGoboRows) * kSheetWide + static_cast<std::size_t>(left)) * 4];
        const auto first = static_cast<std::size_t>(row) * static_cast<std::size_t>(width);
        for (std::size_t i = first; i < first + static_cast<std::size_t>(width); ++i)
            for (const float one : {static_cast<float>(picture[i].x), static_cast<float>(picture[i].y), static_cast<float>(picture[i].z), mFilled[i]}) *to++ = Ogre::Bitwise::floatToHalf(one);
    }
    mDirtyTop = std::min(mDirtyTop, top);
    mDirtyEnd = std::max(mDirtyEnd, top + height);
    mDirtyWide = std::max(mDirtyWide, left + width);
    return true;
}

/// Ce qui a changé part en une fois, par bandes de moins de deux mégaoctets.
void StageField::sendTiles() {
    if (mDirtyEnd <= mDirtyTop) return;
    glBindTexture(GL_TEXTURE_2D, mSheet.id());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, kSheetWide);
    for (int row = mDirtyTop; row < mDirtyEnd; row += 128)
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, row, mDirtyWide, std::min(128, mDirtyEnd - row), GL_RGBA, GL_HALF_FLOAT, &mSending[static_cast<std::size_t>(row - kGoboRows) * kSheetWide * 4]);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}

void StageField::drawSheet() {
    mTiles.clear();
    mSheet.ensure(kSheetWide, kSheetHigh, GL_RGBA16F);
    gl::drawInto(mSheet);
    glViewport(0, 0, kSheetWide, kGoboRows);
    if (mGobos.use()) gl::drawScreen();
    makeDust();
}

/// Un grain doux qui se répète sans bord : ce que l'air a d'irrégulier.
void StageField::makeDust() {
    if (mDust) return;
    constexpr int kSize = 32;
    const auto chance = [](int x, int y, int z, int turn) {
        std::uint32_t h = static_cast<std::uint32_t>(((x % turn + turn) % turn) * 73856093 ^ ((y % turn + turn) % turn) * 19349663 ^ ((z % turn + turn) % turn) * 83492791 ^ turn * 2654435);
        h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
        return static_cast<float>(h & 0xffffu) / 65535.0f;
    };
    const auto noise = [&](float x, float y, float z, int turn) {
        const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y)), iz = static_cast<int>(std::floor(z));
        const auto ease = [](float f) { return f * f * (3.0f - 2.0f * f); };
        const float fx = ease(x - static_cast<float>(ix)), fy = ease(y - static_cast<float>(iy)), fz = ease(z - static_cast<float>(iz));
        float sum = 0.0f;
        for (int k = 0; k < 8; ++k)
            sum += chance(ix + (k & 1), iy + (k >> 1 & 1), iz + (k >> 2), turn) * ((k & 1) ? fx : 1.0f - fx) * ((k >> 1 & 1) ? fy : 1.0f - fy) * ((k >> 2) ? fz : 1.0f - fz);
        return sum;
    };
    std::vector<unsigned char> grain(kSize * kSize * kSize);
    std::size_t at = 0;
    for (int z = 0; z < kSize; ++z)
        for (int y = 0; y < kSize; ++y)
            for (int x = 0; x < kSize; ++x) {
                const auto part = [&](int turn) { const float s = static_cast<float>(turn) / kSize; return noise(static_cast<float>(x) * s, static_cast<float>(y) * s, static_cast<float>(z) * s, turn); };
                const float v = 0.6f * part(4) + 0.4f * part(8);
                grain[at++] = static_cast<unsigned char>(std::clamp((v - 0.5f) * 1.7f + 0.5f, 0.0f, 1.0f) * 255.0f);
            }
    glGenTextures(1, &mDust);
    glBindTexture(GL_TEXTURE_3D, mDust);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexImage3D(GL_TEXTURE_3D, 0, GL_R8, kSize, kSize, kSize, 0, GL_RED, GL_UNSIGNED_BYTE, grain.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    for (const GLenum edge : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_3D, edge, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_3D, 0);
}

// ── Les cases d'une vue ─────────────────────────────────────────────────────

/// Directions des cases et rayons des coquilles : les mêmes pour tous les blocs.
void StageField::cutView(const Vector3& eye, const Ogre::Matrix4& viewProj) {
    const auto back = viewProj.inverse();
    std::array<Vector3, (kColumns + 1) * (kRows + 1)> ways;
    for (int y = 0; y <= kRows; ++y)
        for (int x = 0; x <= kColumns; ++x) {
            const Ogre::Vector4 p = back * Ogre::Vector4(2.0f * static_cast<float>(x) / kColumns - 1.0f, 2.0f * static_cast<float>(y) / kRows - 1.0f, 0.5f, 1.0f);
            // Sans diviser : dans un reflet, le plan proche est penché et ce point peut être au-delà de l'infini.
            ways[static_cast<std::size_t>(y * (kColumns + 1) + x)] = (Vector3(p.x, p.y, p.z) - eye * p.w).normalisedCopy();
        }
    for (int y = 0; y < kRows; ++y)
        for (int x = 0; x < kColumns; ++x) {
            const auto* way = &ways[static_cast<std::size_t>(y * (kColumns + 1) + x)];
            const auto middle = (way[0] + way[1] + way[kColumns + 1] + way[kColumns + 2]).normalisedCopy();
            // La case déborde un peu sur ses voisines (kMelt) : son angle aussi.
            const float corner = std::min({middle.dotProduct(way[0]), middle.dotProduct(way[1]), middle.dotProduct(way[kColumns + 1]), middle.dotProduct(way[kColumns + 2])});
            const float opens = (1.0f + kMelt) * std::sqrt(std::max(1.0f / (corner * corner) - 1.0f, 0.0f));
            mView.middles[static_cast<std::size_t>(y * kColumns + x)] = four(middle, 1.0f / std::sqrt(1.0f + opens * opens));
        }
    // Coquilles autour de l'œil, chacune plus épaisse que la précédente dans le même rapport.
    const float grows = std::pow(kFarthest / kNearest, 1.0f / static_cast<float>(kDepths - 2));
    mShells = 1.0f / std::log2(grows);
    mView.eye = eye;
    mView.radii[0] = 0.0f;
    for (int k = 1; k <= kDepths; ++k) mView.radii[static_cast<std::size_t>(k)] = kNearest * std::pow(grows, static_cast<float>(k - 1));
    mView.radii[kDepths] = 20000.0f;

    // Les lampes, quatre par quatre : panneaux, tubes, puis faisceaux du plus fort au plus faible.
    const std::size_t lamps = static_cast<std::size_t>(mLamps), whole = (lamps + 3) & ~std::size_t{3};
    for (auto& line : mLines) line.assign(whole, 0.0f);
    for (std::size_t i = lamps; i < whole; ++i) mLines[kLow][i] = 1.0e30f;                          // jamais touchée
    mOrder.resize(lamps);
    std::iota(mOrder.begin(), mOrder.end(), std::uint16_t{0});
    std::rotate(mOrder.begin(), mOrder.begin() + mFirstPanel, mOrder.end());
    for (std::size_t i = 0; i < lamps; ++i) {
        const auto& b = mBounds[mOrder[i]];
        const float values[kLines] = {b.from.x, b.from.y, b.from.z, b.way.x, b.way.y, b.way.z, b.sine, b.cosine, b.low, b.high, b.reach, b.strength,
                                      12.0f / ((b.high - b.low) * (b.high - b.low))};
        for (std::size_t k = 0; k < kLines; ++k) mLines[k][i] = values[k];
    }
}

namespace {

struct Quad { __m128 x, y, z; };
/// Quatre distances au carré, et quatre longueurs le long de la lampe.
inline void across(const Quad& at, const Quad& from, const Quad& way, __m128& far2, __m128& along) {
    const __m128 dx = _mm_sub_ps(at.x, from.x), dy = _mm_sub_ps(at.y, from.y), dz = _mm_sub_ps(at.z, from.z);
    far2 = _mm_add_ps(_mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dy, dy)), _mm_mul_ps(dz, dz));
    along = _mm_add_ps(_mm_add_ps(_mm_mul_ps(dx, way.x), _mm_mul_ps(dy, way.y)), _mm_mul_ps(dz, way.z));
}
/// Sphères et segment : la distance au carré jusqu'à la ligne.
inline __m128 toLine(__m128 far2, __m128 along, __m128 low, __m128 high) {
    const __m128 held = _mm_min_ps(_mm_max_ps(along, low), high);
    return _mm_add_ps(_mm_sub_ps(far2, _mm_mul_ps(_mm_add_ps(held, held), along)), _mm_mul_ps(held, held));
}
inline __m128 inCone(__m128 far2, __m128 along, __m128 r, __m128 sine, __m128 cosine, __m128 low, __m128 high) {
    const __m128 side = _mm_sqrt_ps(_mm_max_ps(_mm_sub_ps(far2, _mm_mul_ps(along, along)), _mm_setzero_ps()));
    const __m128 out = _mm_sub_ps(_mm_mul_ps(side, cosine), _mm_mul_ps(along, sine));
    return _mm_and_ps(_mm_cmple_ps(out, r), _mm_and_ps(_mm_cmpge_ps(_mm_add_ps(along, r), low), _mm_cmple_ps(_mm_sub_ps(along, r), high)));
}

/// Une lampe relevée dans une case : sa force ici, puis son rang (la plus petite d'abord à force égale).
using Heard = std::uint64_t;
inline Heard heard(float strength, std::uint16_t name) {
    std::uint32_t bits;
    std::memcpy(&bits, &strength, sizeof(bits));
    return static_cast<Heard>(bits) << 32 | static_cast<std::uint32_t>(0xffffu - name);
}
inline float strengthOf(Heard one) {
    const auto bits = static_cast<std::uint32_t>(one >> 32);
    float strength;
    std::memcpy(&strength, &bits, sizeof(strength));
    return strength;
}
/// Ne garde que les plus fortes, en tête, et rend le renfort qui remplace les autres ; `rest` : la force de celles que la case
/// n'a pas pu relever.
float keepStrongest(Heard* names, int& count, int most, float rest) {
    if (count <= most) return 1.0f;
    std::nth_element(names, names + most, names + count, std::greater<>());
    float kept = 0.0f;
    for (int i = 0; i < count; ++i) (i < most ? kept : rest) += strengthOf(names[i]);
    count = most;
    return kept > 0.0f ? std::min(1.0f + rest / kept, 6.0f) : 1.0f;
}

/// Pour les tubes, dont la lumière dépend beaucoup de la distance et de l'angle : les plus forts, puis quelques autres pris à intervalles
/// réguliers parmi ceux qui restent. Chacun de ceux-là compte pour ses voisins, à sa vraie place. `weak` : le rang du premier d'entre eux.
float keepSome(Heard* names, int& count, int most, float beyond, int& weak) {
    weak = 0;
    if (count <= most) return 1.0f;
    const int picks = most * 2 / 5, strong = most - picks, others = count - strong;
    static thread_local std::vector<Heard> work;
    work.assign(names, names + count);
    std::nth_element(work.begin(), work.begin() + strong - 1, work.end(), std::greater<>());
    const Heard least = work[static_cast<std::size_t>(strong) - 1];
    work.clear();
    float rest = beyond, picked = 0.0f;
    for (int i = 0, first = 0, other = 0; i < count; ++i) {
        const Heard one = names[i];
        if (one >= least) { names[first++] = one; continue; }
        rest += strengthOf(one);
        const auto taken = static_cast<int>(work.size());
        if (taken < picks && other++ == (2 * taken + 1) * others / (2 * picks)) { picked += strengthOf(one); work.push_back(one); }
    }
    std::copy(work.begin(), work.end(), names + strong);
    count = strong + static_cast<int>(work.size());
    weak = strong;
    return picked > 0.0f ? std::min(rest / picked, 100.0f) : 1.0f;
}

} // namespace

void StageField::sortBlock(Block& block) const {
    constexpr int kAcross = kColumns / kBlockAcross, kDown = kRows / kBlockDown;
    alignas(16) std::array<float, kBlockCells> px, py, pz, pr;
    const int bx = block.rank % kAcross * kBlockAcross, by = block.rank / kAcross % kDown * kBlockDown, bz = block.rank / (kAcross * kDown) * kBlockDeep;
    Vector3 middle = Vector3::ZERO;
    const float melts = std::exp2(0.5f * kMelt / mShells);          // une coquille déborde aussi, vers l'œil et vers le fond
    for (int i = 0; i < kBlockCells; ++i) {
        const int x = bx + i % kBlockAcross, y = by + i / kBlockAcross % kBlockDown, z = bz + i / (kBlockAcross * kBlockDown);
        const float from = mView.radii[static_cast<std::size_t>(z)], to = mView.radii[static_cast<std::size_t>(z) + 1], half = 0.5f * (from + to);
        const auto& way = mView.middles[static_cast<std::size_t>(y * kColumns + x)];
        const auto at = mView.eye + Vector3(way[0], way[1], way[2]) * half;
        const auto c = static_cast<std::size_t>(i);
        px[c] = at.x; py[c] = at.y; pz[c] = at.z;
        const float inner = from / melts, outer = to * melts;
        pr[c] = std::sqrt(std::max(inner * inner + half * half - 2.0f * inner * half * way[3], outer * outer + half * half - 2.0f * outer * half * way[3]));
        middle += at;
    }
    middle /= static_cast<float>(kBlockCells);
    float wide = 0.0f;
    for (std::size_t c = 0; c < kBlockCells; ++c) wide = std::max(wide, middle.distance(Vector3(px[c], py[c], pz[c])) + pr[c]);

    // Panneaux, tubes, faisceaux : chaque sorte a sa place dans chaque case, aucune n'en chasse une autre.
    static thread_local std::vector<Heard> names(static_cast<std::size_t>(3 * kMost) * kBlockCells);
    const auto listOf = [](std::size_t cell, std::size_t kind) { return names.data() + (cell * 3 + kind) * static_cast<std::size_t>(kMost); };
    std::array<std::array<int, 3>, kBlockCells> counted{};
    std::array<std::array<float, 3>, kBlockCells> beyond{};     // la force de celles qui n'y tiennent plus
    const auto four = [this](Line line, std::size_t i) { return _mm_loadu_ps(&mLines[line][i]); };
    const auto same = [this](Line line, std::size_t i) { return _mm_set1_ps(mLines[line][i]); };
    const Quad centre{_mm_set1_ps(middle.x), _mm_set1_ps(middle.y), _mm_set1_ps(middle.z)};
    const __m128 whole = _mm_set1_ps(wide);
    const std::size_t lamps = mOrder.size(), firstTube = static_cast<std::size_t>(mFirstTube - mFirstPanel), firstBeam = static_cast<std::size_t>(mLamps - mFirstPanel);
    for (std::size_t group = 0; group < lamps; group += 4) {
        __m128 far2, along;
        across(centre, {four(kX, group), four(kY, group), four(kZ, group)}, {four(kWayX, group), four(kWayY, group), four(kWayZ, group)}, far2, along);
        const __m128 low = four(kLow, group), high = four(kHigh, group), sum = _mm_add_ps(whole, four(kReach, group));
        const int cones = _mm_movemask_ps(inCone(far2, along, whole, four(kSine, group), four(kCosine, group), low, high));
        const int rounds = _mm_movemask_ps(_mm_cmple_ps(toLine(far2, along, low, high), _mm_mul_ps(sum, sum)));
        for (std::size_t i = group; i < std::min(group + 4, lamps); ++i) {
            const bool tube = i >= firstTube && i < firstBeam;
            if (!((tube ? rounds : cones) >> (i - group) & 1)) continue;
            const std::size_t kind = i < firstTube ? 0 : tube ? 1 : 2;
            const Quad from{same(kX, i), same(kY, i), same(kZ, i)}, way{same(kWayX, i), same(kWayY, i), same(kWayZ, i)};
            const __m128 begins = same(kLow, i), ends = same(kHigh, i), sine = same(kSine, i), cosine = same(kCosine, i), reach = same(kReach, i), power = same(kStrength, i), fall = same(kFall, i);
            for (std::size_t c = 0; c < kBlockCells; c += 4) {
                const __m128 r = _mm_load_ps(&pr[c]);
                across({_mm_load_ps(&px[c]), _mm_load_ps(&py[c]), _mm_load_ps(&pz[c])}, from, way, far2, along);
                int hit;
                __m128 weakened;
                if (tube) {
                    // Un tube s'affaiblit depuis sa ligne ; une lampe, depuis sa lentille.
                    const __m128 d2 = _mm_max_ps(toLine(far2, along, begins, ends), _mm_setzero_ps()), wider = _mm_add_ps(r, reach);
                    hit = _mm_movemask_ps(_mm_cmple_ps(d2, _mm_mul_ps(wider, wider)));
                    // Et il s'éteint au bout de sa portée, comme dans field_surface.glsl.
                    const __m128 x2 = _mm_div_ps(d2, _mm_mul_ps(reach, reach)), edge = _mm_max_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_mul_ps(x2, x2)), _mm_set1_ps(1e-3f));
                    weakened = _mm_div_ps(_mm_add_ps(d2, _mm_set1_ps(25.0f)), _mm_mul_ps(edge, edge));
                } else {
                    hit = _mm_movemask_ps(inCone(far2, along, r, sine, cosine, begins, ends));
                    const __m128 past = _mm_sub_ps(_mm_min_ps(_mm_max_ps(along, begins), ends), begins);
                    weakened = _mm_add_ps(_mm_set1_ps(1.0f), _mm_mul_ps(_mm_mul_ps(past, past), fall));
                }
                if (!hit) continue;
                alignas(16) float strength[4];
                _mm_store_ps(strength, _mm_div_ps(power, weakened));
                for (std::size_t k = 0; k < 4; ++k) {
                    if (!(hit >> k & 1)) continue;
                    int& of = counted[c + k][kind];
                    if (of < kMost) listOf(c + k, kind)[of++] = heard(strength[k], mOrder[i]);
                    else beyond[c + k][kind] += strength[k];
                }
            }
        }
    }

    // La liste de chaque case, huit numéros par point.
    block.lists.clear();
    for (std::size_t c = 0; c < kBlockCells; ++c) {
        auto [panels, tubes, beams] = counted[c];
        auto* const own = listOf(c, 0);
        auto* const rods = listOf(c, 1);
        auto* const rays = listOf(c, 2);
        keepStrongest(own, panels, kPanels, 0.0f);              // l'image d'un panneau ne se remplace pas par celle d'un autre
        auto& cell = block.cells[c];
        cell.tubes = keepSome(rods, tubes, kTubes, beyond[c][1], cell.weak);
        cell.weak += panels;
        cell.beams = keepStrongest(rays, beams, kBeams, beyond[c][2]);
        cell.first = static_cast<int>(block.lists.size());
        cell.count = panels + tubes + beams;
        for (int n = 0; n < cell.count; ++n) {
            if (n % 8 == 0) block.lists.emplace_back();
            const auto one = n < panels ? own[n] : n < panels + tubes ? rods[n - panels] : rays[n - panels - tubes];
            const auto name = static_cast<float>(0xffffu - static_cast<std::uint32_t>(one & 0xffffu));
            block.lists.back()[static_cast<std::size_t>(n % 8 / 2)] += name * (n & 1 ? 4096.0f : 1.0f);
        }
    }
}

void StageField::lookFrom(const Vector3& eye, const Ogre::Matrix4& viewProj, float pixel) {
    if (!isLit()) return;
    const auto began = std::chrono::steady_clock::now();
    constexpr int kAcross = kColumns / kBlockAcross, kDown = kRows / kBlockDown, kBlocks = kAcross * kDown * (kDepths / kBlockDeep);
    constexpr std::size_t kAll = static_cast<std::size_t>(kColumns) * kRows * kDepths;
    static_assert(static_cast<std::size_t>(kBlocks) * kBlockCells == kAll);
    mPixel = pixel;
    cutView(eye, viewProj);
    if (mBlocks.empty()) {
        mBlocks.resize(kBlocks);
        for (int b = 0; b < kBlocks; ++b) mBlocks[static_cast<std::size_t>(b)].rank = b;
    }
    // Chaque bloc a ses propres listes : le résultat ne dépend pas du nombre de fils.
    std::for_each(std::execution::par, mBlocks.begin(), mBlocks.end(), [this](Block& block) { sortBlock(block); });

    // Une case par point, puis les listes, bout à bout.
    const std::size_t heads = mFixed.size();
    std::size_t end = heads + kAll, listed = 0;
    for (const auto& block : mBlocks) end += block.lists.size();
    const int rows = static_cast<int>((end + kDataWidth - 1) / kDataWidth);
    mWhole.resize(static_cast<std::size_t>(rows) * kDataWidth);
    std::copy(mFixed.begin(), mFixed.end(), mWhole.begin());
    end = heads + kAll;
    mCount.longest = 0;
    for (const auto& block : mBlocks) {
        const int bx = block.rank % kAcross * kBlockAcross, by = block.rank / kAcross % kDown * kBlockDown, bz = block.rank / (kAcross * kDown) * kBlockDeep;
        for (int i = 0; i < kBlockCells; ++i) {
            const auto& cell = block.cells[static_cast<std::size_t>(i)];
            const int x = bx + i % kBlockAcross, y = by + i / kBlockAcross % kBlockDown, z = bz + i / (kBlockAcross * kBlockDown);
            mWhole[heads + static_cast<std::size_t>((z * kRows + y) * kColumns + x)] =
                {static_cast<float>(end + static_cast<std::size_t>(cell.first)), static_cast<float>(cell.count + 4096 * cell.weak), cell.beams, cell.tubes};
            listed += static_cast<std::size_t>(cell.count);
            mCount.longest = std::max(mCount.longest, cell.count);
        }
        std::copy(block.lists.begin(), block.lists.end(), mWhole.begin() + static_cast<std::ptrdiff_t>(end));
        end += block.lists.size();
    }
    mCount.average = static_cast<float>(listed) / static_cast<float>(kAll);

    mTurn = (mTurn + 1) % mData.size();
    gl::load();
    gl::ActiveTexture(GL_TEXTURE0 + 14);
    auto& texture = mData[mTurn];
    if (!texture) glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (rows > mDataRows[mTurn]) {
        mDataRows[mTurn] = rows + rows / 2;
        ++mMade;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, kDataWidth, mDataRows[mTurn], 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kDataWidth, rows, GL_RGBA, GL_FLOAT, mWhole.data());
    gl::ActiveTexture(GL_TEXTURE0);
    mCount.milliseconds += std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - began).count();
}

void StageField::bind() const {
    if (!isLit()) return;
    for (const auto& [unit, texture] : {std::pair{14, mData[mTurn]}, std::pair{15, mSheet.id()}}) {
        gl::ActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
        gl::BindSampler(static_cast<GLuint>(unit), 0);
        glBindTexture(GL_TEXTURE_2D, texture);
    }
    gl::ActiveTexture(GL_TEXTURE0);
}

// ── Ce qui brille dans l'air ────────────────────────────────────────────────

namespace {

/// Mélange, faces cachées et profondeur, rendus comme OGRE les a laissés : il ne les réécrit pas s'il les croit inchangés.
class KeptBlend {
public:
    KeptBlend() {
        for (std::size_t i = 0; i < mAsked.size(); ++i) glGetIntegerv(kNames[i], &mAsked[i]);
        glEnable(GL_BLEND);
        gl::BlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
        gl::BlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
        glFrontFace(GL_CCW);
    }
    ~KeptBlend() {
        const auto of = [this](std::size_t i) { return static_cast<GLenum>(mAsked[i]); };
        gl::BlendFuncSeparate(of(0), of(1), of(2), of(3));
        gl::BlendEquationSeparate(of(4), of(5));
        glCullFace(of(6));
        glFrontFace(of(7));
        glDepthFunc(of(8));
        glDepthMask(static_cast<GLboolean>(mAsked[9]));
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
    }
    KeptBlend(const KeptBlend&) = delete;
    KeptBlend& operator=(const KeptBlend&) = delete;

private:
    static constexpr std::array<GLenum, 10> kNames = {GL_BLEND_SRC_RGB, GL_BLEND_DST_RGB, GL_BLEND_SRC_ALPHA, GL_BLEND_DST_ALPHA,
                                                     GL_BLEND_EQUATION_RGB, GL_BLEND_EQUATION_ALPHA, GL_CULL_FACE_MODE, GL_FRONT_FACE,
                                                     GL_DEPTH_FUNC, GL_DEPTH_WRITEMASK};
    std::array<GLint, 10> mAsked{};
};

void drawPoints(int count) {
    if (count > 0) glDrawArrays(GL_TRIANGLES, 0, count);
}

} // namespace

bool StageField::ready(gl::Program& program, const Picture& picture, GLuint depth, int width, int height, int first) const {
    if (!program.use()) return false;
    const auto w = static_cast<float>(width), h = static_cast<float>(height);
    program.read("depthTex", depth).set("drawn", Ogre::Vector4(w, h, 1.0f / w, 1.0f / h)).set("floorAt", picture.floor).set("firstLamp", first);
    return true;
}

void StageField::lightAir(const Picture& picture, float dust) {
    if (!isLit() || dust <= 0.0f) return;
    const KeptBlend kept;
    gl::drawNothing();
    const int panels = mFirstTube - mFirstPanel, tubes = mLamps - mFirstTube;
    const int width = std::max(1, picture.width / 2), height = std::max(1, picture.height / 2);
    auto& air = mAir.at(static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height));
    {
        // À demi-taille : seule la face du fond de chaque volume est dessinée, une fois par point, même vue de l'intérieur.
        // Un objet mince ne couvre qu'une partie d'un point : là seulement, l'air est aussi calculé jusqu'à lui. La profondeur
        // de `edges` écarte tous les autres points de ce second passage.
        mMade += air.split.ensure(width, height, GL_RG32F, 1, GL_NEAREST);
        mMade += air.edges.ensure(width, height, GL_DEPTH_COMPONENT16, 1, GL_NEAREST);
        for (auto* texture : {&air.before, &air.whole}) mMade += texture->ensure(width, height, GL_RGBA16F);
        const auto keepDepth = [](GLuint id) { gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, id, 0); };
        glDisable(GL_BLEND);
        gl::drawInto(air.split);
        keepDepth(air.edges.id());
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_ALWAYS);
        if (mSplit.use()) { mSplit.read("depthTex", picture.depth); gl::drawScreen(); }
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LESS);
        glEnable(GL_BLEND);
        glEnable(GL_CULL_FACE);
        glCullFace(picture.mirrored ? GL_BACK : GL_FRONT);
        for (const bool nearest : {true, false}) {
            gl::drawInto(nearest ? air.before : air.whole);
            const float dark[4] = {};
            gl::ClearBufferfv(GL_COLOR, 0, dark);
            const auto lit = [&](gl::Program& program, int first) {
                if (!ready(program, picture, air.split.id(), width, height, first)) return false;
                program.read("dustTex", mDust, GL_TEXTURE_3D).set("nearest", nearest ? 1.0f : 0.0f);
                return true;
            };
            if (mFirstPanel > 0 && lit(mBeam, 0)) drawPoints(mFirstPanel * 144);
            if (panels > 0 && lit(mPanel, mFirstPanel)) { mPanel.set("nearOnly", 0.0f); drawPoints(panels * 36); }
            if (tubes > 0 && lit(mTube, mFirstTube)) drawPoints(tubes * 36);
            keepDepth(0);
            glDisable(GL_DEPTH_TEST);
        }
    }
}

void StageField::shine(const Picture& picture, float dust) {
    if (!isLit()) return;
    const KeptBlend kept;
    gl::drawNothing();
    const int panels = mFirstTube - mFirstPanel, tubes = mLamps - mFirstTube;
    gl::drawInto(picture.texture, picture.width, picture.height);
    if (dust > 0.0f) {
        const auto& air = mAir.at(static_cast<std::uint32_t>(std::max(1, picture.width / 2)), static_cast<std::uint32_t>(std::max(1, picture.height / 2)));
        if (mLay.use()) { mLay.read("farTex", air.whole.id()).read("nearTex", air.before.id()).read("splitTex", air.split.id()).read("depthTex", picture.depth); gl::drawScreen(); }
        // Au ras des panneaux, chaque petit faisceau, en pleine taille.
        glEnable(GL_CULL_FACE);
        if (panels > 0 && ready(mPanelNear, picture, picture.depth, picture.width, picture.height, mFirstPanel)) { mPanelNear.read("dustTex", mDust, GL_TEXTURE_3D).set("nearOnly", 1.0f); drawPoints(panels * 36); }
        glDisable(GL_CULL_FACE);
    }

    // Ce qui brille sur les appareils, puis ce qu'ils éblouissent.
    if (tubes > 0 && ready(mRod, picture, picture.depth, picture.width, picture.height, mFirstTube)) drawPoints(tubes * 6);
    for (int dazzle = 0; dazzle < 3; ++dazzle) {
        if (!ready(mLens, picture, picture.depth, picture.width, picture.height, 0)) break;
        mLens.set("dazzle", dazzle).set("cells", 0);
        if (dazzle < 2) drawPoints(mFirstPanel * 6);
        for (int i = 0; i < panels; ++i) {
            const int cells = mPanelCells[static_cast<std::size_t>(i)];
            mLens.set("firstLamp", mFirstPanel + i).set("cells", cells);
            drawPoints(dazzle < 2 ? cells * 6 : 6);
        }
    }
}

void StageField::release() {
    for (auto& texture : mData) if (texture) glDeleteTextures(1, &texture);
    mData = {};
    mDataRows = {};
    if (mDust) glDeleteTextures(1, &mDust);
    mDust = 0;
    mSheet.release();
    mAir.clear();
    mTiles.clear();
    mLamps = 0;
    for (auto* program : {&mGobos, &mBeam, &mPanel, &mPanelNear, &mTube, &mSplit, &mLay, &mLens, &mRod}) program->release();
}

} // namespace bbfx
