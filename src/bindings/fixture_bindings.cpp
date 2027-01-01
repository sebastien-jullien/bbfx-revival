#include "fixture_bindings.h"
#include "LuaJson.h"
#include "../light/FixtureImport.h"
#include "../light/FixtureLibrary.h"
#include "../light/FixtureSignal.h"

#include <sol/sol.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <cmath>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace bbfx {

namespace {

using light::FixtureLibrary;

nlohmann::json told(const std::vector<FixtureLibrary::Entry>& entries) {
    auto list = nlohmann::json::array();
    for (const auto& e : entries) list.push_back({{"id", e.id}, {"maker", e.maker}, {"model", e.model}, {"kind", e.kind}, {"own", e.own}});
    return list;
}

/// La fiche entière, avec ce qui se calcule : le corps pris à la maison, la place des canaux.
nlohmann::json told(const light::FixtureProfile& profile) {
    auto all = nlohmann::json::parse(light::profileToJson(profile));
    const auto& b = profile.body;
    all["body"] = {{"base", b.base}, {"yoke", b.yoke}, {"head", b.head}, {"yoke_drop", b.yokeDrop}, {"head_drop", b.headDrop}, {"lens_drop", b.lensDrop}, {"scale", b.scale}, {"like", b.like}};
    for (std::size_t i = 0; i < profile.modes.size(); ++i) {
        const auto& mode = profile.modes[i];
        auto& one = all["modes"][i];
        one["footprint"] = mode.footprint();
        const auto places = mode.places();
        auto channels = nlohmann::json::array();
        for (std::size_t k = 0; k < mode.channels.size(); ++k) {
            const auto& c = mode.channels[k];
            nlohmann::json said = {{"does", light::doesNames()[static_cast<std::size_t>(c.does)]}, {"place", places[k] + 1}, {"rest", c.rest}, {"cell", c.cell + 1}, {"inverted", c.inverted}, {"label", c.label}};
            if (c.bytes > 1) said["fine"] = (c.fineAt >= 0 ? c.fineAt : places[k] + 1) + 1;
            auto ranges = nlohmann::json::array();
            for (const auto& r : c.ranges) ranges.push_back({{"from", r.from}, {"to", r.to}, {"is", r.is}, {"low", r.low}, {"high", r.high}, {"label", r.label}, {"color", {r.color.r, r.color.g, r.color.b}}});
            said["ranges"] = std::move(ranges);
            channels.push_back(std::move(said));
        }
        one["channels"] = std::move(channels);
    }
    return all;
}

} // namespace

