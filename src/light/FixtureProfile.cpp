#include "FixtureProfile.h"

#include "../core/Language.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <stdexcept>

using nlohmann::json;
using Kept = nlohmann::ordered_json;            // garde l'ordre d'écriture : la fiche se lit de haut en bas

namespace bbfx::light {

const std::vector<std::string>& doesNames() {
    static const std::vector<std::string> names = {
        "fixed", "dimmer", "strobe", "red", "green", "blue", "white", "warm", "amber", "uv", "cyan", "magenta", "yellow", "temperature",
        "color_wheel", "gobo", "gobo_turn", "prism", "prism_turn", "pan", "tilt", "zoom", "focus", "iris", "frost", "speed", "cell", "effect"};
    return names;
}
Does doesOf(const std::string& name) {
    const auto& names = doesNames();
    const auto found = std::find(names.begin(), names.end(), name);
    return found == names.end() ? Does::effect : static_cast<Does>(found - names.begin());
}
bool isIntensity(Does does) { return does == Does::dimmer || does == Does::cell || (does >= Does::red && does <= Does::uv); }

const std::vector<std::string>& kindNames() {
    static const std::vector<std::string> names = {
        "beam", "spot", "wash", "par", "profile", "bar", "tube", "matrix", "strobe", "blinder", "single", "dimmer"};
    return names;
}

const Mode* modeOf(const FixtureProfile& profile, const std::string& name) {
    for (const auto& mode : profile.modes) if (mode.name == name) return &mode;
    return profile.modes.empty() ? nullptr : &profile.modes.front();
}

namespace {

/// Un mot qui commence par l'un de ceux-là. Le texte est en minuscules.
bool hasWord(const std::string& low, std::initializer_list<std::string_view> words) {
    for (const auto word : words)
        for (auto at = low.find(word); at != std::string::npos; at = low.find(word, at + 1))
            if (at == 0 || low[at - 1] < 'a' || low[at - 1] > 'z') return true;
    return false;
}
std::string small(std::string text) {
    for (char& c : text) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return text;
}

} // namespace

bool isNoLamp(const std::string& model) {
    const auto low = small(model);
    return low.find("laser") != std::string::npos || low.find("lazer") != std::string::npos || hasWord(low, {"flame", "pyro", "co2"}) || (hasWord(low, {"spark"}) && !hasWord(low, {"sparkl"}));
}
bool isShutOff(const std::string& place) {
    const auto low = small(place);
    return low == "off" || low.ends_with(" off") || low.starts_with("off ") || low.starts_with("no laser") || low.starts_with("blackout") || low.starts_with("close");
}
bool isForbidden(const std::string& channel) { return isNoLamp(channel) || hasWord(small(channel), {"fog", "smoke", "haze"}); }

std::vector<int> Mode::places() const {
    std::vector<bool> taken(static_cast<std::size_t>(std::max(footprint(), 0)) + 1);
    for (const auto& channel : channels)
        if (channel.bytes == 2 && channel.fineAt >= 0 && channel.fineAt < footprint()) taken[static_cast<std::size_t>(channel.fineAt)] = true;
    std::vector<int> out;
    int at = 0;
    for (const auto& channel : channels) {
        while (at < footprint() && taken[static_cast<std::size_t>(at)]) ++at;
        out.push_back(at);
        at += channel.fineAt >= 0 ? 1 : channel.bytes;
    }
    return out;
}

// ── Adresses ──────────────────────────────────────────────────────────────

namespace {

constexpr int kUniverse = 512;

Address unitAddress(const Mode& mode, int unit, Address first) {
    const int own = mode.footprint();
    first.universe = std::max(1, first.universe);
    first.channel = std::clamp(first.channel, 1, kUniverse);
    if (own <= 0 || own > kUniverse) return first;
    // Une alimentation tient un nombre entier d'appareils ; sans alimentation commune, chacun a la sienne.
    const int block = mode.block > own && mode.block <= kUniverse ? mode.block : own;
    const int perBlock = block / own;
    int start = first.channel;
    if (const int inside = (start - 1) % block; block > own && inside && inside % own == 0) {     // la suite reprend au milieu d'une alimentation
        start -= inside;
        unit += inside / own;
    }
    int rank = unit / perBlock;
    const int here = start + block - 1 > kUniverse ? 0 : (kUniverse - start + 1) / block, each = kUniverse / block;
    Address address{first.universe, start};
    if (rank >= here) {
        rank -= here;
        address = {first.universe + 1 + rank / each, 1};
        rank %= each;
    }
    address.channel += rank * block + unit % perBlock * own;
    return address;
}

} // namespace

Address addressOf(const Mode& mode, int lamp, Address first) { return unitAddress(mode, std::max(0, lamp) / std::max(1, mode.shared), first); }
Address addressAfter(const Mode& mode, int count, Address first) {
    const int shared = std::max(1, mode.shared);
    return unitAddress(mode, (std::max(0, count) + shared - 1) / shared, first);
}

// ── Lecture ───────────────────────────────────────────────────────────────

namespace {

constexpr std::size_t kLongestText = 4u << 20;
constexpr int kMostCells = 4096, kMostModes = 128, kMostRanges = 256, kMostNames = 128;

[[noreturn]] void refuse(const std::string& where, const std::string& why) { throw std::runtime_error(where + ": " + why); }

float number(const json& value, const std::string& where, float low, float high) {
    if (!value.is_number()) refuse(where, tr("a number is expected"));
    const auto read = value.get<double>();
    return std::isfinite(read) ? static_cast<float>(std::clamp(read, static_cast<double>(low), static_cast<double>(high))) : low;
}
int whole(const json& value, const std::string& where, int low, int high) { return static_cast<int>(std::lround(number(value, where, static_cast<float>(low), static_cast<float>(high)))); }

std::string words(const json& value, const std::string& where, std::size_t most = 200) {
    if (!value.is_string()) refuse(where, tr("a text is expected"));
    auto text = value.get<std::string>();
    std::erase_if(text, [](unsigned char c) { return c < 32 || c == 127; });
    if (text.size() > most) {
        while (most && (static_cast<unsigned char>(text[most]) & 0xC0) == 0x80) --most;       // jamais au milieu d'une lettre
        text.resize(most);
    }
    return text;
}

Ogre::ColourValue color(const json& value, const std::string& where) {
    const auto text = words(value, where, 16);
    unsigned rgb = 0;
    if (text.size() != 7 || text[0] != '#' || text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) refuse(where, tr("a color is written #rrggbb"));
    std::sscanf(text.c_str() + 1, "%x", &rgb);
    return Ogre::ColourValue(static_cast<float>(rgb >> 16 & 255) / 255.0f, static_cast<float>(rgb >> 8 & 255) / 255.0f, static_cast<float>(rgb & 255) / 255.0f);
}
std::string colorText(const Ogre::ColourValue& color) {
    const auto part = [](float v) { return static_cast<int>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); };
    char text[8];
    std::snprintf(text, sizeof(text), "#%02x%02x%02x", part(color.r), part(color.g), part(color.b));
    return text;
}

/// Un objet JSON et l'endroit où il se trouve, pour dire où est la faute.
struct Part {
    const json& at;
    std::string where;

