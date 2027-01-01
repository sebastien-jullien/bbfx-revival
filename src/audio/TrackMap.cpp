#include "TrackMap.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace bbfx {

static constexpr int kFormat = 3;    // une carte écrite avant est refaite

float TrackMap::pulse(const std::vector<TrackHit>& hits, double seconds, double decay) {
    auto after = std::upper_bound(hits.begin(), hits.end(), static_cast<float>(seconds), [](float t, const TrackHit& h) { return t < h.time; });
    if (after == hits.begin()) return 0.0f;
    const auto& hit = *std::prev(after);
    return hit.strength * static_cast<float>(std::exp(-(seconds - hit.time) / std::max(decay, 1e-3)));
}

float TrackMap::energyAt(double seconds) const {
    if (energy.empty()) return 0.0f;
    const double beat = std::clamp(beatAt(seconds) - 0.5, 0.0, static_cast<double>(energy.size() - 1));
    const auto a = static_cast<std::size_t>(beat), b = std::min(a + 1, energy.size() - 1);
    return energy[a] + (energy[b] - energy[a]) * static_cast<float>(beat - static_cast<double>(a));
}

float TrackMap::levelAt(int band, double seconds) const {
    const auto& values = levels.at(static_cast<std::size_t>(band));
    const double at = seconds * kLevelRate;
    if (values.empty() || at < 0.0 || at >= static_cast<double>(values.size())) return 0.0f;
    const auto a = static_cast<std::size_t>(at), b = std::min(a + 1, values.size() - 1);
    return static_cast<float>(values[a] + (values[b] - values[a]) * (at - static_cast<double>(a))) / 255.0f;
}

void TrackMap::scaleTempo(double factor) {
    if (factor <= 0.0) return;
    setTempo(bpm * factor);
}

void TrackMap::setTempo(double value) {
    if (value < 20.0 || value > 400.0 || value == bpm) return;
    const double change = value / bpm;
    // L'énergie et les parties restent au même endroit du morceau.
    std::vector<float> moved(static_cast<std::size_t>(std::max(1.0, std::ceil(static_cast<double>(energy.size()) * change))));
    for (std::size_t i = 0; i < moved.size() && !energy.empty(); ++i)
        moved[i] = energy[std::min(energy.size() - 1, static_cast<std::size_t>(static_cast<double>(i) / change))];
    energy = std::move(moved);
    for (auto& s : sections) {
        const int end = static_cast<int>(std::lround((s.bar + s.bars) * change));
        s.bar = static_cast<int>(std::lround(s.bar * change));
        s.bars = std::max(1, end - s.bar);
    }
    bpm = value;
    corrected = true;
}

nlohmann::json TrackMap::toJson() const {
    const auto list = [](const std::vector<TrackHit>& hits) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& h : hits) j.push_back({std::round(h.time * 10000.0) / 10000.0, std::round(h.strength * 1000.0) / 1000.0});
        return j;
    };
    // Deux chiffres hexadécimaux par valeur : trois courbes de trois minutes tiennent en 100 Ko.
    const auto curve = [](const std::vector<std::uint8_t>& values) {
        std::string text;
        text.reserve(values.size() * 2);
        for (const auto v : values) text += "0123456789abcdef"[v >> 4], text += "0123456789abcdef"[v & 15];
        return text;
    };
    nlohmann::json parts = nlohmann::json::array(), perBeat = nlohmann::json::array();
    for (const auto& s : sections) parts.push_back({{"bar", s.bar}, {"bars", s.bars}, {"kind", s.kind}, {"energy", s.energy}});
    for (float e : energy) perBeat.push_back(std::round(e * 1000.0) / 1000.0);
    return {{"format", "bbfx-track-map"}, {"format_version", kFormat}, {"bpm", bpm}, {"first_beat_s", firstBeat}, {"duration_s", duration},
            {"corrected", corrected}, {"analysis", analysis}, {"kicks", list(kicks)}, {"snares", list(snares)}, {"hats", list(hats)}, {"energy", perBeat}, {"sections", parts},
            {"levels", {curve(levels[0]), curve(levels[1]), curve(levels[2])}}};
}

TrackMap TrackMap::fromJson(const nlohmann::json& j) {
    if (!j.is_object() || j.value("format", std::string()) != "bbfx-track-map") throw std::runtime_error("not a track map");
    if (j.value("format_version", 0) != kFormat) throw std::runtime_error("made by another version");
    TrackMap map;
    map.bpm = j.at("bpm").get<double>();
    if (!(map.bpm >= 20.0 && map.bpm <= 400.0)) throw std::runtime_error("bad tempo in track map");
    map.firstBeat = j.at("first_beat_s").get<double>();
    map.duration = j.at("duration_s").get<double>();
    map.corrected = j.value("corrected", false);
    map.analysis = j.value("analysis", 1);
    const auto list = [&](const char* name) {
        std::vector<TrackHit> hits;
        for (const auto& h : j.at(name)) hits.push_back({h.at(0).get<float>(), h.at(1).get<float>()});
        std::sort(hits.begin(), hits.end(), [](const TrackHit& a, const TrackHit& b) { return a.time < b.time; });
        return hits;
    };
    map.kicks = list("kicks");
    map.snares = list("snares");
    map.hats = list("hats");
    map.energy = j.at("energy").get<std::vector<float>>();
    for (std::size_t band = 0; band < map.levels.size(); ++band) {
        const auto text = j.at("levels").at(band).get<std::string>();
        const auto digit = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
        for (std::size_t i = 0; i + 1 < text.size(); i += 2)
            map.levels[band].push_back(static_cast<std::uint8_t>((digit(text[i]) << 4 | digit(text[i + 1])) & 255));
    }
    for (const auto& s : j.at("sections"))
        map.sections.push_back({s.at("bar").get<int>(), std::max(1, s.at("bars").get<int>()), s.at("kind").get<std::string>(), s.value("energy", 0.0f)});
    return map;
}

} // namespace bbfx
