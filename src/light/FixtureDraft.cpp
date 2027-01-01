#include "FixtureDraft.h"

#include "../core/Language.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>

namespace bbfx::light::draft {

// ── Mots ──────────────────────────────────────────────────────────────────

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return out;
}
std::string tidy(std::string_view text, std::size_t most) {
    std::string out;
    for (const char c : text.substr(0, 4000)) {
        const bool blank = static_cast<unsigned char>(c) <= ' ';
        if (!blank) out += c;
        else if (!out.empty() && out.back() != ' ') out += ' ';
    }
    if (out.size() > most) {
        while (most && (static_cast<unsigned char>(out[most]) & 0xC0) == 0x80) --most;                              // jamais au milieu d'une lettre
        out.resize(most);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}
std::string titled(const std::string& key) {
    std::string out, word;
    const auto put = [&] {
        if (word.empty()) return;
        for (std::size_t i = 0; i < word.size(); ++i) if (i == 0 || word.size() <= 2) word[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(word[i])));
        out += (out.empty() ? "" : " ") + word;
        word.clear();
    };
    for (const char c : key.substr(0, 80)) { if (c == '-' || c == '_' || c == ' ') put(); else word += c; }
    put();
    return out;
}
bool tells(const std::string& text, std::initializer_list<const char*> words) {
    const auto low = lower(text);
    return std::any_of(words.begin(), words.end(), [&](const char* word) { return low.find(word) != std::string::npos; });
}
bool says(const std::string& text, std::initializer_list<const char*> words) {
    const auto low = lower(text);
    return std::any_of(words.begin(), words.end(), [&](const char* word) {
        for (auto at = low.find(word); at != std::string::npos; at = low.find(word, at + 1)) if (at == 0 || low[at - 1] < 'a' || low[at - 1] > 'z') return true;
        return false;
    });
}
bool numberIn(const std::string& text, std::size_t& at, float& value) {
    const auto start = text.find_first_of("0123456789", at);
    if (start == std::string::npos) return false;
    double read = 0.0, unit = 1.0;
    std::size_t i = start;
    for (; i < text.size() && text[i] >= '0' && text[i] <= '9' && i - start < 12; ++i) read = read * 10.0 + (text[i] - '0');
    if (i + 1 < text.size() && (text[i] == '.' || text[i] == ',') && text[i + 1] >= '0' && text[i + 1] <= '9')
        for (++i; i < text.size() && text[i] >= '0' && text[i] <= '9' && i - start < 24; ++i) read += (text[i] - '0') * (unit *= 0.1);
    value = static_cast<float>(read);
    at = i;
    return true;
}