    Part(const json& value, std::string place) : at(value), where(std::move(place)) { if (!at.is_object()) refuse(where, tr("a group { } is expected")); }
    const json* find(const char* key) const { const auto found = at.find(key); return found == at.end() || found->is_null() ? nullptr : &*found; }
    std::string place(const char* key) const { return where.empty() ? key : where + "." + key; }
    void take(const char* key, float& value, float low, float high) const { if (const auto* v = find(key)) value = number(*v, place(key), low, high); }
    void take(const char* key, int& value, int low, int high) const { if (const auto* v = find(key)) value = whole(*v, place(key), low, high); }
    void take(const char* key, std::string& value) const { if (const auto* v = find(key)) value = words(*v, place(key)); }
    void take(const char* key, bool& value) const {
        if (const auto* v = find(key)) { if (!v->is_boolean()) refuse(place(key), tr("true or false is expected")); value = v->get<bool>(); }
    }
    /// Deux nombres, ou un seul qui vaut pour les deux.
    void pair(const char* key, float& first, float& second, float low, float high) const {
        const auto* v = find(key);
        if (!v) return;
        if (v->is_number()) { first = second = number(*v, place(key), low, high); return; }
        if (!v->is_array() || v->size() != 2) refuse(place(key), tr("two numbers are expected"));
        first = number((*v)[0], place(key), low, high);
        second = number((*v)[1], place(key), low, high);
    }
    const json* list(const char* key, std::size_t most) const {
        const auto* v = find(key);
        if (!v) return nullptr;
        if (!v->is_array()) refuse(place(key), tr("a list [ ] is expected"));
        if (v->size() > most) refuse(place(key), trWith("at most {} entries", most));
        return v;
    }
};

float usualRest(Does does) { return does == Does::pan || does == Does::tilt ? 0.5f : 0.0f; }

/// `isFine` : « pan fine », le canal fin d'un canal écrit ailleurs dans le mode.
Channel channelFrom(const json& value, const std::string& where, bool& isFine) {
    Channel channel;
    isFine = false;
    const auto does = [&](std::string name) {
        if (name.ends_with(" fine")) { isFine = true; name.resize(name.size() - 5); }
        else if (name.ends_with(" 16")) { channel.bytes = 2; name.resize(name.size() - 3); }
        channel.does = doesOf(name);
        if (channel.does == Does::effect && name != "effect") refuse(where, trWith("unknown function: {}", name));
        channel.rest = usualRest(channel.does);
    };
    if (value.is_string()) { does(words(value, where)); return channel; }
    const Part part(value, where);
    std::string name;
    part.take("does", name);
    if (name.empty()) refuse(where, tr("what the channel does is missing"));
    does(name);
    part.take("bytes", channel.bytes, 1, 2);
    if (isFine) channel.bytes = 1;
    part.take("rest", channel.rest, 0.0f, 1.0f);
    int cell = 0;
    part.take("cell", cell, 0, kMostCells);
    channel.cell = cell - 1;
    part.take("inverted", channel.inverted);
    part.take("label", channel.label);
    if (const auto* ranges = part.list("ranges", kMostRanges)) {
        for (std::size_t i = 0; i < ranges->size(); ++i) {
            const Part one((*ranges)[i], part.place("ranges") + "[" + std::to_string(i + 1) + "]");
            Range range;
            float from = 0.0f, to = 255.0f;
            one.pair("dmx", from, to, 0.0f, 255.0f);
            range.from = static_cast<int>(std::lround(std::min(from, to)));
            range.to = static_cast<int>(std::lround(std::max(from, to)));
            one.take("is", range.is);
            if (range.is.empty()) range.is = "other";
            one.pair("value", range.low, range.high, -100000.0f, 100000.0f);
            if (const auto* c = one.find("color")) range.color = color(*c, one.place("color"));
            one.take("label", range.label);
            channel.ranges.push_back(std::move(range));
        }
    }
    if (isForbidden(channel.label)) {                       // un laser au milieu d'une lampe : tenu éteint, quoi qu'en dise la fiche
        const auto held = channel.label.rfind(": ");        // « Laser: Off » : la position éteinte n'est pas toujours à zéro
        channel.does = Does::effect;
        if (held == std::string::npos || !isShutOff(channel.label.substr(held + 2))) channel.rest = 0.0f;
        channel.inverted = false;
        channel.ranges.clear();
    }
    return channel;
}

Mode modeFrom(const json& value, const std::string& where, int cells) {
    const Part part(value, where);
    Mode mode;
    part.take("name", mode.name);
    part.take("block", mode.block, 0, kUniverse);
    part.take("shared", mode.shared, 1, kUniverse);
    const auto* channels = part.list("channels", kUniverse);
    if (!channels || channels->empty()) refuse(where, tr("the mode has no channel"));
    struct Fine { Channel channel; int at; std::string place; };
    std::vector<Fine> fine;
    int size = 0;
    const auto add = [&](Channel channel, bool isFine, const std::string& place) {
        if (channel.cell >= cells) refuse(place, trWith("cell {} does not exist: the fixture has {}", channel.cell + 1, cells));
        size += channel.bytes;
        if (size > kUniverse) refuse(where, tr("a mode holds at most 512 channels"));
        if (isFine) fine.push_back({std::move(channel), size - 1, place});
        else mode.channels.push_back(std::move(channel));
    };
    for (std::size_t i = 0; i < channels->size(); ++i) {
        const auto place = part.place("channels") + "[" + std::to_string(i + 1) + "]";
        const auto& one = (*channels)[i];
        bool isFine = false;
        if (!one.is_object() || !one.contains("each_cell")) {
            auto channel = channelFrom(one, place, isFine);
            add(std::move(channel), isFine, place);
            continue;
        }
        // Les mêmes canaux pour chaque cellule, dans l'ordre des cellules ou dans celui qui est écrit.
        const Part group(one, place);
        std::vector<std::pair<Channel, bool>> each;
        if (const auto* list = group.list("each_cell", 64))
            for (const auto& c : *list) {
                auto channel = channelFrom(c, group.place("each_cell"), isFine);
                each.emplace_back(std::move(channel), isFine);
            }
        if (each.empty()) refuse(place, tr("the mode has no channel"));
        std::vector<int> order;
        if (const auto* list = group.list("cells", kMostCells)) for (const auto& c : *list) order.push_back(whole(c, group.place("cells"), 1, kMostCells) - 1);
        else for (int c = 0; c < cells; ++c) order.push_back(c);
        for (const int cell : order)
            for (auto [channel, thin] : each) { channel.cell = cell; add(std::move(channel), thin, place); }
    }
    // Un canal fin va au dernier canal de même fonction écrit avant lui ; à défaut, au premier écrit après.
    const auto none = mode.channels.size();
    std::vector<std::size_t> owner(fine.size(), none);
    std::vector<bool> thin(static_cast<std::size_t>(size) + 1), owned(none);
    for (const auto& one : fine) thin[static_cast<std::size_t>(one.at)] = true;
    std::vector<int> main;                                  // place de chaque canal principal
    for (int at = 0; const auto& channel : mode.channels) {
        while (at < size && thin[static_cast<std::size_t>(at)]) ++at;
        main.push_back(at);
        at += channel.bytes;
    }
    for (std::size_t f = 0; f < fine.size(); ++f) {
        for (std::size_t i = 0; i < none; ++i) {
            const auto& c = mode.channels[i];
            if (!owned[i] && c.does == fine[f].channel.does && c.cell == fine[f].channel.cell && c.bytes == 1 && (main[i] < fine[f].at || owner[f] == none)) owner[f] = i;
        }
        if (owner[f] == none) refuse(fine[f].place, tr("a fine channel without its main channel"));
        owned[owner[f]] = true;
    }
    for (std::size_t f = 0; f < fine.size(); ++f) {
        mode.channels[owner[f]].bytes = 2;
        mode.channels[owner[f]].fineAt = fine[f].at;
    }
    const auto places = mode.places();
    for (std::size_t i = 0; i < places.size(); ++i) if (mode.channels[i].fineAt == places[i] + 1) mode.channels[i].fineAt = -1;
    return mode;
}

/// Une pièce est un nom de fichier, jamais un chemin : une fiche peut venir de n'importe où.
void takePiece(const Part& part, const char* key, std::string& name) {
    part.take(key, name);
    if (name.find_first_of("/\\:") != std::string::npos || name.starts_with('.')) refuse(part.place(key), tr("a file name is expected, not a path"));
}

} // namespace

