#include "FixtureImport.h"

#include "FixtureDraft.h"
#include "../core/Language.h"

#include <pugixml.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>

/// Fiches de QLC+ (.qxf) : https://github.com/mcallegari/qlcplus, resources/schemas/fixture.xsd.
namespace bbfx::light {

using namespace draft;

namespace {

constexpr std::size_t kMostChannels = 2048;

std::string text(const char* value) { return tidy(value); }

struct Capability { int from, to; std::string preset, first, second, label; int width() const { return to - from + 1; } };

/// « du rapide au lent » : le mot qui vient d'abord.
bool fastFirst(const std::string& label) {
    const auto low = lower(label);
    const auto fast = std::min(low.find("fast"), low.find("high")), slow = std::min(low.find("slow"), low.find("low"));
    return fast < slow;
}
/// Les éclats par seconde écrits dans le texte, sinon ceux d'usage, dans l'ordre où ils viennent.
void rates(const std::string& label, Range& range) {
    std::size_t at = 0;
    float a = 0.0f, b = 0.0f;
    const auto low = lower(label);
    if (low.find("hz") != std::string::npos && numberIn(low, at, a) && a > 0.0f && a <= 60.0f) {
        range.low = a;
        range.high = numberIn(low, at, b) && b > 0.0f && b <= 60.0f ? b : a;
        return;
    }
    range.low = 1.0f;
    range.high = 20.0f;
    if (fastFirst(label)) std::swap(range.low, range.high);
}

struct Reader {
    FixtureProfile profile;
    Facts facts;
    std::map<std::string, pugi::xml_node> channels;
    std::map<std::string, Slot> read;                                                       // chaque canal ne se lit qu'une fois

    static std::vector<Capability> capabilitiesOf(const pugi::xml_node& channel) {
        std::vector<Capability> out;
        for (const auto one : channel.children("Capability")) {
            if (out.size() >= 256) break;
            Capability c{std::clamp(one.attribute("Min").as_int(), 0, 255), std::clamp(one.attribute("Max").as_int(255), 0, 255), text(one.attribute("Preset").value()),
                         text(one.attribute("Res1").value()), text(one.attribute("Res2").value()), text(one.child_value())};
            if (c.first.empty()) c.first = text(one.attribute("Res").value()).empty() ? text(one.attribute("Color").value()) : text(one.attribute("Res").value());
            if (c.to < c.from) std::swap(c.from, c.to);
            out.push_back(std::move(c));
        }
        return out;
    }

