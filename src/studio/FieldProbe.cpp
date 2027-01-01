#include "FieldProbe.h"

#include "StudioApp.h"
#include "StudioEngine.h"
#include "../core/Stage.h"
#include "../light/LightOutput.h"
#include "render/Drawable.h"
#include "render/StageField.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

namespace {

constexpr float kDegree = 3.14159265f / 180.0f;
using Ogre::Vector3;

Vector3 vectorOf(const sol::table& from, const char* key, const Vector3& otherwise) {
    const sol::optional<sol::table> v = from[key];
    if (!v) return otherwise;
    return {(*v)[1].get_or(0.0f), (*v)[2].get_or(0.0f), (*v)[3].get_or(0.0f)};
}

/// Ce que montre une cellule, de 0 à 1 ; u et v de -1 à 1.
float drawing(const std::string& name, int x, int y, int columns, int rows) {
    const float u = columns > 1 ? 2.0f * static_cast<float>(x) / static_cast<float>(columns - 1) - 1.0f : 0.0f;
    const float v = rows > 1 ? 2.0f * static_cast<float>(y) / static_cast<float>(rows - 1) - 1.0f : 0.0f;
    const float r = std::sqrt(u * u + v * v);
    if (name == "disc") return std::clamp((0.62f - r) * 8.0f + 0.5f, 0.0f, 1.0f);
    if (name == "ring") return std::clamp((0.18f - std::abs(r - 0.72f)) * 9.0f + 0.5f, 0.0f, 1.0f);
    if (name == "line") return x == columns / 2 ? 1.0f : 0.0f;
    if (name == "row") return y == rows / 2 ? 1.0f : 0.0f;
    if (name == "bars") return x / 3 % 2 == 0 ? 1.0f : 0.0f;
    if (name == "checker") return (x / 5 + y / 5) % 2 == 0 ? 1.0f : 0.0f;
    if (name == "single") return (x + y) % 2 == 0 ? 1.0f : 0.0f;
    if (name == "cross") return std::abs(u) < 0.16f || std::abs(v) < 0.16f ? 1.0f : 0.0f;
    if (name == "one") return x == columns / 2 && y == rows / 2 ? 1.0f : 0.0f;
    if (name == "ramp") return 0.5f * (u + 1.0f);
    if (name == "dots") return x % 4 == 0 ? 1.0f : 0.0f;
    if (name == "letter") {                                     // un « b », pour voir le sens de l'image
        static const char* const rowsOf[7] = {"1....", "1....", "1.11.", "11..1", "1...1", "11..1", "1.11."};
        const int cx = static_cast<int>((u + 1.0f) * 0.5f * 6.99f) - 1, cy = static_cast<int>((v + 1.0f) * 0.5f * 8.99f) - 1;
        return cx >= 0 && cx < 5 && cy >= 0 && cy < 7 && rowsOf[cy][cx] == '1' ? 1.0f : 0.0f;
    }
    return name == "none" ? 0.0f : 1.0f;
}

/// Les cellules d'une source : son dessin, dans sa couleur, ou ses valeurs une à une.
void addCells(std::vector<Vector3>& cells, const sol::table& from, int columns, int rows) {
    const auto color = vectorOf(from, "color", Vector3(1.0f, 0.62f, 0.24f));
    const sol::object picture = from["picture"];
    const bool given = picture.get_type() == sol::type::table;
    const std::string name = picture.get_type() == sol::type::string ? picture.as<std::string>() : "full";
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < columns; ++x)
            cells.push_back(color * (given ? picture.as<sol::table>()[y * columns + x + 1].get_or(0.0f) : drawing(name, x, y, columns, rows)));
}

light::LightOutput sProbe;

