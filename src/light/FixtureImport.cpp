#include "FixtureImport.h"

#include "FixtureDraft.h"
#include "../core/Language.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>

/// Open Fixture Library : https://github.com/OpenLightingProject/open-fixture-library, docs/fixture-format.md.
namespace bbfx::light {

using json = nlohmann::ordered_json;            // l'ordre des groupes de pixels compte
using namespace draft;

namespace {

constexpr std::size_t kMostChannels = 2000, kMostPixels = 4096, kMostNamed = 60000, kMostText = 1u << 20;

const json& none() { static const json empty; return empty; }
const json& at(const json& object, const char* key) {
    if (!object.is_object()) return none();
    const auto found = object.find(key);
    return found == object.end() ? none() : *found;
}
std::string words(const json& value) { return value.is_string() ? tidy(value.get_ref<const std::string&>()) : std::string(); }
float number(const json& value, float otherwise = 0.0f) {
    if (!value.is_number()) return otherwise;
    const auto read = value.get<double>();
    return std::isfinite(read) ? static_cast<float>(std::clamp(read, -1e7, 1e7)) : otherwise;
}

/// Une grandeur écrite « 12Hz », « 540deg », « slow CW » : un nombre et son unité ; un mot vaut un pourcentage.
struct Amount { float value = 0.0f; std::string unit; };
std::optional<Amount> amountOf(const json& value) {
    if (value.is_number()) return Amount{number(value), ""};
    if (!value.is_string()) return std::nullopt;
    static const std::map<std::string, float> spoken = {
        {"fast", 100.0f}, {"slow", 1.0f}, {"stop", 0.0f}, {"slow reverse", -1.0f}, {"fast reverse", -100.0f}, {"fast CW", 100.0f}, {"slow CW", 1.0f},
        {"slow CCW", -1.0f}, {"fast CCW", -100.0f}, {"off", 0.0f}, {"low", 1.0f}, {"high", 100.0f}, {"dark", 1.0f}, {"bright", 100.0f}, {"open", 100.0f},
        {"closed", 0.0f}, {"narrow", 0.0f}, {"wide", 100.0f}, {"near", 0.0f}, {"far", 100.0f}, {"out", 0.0f}, {"in", 100.0f}, {"warm", 100.0f}, {"cold", -100.0f},
        {"default", 0.0f}, {"CTO", 100.0f}, {"CTB", -100.0f}, {"short", 1.0f}, {"long", 100.0f}, {"instant", 0.0f}};
    const auto text = words(value);
    if (const auto found = spoken.find(text); found != spoken.end()) return Amount{found->second, "%"};
    std::size_t place = 0;
    float read = 0.0f;
    if (!numberIn(text, place, read)) return std::nullopt;
    return Amount{text.starts_with('-') ? -read : read, text.substr(place)};
}
/// Les deux bouts d'une grandeur : `speedStart` et `speedEnd`, ou `speed` pour les deux.
struct Ends { Amount low, high; };
std::optional<Ends> endsOf(const json& capability, const std::string& key) {
    const auto low = amountOf(at(capability, (key + "Start").c_str())), high = amountOf(at(capability, (key + "End").c_str()));
    if (low && high) return Ends{*low, *high};
    if (const auto both = amountOf(at(capability, key.c_str()))) return Ends{*both, *both};
    return std::nullopt;
}
float flashes(const Amount& a) { return a.unit == "%" ? (a.value == 0.0f ? 0.0f : 1.0f + std::abs(a.value) * 0.19f) : a.unit == "bpm" ? a.value / 60.0f : a.unit == "ms" ? 1000.0f / std::max(a.value, 1.0f) : a.unit == "s" ? 1.0f / std::max(a.value, 0.01f) : a.value; }
float turns(const Amount& a) { return a.unit == "%" ? a.value * 0.01f : a.unit == "rpm" ? a.value / 60.0f : a.value; }

struct Capability { int from = 0, to = 255; std::string type, comment; const json* at = nullptr; int width() const { return to - from + 1; } };

/// Une fiche en cours de lecture.
struct Reader {
    const json& all;
    FixtureProfile profile;
    Facts facts;
    struct Known { const json* definition = nullptr; std::string key; std::string fineOf; int cell = -1; bool still = false; };
    std::map<std::string, Known> channels;                                                  // par leur nom dans un mode
    std::map<std::string, std::string> switched;                                            // canal changeant : celui d'office
    std::map<std::string, int> cells;                                                       // case d'un pixel ou d'un groupe ; -1 : plusieurs
    std::vector<std::string> pixels, groups;
    std::map<std::string, std::array<int, 3>> spots;
    std::map<std::string, int> gobos;                                                       // motif d'une roue : son rang dans la fiche