    // ── Plages ──
    static Range plainRange(const Capability& c) {
        Range range;
        range.from = c.from;
        range.to = c.to;
        range.is = "other";
        range.label = tidy(c.label, 60);
        return range;
    }
    /// La lampe allumée, sans éclat. Une position qui rallume une lampe à décharge n'en est pas une.
    static bool isOpen(const std::string& label) {
        return tells(label, {"open", "full", "lamp on", "led on", "leds on", "light on", "lights on", "on the light", "solid on", "always on"}) || lower(label) == "on";
    }
    static Range strobeRange(const Capability& c) {
        auto range = plainRange(c);
        const auto& p = c.preset;
        if (isHarmful(c.label)) return range;                                               // « Lamp off » n'est pas un obturateur fermé
        const bool steady = tells(c.label, {"no strobe", "no function", "not used", "no effect", "strobe off", "without strobe", "unused", "steady", "strobo off", "no flash", "strobe effect off", "flash off"});
        const bool moves = !steady && tells(c.label, {"strob", "flash", "puls", "ramp", "slow", "fast", " hz", "random"});
        const bool shut = lower(c.label).starts_with("closed") || lower(c.label) == "blackout" || tells(c.label, {"led off", "leds off", "light off", "lights off"});
        if (p == "ShutterOpen") range.is = shut ? "closed" : "open";                        // l'étiquette l'emporte sur un préréglage pris au hasard
        else if (p == "ShutterClose") range.is = "closed";
        else if (p.starts_with("StrobeRandom")) range.is = "random";
        else if (p.starts_with("Strobe")) range.is = "flashes";
        else if (p.starts_with("Pulse") || p.starts_with("Ramp")) range.is = "pulses";
        else if (!moves && !lower(c.label).starts_with("open") && tells(c.label, {"closed", "blackout", "light off", "lights off", "led off", "leds off", "light is off"})) range.is = "closed";
        else if (tells(c.label, {"random"})) range.is = "random";
        else if (steady) range.is = "open";
        else if (tells(c.label, {"puls", "ramp", "lightning", "fade", "burst", "spike"})) range.is = "pulses";
        else if (tells(c.label, {"strob", "flash", "slow", "shake", " hz", "shutter speed"})) range.is = "flashes";
        else if (isOpen(c.label)) range.is = "open";
        else if (tells(c.label, {"close", "black", "shut", "no light", "dark"}) || lower(c.label) == "off") range.is = "closed";
        if (range.is == "flashes" || range.is == "pulses" || range.is == "random") {
            const auto low = lower(c.label);
            if (tells(low, {"sound", "music", "audio"}) && !low.starts_with("slow") && !low.starts_with("speed")) { range.is = "other"; return range; }      // ces éclats-là suivent le micro de l'appareil
            std::size_t at = 0;
            float a = 0.0f, b = 0.0f;
            if (p.ends_with("FreqRange") && numberIn(c.first, at, a) && (at = 0, numberIn(c.second, at, b))) { range.low = a; range.high = b; }
            else if (p.ends_with("Frequency") && numberIn(c.first, at, a)) range.low = range.high = a;
            else if (p.ends_with("FastToSlow")) { range.low = 20.0f; range.high = 1.0f; }
            else rates(c.label, range);
        }
        return range;
    }
    static Range turnRange(const Capability& c) {
        auto range = plainRange(c);
        if (isHarmful(c.label)) return range;
        const auto& p = c.preset;
        const auto turning = [&](float low, float high) { range.is = "turn"; range.low = low; range.high = high; };
        if (p == "RotationStop") range.is = "stop";
        else if (p == "RotationClockwiseSlowToFast") turning(0.02f, 1.0f);
        else if (p == "RotationClockwiseFastToSlow") turning(1.0f, 0.02f);
        else if (p == "RotationCounterClockwiseSlowToFast") turning(-0.02f, -1.0f);
        else if (p == "RotationCounterClockwiseFastToSlow") turning(-1.0f, -0.02f);
        else if (p == "RotationClockwise") turning(0.5f, 0.5f);
        else if (p == "RotationCounterClockwise") turning(-0.5f, -0.5f);
        else if (p == "RotationIndexed" || tells(c.label, {"index", "position", "degree", "\xC2\xB0", "0-360", "0 - 360", "angle"})) {
            range.is = "value";
            range.low = 0.0f;
            range.high = c.width() > 8 ? 360.0f : 0.0f;
            std::size_t at = 0;
            float a = 0.0f, b = 0.0f;
            if (numberIn(c.label, at, a) && a <= 720.0f) {
                if (numberIn(c.label, at, b) && b <= 720.0f) { range.low = a; range.high = b; }
                else if (c.width() <= 8 || a < 90.0f) range.low = range.high = a;
                else range.high = a;
            }
        } else if (tells(c.label, {"stop", "no rotation", "no function", "off", "unused"})) range.is = "stop";
        else if (tells(c.label, {"rotat", "slow", "fast", "cw", "clockwise", "forward", "backward", "reverse", "spin", "left", "right"})) {
            const float way = tells(c.label, {"ccw", "counter", "anti", "backward", "reverse", "left"}) ? -1.0f : 1.0f;
            if (fastFirst(c.label)) turning(way, way * 0.02f); else turning(way * 0.02f, way);
        }
        return range;
    }
    /// « Open / White », « Empty position » : la place sans filtre, quoi qu'ajoute la suite.
    static bool opens(const std::string& label) {
        const auto low = lower(label);
        return (low.starts_with("open") || low.starts_with("empty") || low.starts_with("no colo")) && !tells(low, {"+", "rotat", "macro"});
    }
    Range colorRange(const Capability& c) {
        auto range = plainRange(c);
        const auto& p = c.preset;
        Ogre::ColourValue color;
        const bool named = p == "ColorMacro" ? colorFromHex(c.first, color) : p.empty() && c.second.empty() && (colorFromHex(c.first, color) || (!tells(c.label, {"rotat", "rainbow", "cycl", "+", "/", " to ", "->", "fade", "jump", "change", "speed", "auto", "sound", "macro", "scroll", "program"}) && colorIn(c.label, color)));
        if (isHarmful(c.label)) return range;
        if (named && std::min({color.r, color.g, color.b}) <= 0.97f) {
            range.is = "color";
            range.color = color;
            if (profile.wheel.size() < 100 && std::find(profile.wheel.begin(), profile.wheel.end(), color) == profile.wheel.end()) profile.wheel.push_back(color);
        } else if (named || (p.empty() && opens(c.label))) range.is = "open";
        else if (p.empty() && tells(c.label, {"open", "no function", "white", "no color", "no colour", "unused", "nothing", "off"}) && !tells(c.label, {"+", "/", "rotat", "macro"})) range.is = "open";
        return range;
    }
    Range goboRange(const Capability& c) {
        auto range = plainRange(c);
        const auto& p = c.preset;
        if (isHarmful(c.label) || p == "GoboShakeMacro" || tells(c.label, {"shak", "rotat", "scroll", "rainbow", "spin", "cw", "bounc", "wheel", "speed", "auto", "sound", "scan"})) return range;
        if (tells(c.first, {"open.svg", "open.png"}) || tells(c.label, {"open", "no gobo", "no function", "white", "blank", "unused"}) || lower(c.label) == "off") range.is = "open";
        else if (p == "GoboMacro" || (p.empty() && tells(c.label, {"gobo", "pattern", "dot", "star", "beam", "spiral", "glass", "triang", "flower", "circle"}))) {
            range.is = "gobo";
            range.low = range.high = static_cast<float>(addGobo(profile, c.label));
        }
        return range;
    }
    static Range prismRange(const Capability& c) {
        auto range = plainRange(c);
        const auto& p = c.preset;
        if (isHarmful(c.label)) return range;
        if (p == "PrismEffectOff" || (p.empty() && (tells(c.label, {"no prism", "open", "excluded", "no function", "without", "unused", "prism off", "no effect", "not used", "removed", "prism out", "white"}) || lower(c.label) == "off" || lower(c.label) == "none"))) range.is = "open";
        else if (p == "PrismEffectOn" || p.starts_with("Rotation") || tells(c.label, {"prism", "facet", "rotat", "in", "on"})) {
            range.is = "value";
            float facets = 3.0f;
            std::size_t at = 0;
            const auto number = p == "PrismEffectOn" && !c.first.empty() ? c.first : tells(c.label, {"facet"}) ? c.label : std::string();
            if (!numberIn(number, at, facets) || facets < 2.0f || facets > 48.0f) facets = 3.0f;
            range.low = range.high = std::min(facets, 12.0f);
        }
        return range;
    }

