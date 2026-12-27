#include "ScoreScript.h"
#include "LuaJson.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

namespace bbfx {

using json = nlohmann::json;

/// Une faute de frappe dans un nom de champ doit se voir.
static void onlyKnows(const json& line, const std::set<std::string>& known, const std::string& where) {
    if (!line.is_object()) throw std::runtime_error(where + ": a table is expected");
    for (const auto& [key, value] : line.items())
        if (!known.count(key)) throw std::runtime_error(where + ": \"" + key + "\" is not known");
}

/// Le nom donné en tête d'une ligne, `{ "nom", bar = 1 }`, ou sous `key`.
static std::string leading(const json& line, const char* key) {
    if (line.is_string()) return line.get<std::string>();
    if (line.is_array()) return line.size() == 1 && line[0].is_string() ? line[0].get<std::string>() : std::string();
    const auto it = line.contains("1") ? line.find("1") : line.find(key);
    return it != line.end() && it->is_string() ? it->get<std::string>() : std::string();
}

Score scoreFromScript(const json& sections, const json& cues) {
    json document = {{"sections", json::array()}, {"cues", json::array()}};
    int next = 1, rank = 0;
    for (const auto& line : sections.is_null() ? json::array() : sections) {
        const std::string where = "section " + std::to_string(++rank);
        onlyKnows(line, {"1", "name", "bar", "bars", "hue", "scene", "transition", "beats", "shots", "patterns"}, where);
        json s = {{"name", leading(line, "name")}, {"bars", line.value("bars", 8)}, {"hue", line.value("hue", std::fmod(0.55f + 0.17f * static_cast<float>(rank - 1), 1.0f))},
                  {"scene", line.value("scene", "")}};
        const int bar = line.value("bar", next);
        if (bar < next) throw std::runtime_error(where + ": it starts before the end of the previous one");
        if (s["bars"].get<int>() < 1) throw std::runtime_error(where + ": it needs at least one bar");
        s["bar"] = bar - 1;
        next = bar + s["bars"].get<int>();
        const std::string kind = line.value("transition", "cut");
        s["transition"] = {{"type", kind}, {"beats", line.value("beats", kind == "cut" ? 0.0 : static_cast<double>(Score::kBeatsPerBar))}};
        if (const auto it = line.find("shots"); it != line.end())
            for (const auto& shot : *it) {
                const std::string node = leading(shot, "shot");
                if (node.empty()) throw std::runtime_error(where + ": a shot needs the name of its node");
                s["shots"].push_back({{"shot", node}, {"bar", (shot.is_object() ? shot.value("bar", 1.0) : 1.0) - 1.0}});
            }
        if (const auto it = line.find("patterns"); it != line.end()) {
            if (!it->is_object()) throw std::runtime_error(where + ": patterns = { sequencer = \"A\" }");
            for (const auto& [node, pattern] : it->items()) s["patterns"].push_back({{"sequencer", node}, {"pattern", pattern}});
        }
        document["sections"].push_back(std::move(s));
    }
    rank = 0;
    for (const auto& line : cues.is_null() ? json::array() : cues) {
        const std::string where = "cue " + std::to_string(++rank);
        onlyKnows(line, {"1", "action", "on", "bar", "beat", "section", "every"}, where);
        const std::string action = leading(line, "action");
        if (action.empty()) throw std::runtime_error(where + ": an action is expected");
        const std::string section = line.value("section", "");
        json c = {{"action", action}, {"on", line.value("on", section.empty() ? "beat" : "section")},
                  {"beat", (line.value("bar", 1.0) - 1.0) * Score::kBeatsPerBar + line.value("beat", 1.0) - 1.0}, {"every", line.value("every", false)}};
        if (!section.empty()) c["section"] = section;
        document["cues"].push_back(std::move(c));
    }
    Score score = Score::fromJson(document);
    for (const auto& cue : score.cues)
        if (!cue.section.empty() && score.find(cue.section) < 0)
            throw std::runtime_error("cue \"" + cue.action + "\": no section is called \"" + cue.section + "\"");
    return score;
}

std::string scoreToScript(const Score& score) {
    const auto number = [](double value) {
        std::string text = json(std::round(value * 10000.0) / 10000.0).dump();
        return text.ends_with(".0") ? text.substr(0, text.size() - 2) : text;
    };
    const auto quote = [](const std::string& text) { return luaLiteral(json(text)); };
    std::string out = "bbfx.score.write({\n";
    int next = 0;
    for (const auto& s : score.sections) {
        out += "    { name = " + quote(s.name);
        if (s.bar != next) out += ", bar = " + std::to_string(s.bar + 1);
        next = s.bar + s.bars;
        out += ", bars = " + std::to_string(s.bars);
        if (!s.scene.empty()) out += ", scene = " + quote(s.scene);
        if (s.transition != "cut") out += ", transition = " + quote(s.transition) + ", beats = " + number(s.transitionBeats);
        if (!s.shots.empty()) {
            out += ",\n      shots = {";
            for (std::size_t i = 0; i < s.shots.size(); ++i)
                out += (i ? ", { " : " { ") + quote(s.shots[i].node) + ", bar = " + number(s.shots[i].beat / Score::kBeatsPerBar + 1.0) + " }";
            out += " }";
        }
        if (!s.patterns.empty()) {
            json patterns = json::object();
            for (const auto& p : s.patterns) patterns[p.node] = p.pattern;
            out += ",\n      patterns = " + luaLiteral(patterns, 6);
        }
        out += ", hue = " + number(s.hue) + " },\n";
    }
    out += "}";
    if (!score.cues.empty()) {
        out += ", {\n";
        for (const auto& c : score.cues) {
            out += "    { " + quote(c.action);
            if (c.on != (c.section.empty() ? "beat" : "section")) out += ", on = " + quote(c.on);
            if (!c.section.empty()) out += ", section = " + quote(c.section);
            const double bar = std::floor(c.beat / Score::kBeatsPerBar), beat = c.beat - bar * Score::kBeatsPerBar;
            if (bar > 0.0) out += ", bar = " + number(bar + 1.0);
            if (beat > 0.0) out += ", beat = " + number(beat + 1.0);
            if (c.every) out += ", every = true";
            out += " },\n";
        }
        out += "}";
    }
    return out + ")\n";
}

} // namespace bbfx