bool colorFromHex(const std::string& text, Ogre::ColourValue& color) {
    unsigned rgb = 0;
    if (text.size() != 7 || text[0] != '#' || text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return false;
    std::sscanf(text.c_str() + 1, "%x", &rgb);
    color = Ogre::ColourValue(static_cast<float>(rgb >> 16 & 255) / 255.0f, static_cast<float>(rgb >> 8 & 255) / 255.0f, static_cast<float>(rgb & 255) / 255.0f);
    return true;
}
bool colorIn(const std::string& text, Ogre::ColourValue& color) {
    // Du plus précis au plus général : « light blue » avant « blue ».
    static const std::pair<const char*, const char*> names[] = {
        {"light blue", "#59b4ff"}, {"pale blue", "#7fc8ff"}, {"dark blue", "#0010a0"}, {"deep blue", "#0010a0"}, {"light green", "#70f070"}, {"dark green", "#008020"},
        {"pale green", "#90f090"}, {"light yellow", "#fff080"}, {"pale yellow", "#fff080"}, {"light pink", "#ffa8d0"}, {"dark red", "#a00000"}, {"light red", "#ff6060"},
        {"turquoise", "#00c8b8"}, {"aquamarine", "#40e0b0"}, {"aqua", "#00e0e0"}, {"teal", "#009090"}, {"cyan", "#00ffff"}, {"congo", "#3a10c8"}, {"indigo", "#4000c0"},
        {"lavender", "#b090ff"}, {"violet", "#8020ff"}, {"purple", "#9010e0"}, {"magenta", "#ff00ff"}, {"fuchsia", "#ff00c0"}, {"pink", "#ff60b0"}, {"salmon", "#ff8070"},
        {"rose", "#ff4090"}, {"amber", "#ffa000"}, {"orange", "#ff7000"}, {"gold", "#ffc030"}, {"lime", "#a0ff20"}, {"yellow", "#ffe600"}, {"green", "#00ff00"},
        {"blue", "#0020ff"}, {"red", "#ff0000"}, {"cto", "#ffc890"}, {"ctb", "#b0d0ff"}, {"uv", "#6000ff"}, {"ultraviolet", "#6000ff"}, {"warm white", "#ffd8a8"}};
    const auto low = lower(text);
    for (const auto& [name, hex] : names) {
        const auto at = low.find(name);
        if (at == std::string::npos) continue;
        const auto letter = [&](std::size_t i) { return i < low.size() && low[i] >= 'a' && low[i] <= 'z'; };
        if ((at && letter(at - 1)) || letter(at + std::string_view(name).size())) continue;
        return colorFromHex(hex, color);
    }
    return false;
}

float middleOf(const Channel& channel, const char* is, float otherwise) {
    for (const auto& range : channel.ranges) if (range.is == is) return static_cast<float>((range.from + range.to) / 2) / 255.0f;
    return otherwise;
}

int addGobo(FixtureProfile& profile, const std::string& label) {
    static const std::pair<const char*, const char*> drawings[] = {
        {"dot", "dots"}, {"honey", "honeycomb"}, {"hexa", "honeycomb"}, {"spiral", "spiral"}, {"swirl", "spiral"}, {"vortex", "spiral"}, {"triang", "triangles"},
        {"stars", "stars"}, {"star", "star"}, {"leaf", "foliage"}, {"leaves", "foliage"}, {"foliage", "foliage"}, {"forest", "branches"}, {"tree", "branches"},
        {"branch", "branches"}, {"glass", "stained_glass"}, {"crystal", "shards"}, {"cloud", "cloud"}, {"ring", "rings"}, {"circle", "rings"}, {"grid", "grid"},
        {"line", "lines"}, {"stripe", "bars"}, {"bar", "bars"}, {"wave", "waves"}, {"water", "water"}, {"moon", "crescent"}, {"cross", "crosses"}, {"cone", "cones"},
        {"flower", "petals"}, {"petal", "petals"}, {"window", "window"}, {"maze", "maze"}, {"ray", "rays"}, {"sun", "rays"}, {"fan", "rays"}};
    static const char* const round[] = {"dots", "bars", "foliage", "stained_glass", "rays", "spiral", "triangles", "rings", "star", "shards", "waves", "honeycomb",
                                        "grid", "branches", "petals", "cones", "lines", "cloud", "crosses", "crescent", "window", "maze", "stars", "water"};
    const char* chosen = round[profile.gobos.size() % std::size(round)];
    for (const auto& [word, drawing] : drawings) if (tells(label, {word})) { chosen = drawing; break; }
    if (profile.gobos.size() < 100) profile.gobos.emplace_back(chosen);
    return static_cast<int>(profile.gobos.size());
}

// ── Canaux ────────────────────────────────────────────────────────────────

Slot still(const std::string& label, float rest, Does does) {
    Slot slot;
    slot.channel.does = does;
    slot.channel.label = label;
    slot.channel.rest = rest;
    slot.name = label;
    return slot;
}

namespace {

/// « off », mais pas « offset ».
bool saysOff(const std::string& label) {
    const auto low = lower(label);
    const auto isLetter = [&](std::size_t i) { return i < low.size() && low[i] >= 'a' && low[i] <= 'z'; };
    for (auto at = low.find("off"); at != std::string::npos; at = low.find("off", at + 1)) if ((!at || !isLetter(at - 1)) && !isLetter(at + 3)) return true;
    return false;
}
/// Une position où le canal ne fait rien. « Lamp off » n'en est pas une : elle agit.
bool isQuiet(const std::string& label) {
    static const std::set<std::string> whole = {"none", "no", "null", "idle", "safe", "free", "normal", "standard", "standby", "manual", "inactive", "disabled", "default"};
    if (says(label, {"lamp", "fan", "power", "reset", "display", "led", "light"})) return false;
    const auto low = lower(label);
    return (label.size() <= 24 && saysOff(label)) || whole.contains(low) || low.starts_with("no ") || says(label, {"no function", "no effect", "not use", "not functional", "not active", "unused", "nothing", "dmx mode", "dmx control", "manual control", "manual mode"});
}
/// Une position dont la notice ne dit rien : bonne si le canal y est déjà, ou faute de mieux.
bool isUnknown(const std::string& label) { return label.empty() || label.front() == '-' || says(label, {"reserved", "empty"}); }
bool isDark(const std::string& label) { return saysOff(label) || says(label, {"blackout", "black out", "black-out", "black", "dark", "close"}); }

void hold(Channel& channel, const Range& place) {
    channel.rest = place.from == 0 ? 0.0f : static_cast<float>((place.from + place.to) / 2) / 255.0f;
    if (!place.label.empty() && place.label != channel.label) channel.label += (channel.label.empty() ? "" : ": ") + place.label;
}
const Range* placeAt(const std::vector<Range>& places, int byte) {
    for (const auto& place : places) if (byte >= place.from && byte <= place.to) return &place;
    return nullptr;
}
template <class Fits>
const Range* firstOf(const std::vector<Range>& places, Fits&& fits) {
    for (const auto& place : places) if (fits(place.label)) return &place;
    return nullptr;
}

} // namespace

bool isHarmful(const std::string& label) {
    if (saysOff(label) && (says(label, {"lamp", "fan", "ballast", "ventilat"}) || tells(label, {"power off"}))) return true;
    if (says(label, {"standby", "stand-by", "stand by"}) && says(label, {"lamp", "led", "light"})) return true;
    if (says(label, {"reset", "reboot", "restart", "shutdown", "shut down", "calibration"}) && !saysOff(label) && !tells(label, {"no reset", "without reset", "reset to ", "no function", "disable"})) return true;
    return tells(label, {"laser", "lazer"}) && !isDark(label) && !tells(label, {"no ", "without"});
}

/// À zéro, un appareil mené par ses programmes est noir : la position qui rend la main à ses gradateurs, s'il y en a une.
static bool hand(Channel& channel, const std::vector<Range>& places) {
    const auto* zero = placeAt(places, 0);
    if (!zero || !isDark(zero->label)) return false;
    const auto* found = firstOf(places, [&](const std::string& label) {
        if (isDark(label)) return false;
        if (tells(label, {"dmx mode", "dmx control", "manual control", "manual mode"})) return true;
        if (tells(label, {"auto", "sound", "music", "speed", "program", "cycl", "chase", "curve", "mode", "fast", "slow", "linear", "response", "->"})) return false;
        return tells(label, {"color mixing", "colour mixing", "full control", "control with channel"}) || says(label, {"dimmer"}) || (says(channel.label, {"light control"}) && lower(label) == "full on");
    });
    if (!found) return false;
    hold(channel, *found);
    if (found->to - found->from >= 48) channel.rest = static_cast<float>(found->to) / 255.0f;       // la course d'un gradateur : grand ouvert
    return true;
}
/// À zéro, le réglage ordinaire de l'appareil : rien à chercher ailleurs.
static bool isCalm(const Channel& channel, const std::string& label) {
    return isQuiet(label) || isUnknown(label) || tells(label, {"normal", "standard", "safe", "default", "manual", "menu", "display", "setting", "open", "index", "tracking", "on unit", "pure", "continuous", "full"})
        || says(channel.label, {"selection", "select", "block", "zone", "module", "individual", "priority"});
}
void settle(Channel& channel, const std::vector<Range>& places, float asked) {
    if (channel.ranges.empty()) channel.ranges = places;    // `finish` y revient, puis les efface
    if (isForbidden(channel.label)) {                       // rien ne le sort de sa place éteinte, zéro s'il n'en dit aucune
        channel.rest = 0.0f;
        const auto* zero = placeAt(places, 0);
        if (const auto* off = zero && isShutOff(zero->label) ? zero : firstOf(places, isShutOff)) hold(channel, *off);
        return;
    }
    const bool cools = says(channel.label, {"fan", "cooling", "ventilat"});
    const auto lights = [](const std::string& label) { return lower(label) == "on" || tells(label, {"lamp on", "power on"}); };
    // « Lamp » : « Off » y coupe la lampe. « Reset » aussi, quand « On » et « Reset » y sont deux positions.
    const bool commands = firstOf(places, lights) && (says(channel.label, {"lamp", "ballast", "on-off", "on/off"}) || (says(channel.label, {"reset"}) && firstOf(places, [](const std::string& label) { return says(label, {"reset"}); })));
    const auto harms = [&](const std::string& label) { return isHarmful(label) || (cools && saysOff(label)) || (commands && lower(label) == "off"); };
    if (asked >= 0.0f) {
        const auto* place = placeAt(places, static_cast<int>(std::lround(asked * 255.0f)));
        if (!place || !harms(place->label)) {
            if (place) hold(channel, *place);
            channel.rest = asked;
            return;
        }
    }
    channel.rest = 0.0f;
    const auto* zero = placeAt(places, 0);
    if (hand(channel, places)) return;
    const auto* chosen = zero && !harms(zero->label) && isCalm(channel, zero->label) ? zero : nullptr;
    if (!chosen) chosen = firstOf(places, [&](const std::string& label) { return isQuiet(label) && !saysOff(label) && !harms(label); });
    if (!chosen) chosen = firstOf(places, [&](const std::string& label) { return isQuiet(label) && !harms(label) && !says(label, {"module", "all", "segment", "output"}); });
    if (!chosen && zero && !harms(zero->label)) chosen = zero;
    if (!chosen) chosen = firstOf(places, isUnknown);
    if (!chosen) chosen = firstOf(places, [&](const std::string& label) { return lights(label) && !harms(label); });
    if (!chosen) chosen = firstOf(places, [&](const std::string& label) { return !harms(label) && !isDark(label); });
    if (chosen) hold(channel, *chosen);
}

// ── Gradateurs ────────────────────────────────────────────────────────────

namespace {

/// La valeur qui laisse passer toute la lumière de ce gradateur, ou aucune.
float endOf(const Channel& channel, bool lit) {
    if (channel.ranges.empty()) return lit != channel.inverted ? 1.0f : 0.0f;
    if (const float at = middleOf(channel, lit ? "open" : "closed", -1.0f); at >= 0.0f) return at;
    for (const auto& range : channel.ranges) if (range.is == "value") return static_cast<float>((range.high > range.low) == lit ? range.to : range.from) / 255.0f;
    return lit ? 1.0f : 0.0f;
}
bool flashes(const Channel& channel) {
    return std::any_of(channel.ranges.begin(), channel.ranges.end(), [](const Range& r) { return r.is == "flashes" || r.is == "pulses" || r.is == "random"; });
}
/// Gradateur et éclats sur un canal, dans un mode qui a un autre gradateur : il ne garde que ses éclats.
void shutterOnly(Channel& channel) {
    const bool opens = middleOf(channel, "open", -1.0f) >= 0.0f;
    std::vector<Range> ranges;
    for (auto range : channel.ranges) {
        if (range.is == "value") {
            range.is = "other";
            if (!opens) {                                                                   // sa pleine force est la seule place ouverte
                auto full = range;
                full.is = "open";
                if (range.high > range.low) full.from = range.to--; else full.to = range.from++;
                ranges.push_back(full);
            }
            range.low = 0.0f;
            range.high = 1.0f;
        }
        ranges.push_back(range);
    }
    std::stable_sort(ranges.begin(), ranges.end(), [](const Range& a, const Range& b) { return a.from < b.from; });
    channel.ranges = std::move(ranges);
    channel.does = Does::strobe;
    channel.rest = middleOf(channel, "open", 0.0f);
}
/// Ce qui reste d'un nom une fois retiré ce que dit déjà sa fonction : « Par 2 Shutter » donne « par 2 ».
std::string lightNamed(const std::string& label) {
    static const std::set<std::string> known = {"shutter", "strobe", "strobo", "stroboscope", "dimmer", "dimming", "dim", "intensity", "master", "general", "effect", "speed", "rate", "control", "and", "mechanical", "electronic", "adjustable"};
    std::string out, word;
    for (const char c : lower(label) + " ") {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { word += c; continue; }
        if (!word.empty() && !known.contains(word)) out += word + " ";
        word.clear();
    }
    return out;
}

/// Trois gradateurs nommés « Red », « Green » et « Blue », dans un mode qui n'a pas d'autres couleurs, sont ses couleurs.
void takeTints(std::vector<Slot>& slots) {
    static const std::pair<const char*, Does> tints[] = {{"red", Does::red}, {"green", Does::green}, {"blue", Does::blue}, {"amber", Does::amber}};
    std::map<Does, std::vector<Slot*>> found;
    for (auto& slot : slots) {
        if (slot.channel.does >= Does::red && slot.channel.does <= Does::uv) return;
        if (slot.fineOf.empty() && slot.channel.does == Does::dimmer && !says(slot.channel.label, {"background", "aura", "preset", "ring"}))
            for (const auto& [word, does] : tints) if (says(slot.channel.label, {word})) { found[does].push_back(&slot); break; }
    }
    if (!found.contains(Does::red) || !found.contains(Does::green) || !found.contains(Does::blue)) return;
    for (const auto& [does, list] : found) for (auto* slot : list) { slot->channel.does = does; slot->channel.ranges.clear(); slot->channel.rest = 0.0f; }
}

/// Un seul gradateur par lumière : ceux qui se suivent se multiplient, et la moitié deviendrait le quart.
void inSeries(std::vector<Slot>& slots) {
    const auto dims = [](const Slot& slot) { return slot.fineOf.empty() && slot.channel.does == Does::dimmer; };
    for (auto& slot : slots) {
        if (!dims(slot) || !flashes(slot.channel)) continue;
        const auto own = lightNamed(slot.channel.label);
        const bool another = std::any_of(slots.begin(), slots.end(), [&](const Slot& other) {
            return dims(other) && !flashes(other.channel) && (other.channel.cell < 0 || other.channel.cell == slot.channel.cell) && (own.empty() || own == lightNamed(other.channel.label));
        });
        if (another) shutterOnly(slot.channel);
    }

    struct Dim { Slot* slot; std::string family; bool second = false, tinted = false, numbered = false, general = false; };
    std::vector<Dim> all;
    std::map<std::string, std::set<std::string>> families;
    for (auto& slot : slots) {
        if (!dims(slot) || slot.channel.cell >= 0) continue;
        auto& one = all.emplace_back();
        one.slot = &slot;
        for (const char c : lower(slot.channel.label)) if (const bool digit = c >= '0' && c <= '9'; !digit || !one.family.ends_with('#')) one.family += digit ? '#' : c;
        families[one.family].insert(slot.channel.label);
    }
    if (all.size() < 2) return;
    for (auto& one : all) {
        const auto& label = one.slot->channel.label;
        Ogre::ColourValue color;
        one.numbered = one.family.find('#') != std::string::npos && families[one.family].size() > 1;
        one.second = says(label, {"background", "aura", "auxiliar", "preset", "shape", "chase", "effect", "uv"}) || (says(label, {"halo"}) && !says(label, {"halogen"})) || (says(label, {"ring"}) && !one.numbered);
        one.tinted = colorIn(label, color);
        one.general = !one.second && !one.numbered && !one.tinted && (one.slot->general || says(label, {"master", "total", "global", "general"}));
    }
    const auto count = [&](auto&& what) { return std::count_if(all.begin(), all.end(), what); };
    const auto isMain = [](const Dim& d) { return !d.second && !d.numbered && !d.tinted && lightNamed(d.slot->channel.label).empty(); };
    if (!count([](const Dim& d) { return !d.second; })) return;
    bool general = count([](const Dim& d) { return d.general; }) > 0;
    // Aucun n'est dit général, mais un seul s'appelle « Dimmer » tout court, devant une suite numérotée ou des teintes : c'est lui.
    if (!general && count(isMain) == 1 && count([](const Dim& d) { return !d.second && (d.numbered || d.tinted); }) > 1) { general = true; std::find_if(all.begin(), all.end(), isMain)->general = true; }
    for (auto& one : all) {
        if (one.general || (!one.second && !(general && (one.numbered || one.tinted)))) continue;
        auto& channel = one.slot->channel;
        channel = still(channel.label, endOf(channel, !one.second), Does::fixed).channel;
    }
}

} // namespace

Mode gather(std::string name, std::vector<Slot> slots) {
    takeTints(slots);
    inSeries(slots);
    Mode mode;
    mode.name = std::move(name);
    std::vector<int> place(slots.size(), -1);                                               // rang dans mode.channels
    for (std::size_t i = 0; i < slots.size(); ++i)
        if (slots[i].fineOf.empty()) {
            place[i] = static_cast<int>(mode.channels.size());
            mode.channels.push_back(slots[i].channel);
        }
    std::vector<std::pair<std::size_t, Channel>> alone;                                     // canaux fins sans leur principal
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (slots[i].fineOf.empty()) continue;
        int owner = -1;
        for (std::size_t k = 0; k < slots.size(); ++k)
            if (slots[k].fineOf.empty() && slots[k].name == slots[i].fineOf && mode.channels[static_cast<std::size_t>(place[k])].bytes == 1 && (k < i || owner < 0)) owner = place[k];
        // Un canal que BBFx ne conduit pas n'a que faire d'un second octet : il tient sa valeur comme les autres.
        if (owner >= 0) if (const auto does = mode.channels[static_cast<std::size_t>(owner)].does; does == Does::effect || does == Does::fixed) owner = -1;
        if (owner < 0) { alone.emplace_back(i, still(slots[i].channel.label.empty() ? slots[i].name : slots[i].channel.label).channel); continue; }
        auto& channel = mode.channels[static_cast<std::size_t>(owner)];
        channel.bytes = 2;
        channel.fineAt = static_cast<int>(i);
    }
    // Un canal fin orphelin garde sa place dans le mode.
    for (const auto& [at, channel] : alone) {
        const auto before = std::count_if(place.begin(), place.begin() + static_cast<std::ptrdiff_t>(at), [](int p) { return p >= 0; });
        const auto earlier = std::count_if(alone.begin(), alone.end(), [at = at](const auto& one) { return one.first < at; });
        mode.channels.insert(mode.channels.begin() + before + earlier, channel);
    }
    const auto places = mode.places();
    for (std::size_t i = 0; i < places.size(); ++i) if (mode.channels[i].fineAt == places[i] + 1) mode.channels[i].fineAt = -1;
    return mode;
}