void registerFixtureBindings(sol::state& lua) {
    sol::table bbfx = lua["bbfx"];
    auto fixtures = bbfx.create_named("fixtures");
    // Un script lit la liste d'un trait : il l'attend. Le Studio, lui, la laisse venir (FixtureLibrary::isReady).
    fixtures["list"] = [](sol::this_state state) {
        FixtureLibrary::instance().wait();
        return jsonToLua(sol::state_view(state), told(FixtureLibrary::instance().entries()));
    };
    /// `most` : le nombre de réponses à rendre, toutes sans lui.
    fixtures["search"] = [](const std::string& words, std::optional<int> most, sol::this_state state) {
        FixtureLibrary::instance().wait();
        auto found = FixtureLibrary::instance().search(words);
        if (most && *most >= 0 && found.size() > static_cast<std::size_t>(*most)) found.resize(static_cast<std::size_t>(*most));
        return jsonToLua(sol::state_view(state), told(found));
    };
    /// La fiche, ou nil et ce qui empêche de la lire.
    fixtures["get"] = [](const std::string& id, sol::this_state state) -> std::tuple<sol::object, std::optional<std::string>> {
        std::string error;
        const auto profile = FixtureLibrary::instance().get(id, &error);
        if (!profile) return {sol::object(sol::state_view(state), sol::in_place, sol::lua_nil), error};
        return {jsonToLua(sol::state_view(state), told(*profile)), std::nullopt};
    };
    /// Les noms des fiches lues, et la première faute s'il y en a une.
    fixtures["import"] = [](const std::string& path) -> std::tuple<sol::as_table_t<std::vector<std::string>>, std::optional<std::string>> {
        std::string error;
        auto ids = FixtureLibrary::instance().import(path, &error);
        return {sol::as_table(std::move(ids)), error.empty() ? std::nullopt : std::optional(error)};
    };
    /// La même lecture dans un autre fil : `imported()` rend ce qui est arrivé, une seule fois, puis nil.
    fixtures["importSoon"] = [](const std::string& path) { FixtureLibrary::instance().importSoon(path); };
    fixtures["imported"] = [](sol::this_state state) -> sol::object {
        const auto done = FixtureLibrary::instance().imported();
        if (!done) return sol::object(sol::state_view(state), sol::in_place, sol::lua_nil);
        return jsonToLua(sol::state_view(state), {{"path", done->path}, {"ids", done->ids}, {"placed", done->placed.size()}, {"error", done->error}});
    };
    /// Une installation (.mvr) : ses appareils, à leur place, avec leur fiche et leur adresse.
    fixtures["rig"] = [](const std::string& path, sol::this_state state) -> std::tuple<sol::object, std::optional<std::string>> {
        try {
            std::vector<light::FixtureProfile> profiles;
            auto list = nlohmann::json::array();
            for (const auto& one : light::rigFromMvr(path, profiles))
                list.push_back({{"name", one.name}, {"profile", one.profile}, {"mode", one.mode}, {"universe", one.universe}, {"channel", one.channel},
                                {"place", {one.place.x, one.place.y, one.place.z}}, {"turn", {one.turn.x, one.turn.y, one.turn.z}}});
            return {jsonToLua(sol::state_view(state), list), std::nullopt};
        } catch (const std::exception& e) {
            return {sol::object(sol::state_view(state), sol::in_place, sol::lua_nil), e.what()};
        }
    };
    /// La fiche d'un fichier, en texte, sans l'ajouter à la bibliothèque : ce qu'emploie tools/fixtures/build.py.
    /// `maker` : le nom exact de la marque, quand le fichier n'en a que l'abrégé.
    fixtures["convert"] = [](const std::string& path, std::optional<std::string> maker) -> std::tuple<std::optional<std::string>, std::optional<std::string>> {
        try {
            auto arrived = light::readFixtures(path);
            if (arrived.profiles.empty()) return {std::nullopt, arrived.notes.empty() ? "nothing to read" : arrived.notes.front()};
            auto& profile = arrived.profiles.front();
            if (maker) profile.maker = *maker;
            profile.id = FixtureLibrary::idOf(profile.maker, profile.model);
            return {light::profileToJson(profile), std::nullopt};
        } catch (const std::exception& e) {
            return {std::nullopt, e.what()};
        }
    };
    /// Le texte d'une fiche relu puis réécrit, ou nil et la faute.
    fixtures["check"] = [](const std::string& text) -> std::tuple<std::optional<std::string>, std::optional<std::string>> {
        try {
            return {light::profileToJson(light::profileFromJson(text)), std::nullopt};
        } catch (const std::exception& e) {
            return {std::nullopt, e.what()};
        }
    };
    /// Univers et canal du énième appareil (à partir de 1) d'une suite.
    fixtures["address"] = [](const std::string& id, const std::string& mode, int lamp, int universe, int channel) -> std::tuple<std::optional<int>, std::optional<int>> {
        const auto profile = FixtureLibrary::instance().get(id);
        const auto* chosen = profile ? light::modeOf(*profile, mode) : nullptr;
        if (!chosen || lamp < 1 || lamp > 100000) return {std::nullopt, std::nullopt};
        const auto at = light::addressOf(*chosen, lamp - 1, {universe, channel});
        return {at.universe, at.channel};
    };
    /// Les octets d'une lampe tenue en blanc à ce niveau, et la lumière, de 0 à 1, qu'elle donne en les recevant. Un canal que rien
    /// n'écrit manque : la chaîne est vide.
    fixtures["play"] = [](const std::string& id, const std::string& mode, float level) -> std::tuple<std::string, float> {
        const auto profile = FixtureLibrary::instance().get(id);
        const auto* chosen = profile ? light::modeOf(*profile, mode) : nullptr;
        if (!chosen || chosen->footprint() < 1) return {"", 0.0f};
        const light::FixtureSignal signal(*profile, *chosen);
        std::string bytes(static_cast<std::size_t>(chosen->footprint()), '\0');
        std::vector<bool> written(bytes.size(), false);
        std::vector<Ogre::Vector3> cells(static_cast<std::size_t>(std::max(profile->cells.count(), 1)), Ogre::Vector3::UNIT_SCALE);
        std::vector<light::FixtureSignal::Value> values;
        light::LampState state;
        state.level = level;
        signal.encode(state, cells.data(), values);
        bool good = true;
        const auto put = [&](int at, unsigned byte) {
            if (at < 0 || at >= static_cast<int>(bytes.size()) || written[static_cast<std::size_t>(at)]) { good = false; return; }
            bytes[static_cast<std::size_t>(at)] = static_cast<char>(byte & 255u);
            written[static_cast<std::size_t>(at)] = true;
        };
        for (const auto& v : values) {
            const float value = std::clamp(v.intensity && level <= 0.0f ? v.dark : v.value, 0.0f, 1.0f);
            const auto both = static_cast<unsigned>(std::lround(value * 65535.0f));
            put(v.offset, v.bytes == 2 ? both >> 8 : static_cast<unsigned>(std::lround(value * 255.0f)));
            if (v.bytes == 2) put(v.fine >= 0 ? v.fine : v.offset + 1, both);
        }
        if (!good || std::find(written.begin(), written.end(), false) != written.end()) return {"", 0.0f};
        signal.decode(reinterpret_cast<const std::uint8_t*>(bytes.data()), state, cells.data());
        float most = 0.0f;
        for (const auto& c : cells) most = std::max({most, c.x, c.y, c.z});
        return {bytes, most * state.level};
    };
    fixtures["refresh"] = [] { FixtureLibrary::instance().refresh(); };
}

} // namespace bbfx