    // ── Un canal ──
    /// Fonction, sens et repos que dit un préréglage ; faux s'il n'est pas connu.
    static bool fromPreset(const std::string& preset, Channel& channel) {
        struct Said { Does does; float rest; bool inverted; };
        static const std::map<std::string, Said> all = {
            {"IntensityDimmer", {Does::dimmer, 0, false}}, {"IntensityMasterDimmer", {Does::dimmer, 0, false}}, {"IntensityLightness", {Does::dimmer, 0, false}},
            {"IntensityValue", {Does::dimmer, 0, false}}, {"IntensityRed", {Does::red, 0, false}}, {"IntensityGreen", {Does::green, 0, false}},
            {"IntensityBlue", {Does::blue, 0, false}}, {"IntensityWhite", {Does::white, 0, false}}, {"IntensityAmber", {Does::amber, 0, false}}, {"IntensityUV", {Does::uv, 0, false}},
            {"IntensityCyan", {Does::cyan, 0, false}}, {"IntensityMagenta", {Does::magenta, 0, false}}, {"IntensityYellow", {Does::yellow, 0, false}},
            {"IntensityLime", {Does::fixed, 0, false}}, {"IntensityIndigo", {Does::fixed, 0, false}}, {"PositionPan", {Does::pan, 0.5f, false}}, {"PositionTilt", {Does::tilt, 0.5f, false}},
            {"PositionXAxis", {Does::effect, 0.5f, false}}, {"PositionYAxis", {Does::effect, 0.5f, false}}, {"SpeedPanTiltFastSlow", {Does::speed, 0, false}}, {"SpeedPanTiltSlowFast", {Does::speed, 1, false}},
            {"SpeedPanFastSlow", {Does::speed, 0, false}}, {"SpeedPanSlowFast", {Does::speed, 1, false}}, {"SpeedTiltFastSlow", {Does::speed, 0, false}}, {"SpeedTiltSlowFast", {Does::speed, 1, false}},
            {"ColorMacro", {Does::effect, 0, false}}, {"ColorWheel", {Does::colorWheel, 0, false}}, {"ColorCTOMixer", {Does::temperature, 0, false}}, {"ColorCTCMixer", {Does::temperature, 0, false}},
            {"ColorCTBMixer", {Does::temperature, 0, false}}, {"GoboWheel", {Does::gobo, 0, false}}, {"GoboIndex", {Does::goboTurn, 0, false}}, {"ShutterStrobeSlowFast", {Does::strobe, 0, false}},
            {"ShutterStrobeFastSlow", {Does::strobe, 1, true}}, {"ShutterIrisMinToMax", {Does::iris, 1, false}}, {"ShutterIrisMaxToMin", {Does::iris, 0, true}}, {"BeamFocusNearFar", {Does::focus, 0.5f, false}},
            {"BeamFocusFarNear", {Does::focus, 0.5f, true}}, {"BeamZoomSmallBig", {Does::zoom, 0, false}}, {"BeamZoomBigSmall", {Does::zoom, 0, true}}, {"PrismRotationSlowFast", {Does::prismTurn, 0, false}},
            {"PrismRotationFastSlow", {Does::prismTurn, 0, false}}, {"NoFunction", {Does::fixed, 0, false}}};
        const auto found = all.find(preset);
        channel.does = found == all.end() ? Does::effect : found->second.does;
        if (found == all.end()) return false;
        channel.rest = found->second.rest;
        channel.inverted = found->second.inverted;
        return true;
    }
    static Does colored(const std::string& name) {
        static const std::map<std::string, Does> all = {{"red", Does::red}, {"green", Does::green}, {"blue", Does::blue}, {"white", Does::white}, {"amber", Does::amber}, {"uv", Does::uv},
                                                       {"cyan", Does::cyan}, {"magenta", Does::magenta}, {"yellow", Does::yellow}, {"generic", Does::dimmer}, {"", Does::dimmer}};
        const auto found = all.find(lower(name));
        return found == all.end() ? Does::fixed : found->second;
    }