FixtureProfile profileFromJson(const std::string& text) {
    if (text.size() > kLongestText) throw std::runtime_error(tr("The fixture file is too large."));
    json read;
    try {
        read = json::parse(text);
    } catch (const json::parse_error& e) {
        const auto upTo = text.begin() + static_cast<std::ptrdiff_t>(std::min(e.byte, text.size()));
        throw std::runtime_error(trWith("The fixture file cannot be read: mistake on line {}.", 1 + std::count(text.begin(), upTo, '\n')));
    }
    const Part all(read, "");
    FixtureProfile profile;
    all.take("id", profile.id);
    all.take("maker", profile.maker);
    all.take("model", profile.model);
    if (profile.model.empty()) refuse("model", tr("the name of the fixture is missing"));
    if (isNoLamp(profile.model)) throw std::runtime_error(tr("BBFx shows lamps only: no laser, smoke or flame."));
    all.take("kind", profile.kind);
    if (const auto& kinds = kindNames(); std::find(kinds.begin(), kinds.end(), profile.kind) == kinds.end()) refuse("kind", trWith("unknown kind of fixture: {}", profile.kind));
    if (const auto* source = all.find("source")) profile.source = words(*source, "source", 1000);
    if (const auto* size = all.list("size", 3)) {
        if (size->size() != 3) refuse("size", tr("three numbers are expected"));
        for (int i = 0; i < 3; ++i) profile.size[i] = number((*size)[i], "size", 0.005f, 50.0f);
    }
    all.take("weight", profile.weight, 0.0f, 5000.0f);
    all.take("watts", profile.watts, 0.0f, 100000.0f);
    all.take("joined", profile.joined, 0.0f, 50.0f);
    all.take("curve", profile.curve);
    if (profile.curve != "linear" && profile.curve != "eye") refuse("curve", tr("linear or eye is expected"));
    all.take("estimated", profile.estimated);
    if (const auto* v = all.find("beam")) {
        const Part beam(*v, "beam");
        beam.pair("angle", profile.beam.narrow, profile.beam.wide, 0.1f, 180.0f);
        if (profile.beam.narrow > profile.beam.wide) std::swap(profile.beam.narrow, profile.beam.wide);
        beam.take("softness", profile.beam.softness, 0.0f, 1.0f);
        beam.take("lens", profile.beam.lens, 0.001f, 2.0f);
        beam.take("lumens", profile.beam.lumens, 0.0f, 2.0e6f);
        beam.take("temperature", profile.beam.temperature, 1000.0f, 20000.0f);
        beam.take("warm_up", profile.beam.warmUp, 0.0f, 5.0f);
    }
    if (const auto* v = all.find("cells")) {
        const Part cells(*v, "cells");
        cells.take("columns", profile.cells.columns, 1, kMostCells);
        cells.take("rows", profile.cells.rows, 1, kMostCells);
        if (profile.cells.columns * profile.cells.rows > kMostCells) refuse("cells", trWith("at most {} entries", kMostCells));
        cells.pair("step", profile.cells.across, profile.cells.down, 0.0f, 5.0f);
        cells.take("colored", profile.cells.colored);
    }
    if (const auto* v = all.find("moves")) {
        const Part moves(*v, "moves");
        moves.take("pan", profile.moves.pan, 0.0f, 36000.0f);
        moves.take("tilt", profile.moves.tilt, 0.0f, 36000.0f);
        moves.take("pan_seconds", profile.moves.panSeconds, 0.05f, 600.0f);
        moves.take("tilt_seconds", profile.moves.tiltSeconds, 0.05f, 600.0f);
    }
    if (const auto* v = all.find("body")) {
        const Part body(*v, "body");
        takePiece(body, "base", profile.body.base);
        takePiece(body, "yoke", profile.body.yoke);
        takePiece(body, "head", profile.body.head);
        body.take("yoke_drop", profile.body.yokeDrop, -20.0f, 20.0f);
        body.take("head_drop", profile.body.headDrop, -20.0f, 20.0f);
        body.take("lens_drop", profile.body.lensDrop, -20.0f, 20.0f);
        body.take("scale", profile.body.scale, 0.01f, 100.0f);
        body.take("like", profile.body.like);
    }
    if (const auto* wheel = all.list("wheel", kMostNames)) for (const auto& c : *wheel) profile.wheel.push_back(color(c, "wheel"));
    if (const auto* gobos = all.list("gobos", kMostNames)) for (const auto& g : *gobos) profile.gobos.push_back(words(g, "gobos"));
    std::set<std::string> names;                            // deux modes ne portent jamais le même nom : c'est par lui qu'on les choisit
    if (const auto* modes = all.list("modes", kMostModes))
        for (std::size_t i = 0; i < modes->size(); ++i) {
            auto mode = modeFrom((*modes)[i], "modes[" + std::to_string(i + 1) + "]", profile.cells.count());
            if (mode.name.empty()) mode.name = trWith("{} channels", mode.footprint());
            const auto base = mode.name;
            for (int n = 2; !names.insert(mode.name).second; ++n) mode.name = base + " (" + std::to_string(n) + ")";
            profile.modes.push_back(std::move(mode));
        }
    return profile;
}

