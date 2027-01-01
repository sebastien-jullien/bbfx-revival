#include "FixtureHooks.h"
#include "LightLooks.h"
#include "nodes/FixtureNode.h"
#include "../core/Animator.h"
#include "../core/Meter.h"

namespace bbfx {

static FixtureNode* named(const std::string& name) { return dynamic_cast<FixtureNode*>(Animator::instance()->getRegisteredNode(name)); }

void addFixtureHooks(sol::state& lua, sol::table& dbg) {
    sol::table light = dbg["light"];
    const auto vector = [&lua](const Ogre::Vector3& v) { return lua.create_table_with("x", v.x, "y", v.y, "z", v.z); };

    // Chaque appareil : ce qu'on lui demande, l'adresse où il écoute, et où en sont ses moteurs.
    light["lamps"] = [&lua, vector](const std::string& name) -> sol::optional<sol::table> {
        const auto* node = named(name);
        if (!node) return sol::nullopt;
        auto out = lua.create_table();
        const auto& states = node->getStates();
        const auto& addresses = node->getAddresses();
        const auto& poses = node->getPoses();
        for (std::size_t i = 0; i < states.size(); ++i) {
            const auto& s = states[i];
            auto row = lua.create_table_with("level", s.level, "hue", vector(s.hue), "pan", s.pan, "tilt", s.tilt, "zoom", s.zoom, "focus", s.focus, "frost", s.frost, "strobe", s.strobe,
                                             "gobo", s.gobo, "gobo_turn", s.goboTurn, "gobo_angle", s.goboAngle, "prism", s.prism, "prism_turn", s.prismTurn, "prism_angle", s.prismAngle);
            row["universe"] = addresses[i].universe;
            row["channel"] = addresses[i].channel;
            row["place"] = vector(poses[i].place);
            row["motor_pan"] = poses[i].pan;
            row["motor_tilt"] = poses[i].tilt;
            out.add(row);
        }
        return out;
    };
    // Ce qu'un nœud donne à dessiner.
    light["output"] = [&lua, vector](const std::string& name) -> sol::optional<sol::table> {
        const auto* node = named(name);
        if (!node) return sol::nullopt;
        const auto& given = node->getOutput();
        auto beams = lua.create_table(), panels = lua.create_table(), tubes = lua.create_table(), cells = lua.create_table();
        for (const auto& b : given.beams)
            beams.add(lua.create_table_with("place", vector(b.place), "way", vector(b.way), "up", vector(b.up), "color", vector(b.color), "half", b.half, "softness", b.softness, "lens", b.lens,
                                            "reach", b.reach, "air", b.air, "gobo", b.gobo, "turn", b.goboTurn, "blur", b.blur, "facets", b.facets, "shadow", b.shadow));
        for (const auto& p : given.panels)
            panels.add(lua.create_table_with("place", vector(p.place), "way", vector(p.way), "right", vector(p.right), "down", vector(p.down), "columns", p.columns, "rows", p.rows, "first", p.first,
                                             "across", p.across, "down_step", p.downStep, "power", p.power, "reach", p.reach, "half", p.half, "shadow", p.shadow));
        for (const auto& t : given.tubes)
            tubes.add(lua.create_table_with("from", vector(t.from), "to", vector(t.to), "facing", vector(t.facing), "radius", t.radius, "first", t.first, "cells", t.cells, "power", t.power));
        for (const auto& c : given.cells) cells.add(vector(c));
        return lua.create_table_with("beams", beams, "panels", panels, "tubes", tubes, "cells", cells, "shown", given.shown);
    };
    // Le trajet du fondu d'un look ; avec un second nom, le change.
    light["look_travel"] = [](const std::string& look, sol::optional<std::string> travel) {
        if (travel) LightLooks::instance().setTravel(look, *travel);
        return LightLooks::instance().getTravel(look);
    };
    // Relève le temps de chaque nœud (`dbg.perf_report().lines`) sans ouvrir Performance Meter.
    light["measure"] = [](bool on) { on ? Meter::instance().look() : Meter::instance().rest(); };
}

} // namespace bbfx