    /// Un canal rangé avec les lumières alors qu'il règle autre chose : une commande de lampe, une courbe, un programme.
    static bool isSetting(const std::string& name) {
        const auto low = lower(name);
        if (low == "mode" || says(low, {"mode ", "functions "}) || tells(low, {"power output", "curve", "dim mode", "dimmer mode", "fade time", "bit dimmer", "node dim", "lamp control", "lamp on", "lampswitch", "lamp switch", "temperature", "balance", "macro +"})) return true;
        if (tells(low, {"master", "dimmer/", "dimmer /", "dim &", "/ dimmer", "/dimmer"})) return false;        // « Master dimmer / Speed » gradue
        return says(low, {"hue", "saturation", "lightness", "tint", "cto", "ctc", "speed", "mspeed", "macro", "program", "chase program", "automat", "auto", "function", "crossfade", "blackout", "black out", "color point", "colour point",
                          "custom color", "virtual color", "sound", "music", "sensitiv", "control", "dimming control", "direction", "synchron", "device id", "pattern", "effect color", "effect-", "background effect", "rotating prism"})
            || tells(low, {"sensitiv", "speed", "crossfade", " control", "/music", "macros", "program", "strobe speed", "dimmer fade", "macro fade", "synchron", "background effect color"});
    }
    /// Gradateur et éclats sur un même canal : la part qui gradue est écrite. Faux s'il n'en a pas d'au moins `least` pas.
    static bool takeDimmer(Channel& channel, const std::vector<Capability>& list, int least) {
        // Un pourcentage seul peut être celui des éclats : il ne gradue que si les éclats sont ailleurs, ou si le canal le dit.
        const bool plain = tells(channel.label, {"dim"}) || std::any_of(list.begin(), list.end(), [](const Capability& c) { const auto is = strobeRange(c).is; return is == "flashes" || is == "random" || is == "pulses"; });
        const Capability* main = nullptr;
        for (const auto& c : list)
            if ((tells(c.label, {"dim", "intensity", "bright", "dark", "gradual"}) || (plain && tells(c.label, {"0%", "0 %", "0-100"}))) && !tells(c.label, {"strob", "random", "puls", "activation", "speed", "rate", "add", "dimmer mode"}) && !isHarmful(c.label) && (!main || c.width() > main->width())) main = &c;
        if (!main || main->width() < least) return false;
        // Les deux bouts écrits, « 75% - 0 » compris ; de zéro à la pleine force s'ils ne le sont pas.
        float low = 0.0f, high = 1.0f, a = 0.0f, b = 0.0f;
        std::size_t at = 0;
        if (tells(main->label, {"%"}) && numberIn(main->label, at, a) && numberIn(main->label, at, b) && std::max(a, b) >= 50.0f && std::max(a, b) <= 100.0f) { low = a * 0.01f; high = b * 0.01f; }
        else if (tells(main->label, {"bright to dark", "100 - 0", "100-0"})) std::swap(low, high);
        channel.does = Does::dimmer;
        channel.rest = 0.0f;
        channel.inverted = main->width() >= 230 && low > high;
        if (main->width() >= 230) return true;                                              // tout le canal : pas besoin de plages
        for (const auto& c : list) {
            auto range = &c == main ? plainRange(c) : strobeRange(c);
            if (&c == main) { range.is = "value"; range.low = low; range.high = high; }
            channel.ranges.push_back(range);
        }
        return true;
    }