    explicit Reader(const json& read) : all(read) {}

    // ── Roues ──
    const json& slotAt(const std::string& wheel, float number_) const {
        const auto& slots = at(at(at(all, "wheels"), wheel.c_str()), "slots");
        const auto rank = static_cast<int>(std::lround(number_)) - 1;
        return slots.is_array() && rank >= 0 && rank < static_cast<int>(slots.size()) ? slots[static_cast<std::size_t>(rank)] : none();
    }
    std::string wheelOf(const Capability& c, const std::string& channel) const {
        const auto& wheel = at(*c.at, "wheel");
        if (wheel.is_string()) return words(wheel);
        if (wheel.is_array() && !wheel.empty()) return words(wheel[0]);
        return channel;
    }
    /// Ce que porte une roue : « Color », « Gobo », « Prism », ou rien de connu.
    std::string wheelKind(const std::string& wheel) const {
        std::map<std::string, int> count;
        const auto& slots = at(at(at(all, "wheels"), wheel.c_str()), "slots");
        if (slots.is_array()) for (const auto& slot : slots) ++count[words(at(slot, "type"))];
        for (const char* kind : {"Gobo", "Color", "Prism"}) if (count[kind] > 0 && count[kind] >= static_cast<int>(slots.size()) / 3) return kind;
        return tells(wheel, {"gobo"}) ? "Gobo" : tells(wheel, {"color", "colour"}) ? "Color" : tells(wheel, {"prism"}) ? "Prism" : "";
    }

    // ── Un canal ──
    static std::vector<Capability> capabilitiesOf(const json& definition) {
        std::vector<Capability> out;
        const auto& fine = at(definition, "fineChannelAliases");
        const auto& resolution = at(definition, "dmxValueResolution");
        const int octets = resolution.is_string() ? (words(resolution) == "8bit" ? 1 : words(resolution) == "16bit" ? 2 : 3) : 1 + (fine.is_array() ? static_cast<int>(std::min<std::size_t>(fine.size(), 2)) : 0);
        const double unit = octets == 1 ? 1.0 : octets == 2 ? 256.0 : 65536.0;
        const auto add = [&](const json& one) {
            if (!one.is_object() || out.size() >= 256) return;
            Capability c;
            c.at = &one;
            c.type = words(at(one, "type"));
            c.comment = words(at(one, "comment"));
            const auto& range = at(one, "dmxRange");
            if (range.is_array() && range.size() == 2 && range[0].is_number() && range[1].is_number()) {
                c.from = static_cast<int>(std::clamp(range[0].get<double>() / unit, 0.0, 255.0));
                c.to = static_cast<int>(std::clamp(range[1].get<double>() / unit, 0.0, 255.0));
                if (c.to < c.from) std::swap(c.from, c.to);
            }
            out.push_back(std::move(c));
        };
        if (const auto& one = at(definition, "capability"); one.is_object()) add(one);
        if (const auto& list = at(definition, "capabilities"); list.is_array()) for (const auto& one : list) add(one);
        return out;
    }

    Does doesFor(const Capability& c, const std::string& channel) const {
        static const std::map<std::string, Does> direct = {
            {"Intensity", Does::dimmer}, {"ShutterStrobe", Does::strobe}, {"ColorPreset", Does::colorWheel}, {"ColorTemperature", Does::temperature}, {"Pan", Does::pan},
            {"Tilt", Does::tilt}, {"PanTiltSpeed", Does::speed}, {"Zoom", Does::zoom}, {"BeamAngle", Does::zoom}, {"Focus", Does::focus}, {"Iris", Does::iris},
            {"Frost", Does::frost}, {"Prism", Does::prism}, {"PrismRotation", Does::prismTurn}};
        if (const auto found = direct.find(c.type); found != direct.end()) return found->second;
        if (c.type == "ColorIntensity") {
            static const std::map<std::string, Does> lamps = {
                {"Red", Does::red}, {"Green", Does::green}, {"Blue", Does::blue}, {"White", Does::white}, {"Cold White", Does::white}, {"Warm White", Does::warm},
                {"Amber", Does::amber}, {"UV", Does::uv}, {"Cyan", Does::cyan}, {"Magenta", Does::magenta}, {"Yellow", Does::yellow}};
            const auto found = lamps.find(words(at(*c.at, "color")));
            return found == lamps.end() ? Does::fixed : found->second;                      // citron, indigo : tenus à zéro
        }
        if (c.type == "WheelSlot" || c.type == "WheelShake" || c.type == "WheelRotation" || c.type == "WheelSlotRotation") {
            const auto kind = wheelKind(wheelOf(c, channel));
            const bool turning = c.type == "WheelSlotRotation";
            return kind == "Gobo" ? (turning ? Does::goboTurn : Does::gobo) : kind == "Color" ? Does::colorWheel : kind == "Prism" ? (turning ? Does::prismTurn : Does::prism) : Does::effect;
        }
        return Does::effect;
    }