// ── Écriture ──────────────────────────────────────────────────────────────

namespace {

/// Trois ou quatre chiffres suffisent à une mesure : 0.06 et non 0.05999999865889549.
double brief(float value) {
    if (!std::isfinite(value) || value == 0.0f) return 0.0;
    char text[32];
    std::snprintf(text, sizeof(text), "%.6g", static_cast<double>(value));
    return std::strtod(text, nullptr);
}
Kept pairOf(float a, float b) { return Kept::array({brief(a), brief(b)}); }

std::string nameOf(const Channel& channel) {
    const auto& name = doesNames()[static_cast<std::size_t>(channel.does)];
    return channel.bytes == 2 && channel.fineAt < 0 ? name + " 16" : name;
}
Kept channelText(const Channel& channel, bool withCell) {
    const auto name = nameOf(channel);
    const bool plain = channel.rest == usualRest(channel.does) && !channel.inverted && channel.label.empty() && channel.ranges.empty() && (!withCell || channel.cell < 0);
    if (plain) return name;
    Kept out;
    out["does"] = name;
    if (withCell && channel.cell >= 0) out["cell"] = channel.cell + 1;
    if (!channel.label.empty()) out["label"] = channel.label;
    if (channel.rest != usualRest(channel.does)) out["rest"] = brief(channel.rest);
    if (channel.inverted) out["inverted"] = true;
    for (const auto& range : channel.ranges) {
        Kept one;
        one["dmx"] = Kept::array({range.from, range.to});
        one["is"] = range.is;
        if (range.low != 0.0f || range.high != 1.0f) one["value"] = pairOf(range.low, range.high);
        if (range.color != Ogre::ColourValue::White) one["color"] = colorText(range.color);
        if (!range.label.empty()) one["label"] = range.label;
        out["ranges"].push_back(std::move(one));
    }
    return out;
}

/// Les canaux d'un mode ; ceux qui se répètent de cellule en cellule ne s'écrivent qu'une fois.
Kept channelsText(const Mode& mode, int cells) {
    struct Line { int cell = -1; Kept alone, inGroup; };
    std::vector<Line> all(static_cast<std::size_t>(mode.footprint()));
    std::vector<bool> written(all.size());
    const auto places = mode.places();
    for (std::size_t i = 0; i < places.size(); ++i) {
        const auto& channel = mode.channels[i];
        const auto put = [&](int at, Kept alone, Kept inGroup) {
            if (at < 0 || at >= static_cast<int>(all.size())) return;
            all[static_cast<std::size_t>(at)] = {channel.cell, std::move(alone), std::move(inGroup)};
            written[static_cast<std::size_t>(at)] = true;
        };
        put(places[i], channelText(channel, true), channelText(channel, false));
        if (channel.bytes == 2 && channel.fineAt >= 0) {
            const auto name = nameOf(channel) + " fine";
            put(channel.fineAt, channel.cell < 0 ? Kept(name) : Kept({{"does", name}, {"cell", channel.cell + 1}}), Kept(name));
        }
    }
    // Les places du second octet, juste derrière le premier, ne s'écrivent pas.
    for (std::size_t from = 0, to = 0; from <= all.size(); ++from) {
        if (from == all.size()) { all.resize(to); break; }
        if (!written[from]) continue;
        if (to != from) all[to] = std::move(all[from]);
        ++to;
    }
    Kept out = Kept::array();
    for (std::size_t i = 0; i < all.size();) {
        std::size_t group = 0;
        while (i + group < all.size() && all[i + group].cell == all[i].cell) ++group;
        std::vector<int> order;
        if (all[i].cell >= 0) {
            const auto same = [&](std::size_t from) {
                if (from + group > all.size() || (from + group < all.size() && all[from + group].cell == all[from].cell)) return false;
                for (std::size_t k = 0; k < group; ++k)
                    if (all[from + k].cell != all[from].cell || all[from].cell < 0 || all[from + k].inGroup != all[i + k].inGroup) return false;
                return true;
            };
            for (std::size_t from = i; same(from); from += group) order.push_back(all[from].cell);
        }
        if (order.size() < 2) {
            for (std::size_t k = 0; k < group; ++k) out.push_back(all[i + k].alone);
            i += group;
            continue;
        }
        Kept one;
        for (std::size_t k = 0; k < group; ++k) one["each_cell"].push_back(all[i + k].inGroup);
        bool usual = static_cast<int>(order.size()) == cells;
        for (std::size_t k = 0; k < order.size(); ++k) usual = usual && order[k] == static_cast<int>(k);
        if (!usual) for (const int cell : order) one["cells"].push_back(cell + 1);
        out.push_back(std::move(one));
        i += group * order.size();
    }
    return out;
}

/// Une liste ou un groupe court tient sur une ligne.
void write(const Kept& value, int indent, std::string& out) {
    const auto flat = value.dump(-1, ' ', false, Kept::error_handler_t::replace);
    if (!value.is_structured() || value.empty() || (indent > 0 && flat.size() + static_cast<std::size_t>(indent) * 2 < 130)) {
        // Un espace après chaque virgule et chaque deux-points, hors des textes.
        bool inText = false, escaped = false;
        for (const char c : flat) {
            out += c;
            if (escaped) { escaped = false; continue; }
            if (inText && c == '\\') escaped = true;
            else if (c == '"') inText = !inText;
            else if (!inText && (c == ',' || c == ':')) out += ' ';
        }
        return;
    }
    const std::string inner(static_cast<std::size_t>(indent + 1) * 2, ' ');
    out += value.is_object() ? "{\n" : "[\n";
    std::size_t left = value.size();
    for (auto it = value.begin(); it != value.end(); ++it) {
        out += inner;
        if (value.is_object()) out += Kept(it.key()).dump(-1, ' ', false, Kept::error_handler_t::replace) + ": ";
        write(*it, indent + 1, out);
        out += --left ? ",\n" : "\n";
    }
    out += std::string(static_cast<std::size_t>(indent) * 2, ' ') + (value.is_object() ? "}" : "]");
}

} // namespace