    /// « Dimmer / Speed / Sound » : un gradateur tant qu'aucun programme ne tourne, même rangé avec les effets.
    static bool grades(const std::string& name, const std::vector<Capability>& list) {
        const auto low = lower(name);
        const auto slash = low.find('/');
        const auto head = tidy(low.substr(0, slash));
        if (low.starts_with("master dimmer (")) return true;                                // « Master Dimmer (11<=Ch1<=21) Speed (Ch1>=99) »
        if (slash != std::string::npos && (head == "dimmer" || head == "master dimmer" || head == "dimming" || head == "dim" || head == "intensity")) return true;
        return std::any_of(list.begin(), list.end(), [](const Capability& c) { return c.width() >= 48 && says(c.label, {"dimmer"}); })
            && std::any_of(list.begin(), list.end(), [](const Capability& c) { return c.width() >= 32 && tells(c.label, {"strob"}) && strobeRange(c).is == "flashes"; });
    }

    Slot slotOf(const std::string& name) {
        const auto found = channels.find(name);
        if (found == channels.end()) return still(tidy(name, 80));
        const auto& node = found->second;
        Slot slot = still(tidy(name, 80));
        slot.name = name;
        auto& channel = slot.channel;
        const auto list = capabilitiesOf(node);
        std::vector<Range> places;
        for (const auto& c : list) places.push_back(plainRange(c));
        if (isForbidden(name)) { settle(channel, places); return slot; }                    // un laser au milieu d'une lampe : tenu éteint
        auto preset = text(node.attribute("Preset").value());
        slot.general = preset == "IntensityMasterDimmer";
        const auto group = node.child("Group");
        const bool fine = preset.ends_with("Fine") || group.attribute("Byte").as_int() == 1;
        if (fine) { slot.fineOf = "?" + (preset.ends_with("Fine") ? preset.substr(0, preset.size() - 4) : lower(text(group.child_value()))); return slot; }
        if (!preset.empty()) {
            const bool other = (preset == "IntensityValue" || preset == "IntensityLightness") && tells(name, {"speed", "volume", "sensitiv"});     // un préréglage pris au hasard
            if (!fromPreset(other ? "" : preset, channel) || channel.does == Does::effect || channel.does == Does::fixed) settle(channel, places, channel.rest);
            return slot;
        }

        auto kind = lower(text(group.child_value()));
        const auto tint = text(node.child_value("Colour"));
        const auto has = [&](const char* is) { return std::any_of(list.begin(), list.end(), [is](const Capability& c) { return strobeRange(c).is == is; }); };
        if ((kind == "effect" || kind == "speed" || kind == "maintenance" || (kind == "beam" && ((has("open") && has("closed")) || tells(name, {"blade", "fram", "shaper", "knife"})))) && tells(name, {"strob", "shutter"}) && !tells(name, {"macro", "program", "mode", "color", "colour", "pan", "tilt"})) kind = "shutter";
        const bool rotates = tells(name, {"rotat", "index", "spin", "rot.", "rot "}) || (!list.empty() && std::none_of(list.begin(), list.end(), [](const Capability& c) { return c.preset == "GoboMacro" || c.preset == "PrismEffectOn" || c.preset == "ColorMacro"; })
                            && std::any_of(list.begin(), list.end(), [](const Capability& c) { return c.preset.starts_with("Rotation"); }));
        const auto count = [&](std::initializer_list<const char*> presets) {
            return std::count_if(list.begin(), list.end(), [&](const Capability& c) { return std::any_of(presets.begin(), presets.end(), [&](const char* p) { return c.preset == p; }); });
        };
        const auto fill = [&](Does does, auto&& range, const char* resting) {
            channel.does = does;
            for (const auto& c : list) channel.ranges.push_back(range(c));
            channel.rest = middleOf(channel, resting, 0.0f);
        };
        const auto strobe = [](const Capability& c) { return strobeRange(c); };
        const auto turn = [](const Capability& c) { return turnRange(c); };
        const auto prism = [](const Capability& c) { return prismRange(c); };
        const auto color = [this](const Capability& c) { return colorRange(c); };
        const auto gobo = [this](const Capability& c) { return goboRange(c); };
        const auto direction = [&](std::initializer_list<const char*> firsts) {                 // vrai si le grand bout est au début
            const auto low = lower(list.empty() ? name : list.front().label);
            std::size_t first = std::string::npos, any = std::string::npos;
            for (const char* w : firsts) first = std::min(first, low.find(w));
            for (const char* w : {"small", "narrow", "min", "near", "closed", "0%", "spot"}) any = std::min(any, low.find(w));
            return first < any;
        };

        if ((kind == "effect" || kind == "speed" || kind == "maintenance") && grades(name, list)) {
            if (list.size() < 2) { channel.does = Does::dimmer; return slot; }
            if (takeDimmer(channel, list, 48)) return slot;
        }

        float resting = -1.0f;                                                              // le repos qu'on sait d'avance, pour un canal non conduit
        if (kind == "intensity") {
            channel.does = colored(tint);
            if (channel.does != Does::dimmer) return slot;
            if (!isSetting(name)) {
                if (list.size() < 2 || takeDimmer(channel, list, 32) || std::any_of(list.begin(), list.end(), [](const Capability& c) { return c.width() >= 230; })) return slot;
                if (std::any_of(list.begin(), list.end(), [](const Capability& c) { return strobeRange(c).is == "open" || c.preset == "ShutterClose" || tells(c.label, {"strob"}); })) fill(Does::strobe, strobe, "open");
                return slot;
            }
            if (takeDimmer(channel, list, says(name, {"lamp"}) ? 32 : 128)) return slot;     // il règle et il gradue au même endroit
            channel.does = Does::effect;
        } else if (kind == "shutter" && tells(name, {"blade", "fram", "shaper", "knife", "barn"})) {
            resting = tells(name, {"rotat", "angle", "swivel"}) ? 0.5f : 0.0f;                        // un couteau, droit et sorti
        } else if (kind == "shutter" && tells(name, {"iris"}) && !tells(name, {"strob"})) {
            channel.does = Does::iris;
            const bool openFirst = direction({"open", "max", "big", "100%", "large"});
            channel.inverted = openFirst;
            channel.rest = openFirst ? 0.0f : 1.0f;
        } else if (kind == "shutter") {
            if (list.empty() || (list.size() == 1 && list.front().width() >= 250)) channel.does = Does::strobe;       // tout le canal : éteint à zéro
            else if (!takeDimmer(channel, list, 48)) fill(Does::strobe, strobe, "open");
        } else if (kind == "colour") {
            if (tells(name, {"cto", "ctb", "ctc", "temperature"}) && !count({"ColorMacro"})) channel.does = Does::temperature;
            else if (count({"ColorMacro", "ColorDoubleMacro"}) || tells(name, {"wheel", "color", "colour"})) fill(Does::colorWheel, color, "open");
        } else if (kind == "gobo") {
            if (rotates && !count({"GoboMacro"})) fill(Does::goboTurn, turn, "stop");
            else if (!tells(name, {"speed", "shake", "animation", "scroll"}) || count({"GoboMacro"})) fill(Does::gobo, gobo, "open");
        } else if (kind == "prism") {
            if (rotates && !count({"PrismEffectOn", "PrismEffectOff"})) fill(Does::prismTurn, turn, "stop");
            else fill(Does::prism, prism, "open");
        } else if (kind == "speed" && !rotates && tells(name, {"pan", "tilt", "movement", "motor", "p/t", "xy", "x/y", "vector", "head"}) && !tells(name, {"macro", "program", "auto"})) {
            channel.does = Does::speed;
            const auto low = lower(list.empty() ? name : list.size() > 1 && list.front().width() < 32 ? list[1].label : list.front().label);
            channel.rest = low.find("slow") < low.find("fast") ? 1.0f : 0.0f;
        } else if (kind == "beam" || kind == "effect") {
            if (tells(name, {"zoom"}) && !tells(name, {"macro", "effect", "speed", "auto"})) { channel.does = Does::zoom; channel.inverted = direction({"wide", "big", "large", "max", "flood"}); }
            else if (tells(name, {"focus"}) && !tells(name, {"auto", "speed"})) { channel.does = Does::focus; channel.rest = 0.5f; channel.inverted = direction({"far", "infinit"}); }
            else if (tells(name, {"iris"}) && !tells(name, {"macro", "speed", "effect"})) {
                channel.does = Does::iris;
                channel.inverted = direction({"open", "max", "big", "100%", "large"});
                channel.rest = channel.inverted ? 0.0f : 1.0f;
            } else if (tells(name, {"frost", "diffus"})) channel.does = Does::frost;
            else if (tells(name, {"prism"}) && !tells(name, {"macro", "speed"})) { if (rotates) fill(Does::prismTurn, turn, "stop"); else fill(Does::prism, prism, "open"); }
        } else if (kind == "pan" || kind == "tilt") {
            // Une rotation sans fin n'a pas de position : elle reste à l'arrêt.
            if (tells(name, {"rotat", "contin", "endless", "infinite", "speed", "macro", "mode"})) { Channel probe; for (const auto& c : list) probe.ranges.push_back(turnRange(c)); resting = middleOf(probe, "stop", -1.0f); }
            else { channel.does = kind == "pan" ? Does::pan : Does::tilt; channel.rest = 0.5f; }
        } else if (kind == "nothing") channel.does = Does::fixed;
        // Un fondu du blanc aux couleurs reste du côté des couleurs, sinon la lampe ne donnerait que son blanc.
        if (tells(name, {"crossfade", "xfade"}) && tells(name + (list.empty() ? "" : " " + list.front().label), {"to color", "to colour", "to rgb"})) resting = 1.0f;

        if (channel.does == Does::effect || channel.does == Does::fixed) settle(channel, places, resting);
        return slot;
    }

