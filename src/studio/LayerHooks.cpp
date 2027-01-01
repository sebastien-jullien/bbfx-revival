#include "LayerHooks.h"
#include "../core/Animator.h"
#include "../light/LightLayer.h"

#include <OgreImage.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <vector>

namespace bbfx {

/// Un parc d'appareils tous pareils, à la suite le long de X (ou de Y, ou de Z), les cellules tournées vers le public.
static std::vector<light::CellSite> rowOf(const sol::table& how) {
    const int lamps = how.get_or("lamps", 1), columns = how.get_or("columns", 1), rows = how.get_or("rows", 1), lines = how.get_or("lines", 1);
    const float cell = how.get_or("cell", 2.0f), gap = how.get_or("gap", 0.0f);
    const auto way = how.get_or<std::string>("way", "x");
    const Ogre::Vector3 centre(how.get_or("x", 0.0f), how.get_or("y", 0.0f), how.get_or("z", 0.0f));
    const Ogre::Vector3 next = way == "y" ? Ogre::Vector3(0.0f, static_cast<float>(rows) * cell + gap, 0.0f) : way == "z" ? Ogre::Vector3(0.0f, 0.0f, cell + gap) : Ogre::Vector3(static_cast<float>(columns) * cell + gap, 0.0f, 0.0f);
    const Ogre::Vector3 under(0.0f, -(static_cast<float>(rows) * cell + gap), 0.0f);
    const int across = std::max((lamps + lines - 1) / std::max(lines, 1), 1);
    std::vector<light::CellSite> sites;
    sites.reserve(static_cast<std::size_t>(lamps * columns * rows));
    for (int l = 0; l < lamps; ++l) {
        const Ogre::Vector3 at = centre + next * (static_cast<float>(l % across) - 0.5f * static_cast<float>(across - 1)) + under * (static_cast<float>(l / across) - 0.5f * static_cast<float>(lines - 1));
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < columns; ++c)
                sites.push_back({at + Ogre::Vector3((static_cast<float>(c) - 0.5f * static_cast<float>(columns - 1)) * cell, (0.5f * static_cast<float>(rows - 1) - static_cast<float>(r)) * cell, 0.0f),
                                 columns >= rows ? (columns > 1 ? static_cast<float>(c) / static_cast<float>(columns - 1) : 0.5f) : static_cast<float>(r) / static_cast<float>(rows - 1), l, lamps, r * columns + c, columns, rows});
    }
    return sites;
}

void addLayerHooks(sol::state& lua, sol::table& dbg) {
    // dbg.layer(nom, { lamps, columns, rows, lines, cell, gap, way, x, y, z, times, picture, colors }) : la clarté de chaque
    // cellule, ou ses trois couleurs ; `milliseconds` : le meilleur temps de `times` calculs ; `picture` : une planche PNG.
    dbg["layer"] = [&lua](const std::string& name, const sol::table& how) -> sol::optional<sol::table> {
        auto* layer = dynamic_cast<light::LightLayer*>(Animator::instance()->getRegisteredNode(name));
        if (!layer) return sol::nullopt;
        const auto sites = rowOf(how);
        std::vector<light::CellPaint> paint;
        double best = 1e9;
        for (int i = 0; i < std::max(how.get_or("times", 1), 1); ++i) {
            paint.assign(sites.size(), {});
            const auto start = std::chrono::steady_clock::now();
            layer->paint(sites, paint);
            best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        auto out = lua.create_table();
        out["milliseconds"] = best;
        out["count"] = sites.size();
        const bool colors = how.get_or("colors", false);
        double sum = 0.0;
        for (std::size_t i = 0; i < paint.size(); ++i) {
            const Ogre::Vector3 shown = paint[i].color * paint[i].level;
            const float most = std::max({shown.x, shown.y, shown.z});
            sum += most;
            if (how.get_or("quiet", false)) continue;
            if (colors) out.add(lua.create_table_with(1, shown.x, 2, shown.y, 3, shown.z));
            else out.add(most);
        }
        out["mean"] = sum / static_cast<double>(std::max<std::size_t>(paint.size(), 1));
        if (const auto file = how.get_or<std::string>("picture", ""); !file.empty()) {
            // Chaque cellule à sa place, en carrés de quelques points.
            const int size = std::max(how.get_or("dot", 8), 1);
            const float cell = how.get_or("cell", 2.0f);
            Ogre::Vector3 low(1e9f), high(-1e9f);
            for (const auto& site : sites) { low.makeFloor(site.place); high.makeCeil(site.place); }
            const int width = static_cast<int>(std::lround((high.x - low.x) / cell) + 1) * size, height = static_cast<int>(std::lround((high.y - low.y) / cell) + 1) * size;
            std::vector<std::uint8_t> points(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3, 24);
            for (std::size_t i = 0; i < sites.size(); ++i) {
                const int x = static_cast<int>(std::lround((sites[i].place.x - low.x) / cell * static_cast<float>(size))), y = static_cast<int>(std::lround((high.y - sites[i].place.y) / cell * static_cast<float>(size)));
                const Ogre::Vector3 shown = paint[i].color * paint[i].level * 255.0f;
                for (int b = 0; b < size - (size > 3); ++b)
                    for (int a = 0; a < size - (size > 3); ++a) {
                        if (x + a >= width || y + b >= height) continue;
                        auto* point = &points[(static_cast<std::size_t>(y + b) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x + a)) * 3];
                        for (int k = 0; k < 3; ++k) point[k] = static_cast<std::uint8_t>(std::clamp(shown[k], 0.0f, 255.0f));
                    }
            }
            Ogre::Image image;
            image.loadDynamicImage(points.data(), static_cast<Ogre::uint32>(width), static_cast<Ogre::uint32>(height), 1, Ogre::PF_BYTE_RGB);
            image.save(file);
        }
        return out;
    };
    // dbg.blends(tirages) : le plus grand écart entre le mélange d'une cellule et celui d'une suite, sur des couleurs au
    // hasard, dont des cellules noires et des forces au bord ; puis ce que la suite ne traite pas comme l'autre.
    dbg["blends"] = [](int draws) {
        std::uint32_t seed = 7;
        const auto chance = [&seed] { seed = seed * 1664525u + 1013904223u; return static_cast<float>(seed >> 8) / 16777216.0f; };
        const auto one = [&] {
            light::CellPaint cell{{chance() * 1.2f, chance() * 1.2f, chance() * 1.2f}, chance() * 1.5f};
            if (chance() < 0.2f) cell.level = 0.0f;
            if (chance() < 0.1f) cell.color = Ogre::Vector3::ZERO;
            return cell;
        };
        float worst = 0.0f;
        for (int i = 0; i < draws; ++i) {
            const int how = i % static_cast<int>(light::blendNames().size());
            const float strength = i % 5 == 0 ? 1.0f : i % 7 == 0 ? 0.0f : chance() * 1.2f - 0.1f;
            std::vector<light::CellPaint> above(17), below(17), alone;
            for (auto& cell : above) cell = one();
            for (auto& cell : below) cell = one();
            alone = below;
            light::blend(how, strength, above.data(), below.data(), below.size());
            for (std::size_t k = 0; k < alone.size(); ++k) {
                light::blend(how, strength, above[k], alone[k]);
                const Ogre::Vector3 gap = alone[k].color - below[k].color;
                worst = std::max({worst, std::abs(gap.x), std::abs(gap.y), std::abs(gap.z), std::abs(alone[k].level - below[k].level)});
            }
        }
        return worst;
    };
}

} // namespace bbfx
