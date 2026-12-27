#include "show_bindings.h"
#include "LuaJson.h"
#include "ScoreScript.h"
#include "../audio/Music.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Transport.h"
#include "../core/Version.h"

#include <sol/sol.hpp>

#include <stdexcept>

namespace bbfx {

void registerShowBindings(sol::state& lua) {
    sol::table bbfx = lua["bbfx"];
    bbfx["version"] = BBFX_VERSION_STRING;

    // ── bbfx.music.* ── Le morceau du projet. Les instants sont en secondes.
    auto music = bbfx.create_named("music");
    music["load"] = [](const std::string& path) { Music::instance().load(path); };
    music["unload"] = [] { Music::instance().unload(); };
    music["isReady"] = [] { return Music::instance().isReady(); };
    music["isAnalyzed"] = [] { return Music::instance().isAnalyzed(); };
    music["getError"] = [] { return Music::instance().getError(); };
    music["play"] = [] { Transport::instance().setPaused(false); };
    music["pause"] = [] { Transport::instance().setPaused(true); };
    music["stop"] = [] {
        Transport::instance().setPaused(true);
        Transport::instance().rewind();
    };
    music["isPlaying"] = [] { return !Transport::instance().isPaused(); };
    music["seek"] = [](double seconds) {
        if (auto* time = RootTimeNode::instance())
            time->seekToBeat(static_cast<float>(Music::instance().getMap().beatAt(seconds)));
    };
    music["getPosition"] = [] { return Music::instance().getSeconds(); };
    music["setVolume"] = [](float volume) { Music::instance().getPlayer().setVolume(volume); };
    music["getVolume"] = [] { return Music::instance().getPlayer().getVolume(); };
    music["setLatency"] = [](float milliseconds) { Music::instance().getPlayer().setLatency(milliseconds); };
    music["getLatency"] = [] { return Music::instance().getPlayer().getLatency(); };
    music["setGrid"] = [](double bpm, double firstBeat) {
        if (!(bpm >= 20.0 && bpm <= 400.0)) throw std::runtime_error("the tempo goes from 20 to 400");
        Music::instance().setGrid(bpm, firstBeat);
    };
    // Tempo, coups et parties du morceau, sans les courbes de niveau ; nil tant qu'il n'est pas analysé.
    music["getMap"] = [&lua]() -> std::optional<sol::table> {
        const auto& track = Music::instance();
        if (!track.isAnalyzed()) return std::nullopt;
        auto map = track.getMap().toJson();
        for (const char* key : {"format", "format_version", "levels"}) map.erase(key);
        return jsonToLua(lua, map).as<sol::table>();
    };

    // ── bbfx.score.* ── Les sections du show. Les mesures se comptent à partir de 1.
    auto score = bbfx.create_named("score");
    score["write"] = [](const sol::object& sections, const sol::object& cues) {
        Score::instance() = scoreFromScript(luaToJson(sections), luaToJson(cues));
    };
    // La même écriture, rendue comme le bloc `score` d'un projet au lieu d'être posée (voir show.lua).
    score["build"] = [&lua](const sol::object& sections, const sol::object& cues) {
        return jsonToLua(lua, scoreFromScript(luaToJson(sections), luaToJson(cues)).toJson());
    };
    score["text"] = [] { return scoreToScript(Score::instance()); };
    // La section jouée, ou celle de ce nom ; nil s'il n'y en a pas.
    score["section"] = [&lua](const sol::optional<std::string>& name) -> std::optional<sol::table> {
        const auto& all = Score::instance();
        const double beat = RootTimeNode::instance() ? RootTimeNode::instance()->getExactBeat() : 0.0;
        const int index = name ? all.find(*name) : all.sectionAt(beat);
        if (index < 0) return std::nullopt;
        const auto& s = all.sections[index];
        sol::table out = lua.create_table();
        out["index"] = index + 1;
        out["name"] = s.name;
        out["bar"] = s.bar + 1;
        out["bars"] = s.bars;
        out["scene"] = s.scene;
        out["progress"] = std::clamp((beat - s.start()) / s.length(), 0.0, 1.0);
        return out;
    };
    // Va au début de cette section, donnée par son nom ou son rang, à la fin de la mesure.
    score["jump"] = [](const sol::object& target) {
        const auto& all = Score::instance();
        const int index = target.is<std::string>() ? all.find(target.as<std::string>()) : target.is<double>() ? static_cast<int>(target.as<double>()) - 1 : -1;
        if (index < 0 || index >= static_cast<int>(all.sections.size())) throw std::runtime_error("no such section");
        Transport::instance().jump(all.sections[index].start(), Score::kBeatsPerBar);
    };
}

} // namespace bbfx
