#include "Take.h"
#include "../core/Language.h"
#include "../audio/TrackMap.h"
#include "../core/Version.h"

#include <filesystem>
#include <stdexcept>

namespace bbfx {

using nlohmann::json;
using Kind = Take::Kind;

static double rounded(double value) { return std::round(value * 1e6) / 1e6; }

static json toLine(const Take::Gesture& g) {
    json line{{"t", rounded(g.time)}};
    if (!std::isnan(g.beat)) line["b"] = rounded(g.beat);
    switch (g.kind) {
        case Kind::Value: line["set"] = {g.port.node, g.port.port, g.value}; break;
        case Kind::Heard: line["heard"] = {g.port.node, g.port.port, g.value}; break;
        case Kind::Fader: line["fader"] = {g.slot, g.value}; break;
        case Kind::Pad: line["pad"] = {g.page, g.slot, g.on}; break;
        case Kind::Crossfader: line["crossfader"] = {g.on, g.value}; break;
        case Kind::Chord: line["chord"] = {g.name, g.on}; break;
        case Kind::Scene: line["scene"] = g.name; break;
        case Kind::Shot: line["shot"] = g.name; break;
        case Kind::Tempo: line["bpm"] = g.value; break;
        case Kind::Play: line["play"] = g.on; break;
        case Kind::Jump: line["jump"] = rounded(g.land); break;
        case Kind::Panic: line["panic"] = g.on; break;
        case Kind::Sound: line["sound"] = g.name; break;
        case Kind::Key: line["key"] = {g.page, g.on}; break;
        case Kind::Light: line["light"] = g.name; break;
        case Kind::End: line["end"] = true; break;
    }
    return line;
}

/// Une ligne écrite par la 3.5 : des touches du clavier, sans battement.
static bool fromOldLine(const json& line, Take::Gesture& g) {
    if (line.value("type", "") != "key") return false;
    g.kind = Kind::Key;
    g.page = line.at("code").get<int>();
    g.on = line.value("state", "") == "press";
    return true;
}

static bool fromLine(const json& line, Take::Gesture& g) {
    g.time = line.at("t").get<double>();
    if (line.contains("type")) return fromOldLine(line, g);
    if (line.contains("b")) g.beat = line["b"].get<double>();
    const auto has = [&](const char* key, Kind kind) {
        if (!line.contains(key)) return false;
        g.kind = kind;
        return true;
    };
    if (has("set", Kind::Value) || has("heard", Kind::Heard)) {
        const auto& v = line.at(g.kind == Kind::Value ? "set" : "heard");
        g.port = {v.at(0).get<std::string>(), v.at(1).get<std::string>()};
        g.value = v.at(2).get<float>();
    } else if (has("fader", Kind::Fader)) {
        g.slot = line["fader"].at(0).get<int>();
        g.value = line["fader"].at(1).get<float>();
    } else if (has("pad", Kind::Pad)) {
        g.page = line["pad"].at(0).get<int>();
        g.slot = line["pad"].at(1).get<int>();
        g.on = line["pad"].at(2).get<bool>();
    } else if (has("crossfader", Kind::Crossfader)) {
        g.on = line["crossfader"].at(0).get<bool>();
        g.value = line["crossfader"].at(1).get<float>();
    } else if (has("chord", Kind::Chord)) {
        g.name = line["chord"].at(0).get<std::string>();
        g.on = line["chord"].at(1).get<bool>();
    } else if (has("scene", Kind::Scene)) g.name = line["scene"].get<std::string>();
    else if (has("shot", Kind::Shot)) g.name = line["shot"].get<std::string>();
    else if (has("sound", Kind::Sound)) g.name = line["sound"].get<std::string>();
    else if (has("light", Kind::Light)) g.name = line["light"].get<std::string>();
    else if (has("bpm", Kind::Tempo)) g.value = line["bpm"].get<float>();
    else if (has("play", Kind::Play)) g.on = line["play"].get<bool>();
    else if (has("jump", Kind::Jump)) g.land = line["jump"].get<double>();
    else if (has("panic", Kind::Panic)) g.on = line["panic"].get<bool>();
    else return has("end", Kind::End);
    return true;
}

bool TakeWriter::open(const Take& start) {
    mFile.open(std::filesystem::path(reinterpret_cast<const char8_t*>(start.file.c_str())), std::ios::trunc);
    if (!mFile) return false;
    json pads = json::array();
    for (const auto& [page, slot] : start.pads) pads.push_back({page, slot});
    json head{{"bbfx_session", 2}, {"version", kVersionString}, {"beat", start.beat}, {"bpm", start.bpm}, {"playing", start.playing},
                    {"values", toJson(start.values)}, {"heard", toJson(start.heard)}, {"faders", start.faders}, {"pads", pads}, {"chords", start.chords},
                    {"crossfading", start.crossfading}, {"crossfader", start.crossfader}, {"scene", start.scene}, {"shot", start.shot}, {"shotBeat", start.shotBeat}};
    if (!start.lights.empty()) head["lights"] = start.lights;
    mFile << head.dump(-1, ' ', false, json::error_handler_t::replace) << std::endl;
    return static_cast<bool>(mFile);
}

bool TakeWriter::write(const Take::Gesture& gesture) {
    mFile << toLine(gesture).dump(-1, ' ', false, json::error_handler_t::replace) << std::endl;
    return static_cast<bool>(mFile);
}

Take Take::read(const std::string& path) {
    std::ifstream in(std::filesystem::path(reinterpret_cast<const char8_t*>(path.c_str())));
    if (!in) throw std::runtime_error(tr("this file cannot be read"));
    Take take;
    take.file = path;
    std::string text;
    bool first = true;
    while (std::getline(in, text)) {
        // Une ligne coupée par un arrêt brutal : la prise s'arrête là.
        const auto line = json::parse(text, nullptr, false);
        if (!line.is_object()) {
            if (first) throw std::runtime_error(tr("this is not a recorded take"));
            break;
        }
        try {
            if (std::exchange(first, false) && line.contains("bbfx_session")) {
                if (line["bbfx_session"].get<int>() > 2) throw std::runtime_error(tr("this take was recorded by a newer version of BBFx"));
                take.beat = line.at("beat").get<double>();
                take.bpm = line.at("bpm").get<float>();
                take.playing = line.at("playing").get<bool>();
                take.values = portValuesFromJson(line.at("values"));
                take.heard = portValuesFromJson(line.at("heard"));
                take.faders = line.at("faders").get<std::array<float, 8>>();
                for (const auto& pad : line.at("pads")) take.pads.emplace_back(pad.at(0).get<int>(), pad.at(1).get<int>());
                take.chords = line.at("chords").get<std::vector<std::string>>();
                take.crossfading = line.at("crossfading").get<bool>();
                take.crossfader = line.at("crossfader").get<float>();
                take.scene = line.at("scene").get<std::string>();
                take.shot = line.at("shot").get<std::string>();
                take.shotBeat = line.at("shotBeat").get<double>();
                take.lights = line.value("lights", std::vector<std::string>());
                continue;
            }
            Gesture gesture;
            if (fromLine(line, gesture)) take.gestures.push_back(std::move(gesture));
        } catch (const json::exception&) {
            throw std::runtime_error(tr("this take is damaged"));
        }
    }
    if (take.gestures.empty()) throw std::runtime_error(tr("this take is empty"));
    if (take.gestures.back().kind != Kind::End) {
        auto end = take.gestures.back();
        end.kind = Kind::End;
        take.gestures.push_back(end);
    }
    return take;
}

std::vector<std::pair<double, double>> Take::soundPieces(const TrackMap& map) const {
    std::vector<std::pair<double, double>> pieces;
    double from = beat, stopped = 0.0;
    bool runs = playing;
    const auto silence = [&](double length) { if (length > 0.0) pieces.emplace_back(-1.0 - length, -1.0); };
    const auto play = [&](double to) { if (to > from) pieces.emplace_back(map.secondsAt(from), map.secondsAt(to)); };
    for (const auto& g : gestures) {
        const bool ends = g.kind == Kind::End;
        if (g.kind == Kind::Jump) {
            if (runs) play(g.beat);
            from = g.land;
        } else if (g.kind == Kind::Play || ends) {
            if (runs) play(g.beat);
            else silence(g.time - stopped);
            from = g.beat;
            stopped = g.time;
            runs = !ends && g.on;
        }
    }
    return pieces;
}

} // namespace bbfx
