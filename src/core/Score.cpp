#include "Score.h"
#include "Language.h"
#include "PortRef.h"
#include "../audio/Music.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <set>
#include <stdexcept>

namespace bbfx {

double ScoreSection::start() const { return static_cast<double>(bar) * Score::kBeatsPerBar; }
double ScoreSection::length() const { return static_cast<double>(bars) * Score::kBeatsPerBar; }

const std::vector<std::string>& transitionNames() {
    static const std::vector<std::string> names = {"cut", "crossfade", "fade_black", "flash", "wipe", "zoom", "glitch", "mask"};
    return names;
}

Score& Score::instance() {
    static Score score;
    return score;
}

int Score::sectionAt(double beat) const {
    for (std::size_t i = 0; i < sections.size(); ++i)
        if (beat >= sections[i].start() && beat < sections[i].start() + sections[i].length()) return static_cast<int>(i);
    return -1;
}

int Score::find(const std::string& name) const {
    auto it = std::find_if(sections.begin(), sections.end(), [&](const auto& s) { return s.name == name; });
    // Le nom lu à l'écran convient aussi : « Refrain » est la section « Chorus ».
    if (it == sections.end()) it = std::find_if(sections.begin(), sections.end(), [called = Language::instance().partCalled(name)](const auto& s) { return s.name == called; });
    return it == sections.end() ? -1 : static_cast<int>(it - sections.begin());
}

std::vector<double> Score::instants(const ScoreCue& cue) const {
    double from = 0.0, to = 1e9;
    if (!cue.section.empty()) {
        const int index = find(cue.section);
        if (index < 0) return {};
        from = sections[index].start();
        to = from + sections[index].length();
    }
    from += cue.beat;
    if (cue.on == "beat" || cue.on == "section") return from < to ? std::vector<double>{from} : std::vector<double>{};

    const auto& map = Music::instance().getMap();
    const auto& hits = cue.on == "kick" ? map.kicks : cue.on == "snare" ? map.snares : map.hats;
    std::vector<double> beats;
    for (const auto& hit : hits) {
        const double beat = map.beatAt(hit.time);
        // Un coup joué un rien avant le premier temps en fait partie.
        if (beat < from - 0.05 || beat >= to - 0.05) continue;
        beats.push_back(std::max(beat, from));
        if (!cue.every) break;
    }
    return beats;
}

// ── Édition ─────────────────────────────────────────────────────────────────

std::string Score::freeName(const std::string& wanted, int except) const {
    std::set<std::string> taken;
    for (std::size_t i = 0; i < sections.size(); ++i)
        if (static_cast<int>(i) != except) taken.insert(sections[i].name);
    const std::string base = wanted.empty() ? "Section" : wanted;
    std::string name = base;
    for (int n = 2; taken.count(name); ++n) name = base + " " + std::to_string(n);
    return name;
}

int Score::insert(ScoreSection section) {
    section.bar = std::max(0, section.bar);
    section.bars = std::max(1, section.bars);
    section.name = freeName(section.name);
    // Posée au milieu d'une autre : elle prend place après elle.
    for (const auto& s : sections)
        if (section.bar > s.bar && section.bar < s.bar + s.bars) section.bar = s.bar + s.bars;
    const auto at = std::find_if(sections.begin(), sections.end(), [&](const auto& s) { return s.bar >= section.bar; });
    const auto index = static_cast<std::size_t>(at - sections.begin());
    sections.insert(at, std::move(section));
    for (std::size_t i = index + 1; i < sections.size(); ++i)
        sections[i].bar = std::max(sections[i].bar, sections[i - 1].bar + sections[i - 1].bars);
    return static_cast<int>(index);
}

int Score::duplicate(int index, int bar, int bars) {
    ScoreSection copy = sections.at(index);
    const std::string from = copy.name;
    copy.bar = bar >= 0 ? bar : copy.bar + copy.bars;
    if (bars > 0) copy.bars = bars;
    const int at = insert(std::move(copy));
    // Ses tops la suivent, comme ses plans et ses motifs.
    for (std::size_t i = 0, count = cues.size(); i < count; ++i)
        if (cues[i].section == from) {
            ScoreCue cue = cues[i];
            cue.section = sections[at].name;
            cues.push_back(std::move(cue));
        }
    return at;
}

void Score::place(int index, int bar, int bars) {
    auto section = sections.at(index);
    sections.erase(sections.begin() + index);
    bars = std::max(1, bars);
    bar = std::max(0, bar);
    // Les emplacements libres assez longs, au plus près de la place demandée.
    int best = -1, distance = 0, from = 0;
    for (std::size_t i = 0; i <= sections.size(); ++i) {
        const int to = i < sections.size() ? sections[i].bar : 1 << 28;
        if (to - from >= bars) {
            const int at = std::clamp(bar, from, to - bars);
            if (best < 0 || std::abs(at - bar) < distance) best = at, distance = std::abs(at - bar);
        }
        if (i < sections.size()) from = sections[i].bar + sections[i].bars;
    }
    section.bar = best;
    section.bars = bars;
    const auto at = std::find_if(sections.begin(), sections.end(), [&](const auto& s) { return s.bar > best; });
    sections.insert(at, std::move(section));
}

void Score::rename(int index, const std::string& name) {
    const std::string before = sections.at(index).name;
    sections[index].name = freeName(name, index);
    const std::string now = sections[index].name;
    for (auto& cue : cues) {
        if (cue.section == before) cue.section = now;
        if (cue.action == "section:" + before) cue.action = "section:" + now;
    }
}

int Score::move(int index, int bar, int bars) {
    auto section = sections.at(index);
    sections.erase(sections.begin() + index);       // et non `erase` : ses tops restent les siens
    section.bar = bar;
    section.bars = bars;
    return insert(std::move(section));
}

void Score::erase(int index) {
    const std::string name = sections.at(index).name;
    sections.erase(sections.begin() + index);
    std::erase_if(cues, [&](const auto& cue) { return cue.section == name; });
}

void Score::renameNode(const std::string& from, const std::string& to) {
    for (auto& s : sections) {
        if (s.scene == from) s.scene = to;
        for (auto& shot : s.shots) if (shot.node == from) shot.node = to;
        for (auto& pattern : s.patterns) if (pattern.node == from) pattern.node = to;
    }
    for (auto& cue : cues) renameNodeInAction(cue.action, from, to);
}

// ── Fichier ─────────────────────────────────────────────────────────────────

nlohmann::json Score::toJson() const {
    nlohmann::json j = {{"sections", nlohmann::json::array()}, {"cues", nlohmann::json::array()}};
    for (const auto& s : sections) {
        nlohmann::json section = {{"name", s.name}, {"bar", s.bar}, {"bars", s.bars}, {"hue", s.hue}, {"scene", s.scene},
                                  {"transition", {{"type", s.transition}, {"beats", s.transitionBeats}}}};
        for (const auto& shot : s.shots) section["shots"].push_back({{"shot", shot.node}, {"bar", shot.beat / kBeatsPerBar}});
        for (const auto& p : s.patterns) section["patterns"].push_back({{"sequencer", p.node}, {"pattern", p.pattern}});
        j["sections"].push_back(std::move(section));
    }
    for (const auto& c : cues) {
        nlohmann::json cue = {{"action", c.action}, {"on", c.on}, {"beat", c.beat}};
        if (!c.section.empty()) cue["section"] = c.section;
        if (c.every) cue["every"] = true;
        j["cues"].push_back(std::move(cue));
    }
    return j;
}

Score Score::fromJson(const nlohmann::json& j) {
    Score score;
    const auto list = [&](const nlohmann::json& from, const char* key) {
        const auto it = from.find(key);
        if (it == from.end() || it->is_null()) return nlohmann::json::array();
        if (!it->is_array()) throw std::runtime_error(std::string("\"") + key + "\" should be a list");
        return nlohmann::json(*it);
    };
    for (const auto& s : list(j, "sections")) {
        ScoreSection section;
        section.name = s.value("name", "");
        section.bar = s.value("bar", 0);
        section.bars = s.value("bars", 8);
        section.hue = s.value("hue", 0.0f);
        section.scene = s.value("scene", "");
        if (const auto it = s.find("transition"); it != s.end() && it->is_object()) {
            section.transition = it->value("type", "cut");
            section.transitionBeats = std::clamp(it->value("beats", 0.0), 0.0, 32.0);
        }
        const auto& known = transitionNames();
        if (std::find(known.begin(), known.end(), section.transition) == known.end())
            throw std::runtime_error("section \"" + section.name + "\": unknown transition \"" + section.transition + "\"");
        for (const auto& shot : list(s, "shots")) section.shots.push_back({shot.value("shot", ""), shot.value("bar", 0.0) * kBeatsPerBar});
        std::stable_sort(section.shots.begin(), section.shots.end(), [](const auto& a, const auto& b) { return a.beat < b.beat; });
        for (const auto& p : list(s, "patterns")) section.patterns.push_back({p.value("sequencer", ""), p.value("pattern", "A")});
        score.insert(std::move(section));
    }
    for (const auto& c : list(j, "cues")) {
        ScoreCue cue{c.value("action", ""), c.value("on", "beat"), c.value("beat", 0.0), c.value("section", ""), c.value("every", false)};
        static const std::set<std::string> kinds = {"beat", "section", "kick", "snare", "hat"};
        if (!kinds.count(cue.on)) throw std::runtime_error("cue \"" + cue.action + "\": \"" + cue.on + "\" is not a known moment");
        score.cues.push_back(std::move(cue));
    }
    return score;
}

} // namespace bbfx