    /// Ce que fait la plus grande part du canal. Les plages sans fonction n'y comptent pas.
    Does mainOf(const std::vector<Capability>& list, const std::string& channel) const {
        std::map<Does, int> share;
        for (const auto& c : list) if (c.type != "NoFunction" && c.type != "Maintenance" && c.type != "Generic") share[doesFor(c, channel)] += c.width();
        if (share.empty()) return Does::fixed;
        if (share.contains(Does::dimmer) && share[Does::dimmer] >= 64) return Does::dimmer;
        if (share.contains(Does::strobe) && share[Does::strobe] >= 32) return Does::strobe;
        if (share.contains(Does::gobo) && share.contains(Does::goboTurn)) share[Does::gobo] += share[Does::goboTurn];
        if (share.contains(Does::prism)) share[Does::prism] += share[Does::prismTurn];
        return std::max_element(share.begin(), share.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
    }

    Range rangeOf(const Capability& c, Does main, const std::string& channel) {
        Range range;
        range.from = c.from;
        range.to = c.to;
        range.is = "other";
        range.label = tidy(c.comment, 60);
        const auto does = c.type == "NoFunction" ? main : doesFor(c, channel);
        const auto turning = [&](const char* angle) {
            if (const auto speed = endsOf(*c.at, "speed")) {
                range.low = turns(speed->low);
                range.high = turns(speed->high);
                range.is = range.low == 0.0f && range.high == 0.0f ? "stop" : "turn";
            } else if (const auto place = endsOf(*c.at, angle)) {
                const auto degrees = [](const Amount& a) { return a.unit == "%" ? a.value * 3.6f : a.value; };
                range.is = "value";
                range.low = degrees(place->low);
                range.high = degrees(place->high);
            }
        };
        if (does == Does::strobe && c.type == "ShutterStrobe") {
            const auto effect = words(at(*c.at, "shutterEffect"));
            if (effect == "Open") range.is = "open";
            else if (effect == "Closed") range.is = "closed";
            else {
                range.is = at(*c.at, "randomTiming") == true ? "random" : effect == "Strobe" ? "flashes" : "pulses";
                auto ends = endsOf(*c.at, "speed");
                if (!ends) ends = endsOf(*c.at, "duration");
                range.low = ends ? flashes(ends->low) : 1.0f;
                range.high = ends ? flashes(ends->high) : 20.0f;
            }
            return range;
        }
        if (c.type == "NoFunction") {
            if (main == Does::colorWheel && range.label.empty()) range.label = "No function";
            if (main == Does::strobe || main == Does::gobo || main == Does::colorWheel || main == Does::prism) range.is = "open";
            else if (main == Does::goboTurn || main == Does::prismTurn) range.is = "stop";
            return range;
        }
        switch (does) {
            case Does::dimmer: {
                const auto ends = endsOf(*c.at, "brightness");
                range.is = "value";
                range.low = ends ? std::clamp(ends->low.value * 0.01f, 0.0f, 1.0f) : 0.0f;
                range.high = ends ? std::clamp(ends->high.value * 0.01f, 0.0f, 1.0f) : 1.0f;
                break;
            }
            case Does::colorWheel: {
                Ogre::ColourValue color;
                std::string label;
                bool known = false;
                if (c.type == "ColorPreset") {
                    const auto& colors = at(*c.at, "colors");
                    known = colors.is_array() && colors.size() == 1 && colorFromHex(words(colors[0]), color);
                    if (!colors.is_array() && !known) known = colorIn(c.comment, color);
                    if (!known && tells(c.comment, {"open", "white"}) && !colors.is_array()) { color = Ogre::ColourValue::White; known = true; }
                } else if (c.type == "WheelSlot" && at(*c.at, "slotNumber").is_number()) {
                    const float rank = number(at(*c.at, "slotNumber"));
                    if (rank == std::floor(rank)) {
                        const auto& slot = slotAt(wheelOf(c, channel), rank);
                        const auto kind = words(at(slot, "type"));
                        label = words(at(slot, "name"));
                        const auto& colors = at(slot, "colors");
                        if (kind == "Open") { color = Ogre::ColourValue::White; known = true; }
                        else if (kind == "Color") {
                            known = colors.is_array() && !colors.empty() && colorFromHex(words(colors[0]), color);
                            if (!known) known = colorIn(label, color);
                        }
                    }
                }
                if (!known) break;
                if (!label.empty()) range.label = tidy(label, 60);
                range.is = std::min({color.r, color.g, color.b}) > 0.97f ? "open" : "color";
                range.color = color;
                if (range.is == "color" && profile.wheel.size() < 100 && std::find(profile.wheel.begin(), profile.wheel.end(), color) == profile.wheel.end()) profile.wheel.push_back(color);
                break;
            }
            case Does::gobo:
                if (c.type == "WheelSlot" && at(*c.at, "slotNumber").is_number()) {
                    const float rank = number(at(*c.at, "slotNumber"));
                    if (rank != std::floor(rank)) break;
                    const auto wheel = wheelOf(c, channel);
                    const auto& slot = slotAt(wheel, rank);
                    const auto kind = words(at(slot, "type"));
                    if (kind == "Open") { range.is = "open"; break; }
                    if (kind == "Closed" || kind == "Iris" || kind == "Frost") break;
                    auto label = words(at(slot, "name"));
                    if (label.empty()) label = c.comment;
                    const auto key = wheel + "/" + std::to_string(static_cast<int>(rank));
                    if (!gobos.contains(key)) gobos[key] = addGobo(profile, label);
                    range.is = "gobo";
                    range.low = range.high = static_cast<float>(gobos[key]);
                    if (!label.empty()) range.label = tidy(label, 60);
                }
                break;
            case Does::prism: case Does::prismTurn:
                if (main == Does::prism) {                                                  // ses facettes, écrites ou les trois d'usage
                    float facets = 3.0f;
                    std::size_t place = 0;
                    if (c.type == "WheelSlot") {
                        const auto& slot = slotAt(wheelOf(c, channel), number(at(*c.at, "slotNumber")));
                        if (words(at(slot, "type")) == "Open") { range.is = "open"; break; }
                        facets = number(at(slot, "facets"), 3.0f);
                    } else if (tells(c.comment, {"facet"}) && !numberIn(c.comment, place, facets)) facets = 3.0f;
                    range.is = "value";
                    range.low = range.high = std::clamp(facets, 2.0f, 12.0f);
                } else turning("angle");
                break;
            case Does::goboTurn: turning("angle"); break;
            case Does::temperature:
                if (const auto ends = endsOf(*c.at, "colorTemperature")) {
                    const auto kelvins = [](const Amount& a) { return a.unit == "%" ? 6500.0f - a.value * 33.0f : a.value; };
                    range.is = "value";
                    range.low = kelvins(ends->low);
                    range.high = kelvins(ends->high);
                }
                break;
            case Does::iris:
                if (const auto ends = endsOf(*c.at, "openPercent")) {
                    range.is = "value";
                    range.low = ends->low.value * 0.01f;
                    range.high = ends->high.value * 0.01f;
                }
                break;
            default: break;
        }
        return range;
    }

    Channel channelOf(const json& definition, const std::string& name) {
        Channel channel;
        const auto list = capabilitiesOf(definition);
        channel.does = mainOf(list, name);
        if (channel.does == Does::dimmer && says(name, {"hue", "saturation"})) channel.does = Does::effect;         // une teinte ne suit pas le niveau
        channel.label = tidy(name, 60);
        const Capability* main = nullptr;                                                   // la plus large plage de sa fonction
        for (const auto& c : list) if (doesFor(c, name) == channel.does && (!main || c.width() > main->width())) main = &c;
        const auto backward = [&](const char* key) { const auto ends = main ? endsOf(*main->at, key) : std::nullopt; return ends && ends->low.value > ends->high.value; };

        // ── Repos ── celui de la fiche, sinon une plage sans effet.
        const auto& written = at(definition, "defaultValue");
        const auto& aliases = at(definition, "fineChannelAliases");
        const auto& resolution = at(definition, "dmxValueResolution");
        const double full = resolution.is_string() ? (words(resolution) == "8bit" ? 255.0 : words(resolution) == "16bit" ? 65535.0 : 16777215.0)
                          : aliases.is_array() && !aliases.empty() ? (aliases.size() > 1 ? 16777215.0 : 65535.0) : 255.0;
        std::vector<Range> places;                                                          // ce que dit chaque position, pour un canal non conduit
        for (const auto& c : list) { auto& place = places.emplace_back(); place.from = c.from; place.to = c.to; place.label = c.type == "NoFunction" ? "No function" : tidy(c.comment.empty() ? c.type : c.comment, 60); }
        const bool smokes = std::any_of(list.begin(), list.end(), [](const Capability& c) { return c.type.starts_with("Fog"); });
        if (smokes || isForbidden(name)) {                                                  // un laser, de la fumée au milieu d'une lampe : tenus éteints
            channel.does = Does::effect;
            if (!isForbidden(channel.label)) channel.label = "Fog: " + channel.label;
            settle(channel, places);
            return channel;
        }
        bool said = false;
        if (written.is_number()) { channel.rest = static_cast<float>(std::clamp(written.get<double>() / full, 0.0, 1.0)); said = true; }
        else if (const auto text = words(written); text.ends_with('%')) { channel.rest = std::clamp(amountOf(written).value_or(Amount{}).value * 0.01f, 0.0f, 1.0f); said = true; }
        else if (channel.does == Does::effect || channel.does == Does::fixed) { settle(channel, places); return channel; }
        else for (const auto& c : list) if (c.type == "NoFunction") { channel.rest = c.from == 0 ? 0.0f : static_cast<float>((c.from + c.to) / 2) / 255.0f; said = true; break; }

        switch (channel.does) {
            case Does::pan: case Does::tilt: {
                channel.inverted = backward("angle");
                float& course = channel.does == Does::pan ? profile.moves.pan : profile.moves.tilt;
                if (const auto ends = main ? endsOf(*main->at, "angle") : std::nullopt; ends && ends->low.unit == "deg") course = std::max(course, std::abs(ends->high.value - ends->low.value));
                if (!said) channel.rest = 0.5f;
                break;
            }
            case Does::zoom: {
                channel.inverted = backward("angle");
                if (const auto ends = main ? endsOf(*main->at, "angle") : std::nullopt; ends && ends->low.unit == "deg") {
                    facts.narrow = std::min(ends->low.value, ends->high.value);
                    facts.wide = std::max(ends->low.value, ends->high.value);
                }
                break;
            }
            case Does::focus: channel.inverted = backward("distance"); if (!said) channel.rest = 0.5f; break;
            case Does::frost: channel.inverted = backward("frostIntensity"); channel.rest = channel.inverted ? 1.0f : 0.0f; break;
            case Does::speed: if (main) if (const auto ends = endsOf(*main->at, "speed")) channel.rest = ends->high.value > ends->low.value ? 1.0f : 0.0f; break;
            case Does::iris: if (!said) channel.rest = backward("openPercent") ? 0.0f : 1.0f; break;
            case Does::effect: case Does::fixed: settle(channel, places, channel.rest); return channel;
            default: if (isIntensity(channel.does)) channel.rest = 0.0f; break;
        }
        if (const bool colored = channel.does >= Does::red && channel.does <= Does::yellow; colored) return channel;
        for (const auto& c : list) channel.ranges.push_back(rangeOf(c, channel.does, name));
        if (channel.does == Does::dimmer) {
            // Un gradateur qui prend tout le canal n'a pas besoin de plages.
            if (main && main->width() >= 230) {
                channel.inverted = channel.ranges.empty() ? false : backward("brightness");
                channel.ranges.clear();
            }
        } else if (channel.does == Does::strobe || channel.does == Does::gobo || channel.does == Does::colorWheel || channel.does == Does::prism) {
            channel.rest = middleOf(channel, "open", said ? channel.rest : 0.0f);
            if (channel.does == Does::strobe && list.size() == 1 && middleOf(channel, "flashes", -1.0f) >= 0.0f) channel.rest = 0.0f;
        } else if (channel.does == Does::goboTurn || channel.does == Does::prismTurn) {
            if (!said) channel.rest = middleOf(channel, "stop", 0.0f);
        } else if (channel.does != Does::temperature && channel.does != Does::iris) channel.ranges.clear();
        return channel;
    }

    // ── Pixels ──
    static bool natural(const std::string& a, const std::string& b) {
        std::size_t i = 0, k = 0;
        const auto digit = [](char c) { return c >= '0' && c <= '9'; };
        while (i < a.size() && k < b.size()) {
            if (digit(a[i]) && digit(b[k])) {
                std::size_t x = i, y = k;
                while (x < a.size() && digit(a[x])) ++x;
                while (y < b.size() && digit(b[y])) ++y;
                const auto bare = [](std::string s) { const auto first = s.find_first_not_of('0'); return first == std::string::npos ? std::string() : s.substr(first); };
                const auto left = bare(a.substr(i, x - i)), right = bare(b.substr(k, y - k));
                if (left.size() != right.size()) return left.size() < right.size();
                if (left != right) return left < right;
                i = x;
                k = y;
            } else {
                const auto left = lower(a.substr(i, 1)), right = lower(b.substr(k, 1));
                if (left != right) return left < right;
                ++i;
                ++k;
            }
        }
        return a.size() - i < b.size() - k;
    }

    void takeMatrix() {
        const auto& matrix = at(all, "matrix");
        if (!matrix.is_object()) return;
        std::array<int, 3> size{1, 1, 1};
        bool full = true;
        if (const auto& keys = at(matrix, "pixelKeys"); keys.is_array()) {
            size = {0, 0, static_cast<int>(keys.size())};
            for (std::size_t z = 0; z < keys.size(); ++z) {
                if (!keys[z].is_array()) return;
                size[1] = std::max(size[1], static_cast<int>(keys[z].size()));
                for (std::size_t y = 0; y < keys[z].size(); ++y) {
                    if (!keys[z][y].is_array()) return;
                    size[0] = std::max(size[0], static_cast<int>(keys[z][y].size()));
                    for (std::size_t x = 0; x < keys[z][y].size(); ++x) {
                        if (!keys[z][y][x].is_string()) { full = false; continue; }
                        if (pixels.size() >= kMostPixels) throw std::runtime_error(trWith("at most {} entries", kMostPixels));
                        pixels.push_back(words(keys[z][y][x]));
                        spots[pixels.back()] = {static_cast<int>(x), static_cast<int>(y), static_cast<int>(z)};
                    }
                }
            }
        } else if (const auto& count = at(matrix, "pixelCount"); count.is_array() && count.size() == 3) {
            for (std::size_t i = 0; i < 3; ++i) size[i] = static_cast<int>(std::clamp(number(count[i], 1.0f), 1.0f, 4096.0f));
            if (static_cast<std::size_t>(size[0]) * static_cast<std::size_t>(size[1]) > kMostPixels || static_cast<std::size_t>(size[0]) * static_cast<std::size_t>(size[1]) * static_cast<std::size_t>(size[2]) > kMostPixels)
                throw std::runtime_error(trWith("at most {} entries", kMostPixels));
            std::vector<int> axes;
            for (int i = 0; i < 3; ++i) if (size[static_cast<std::size_t>(i)] > 1) axes.push_back(i);
            for (int z = 0; z < size[2]; ++z) for (int y = 0; y < size[1]; ++y) for (int x = 0; x < size[0]; ++x) {
                const std::array<int, 3> spot{x, y, z};
                std::string key;
                for (const int axis : axes) key += (key.empty() ? "" : ", ") + std::to_string(spot[static_cast<std::size_t>(axis)] + 1);
                if (axes.size() > 1) key = "(" + key + ")";
                else if (axes.empty()) key = "1";
                pixels.push_back(key);
                spots[key] = spot;
            }
        }
        if (const auto& named = at(matrix, "pixelGroups"); named.is_object()) for (const auto& [name, group] : named.items()) if (groups.size() < 512) groups.push_back(name);
        full = full && static_cast<int>(pixels.size()) == size[0] * size[1] * size[2];

        // Les modes ne parlent-ils que de groupes ? Chacun est alors une cellule.
        bool single = false, grouped = false;
        const auto see = [&](const std::string& key) { (spots.contains(key) ? single : grouped) = true; };
        if (const auto& modes = at(all, "modes"); modes.is_array())
            for (const auto& mode : modes)
                if (const auto& list = at(mode, "channels"); list.is_array())
                    for (const auto& one : list)
                        if (one.is_object()) {
                            const auto& each = at(one, "repeatFor");
                            if (each.is_array()) for (const auto& key : each) see(words(key));
                            else if (words(each) == "eachPixelGroup") grouped = true;
                            else single = true;
                        }
        if (!single && grouped && groups.size() > 1) {
            const bool tall = size[1] > size[0];
            profile.cells.columns = tall ? 1 : static_cast<int>(groups.size());
            profile.cells.rows = tall ? static_cast<int>(groups.size()) : 1;
            for (std::size_t i = 0; i < groups.size(); ++i) cells[groups[i]] = static_cast<int>(i);
            return;
        }
        const int across = size[0], down = size[1] > 1 ? size[1] : size[2];
        if (!full || pixels.size() < 2 || (size[1] > 1 && size[2] > 1)) return;
        profile.cells.columns = across;
        profile.cells.rows = down;
        for (const auto& [key, spot] : spots) cells[key] = spot[0] + (size[1] > 1 ? spot[1] : spot[2]) * across;
        const auto& laid = at(at(all, "physical"), "matrixPixels");
        const auto& dimensions = at(laid, "dimensions");
        const auto& spacing = at(laid, "spacing");
        if (dimensions.is_array() && dimensions.size() == 3 && spacing.is_array() && spacing.size() == 3) {
            const std::size_t second = size[1] > 1 ? 1 : 2;
            profile.cells.across = (number(dimensions[0]) + number(spacing[0])) * 0.001f;
            profile.cells.down = (number(dimensions[second]) + number(spacing[second])) * 0.001f;
        }
    }
    std::vector<std::string> keysFor(const json& each) const {
        std::vector<std::string> keys;
        if (each.is_array()) { for (const auto& key : each) if (keys.size() < kMostPixels) keys.push_back(words(key)); return keys; }
        const auto text = words(each);
        if (text == "eachPixelGroup") return groups;
        keys = pixels;
        if (text == "eachPixelABC") { std::sort(keys.begin(), keys.end(), natural); return keys; }
        if (text.size() == 12 && text.starts_with("eachPixel")) {
            const std::array<int, 3> order{text[9] - 'X', text[10] - 'X', text[11] - 'X'};
            if (std::any_of(order.begin(), order.end(), [](int axis) { return axis < 0 || axis > 2; })) return keys;
            std::stable_sort(keys.begin(), keys.end(), [&](const std::string& a, const std::string& b) {
                const auto &p = spots.at(a), &q = spots.at(b);
                for (const int i : {2, 1, 0}) { const auto axis = static_cast<std::size_t>(order[static_cast<std::size_t>(i)]); if (p[axis] != q[axis]) return p[axis] < q[axis]; }
                return false;
            });
        }
        return keys;
    }

    // ── Les canaux par leur nom ──
    static std::string filled(std::string text, const std::string& key) {
        for (std::size_t place = 0; (place = text.find("$pixelKey", place)) != std::string::npos; place += key.size()) text.replace(place, 9, key);
        return text;
    }
    void name(const std::string& key, const json& definition, const std::string& pixel, bool templated) {
        const int cell = pixel.empty() ? -1 : cells.contains(pixel) ? cells.at(pixel) : -1;
        const auto put = [&](const std::string& as, Known known) { if (channels.size() < kMostNamed) (templated ? channels.try_emplace(as, known) : channels.insert_or_assign(as, known)); };
        put(filled(key, pixel), {&definition, filled(key, pixel), "", cell, false});
        const auto& fine = at(definition, "fineChannelAliases");
        if (fine.is_array()) for (std::size_t i = 0; i < std::min<std::size_t>(fine.size(), 3); ++i)
            put(filled(words(fine[i]), pixel), {&definition, filled(words(fine[i]), pixel), i ? "" : filled(key, pixel), cell, i > 0});
    }
    void takeChannels() {
        const auto& known = at(all, "availableChannels");
        const auto& templates = at(all, "templateChannels");
        if (known.is_object()) {
            if (known.size() > kMostChannels) throw std::runtime_error(trWith("at most {} entries", kMostChannels));
            for (const auto& [key, definition] : known.items()) if (definition.is_object()) name(key, definition, "", false);
        }
        if (templates.is_object()) {
            if (templates.size() * (pixels.size() + groups.size()) > kMostNamed) throw std::runtime_error(trWith("at most {} entries", kMostNamed));
            for (const auto& [key, definition] : templates.items())
                if (definition.is_object()) for (const auto* list : {&pixels, &groups}) for (const auto& pixel : *list) name(key, definition, pixel, true);
        }
        // Un canal qui change de fonction selon un autre : on garde celle d'office.
        if (known.is_object())
            for (const auto& [key, definition] : known.items()) {
                const auto list = capabilitiesOf(definition);
                const auto& written = at(definition, "defaultValue");
                const auto& fine = at(definition, "fineChannelAliases");
                float rest = number(written);
                if (fine.is_array() && !fine.empty() && rest > 255.0f) rest /= 256.0f;
                for (int pass = 0; pass < 2; ++pass)
                    for (const auto& c : list) {
                        if (pass == 0 && (rest < static_cast<float>(c.from) || rest >= static_cast<float>(c.to) + 1.0f)) continue;
                        const auto& changes = at(*c.at, "switchChannels");
                        if (changes.is_object()) for (const auto& [alias, target] : changes.items()) switched.try_emplace(alias, words(target));
                    }
            }
    }

    Slot slotFor(const std::string& wanted) {
        auto key = wanted;
        if (const auto change = switched.find(key); change != switched.end() && !channels.contains(key)) key = change->second;
        const auto found = channels.find(key);
        if (found == channels.end()) return still(wanted);
        const auto& known = found->second;
        Slot slot;
        if (known.still) slot = still(known.key);
        else if (known.fineOf.empty()) slot.channel = channelOf(*known.definition, known.key);
        slot.name = known.key;
        slot.fineOf = known.fineOf;
        slot.channel.cell = known.cell;
        return slot;
    }

    void takeModes() {
        const auto& modes = at(all, "modes");
        if (!modes.is_array()) return;
        for (const auto& mode : modes) {
            if (profile.modes.size() >= 100) break;
            const auto& list = at(mode, "channels");
            if (!list.is_array()) continue;
            std::vector<Slot> slots;
            const auto isFull = [&] { return slots.size() > 512; };                          // plus qu'un univers : le mode ne se garde pas, inutile de continuer
            const auto add = [&](const json& one) {
                if (!isFull()) slots.push_back(one.is_string() ? slotFor(words(one)) : still("", 0.0f, Does::fixed));
            };
            for (const auto& one : list) {
                if (isFull()) break;
                if (!one.is_object()) { add(one); continue; }
                const auto& inside = at(one, "templateChannels");
                if (!inside.is_array() || inside.empty()) continue;
                const auto keys = keysFor(at(one, "repeatFor"));
                const auto put = [&](const std::string& key, const json& channel) { channel.is_string() ? add(json(filled(words(channel), key))) : add(none()); };
                if (words(at(one, "channelOrder")) == "perChannel") { for (const auto& channel : inside) for (const auto& key : keys) { if (isFull()) break; put(key, channel); } }
                else for (const auto& key : keys) for (const auto& channel : inside) { if (isFull()) break; put(key, channel); }
            }
            if (!isFull() && !slots.empty()) profile.modes.push_back(gather(words(at(mode, "name")), slots));
        }
    }

    void takePhysical() {
        const auto& physical = at(all, "physical");
        const auto& dimensions = at(physical, "dimensions");
        profile.size = Ogre::Vector3::ZERO;
        if (dimensions.is_array() && dimensions.size() == 3) for (int i = 0; i < 3; ++i) profile.size[i] = number(dimensions[static_cast<std::size_t>(i)]) * 0.001f;
        profile.weight = std::clamp(number(at(physical, "weight")), 0.0f, 5000.0f);
        profile.watts = std::clamp(number(at(physical, "power")), 0.0f, 100000.0f);
        const auto& bulb = at(physical, "bulb");
        facts.bulb = words(at(bulb, "type"));
        facts.kelvins = number(at(bulb, "colorTemperature"));
        facts.lumens = number(at(bulb, "lumens"));
        const auto& lens = at(physical, "lens");
        facts.lens = words(at(lens, "name"));
        if (const auto& angles = at(lens, "degreesMinMax"); angles.is_array() && angles.size() == 2) { facts.narrow = number(angles[0]); facts.wide = number(angles[1]); }
        const auto& focus = at(physical, "focus");
        const auto course = [](const json& value) { return value.is_string() ? 540.0f : std::clamp(number(value), 0.0f, 36000.0f); };       // « infinite »
        profile.moves.pan = course(at(focus, "panMax"));
        profile.moves.tilt = course(at(focus, "tiltMax"));
    }
};

} // namespace

FixtureProfile fromOpenFixtureLibrary(const std::string& text, const std::string& maker, const std::string& name) {
    if (text.size() > kMostText) throw std::runtime_error(tr("The fixture file is too large."));
    // Cet objet garde l'ordre écrit et cherche chaque clé en les parcourant toutes : leur nombre se borne pendant la lecture.
    std::vector<std::size_t> keys;
    const auto read = json::parse(text, [&keys](int depth, json::parse_event_t event, json&) {
        keys.resize(static_cast<std::size_t>(std::max(depth, 0)) + 1);
        if (event == json::parse_event_t::key && ++keys.back() > kMostChannels) throw std::runtime_error(trWith("at most {} entries", kMostChannels));
        return true;
    }, false);
    if (!read.is_object() || !at(read, "modes").is_array()) throw std::runtime_error(tr("This is not a fixture of the Open Fixture Library."));
    Reader reader(read);
    auto& profile = reader.profile;
    profile.maker = maker;
    profile.model = words(at(read, "name"));
    if (profile.model.empty()) profile.model = name;
    if (const auto& kinds = at(read, "categories"); kinds.is_array()) for (const auto& kind : kinds) reader.facts.type += words(kind) + ", ";
    std::string authors;
    if (const auto& list = at(at(read, "meta"), "authors"); list.is_array()) for (const auto& one : list) if (authors.size() < 200) authors += (authors.empty() ? "" : ", ") + words(one);
    profile.source = "Open Fixture Library (MIT)" + (authors.empty() ? "" : ", by " + authors);
    reader.takePhysical();
    reader.takeMatrix();
    reader.takeChannels();
    reader.takeModes();
    finish(profile, reader.facts);
    return profile;
}

} // namespace bbfx::light