std::string profileToJson(const FixtureProfile& profile) {
    Kept out;
    if (!profile.id.empty()) out["id"] = profile.id;
    out["maker"] = profile.maker;
    out["model"] = profile.model;
    out["kind"] = profile.kind;
    if (!profile.source.empty()) out["source"] = profile.source;
    out["size"] = Kept::array({brief(profile.size.x), brief(profile.size.y), brief(profile.size.z)});
    if (profile.weight > 0.0f) out["weight"] = brief(profile.weight);
    if (profile.watts > 0.0f) out["watts"] = brief(profile.watts);
    if (profile.joined > 0.0f) out["joined"] = brief(profile.joined);
    if (profile.curve != "linear") out["curve"] = profile.curve;
    if (profile.estimated) out["estimated"] = true;
    auto& beam = out["beam"];
    beam["angle"] = pairOf(profile.beam.narrow, profile.beam.wide);
    beam["softness"] = brief(profile.beam.softness);
    beam["lens"] = brief(profile.beam.lens);
    beam["lumens"] = brief(profile.beam.lumens);
    beam["temperature"] = brief(profile.beam.temperature);
    if (profile.beam.warmUp > 0.0f) beam["warm_up"] = brief(profile.beam.warmUp);
    if (profile.cells.count() > 1 || !profile.cells.colored) {
        auto& cells = out["cells"];
        cells["columns"] = profile.cells.columns;
        cells["rows"] = profile.cells.rows;
        cells["step"] = pairOf(profile.cells.across, profile.cells.down);
        cells["colored"] = profile.cells.colored;
    }
    if (profile.isMoving()) {
        auto& moves = out["moves"];
        moves["pan"] = brief(profile.moves.pan);
        moves["tilt"] = brief(profile.moves.tilt);
        moves["pan_seconds"] = brief(profile.moves.panSeconds);
        moves["tilt_seconds"] = brief(profile.moves.tiltSeconds);
    }
    auto& body = out["body"];
    // Un corps de la maison se déduit de sa fiche ; celui d'un fichier reçu s'écrit, la maison en secours.
    const auto& piece = profile.body.head.empty() ? profile.body.base : profile.body.head;
    if (!profile.body.like.empty()) body["like"] = profile.body.like;
    if (profile.body.like.empty() || (!piece.empty() && !piece.starts_with("stage_"))) {
        if (profile.body.scale != 1.0f) body["scale"] = brief(profile.body.scale);
        if (!profile.body.base.empty()) body["base"] = profile.body.base;
        if (!profile.body.yoke.empty()) body["yoke"] = profile.body.yoke;
        if (!profile.body.head.empty()) body["head"] = profile.body.head;
        body["yoke_drop"] = brief(profile.body.yokeDrop);
        body["head_drop"] = brief(profile.body.headDrop);
        body["lens_drop"] = brief(profile.body.lensDrop);
    }
    for (const auto& c : profile.wheel) out["wheel"].push_back(colorText(c));
    for (const auto& g : profile.gobos) out["gobos"].push_back(g);
    for (const auto& mode : profile.modes) {
        Kept one;
        one["name"] = mode.name;
        if (mode.block > 0) one["block"] = mode.block;
        if (mode.shared > 1) one["shared"] = mode.shared;
        one["channels"] = channelsText(mode, profile.cells.count());
        out["modes"].push_back(std::move(one));
    }
    std::string text;
    write(out, 0, text);
    return text + "\n";
}

} // namespace bbfx::light