    // ── Modes ──
    void takeModes(const pugi::xml_node& root) {
        struct Heads { std::vector<std::set<int>> all; };
        std::size_t most = 0;
        std::vector<std::pair<pugi::xml_node, Heads>> modes;
        for (const auto mode : root.children("Mode")) {
            if (modes.size() >= 100) break;
            Heads heads;
            for (const auto head : mode.children("Head")) {
                if (heads.all.size() >= 512) break;
                auto& one = heads.all.emplace_back();
                for (const auto number : head.children("Channel")) if (one.size() < 512) one.insert(number.text().as_int(-1));
            }
            most = std::max(most, heads.all.size());
            modes.emplace_back(mode, std::move(heads));
        }
        if (most > 1) {
            const auto layout = root.child("Physical").child("Layout");
            const int w = std::clamp(layout.attribute("Width").as_int(1), 1, 512), h = std::clamp(layout.attribute("Height").as_int(1), 1, 512), count = static_cast<int>(most);
            const bool moving = tells(facts.type, {"moving head"});
            if (w * h == count) { profile.cells.columns = w; profile.cells.rows = h; }
            else if (moving) facts.irregular = true;                                        // des anneaux de LED, le plus souvent
            else {
                int rows = 1;
                if (!tells(facts.type, {"bar"}) && count > 6)
                    for (int r = static_cast<int>(std::sqrt(static_cast<double>(count))); r > 1; --r) if (count % r == 0) { rows = r; break; }
                profile.cells.rows = rows;
                profile.cells.columns = count / rows;
            }
        }
        for (const auto& [mode, heads] : modes) {
            std::vector<std::string> names(512);
            int size = 0;
            for (const auto channel : mode.children("Channel")) {
                const int number = channel.attribute("Number").as_int(-1);
                if (number < 0 || number >= 512) continue;
                names[static_cast<std::size_t>(number)] = text(channel.child_value());
                size = std::max(size, number + 1);
            }
            std::vector<Slot> slots;
            for (int i = 0; i < size; ++i) {
                const auto& name = names[static_cast<std::size_t>(i)];
                auto known = read.find(name);
                if (known == read.end()) known = read.emplace(name, slotOf(name)).first;
                auto slot = known->second;
                int cell = -1, holders = 0;
                for (std::size_t h = 0; h < heads.all.size(); ++h) if (heads.all[h].contains(i)) { cell = static_cast<int>(h); ++holders; }
                slot.channel.cell = holders == 1 && heads.all.size() > 1 ? cell : -1;
                slot.name = std::to_string(i);                                              // un nom peut servir deux fois dans un mode
                // Le canal fin va au dernier canal de même fonction, avant lui, sinon après.
                if (!slot.fineOf.empty()) slot.fineOf = ownerOf(slot, slots, names, i, size);
                slots.push_back(std::move(slot));
            }
            if (!slots.empty()) profile.modes.push_back(gather(text(mode.attribute("Name").value()), slots));
        }
    }
    /// Un nom sans ce qui dit « second octet » : « Focus (Fine) » donne « focus ».
    static std::string rootOf(const std::string& name) {
        auto low = lower(name);
        for (const char* word : {"fine", "16 bit", "16bit", "16-bit", "lsb"}) if (const auto at = low.find(word); at != std::string::npos) low.erase(at, std::string_view(word).size());
        std::erase_if(low, [](char c) { return c == ' ' || c == '(' || c == ')' || c == '-' || c == '_' || c == '/' || c == '.'; });
        return low;
    }
    std::string ownerOf(const Slot& fine, const std::vector<Slot>& before, const std::vector<std::string>& names, int at, int size) {
        const auto wanted = fine.fineOf.substr(1);
        Channel asked;
        const bool isPreset = fromPreset(wanted, asked);
        const auto fits = [&](const Slot& slot, const std::string& name) {
            if (!slot.fineOf.empty()) return false;
            const auto node = channels.find(name);
            if (node == channels.end()) return false;
            if (isPreset) {
                if (wanted == "IntensityDimmer" || wanted == "IntensityMasterDimmer") return slot.channel.does == Does::dimmer;
                if (wanted == "IntensityLime" || wanted == "IntensityIndigo") return text(node->second.attribute("Preset").value()) == wanted;
                return slot.channel.does == asked.does;
            }
            return lower(text(node->second.child("Group").child_value())) == wanted || (wanted == "pan" && slot.channel.does == Does::pan) || (wanted == "tilt" && slot.channel.does == Does::tilt)
                || (wanted == "intensity" && slot.channel.does == colored(text(channels.at(names[static_cast<std::size_t>(at)]).child_value("Colour"))));
        };
        const auto taken = [&](const std::string& rank) { return std::any_of(before.begin(), before.end(), [&](const Slot& s) { return s.fineOf == rank; }); };
        // Le même nom d'abord : la fonction seule confondrait la mise au point et le zoom.
        const auto root = rootOf(names[static_cast<std::size_t>(at)]);
        const auto written = channels.find(names[static_cast<std::size_t>(at)]);
        const auto about = written == channels.end() ? std::vector<Capability>{} : capabilitiesOf(written->second);
        const bool turning = std::any_of(about.begin(), about.end(), [](const Capability& c) { return tells(c.label, {"rotat", "index"}); });       // celui d'une rotation, pas de sa roue
        for (int i = at - 1; i >= 0; --i) if (const auto& slot = before[static_cast<std::size_t>(i)]; slot.fineOf.empty() && !(turning && slot.channel.does == Does::gobo) && rootOf(names[static_cast<std::size_t>(i)]) == root && !taken(std::to_string(i))) {
            // Entre deux canaux de même fonction, une fiche donne le canal fin au plus proche : ils reçoivent la même valeur.
            for (int k = at - 1; k > i; --k) if (const auto& near = before[static_cast<std::size_t>(k)]; near.fineOf.empty() && near.channel.does == slot.channel.does && near.channel.cell == slot.channel.cell && !taken(std::to_string(k))) return std::to_string(k);
            return std::to_string(i);
        }
        for (int i = at - 1; i >= 0; --i) if (fits(before[static_cast<std::size_t>(i)], names[static_cast<std::size_t>(i)]) && !taken(std::to_string(i))) return std::to_string(i);
        for (int i = at + 1; i < size; ++i) {
            const auto& name = names[static_cast<std::size_t>(i)];
            auto known = read.find(name);
            if (known == read.end()) known = read.emplace(name, slotOf(name)).first;
            if (fits(known->second, name) && !taken(std::to_string(i))) return std::to_string(i);
        }
        return "?";                                                                         // aucun : le canal reste au repos
    }