// ── Compléter ─────────────────────────────────────────────────────────────

namespace {

bool mixes(const Mode& mode) { return mode.has(Does::red) && mode.has(Does::green) && mode.has(Does::blue); }
/// Les couleurs toutes faites d'un appareil qui les mélange : à la place où le mélange a la main, jamais sur la case blanche.
void leaveMacro(Channel& channel) {
    const auto mixing = [](const Range& r) {
        if (r.is == "color" || isHarmful(r.label)) return false;
        return isQuiet(r.label) || (tells(r.label, {"mix", "manual", "rgb mode", "rgb control", "cmy mode", "by ch", "via ch"}) && !tells(r.label, {"auto", "sound", "program", "chase", "speed", "cycl", "fade", "+", "disabled"}));
    };
    const auto* zero = placeAt(channel.ranges, 0);
    const bool bare = !zero || (zero->is != "color" && !isHarmful(zero->label) && (zero->is != "open" || lower(zero->label) == "open"));       // aucune couleur n'y est dite
    const auto found = std::find_if(channel.ranges.begin(), channel.ranges.end(), mixing);
    if (hand(channel, channel.ranges)) {}
    else if (bare && !zero) channel.rest = 0.0f;
    else if (mixing(*zero) || (bare && !isDark(zero->label))) hold(channel, *zero);
    else if (found != channel.ranges.end()) hold(channel, *found);
    else if (bare) hold(channel, *zero);
    else if (!isHarmful(zero->label)) hold(channel, *zero);   // une teinte dès zéro : la notice y met « Off », oublié par la source
    else if (const auto* place = placeAt(channel.ranges, static_cast<int>(std::lround(channel.rest * 255.0f)))) hold(channel, *place);
    channel.does = Does::effect;
}
/// Une roue de couleurs qui rend la main au mélange cyan, magenta, jaune.
bool isMacro(const Channel& channel, const Mode& mode) {
    if (channel.does != Does::colorWheel) return false;
    if (mixes(mode)) return true;
    const auto* zero = placeAt(channel.ranges, 0);
    return mode.has(Does::cyan) && mode.has(Does::magenta) && mode.has(Does::yellow) && zero && says(zero->label, {"mix", "cmy", "rgb"});
}
bool lights(const Mode& mode) {
    return std::any_of(mode.channels.begin(), mode.channels.end(), [](const Channel& c) {
        return isIntensity(c.does) || c.does == Does::colorWheel || (c.does == Does::strobe && middleOf(c, "closed", -1.0f) >= 0.0f && middleOf(c, "open", -1.0f) >= 0.0f);
    });
}

/// Une place allumée qui ne bouge pas.
bool isStill(const Range& r) {
    return !isHarmful(r.label) && !isDark(r.label) && !r.label.empty()
        && !tells(r.label, {"auto", "sound", "music", "program", "fade", "fading", "jump", "change", "cycl", "speed", "strob", "running", "blinder", "display", "show", "slow", "fast"}) && (!tells(r.label, {"chase"}) || tells(r.label, {"pattern"}));
}
/// Vrai si la place est le noir même, pas un réglage qui en parle (« Blackout at color change »).
bool isBlack(const std::string& label) {
    const auto low = lower(label);
    return (low == "black" || low.starts_with("blackout") || low.starts_with("black out") || low.starts_with("black-out") || low.starts_with("closed"))
        && !tells(low, {"open", "strobe", "+", "->", " at ", "while", "during", "when", "change", "move", "rotat"});
}
/// Tient une place allumée : la blanche, sinon la première teinte ou le premier motif. Faux s'il n'y en a pas.
bool holdLit(Channel& c) {
    auto lit = std::find_if(c.ranges.begin(), c.ranges.end(), [](const Range& r) { return r.is == "open"; });
    if (lit == c.ranges.end()) lit = std::find_if(c.ranges.begin(), c.ranges.end(), [](const Range& r) { return r.is == "color" || r.is == "gobo"; });
    if (lit == c.ranges.end()) {                        // aucune teinte dite : la première place allumée tient lieu de blanc
        lit = std::find_if(c.ranges.begin(), c.ranges.end(), [](const Range& r) { return r.is == "other" && isStill(r); });
        if (lit != c.ranges.end() && c.does == Does::colorWheel) lit->is = "open";
    }
    if (lit != c.ranges.end()) hold(c, *lit);
    return lit != c.ranges.end();
}
/// Les places noires des roues. Une couleur noire n'est pas une couleur ; et quand les couleurs toutes faites font la lumière
/// elles-mêmes (`own`), « Off » n'est pas la place sans filtre, c'est le noir. Faux si une roue ne sait que le noir ou des
/// programmes.
bool findDark(Mode& mode, bool own) {
    const auto filters = [](const Channel& c) { return c.does == Does::cyan || c.does == Does::magenta || c.does == Does::yellow; };
    bool good = true;
    const bool named = (own || !goesDark(mode)) && std::none_of(mode.channels.begin(), mode.channels.end(), filters);
    for (auto& c : mode.channels) {
        if (c.does != Does::colorWheel && c.does != Does::gobo) continue;
        for (auto& r : c.ranges) {
            const bool black = r.is == "color" && std::max({r.color.r, r.color.g, r.color.b}) < 0.04f;
            const bool off = named && c.does == Does::colorWheel && saysOff(r.label) && !tells(r.label, {"open", "strobe", "+"});
            if (black || off || (isBlack(r.label) && r.is != "gobo")) r = {r.from, r.to, "closed", 0.0f, 0.0f, Ogre::ColourValue::Black, r.label};
        }
        if (const auto* held = placeAt(c.ranges, static_cast<int>(std::lround(c.rest * 255.0f))); held && held->is == "closed") good = holdLit(c) && good;
    }
    return good;
}
/// Un mode dont un canal d'effets fait toute la couleur, tenu au noir : ses teintes en font une roue, sinon sa première place
/// allumée est tenue. Faux si rien ne l'allume sans lancer un programme.
bool lightUp(Mode& mode, std::vector<Ogre::ColourValue>& wheel) {
    for (const auto& c : mode.channels) if ((isIntensity(c.does) && c.does != Does::dimmer) || c.does == Does::colorWheel || c.does == Does::cyan || c.does == Does::magenta || c.does == Does::yellow) return true;
    bool good = true;
    for (auto& c : mode.channels) {
        if ((c.does != Does::effect && c.does != Does::fixed) || says(c.label, {"speed"})) continue;
        const auto* held = placeAt(c.ranges, static_cast<int>(std::lround(c.rest * 255.0f)));
        if (!held || !(isBlack(held->label) || says(held->label, {"led off", "leds off"}))) continue;
        auto places = c.ranges;
        int tints = 0;
        for (auto& r : places) {
            Ogre::ColourValue color;
            if (isBlack(r.label) || says(r.label, {"led off", "leds off"})) r = {r.from, r.to, "closed", 0.0f, 0.0f, Ogre::ColourValue::Black, r.label};
            else if (isStill(r) && !tells(r.label, {"+", "/"}) && (lower(r.label) == "white" || colorIn(r.label, color))) {
                r.is = lower(r.label) == "white" ? "open" : "color";
                r.color = r.is == "open" ? Ogre::ColourValue::White : color;
                ++tints;
            }
        }
        if (tints >= 3) {
            c.does = Does::colorWheel;
            c.ranges = std::move(places);
            for (const auto& r : c.ranges) if (r.is == "color" && wheel.size() < 100 && std::find(wheel.begin(), wheel.end(), r.color) == wheel.end()) wheel.push_back(r.color);
            holdLit(c);
        } else if (const auto still = std::find_if(c.ranges.begin(), c.ranges.end(), isStill); still != c.ranges.end()) {
            c.label = c.label.substr(0, c.label.rfind(": "));
            hold(c, *still);
        } else good = false;
    }
    return good;
}

std::string kindOf(const FixtureProfile& profile, const Facts& facts, bool colors, bool gobos) {
    const auto name = lower(profile.model), type = lower(facts.type);
    const bool moving = tells(type, {"moving head", "scanner"}) || (profile.moves.pan > 0.0f && profile.moves.tilt > 0.0f);
    const float wide = std::max(facts.wide, facts.narrow), longest = std::max({profile.size.x, profile.size.y, profile.size.z}), middle = profile.size.x + profile.size.y + profile.size.z - longest - std::min({profile.size.x, profile.size.y, profile.size.z});
    // Un bloc de gradateurs, pas une lampe qui a un gradateur : rien n'y parle de lumière.
    if (tells(type, {"dimmer"}) && !colors && !gobos && (tells(name, {"dimmer", "dimpack", "dim pack", "switch", "relay"}) || (wide <= 0.0f && facts.lumens <= 0.0f && facts.bulb.empty()))) return "dimmer";
    if (moving) {
        if (tells(name, {"wash", "b-eye", "beye"})) return "wash";
        if (tells(name, {"spot", "profile"})) return "spot";
        if (tells(name, {"beam", "sharpy"}) || (gobos && wide > 0.0f && wide <= 8.0f)) return "beam";
        return colors && !gobos ? "wash" : "spot";
    }
    if (tells(name, {"tube"}) && !tells(name, {"tubes"})) return "tube";
    if (tells(name, {"batten"}) || (longest > 0.45f && longest > middle * 4.0f)) return "bar";
    if (tells(type, {"strobe"}) || tells(name, {"strobe", "stroboscope"})) return "strobe";
    if (tells(name, {"blinder"})) return "blinder";
    if (tells(type, {"bar"})) return "bar";
    if (profile.isMatrix() && profile.cells.rows > 1 && profile.cells.columns > 1) return "matrix";
    if (tells(name, {"profile", "ellipsoid", "leko", "source four", "source 4", "framing", "zoomspot"})) return "profile";
    if (tells(name, {"fresnel", "flood", "cyc", "wash", "panel"})) return "wash";
    if (tells(type, {"blinder"}) && !tells(name, {"par"})) return "blinder";
    return "par";
}

/// Ce qu'on trouve d'habitude, genre par genre.
struct Usual { float narrow, wide, softness, watts, perWatt; Ogre::Vector3 size; const char* like; };
const Usual& usualOf(const std::string& kind) {
    static const std::map<std::string, Usual> all = {
        {"beam", {3.0f, 3.0f, 0.12f, 300.0f, 25.0f, {0.34f, 0.52f, 0.25f}, "bbfx/beam-head"}},
        {"spot", {17.0f, 17.0f, 0.12f, 300.0f, 25.0f, {0.38f, 0.62f, 0.28f}, "bbfx/spot-head"}},
        {"wash", {25.0f, 25.0f, 0.7f, 250.0f, 30.0f, {0.36f, 0.45f, 0.28f}, "bbfx/wash-head"}},
        {"par", {25.0f, 25.0f, 0.6f, 100.0f, 35.0f, {0.27f, 0.30f, 0.22f}, "bbfx/par-led"}},
        {"profile", {26.0f, 26.0f, 0.07f, 300.0f, 25.0f, {0.33f, 0.64f, 0.26f}, "bbfx/profile"}},
        {"bar", {25.0f, 25.0f, 0.45f, 100.0f, 35.0f, {1.0f, 0.10f, 0.10f}, "bbfx/bar-18"}},
        {"tube", {120.0f, 120.0f, 1.0f, 50.0f, 40.0f, {1.03f, 0.07f, 0.045f}, "bbfx/tube-1m"}},
        {"matrix", {40.0f, 40.0f, 0.7f, 200.0f, 35.0f, {0.50f, 0.50f, 0.12f}, "bbfx/strobe"}},
        {"strobe", {110.0f, 110.0f, 0.95f, 600.0f, 35.0f, {0.45f, 0.30f, 0.20f}, "bbfx/strobe"}},
        {"blinder", {60.0f, 60.0f, 0.8f, 650.0f, 18.0f, {0.47f, 0.30f, 0.21f}, "bbfx/blinder-2"}},
        {"single", {20.0f, 20.0f, 0.6f, 5.0f, 60.0f, {0.06f, 0.06f, 0.05f}, "bbfx/par-led"}},
        {"dimmer", {30.0f, 30.0f, 0.6f, 575.0f, 15.0f, {0.27f, 0.30f, 0.22f}, "bbfx/par-led"}}};
    return all.at(kind);
}

} // namespace