void fill(const sol::table& asked) {
    sProbe.clear();
    sProbe.shown = asked.get_or("shown", true);
    const auto each = [&](const char* key, const auto& add) {
        const sol::optional<sol::table> list = asked[key];
        if (list) for (std::size_t i = 1; i <= list->size(); ++i) add((*list)[i].template get<sol::table>());
    };
    each("beams", [&](const sol::table& t) {
        light::BeamSource s;
        s.place = vectorOf(t, "place", Vector3(0, 60, 0));
        s.way = vectorOf(t, "way", Vector3::NEGATIVE_UNIT_Y);
        s.up = vectorOf(t, "up", Vector3::UNIT_Z);
        s.color = vectorOf(t, "color", Vector3(1.0f, 0.75f, 0.45f));
        s.half = t.get_or("half", 8.0f) * kDegree;
        s.softness = t.get_or("softness", 0.3f);
        s.lens = t.get_or("lens", 1.2f);
        s.reach = t.get_or("reach", 300.0f);
        s.air = t.get_or("air", 1.0f);
        const sol::object gobo = t["gobo"];
        if (gobo.get_type() == sol::type::string) {
            const auto& names = StageField::goboNames();
            const auto found = std::find(names.begin(), names.end(), gobo.as<std::string>());
            s.gobo = found == names.end() ? 0 : static_cast<int>(found - names.begin());
        } else if (gobo.get_type() == sol::type::number) s.gobo = gobo.as<int>();
        s.goboTurn = t.get_or("turn", 0.0f) * kDegree;
        s.blur = t.get_or("blur", 0.0f);
        s.facets = t.get_or("facets", 1);
        s.facetTurn = t.get_or("facet_turn", 0.0f) * kDegree;
        s.facetSpread = t.get_or("facet_spread", 8.0f) * kDegree;
        s.shadow = t.get_or("shadow", false);
        sProbe.beams.push_back(s);
    });
    each("panels", [&](const sol::table& t) {
        light::PanelSource s;
        s.place = vectorOf(t, "place", Vector3(0, 60, 0));
        s.right = vectorOf(t, "right", Vector3::UNIT_X).normalisedCopy();
        s.down = vectorOf(t, "down", Vector3::NEGATIVE_UNIT_Y).normalisedCopy();
        s.way = vectorOf(t, "way", s.down.crossProduct(s.right)).normalisedCopy();
        s.columns = std::clamp(t.get_or("columns", 15), 1, 256);
        s.rows = std::clamp(t.get_or("rows", s.columns), 1, 256);
        s.across = t.get_or("across", 1.2f);
        s.downStep = t.get_or("down_step", s.across);
        s.half = t.get_or("half", 4.5f) * kDegree;
        s.lens = t.get_or("lens", 0.3f);
        s.reach = t.get_or("reach", 300.0f);
        s.air = t.get_or("air", 1.0f);
        s.power = t.get_or("power", 1.0f);
        s.shadow = t.get_or("shadow", false);
        s.first = static_cast<int>(sProbe.cells.size());
        addCells(sProbe.cells, t, s.columns, s.rows);
        sProbe.panels.push_back(s);
    });
    each("tubes", [&](const sol::table& t) {
        light::TubeSource s;
        s.from = vectorOf(t, "from", Vector3(0, 20, 0));
        s.to = vectorOf(t, "to", Vector3(0, 40, 0));
        s.facing = vectorOf(t, "facing", Vector3::ZERO);
        s.radius = t.get_or("radius", 0.4f);
        s.cells = std::clamp(t.get_or("cells", 16), 1, 500);
        s.reach = t.get_or("reach", 160.0f);
        s.air = t.get_or("air", 0.6f);
        s.power = t.get_or("power", 1.0f);
        s.first = static_cast<int>(sProbe.cells.size());
        addCells(sProbe.cells, t, s.cells, 1);
        sProbe.tubes.push_back(s);
    });
}

} // namespace

void addFieldHooks(sol::state& lua, sol::table& dbg, StudioApp* app) {
    dbg["field_probe"] = [app](const sol::optional<sol::table>& asked) {
        auto* engine = app ? app->getEngine() : nullptr;
        if (!engine) return;
        // Le décor commun et celui de la scène montrée : retirée de l'un quand elle passe à l'autre.
        const auto& stage = Stages::instance().getMix().to;
        for (auto* scene : {engine->getSceneManager(), stage ? stage->getScene() : engine->getSceneManager()}) std::erase(engine->settingOf(scene).lights, &sProbe);
        if (!asked) { sProbe.clear(); return; }
        fill(*asked);
        const bool common = asked->get_or("common", false);
        engine->settingOf(stage && !common ? stage->getScene() : engine->getSceneManager()).lights.push_back(&sProbe);
    };
    dbg["field_info"] = [&lua, app]() -> sol::object {
        auto* engine = app ? app->getEngine() : nullptr;
        if (!engine) return sol::lua_nil;
        const auto& stage = engine->getStageLight();
        const auto& c = stage.getField().getCount();
        return sol::make_object(lua, lua.create_table_with("beams", c.beams, "panels", c.panels, "tubes", c.tubes, "cells", c.cells, "shadows", c.shadows,
            "casters", Drawable::sCast, "longest", c.longest, "refused", c.refused, "average", c.average, "milliseconds", c.milliseconds, "sizes", stage.getSizes(), "made", stage.getMade()));
    };
    dbg["gobo_names"] = [] { return sol::as_table(StageField::goboNames()); };
}

} // namespace bbfx