    void takePhysical(const pugi::xml_node& root) {
        auto physical = root.child("Physical");
        if (!physical) physical = root.child("Mode").child("Physical");
        const auto size = physical.child("Dimensions");
        const auto positive = [](const pugi::xml_attribute& a, float most) { const auto v = a.as_float(); return std::isfinite(v) ? std::clamp(v, 0.0f, most) : 0.0f; };
        profile.size = Ogre::Vector3(positive(size.attribute("Width"), 20000.0f), positive(size.attribute("Height"), 20000.0f), positive(size.attribute("Depth"), 20000.0f)) * 0.001f;
        profile.weight = positive(size.attribute("Weight"), 5000.0f);
        profile.watts = positive(physical.child("Technical").attribute("PowerConsumption"), 100000.0f);
        const auto bulb = physical.child("Bulb"), lens = physical.child("Lens"), focus = physical.child("Focus");
        facts.bulb = text(bulb.attribute("Type").value());
        facts.lumens = positive(bulb.attribute("Lumens"), 1.0e6f);
        facts.kelvins = positive(bulb.attribute("ColourTemperature"), 50000.0f);
        facts.lens = text(lens.attribute("Name").value());
        facts.narrow = positive(lens.attribute("DegreesMin"), 360.0f);
        facts.wide = positive(lens.attribute("DegreesMax"), 360.0f);
        profile.moves.pan = positive(focus.attribute("PanMax"), 36000.0f);
        profile.moves.tilt = positive(focus.attribute("TiltMax"), 36000.0f);
    }
};

} // namespace

FixtureProfile fromQlcPlus(const std::string& xml) {
    if (xml.size() > (8u << 20)) throw std::runtime_error(tr("The fixture file is too large."));
    pugi::xml_document document;
    const auto parsed = document.load_buffer(xml.data(), xml.size());                       // ni entité externe ni DTD : pugixml les ignore
    const auto root = document.child("FixtureDefinition");
    if (!parsed || !root) throw std::runtime_error(tr("This is not a QLC+ fixture."));
    Reader reader;
    auto& profile = reader.profile;
    profile.maker = text(root.child_value("Manufacturer"));
    profile.model = text(root.child_value("Model"));
    if (profile.model.empty()) throw std::runtime_error(tr("the name of the fixture is missing"));
    reader.facts.type = text(root.child_value("Type"));
    const auto author = text(root.child("Creator").child_value("Author"));
    profile.source = "QLC+ (Apache 2.0)" + (author.empty() ? "" : ", by " + author) + "; converted for BBFx";
    for (const auto channel : root.children("Channel")) {
        if (reader.channels.size() >= kMostChannels) throw std::runtime_error(trWith("at most {} entries", kMostChannels));
        reader.channels.emplace(text(channel.attribute("Name").value()), channel);
    }
    reader.takePhysical(root);
    reader.takeModes(root);
    finish(profile, reader.facts);
    return profile;
}

} // namespace bbfx::light