bool goesDark(const Mode& mode) {
    // La même règle que FixtureSignal : ce qui se dose, sinon une place fermée. Un obturateur qui ne sait que clignoter ou se
    // taire n'allume pas la lampe.
    bool uv = false, filtered = false;
    for (const auto& c : mode.channels) {
        const bool closes = middleOf(c, "closed", -1.0f) >= 0.0f;
        if (isIntensity(c.does) && c.does != Does::uv) return true;
        if (closes && (c.does == Does::colorWheel || c.does == Does::gobo || (c.does == Does::strobe && middleOf(c, "open", -1.0f) >= 0.0f))) return true;
        uv = uv || c.does == Does::uv;
        filtered = filtered || c.does == Does::colorWheel || c.does == Does::cyan || c.does == Does::magenta || c.does == Does::yellow;
    }
    return uv && !filtered;
}

void finish(FixtureProfile& profile, const Facts& facts) {
    if (tells(facts.type, {"laser", "smoke", "hazer", "fan", "stand", "flame", "co2", "spark"}) || tells(facts.bulb, {"laser", "lazer"}) || isNoLamp(profile.model))
        throw std::runtime_error(tr("BBFx shows lamps only: no laser, smoke or flame."));

    // ── Modes ──
    // Sur une tête ronde, des cellules à la file sont des anneaux ou des quartiers.
    const float across = std::max(profile.size.x, profile.size.z), deep = std::min(profile.size.x, profile.size.z);
    const bool rings = profile.moves.pan > 0.0f && (profile.cells.rows == 1 || profile.cells.columns == 1) && profile.cells.count() > 2 && across < std::max(deep, 0.01f) * 1.8f;
    if (facts.irregular || rings) profile.cells = {};
    std::set<std::string> names, dull;                   // les noms pris ; ceux des modes qui restent noirs
    std::vector<Mode> modes;
    bool colors = false, gobos = false, pans = false, tilts = false, zooms = false;
    const int cells = profile.cells.count();
    // Un appareil qui mélange ailleurs ses propres couleurs n'a pas de roue devant une lampe.
    const bool own = std::any_of(profile.modes.begin(), profile.modes.end(), [](const Mode& mode) { return std::any_of(mode.channels.begin(), mode.channels.end(), [](const Channel& c) { return isIntensity(c.does) && c.does != Does::dimmer && c.does != Does::uv; }); });
    for (auto& mode : profile.modes) {
        const int size = mode.footprint();
        if (size < 1 || size > 512 || !lights(mode) || modes.size() >= 100) continue;
        const bool shows = lightUp(mode, profile.wheel) && (mixes(mode) || findDark(mode, own));
        // Un mode qui ne conduit qu'une partie des cellules les conduit toutes ensemble : les autres resteraient allumées.
        std::set<int> lit;
        for (const auto& c : mode.channels) if (c.cell >= 0 && isIntensity(c.does)) lit.insert(c.cell);
        const bool whole = cells < 2 || static_cast<int>(lit.size()) != cells || *lit.rbegin() >= cells;
        for (auto& c : mode.channels) {
            if (whole || c.cell >= cells) c.cell = -1;
            if (isMacro(c, mode)) leaveMacro(c);
            if (c.does == Does::effect || c.does == Does::fixed || c.does == Does::speed) c.ranges.clear();
            else c.label.clear();
            c.rest = std::clamp(c.rest, 0.0f, 1.0f);
            if (std::abs(c.rest - 0.5f) < 0.004f && (c.does == Does::pan || c.does == Does::tilt || c.does == Does::focus)) c.rest = 0.5f;      // 127 ou 128 : le milieu
        }
        if (mode.name.empty()) mode.name = std::format("{} channels", size);       // il entre dans la fiche et dans le projet : en anglais
        const auto base = mode.name;
        for (int i = 2; !names.insert(mode.name).second; ++i) mode.name = base + " (" + std::to_string(i) + ")";
        colors = colors || mixes(mode) || mode.has(Does::cyan) || mode.has(Does::colorWheel) || (mode.has(Does::red) && mode.has(Does::green));
        gobos = gobos || mode.has(Does::gobo);
        pans = pans || mode.has(Does::pan);
        tilts = tilts || mode.has(Does::tilt);
        zooms = zooms || mode.has(Does::zoom);
        if (!shows) dull.insert(mode.name);
        modes.push_back(std::move(mode));
    }
    profile.modes = std::move(modes);
    if (dull.size() < profile.modes.size()) std::erase_if(profile.modes, [&](const Mode& mode) { return dull.contains(mode.name); });
    if (profile.modes.empty()) throw std::runtime_error(tr("No mode of this fixture drives any light."));
    // Un mode où rien n'éteint la lampe ne sert à personne quand un autre le permet.
    if (std::any_of(profile.modes.begin(), profile.modes.end(), goesDark)) std::erase_if(profile.modes, [](const Mode& mode) { return !goesDark(mode); });
    if (!gobos) profile.gobos.clear();
    if (std::none_of(profile.modes.begin(), profile.modes.end(), [](const Mode& mode) { return mode.has(Does::colorWheel); })) profile.wheel.clear();
    std::erase_if(profile.wheel, [](const Ogre::ColourValue& c) { return std::max({c.r, c.g, c.b}) < 0.04f; });
    profile.cells.colored = colors;

    if (profile.watts > 6000.0f) profile.watts = 0.0f;

    // ── Genre et taille ──
    // Plus lourd que l'acier : la source s'est trompée d'unité.
    const float volume = profile.size.x * profile.size.y * profile.size.z;
    const float longest = std::max({profile.size.x, profile.size.y, profile.size.z});
    const bool measured = longest >= 0.03f && longest <= 3.5f && profile.weight <= std::max(volume, 1e-6f) * 5000.0f;
    if (!measured) profile.size = Ogre::Vector3::ZERO;
    profile.kind = kindOf(profile, facts, colors, gobos);
    if ((profile.kind == "bar" || profile.kind == "tube") && profile.cells.columns == 1 && profile.cells.rows > 1) {        // une barre se tient couchée
        std::swap(profile.cells.columns, profile.cells.rows);
        std::swap(profile.cells.across, profile.cells.down);
        if (profile.size.y > profile.size.x) std::swap(profile.size.x, profile.size.y);
    }
    const auto& usual = usualOf(profile.kind);
    if (!measured) profile.size = usual.size;
    for (int i = 0; i < 3; ++i) profile.size[i] = std::clamp(profile.size[i] >= 0.005f ? profile.size[i] : usual.size[i], 0.01f, 10.0f);
    if (profile.kind == "tube" && std::max(profile.size.x, profile.size.z) > 1.5f) profile.body.like = "bbfx/tube-2m";
    else profile.body.like = usual.like;

    // ── Faisceau ──
    auto& beam = profile.beam;
    beam.narrow = std::clamp(facts.narrow > 0.0f ? facts.narrow : facts.wide, 0.0f, 180.0f);
    beam.wide = std::clamp(std::max(facts.wide, facts.narrow), 0.0f, 180.0f);
    if (beam.narrow > beam.wide) std::swap(beam.narrow, beam.wide);
    if (beam.narrow < 0.5f && beam.wide < 0.5f) { beam.narrow = usual.narrow; beam.wide = zooms ? usual.wide * 2.0f : usual.wide; profile.estimated = true; }
    else if (beam.narrow < 0.5f) beam.narrow = beam.wide;
    beam.softness = tells(facts.lens, {"fresnel"}) ? 0.8f : tells(facts.lens, {"pc"}) ? std::max(usual.softness, 0.3f) : usual.softness;
    const bool filament = tells(facts.bulb, {"halogen", "tungsten", "par 64", "par64", "par 56", "par36", "par 36", "mr16", "ehj", "elc", "efr", "efp", "enx", "evc", "ffl", "cp60", "cp61", "cp62", "gkv", "gu10", "gx5.3", "hpl", "dwe", "jcr", "r7s", "a1/2"});
    const bool arc = !filament && !tells(facts.bulb, {"led"}) && tells(facts.bulb, {"msd", "msr", "hmi", "hti", "hri", "hsd", "hsr", "hit", "cdm", "mhn", "platinum", "sirius", "discharge", "arc", "hid", "xenon", "xop", "yodn", "zb-", "ba 250", "lok-it", "osram", "philips"});
    const float watts = profile.watts > 0.0f ? profile.watts : usual.watts;
    // Une ampoule donne son flux nu ; ce qui sort de l'appareil en est le tiers.
    // Un flux hors de tout rendement connu est une mesure en lux, ou une faute : la puissance dit mieux.
    const float most = profile.kind == "strobe" ? 300.0f : 105.0f;
    const bool told = facts.lumens > 0.0f && (profile.watts <= 0.0f || (facts.lumens <= profile.watts * most && facts.lumens >= profile.watts * 1.5f));
    beam.lumens = told ? facts.lumens * (arc || filament ? 0.35f : 1.0f) : watts * (filament ? 10.0f : usual.perWatt);
    if (!told || arc || filament) profile.estimated = true;
    beam.lumens = std::clamp(beam.lumens, 5.0f, 300000.0f);
    beam.temperature = facts.kelvins >= 1500.0f && facts.kelvins <= 15000.0f ? facts.kelvins : filament ? 3200.0f : arc ? 7000.0f : 6500.0f;
    beam.warmUp = filament ? 0.25f : 0.0f;

    // ── Cellules et lentille ──
    const float face = profile.isMoving() || pans || tilts ? 0.62f : 0.92f, height = std::max(profile.size.y, profile.size.z);
    auto& grid = profile.cells;
    if (grid.count() > 1) {
        if (grid.across <= 0.0f) grid.across = profile.size.x * face / static_cast<float>(grid.columns);
        if (grid.down <= 0.0f) grid.down = grid.rows > 1 ? height * face / static_cast<float>(grid.rows) : 0.0f;
        if (grid.rows == 1) grid.down = 0.0f;
        if (grid.columns == 1) grid.across = 0.0f;
        beam.lens = 0.4f * (grid.rows > 1 && grid.columns > 1 ? std::min(grid.across, grid.down) : std::max(grid.across, grid.down));
    } else beam.lens = profile.kind == "beam" || profile.kind == "spot" || profile.kind == "profile" ? profile.size.x * 0.2f : std::min(profile.size.x, height) * 0.38f;
    beam.lens = std::clamp(beam.lens, 0.004f, 0.3f);

    // ── Course ──
    auto& moves = profile.moves;
    const bool scanner = tells(facts.type, {"scanner"});
    if (!pans) moves.pan = 0.0f;
    else if (moves.pan < 1.0f) { moves.pan = scanner ? 180.0f : 540.0f; profile.estimated = true; }
    if (!tilts) moves.tilt = 0.0f;
    else if (moves.tilt < 1.0f) { moves.tilt = scanner ? 90.0f : pans ? 270.0f : 180.0f; profile.estimated = true; }
    const float slow = std::clamp(std::max(1.0f, profile.weight / 18.0f), 1.0f, 2.2f);
    if (scanner) { moves.panSeconds = 0.5f; moves.tiltSeconds = 0.4f; }
    else { moves.panSeconds = 2.4f * slow * std::max(moves.pan, 90.0f) / 540.0f; moves.tiltSeconds = 1.4f * slow * std::max(moves.tilt, 60.0f) / 270.0f; }
}

} // namespace bbfx::light::draft
