#include "FixtureImport.h"

#include "BodyPieces.h"
#include "FixtureDraft.h"
#include "FixtureLibrary.h"
#include "ZipBox.h"
#include "../core/Language.h"

#include <OgreMatrix3.h>

#include <nlohmann/json.hpp>
#include <pugixml.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>

/// GDTF 1.0 à 1.2 (DIN SPEC 15800) et MVR : https://github.com/mvrdevelopment/spec.
/// Dans ces fichiers, Z va vers le haut et Y vers le fond ; dans BBFx, Y vers le haut et Z vers le public.
namespace bbfx::light {

using namespace draft;

namespace {

constexpr std::int64_t kLargestText = 32LL << 20, kLargestModel = 64LL << 20, kLargestFixture = 128LL << 20;
constexpr int kDeepest = 24;
constexpr std::size_t kMostGeometries = 4096, kMostInstances = 1024, kMostPlaced = 4096, kMostSteps = 200000;

std::string text(const char* value) { return tidy(value); }
std::string attribute(const pugi::xml_node& node, const char* name) { return text(node.attribute(name).value()); }
float amount(const pugi::xml_node& node, const char* name, float otherwise = 0.0f) {
    const float read = node.attribute(name).as_float(otherwise);
    return std::isfinite(read) ? std::clamp(read, -1e7f, 1e7f) : otherwise;
}
/// Tous les nombres d'un texte comme « {1,0,0}{0,1,0} » ou « 0.31,0.33,100 ».
std::vector<float> numbers(const char* written, std::size_t most) {
    std::vector<float> out;
    for (const char* at = written; *at && out.size() < most;) {
        char* end = nullptr;
        const float read = std::strtof(at, &end);
        if (end == at) { ++at; continue; }
        out.push_back(std::isfinite(read) ? std::clamp(read, -1e7f, 1e7f) : 0.0f);
        at = end;
    }
    return out;
}

/// D'un repère à l'autre : x reste, z devient y, y devient -z.
Ogre::Matrix3 turned(const Ogre::Matrix3& m) {
    const Ogre::Matrix3 to(1, 0, 0, 0, 0, 1, 0, -1, 0);
    return to * m * to.transpose();
}
Ogre::Affine3 joined(const Ogre::Matrix3& turn, const Ogre::Vector3& place) {
    Ogre::Affine3 out = Ogre::Affine3::IDENTITY;
    for (int r = 0; r < 3; ++r) { for (int c = 0; c < 3; ++c) out[r][c] = turn[r][c]; out[r][3] = place[r]; }
    return out;
}
Ogre::Vector3 toScene(const Ogre::Vector3& v) { return {v.x, v.z, -v.y}; }
Ogre::Affine3 placeOf(const pugi::xml_node& node) {
    const auto n = numbers(node.attribute("Position").value(), 16);
    if (n.size() != 16) return Ogre::Affine3::IDENTITY;
    return joined(turned(Ogre::Matrix3(n[0], n[1], n[2], n[4], n[5], n[6], n[8], n[9], n[10])), toScene({n[3], n[7], n[11]}));
}

/// Une valeur « 128/1 » ou « 32768/2 », de 0 à 1 ; « 0/1s » se lit pareil.
float dmxPart(const std::string& written, float otherwise = 0.0f) {
    char* end = nullptr;
    const double value = std::strtod(written.c_str(), &end);
    if (end == written.c_str()) return otherwise;
    int octets = 1;
    if (*end == '/') octets = std::clamp(std::atoi(end + 1), 1, 4);
    return static_cast<float>(std::clamp(value / (std::pow(256.0, octets) - 1.0), 0.0, 1.0));
}
/// L'octet que reçoit le canal pour cette même valeur : le plus fort, de 0 à 255.
int dmxByte(const std::string& written) {
    char* end = nullptr;
    const double value = std::strtod(written.c_str(), &end);
    if (end == written.c_str()) return 0;
    const int octets = *end == '/' ? std::clamp(std::atoi(end + 1), 1, 4) : 1;
    return static_cast<int>(std::clamp(value / std::pow(256.0, octets - 1), 0.0, 255.0));
}
Ogre::ColourValue colorOf(const std::string& written) {
    const auto n = numbers(written.c_str(), 3);
    if (n.size() != 3 || n[1] < 1e-4f) return Ogre::ColourValue::White;
    const float x = n[0] / n[1], z = (1.0f - n[0] - n[1]) / n[1];                           // luminance 1
    Ogre::Vector3 c(3.2406f * x - 1.5372f - 0.4986f * z, -0.9689f * x + 1.8758f + 0.0415f * z, 0.0557f * x - 0.2040f + 1.0570f * z);
    c.makeCeil(Ogre::Vector3::ZERO);
    const float most = std::max({c.x, c.y, c.z, 1e-6f});
    const auto shown = [&](float v) { v /= most; return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f; };
    return Ogre::ColourValue(shown(c.x), shown(c.y), shown(c.z));
}

// ── Fonctions ──

/// « Gobo2PosRotate » : « GoboPosRotate ». Le rang ne change rien à ce que fait le canal.
std::string bare(const std::string& name) { std::string out; for (const char c : name) if (c < '0' || c > '9') out += c; return out; }

Does doesFor(const std::string& written) {
    static const std::map<std::string, Does> all = {
        {"Dimmer", Does::dimmer}, {"Pan", Does::pan}, {"Tilt", Does::tilt}, {"Zoom", Does::zoom}, {"Focus", Does::focus}, {"Iris", Does::iris}, {"Frost", Does::frost},
        {"ColorAdd_R", Does::red}, {"ColorAdd_G", Does::green}, {"ColorAdd_B", Does::blue}, {"ColorAdd_W", Does::white}, {"ColorAdd_CW", Does::white}, {"ColorAdd_WW", Does::warm},
        {"ColorAdd_A", Does::amber}, {"ColorAdd_RY", Does::amber}, {"ColorAdd_UV", Does::uv}, {"ColorRGB_Red", Does::red}, {"ColorRGB_Green", Does::green}, {"ColorRGB_Blue", Does::blue},
        {"ColorSub_C", Does::cyan}, {"ColorSub_M", Does::magenta}, {"ColorSub_Y", Does::yellow}, {"CTO", Does::temperature}, {"CTC", Does::temperature}, {"CTB", Does::temperature},
        {"Color", Does::colorWheel}, {"Gobo", Does::gobo}, {"GoboPos", Does::goboTurn}, {"GoboPosRotate", Does::goboTurn}, {"Prism", Does::prism}, {"PrismPos", Does::prismTurn},
        {"PrismPosRotate", Does::prismTurn}, {"PositionMSpeed", Does::speed}, {"PanTiltSpeed", Does::speed}, {"PanSpeed", Does::speed}, {"TiltSpeed", Does::speed}, {"NoFeature", Does::fixed}};
    const auto name = bare(written);
    if (const auto found = all.find(name); found != all.end()) return found->second;
    if (name.starts_with("Shutter") || name.starts_with("StrobeMode")) return Does::strobe;
    if (name.starts_with("ColorAdd_")) return Does::fixed;                                  // une LED que BBFx ne mélange pas : tenue à zéro
    if (name.starts_with("Color") && (name.ends_with("Spin") || name.ends_with("Random") || name.ends_with("Audio")) && !name.starts_with("ColorMacro") && !name.starts_with("ColorEffect")) return Does::colorWheel;
    if (name.starts_with("GoboWheel") || name.starts_with("GoboSelect")) return Does::gobo;
    return Does::effect;
}

struct Function { std::string attribute, name, wheel; int from = 0, to = 255; float low = 0.0f, high = 1.0f; float start = 0.0f; pugi::xml_node node; };

/// Une forme de l'appareil dans un mode : sa place, et l'exemplaire dont elle fait partie.
struct Holder { std::string geometry; int copy = -1; Ogre::Affine3 at = Ogre::Affine3::IDENTITY; };

/// Les formes d'un mode, relevées en un seul passage. `in` et `out` : de quelle étape à quelle étape va ce qu'une forme contient.
struct Shapes {
    struct Stop { Ogre::Affine3 at = Ogre::Affine3::IDENTITY; int in = 0, out = 0; };
    struct Copy { Ogre::Affine3 at = Ogre::Affine3::IDENTITY; int rank = 0; pugi::xml_node node; };
    std::map<std::string, std::vector<Stop>> named;
    std::map<std::string, std::vector<Copy>> copies;                                        // par nom de la forme répétée
    int steps = 0, copied = 0;

    bool isWithin(const std::string& outer, const std::string& inner) const {
        const auto around = named.find(outer), inside = named.find(inner);
        if (around == named.end() || inside == named.end()) return false;
        const auto& [at, in, out] = around->second.front();
        return std::any_of(inside->second.begin(), inside->second.end(), [&](const Stop& one) { return one.in >= in && one.in <= out; });
    }
};

struct Reader {
    pugi::xml_node type;
    const ZipBox& box;
    FixtureProfile profile;
    Facts facts;
    std::string stamp;                                                                      // propre à cette description
    std::map<std::string, pugi::xml_node> tops, models, wheels;
    std::map<std::string, std::set<std::string>> holders;                                   // nom de forme : les formes répétables qui la contiennent
    std::set<std::string> lasers;                                                           // les formes d'un laser
    std::map<std::string, Shapes> traveled;                                                // par forme de départ d'un mode
    std::map<std::string, int> gobos;
    std::string panAxis, tiltAxis;
    float flux = 0.0f, power = 0.0f;
    std::size_t walked = 0;

    Reader(const pugi::xml_node& node, const ZipBox& archive) : type(node), box(archive) {
        for (const auto one : type.child("Geometries").children()) if (tops.size() < kMostGeometries) tops.emplace(attribute(one, "Name"), one);
        for (const auto one : type.child("Models").children("Model")) if (models.size() < kMostGeometries) models.emplace(attribute(one, "Name"), one);
        for (const auto one : type.child("Wheels").children("Wheel")) if (wheels.size() < kMostGeometries) wheels.emplace(attribute(one, "Name"), one);
        bool beams = false, beamless = false;
        for (const auto& [name, top] : tops) {
            walked = 0;
            const auto found = survey(top, name, false, 0);
            beams = beams || found.beam;
            beamless = beamless || found.laser;
        }
        if (beamless && !beams) throw std::runtime_error(tr("BBFx shows lamps only: no laser, smoke or flame."));
    }

    // ── Formes ──
    static bool isShape(const pugi::xml_node& node) {
        static const std::set<std::string> known = {"Geometry", "Axis", "Beam", "FilterBeam", "FilterColor", "FilterGobo", "FilterShaper", "GeometryReference", "MediaServerLayer", "MediaServerCamera",
                                                    "MediaServerMaster", "Display", "Laser", "WiringObject", "Inventory", "Structure", "Support", "Magnet"};
        return known.contains(node.name());
    }
    /// Relève ce que contient une forme répétable. Une forme est d'un laser si elle en porte un sans aucun faisceau, ou si elle en fait partie.
    struct Found { bool beam = false, laser = false; };
    Found survey(const pugi::xml_node& node, const std::string& top, bool inLaser, int depth) {
        if (depth > kDeepest || ++walked > kMostSteps) return {};
        const std::string_view kind = node.name();
        const auto name = attribute(node, "Name");
        Found found{kind == "Beam", kind == "Laser"};
        if (kind == "GeometryReference") if (const auto copied = tops.find(attribute(node, "Geometry")); copied != tops.end()) found.beam = !copied->second.select_node(".//Beam | self::Beam").node().empty();
        inLaser = inLaser || found.laser;
        for (const auto child : node.children()) if (isShape(child)) {
            const auto inside = survey(child, top, inLaser, depth + 1);
            found.beam = found.beam || inside.beam;
            found.laser = found.laser || inside.laser;
        }
        if (inLaser || (found.laser && !found.beam)) lasers.insert(name);
        holders[name].insert(top);
        return found;
    }
    void walk(Shapes& all, const pugi::xml_node& node, const Ogre::Affine3& at, int depth) {
        if (depth > kDeepest || ++walked > kMostSteps) return;
        const auto here = at * placeOf(node);
        const int in = all.steps++;
        if (std::string_view(node.name()) == "GeometryReference") {
            auto& list = all.copies[attribute(node, "Geometry")];
            if (list.size() < kMostInstances) list.push_back({here, all.copied++, node});
        }
        const auto name = attribute(node, "Name");
        auto& list = all.named[name];
        const auto rank = list.size();
        if (rank < kMostInstances) list.push_back({here, in, in});
        for (const auto child : node.children()) if (isShape(child)) walk(all, child, here, depth + 1);
        if (rank < kMostInstances) all.named[name][rank].out = all.steps - 1;
    }
    const Shapes& shapesOf(const std::string& name, const pugi::xml_node& root) {
        const auto [found, isNew] = traveled.try_emplace(name);
        if (isNew) { walked = 0; walk(found->second, root, Ogre::Affine3::IDENTITY, 0); }
        return found->second;
    }

    // ── Roues ──
    pugi::xml_node slotAt(const std::string& wheel, int rank) const {
        const auto found = wheels.find(wheel);
        if (rank < 1 || rank > 256 || found == wheels.end()) return {};
        for (const auto slot : found->second.children("Slot")) if (--rank == 0) return slot;
        return {};
    }

    // ── Plages ──
    std::vector<Function> functionsOf(const pugi::xml_node& channel) const {
        std::vector<Function> all;
        for (const auto logical : channel.children("LogicalChannel"))
            for (const auto one : logical.children("ChannelFunction")) {
                if (all.size() >= 256) break;
                Function f;
                f.node = one;
                f.attribute = attribute(one, "Attribute");
                if (f.attribute.empty()) f.attribute = attribute(logical, "Attribute");
                f.name = attribute(one, "Name");
                f.wheel = attribute(one, "Wheel");
                f.low = amount(one, "PhysicalFrom");
                f.high = amount(one, "PhysicalTo", 1.0f);
                f.from = dmxByte(attribute(one, "DMXFrom"));
                f.start = dmxPart(attribute(one, "Default"));
                all.push_back(std::move(f));
            }
        std::stable_sort(all.begin(), all.end(), [](const Function& a, const Function& b) { return a.from < b.from; });
        for (std::size_t i = 0; i < all.size(); ++i) {
            // Deux fonctions sur la même plage dépendent d'un autre canal : la première est celle d'office.
            std::size_t next = i + 1;
            while (next < all.size() && all[next].from == all[i].from) all.erase(all.begin() + static_cast<std::ptrdiff_t>(next));
            all[i].to = next < all.size() ? std::max(all[next].from - 1, all[i].from) : 255;
        }
        return all;
    }
    /// Les parties nommées d'une fonction, ou la fonction entière si elle n'en a pas.
    struct Part { int from, to; std::string name; int slot; float low, high; };
    static std::vector<Part> partsOf(const Function& f) {
        std::vector<Part> out;
        for (const auto set : f.node.children("ChannelSet")) {
            if (out.size() >= 256) break;
            const int from = std::clamp(dmxByte(attribute(set, "DMXFrom")), f.from, f.to);
            Part part{from, f.to, attribute(set, "Name"), set.attribute("WheelSlotIndex").as_int(), amount(set, "PhysicalFrom", std::numeric_limits<float>::quiet_NaN()), 0.0f};
            part.high = amount(set, "PhysicalTo", part.low);
            out.push_back(std::move(part));
        }
        std::stable_sort(out.begin(), out.end(), [](const Part& a, const Part& b) { return a.from < b.from; });
        for (std::size_t i = 0; i + 1 < out.size(); ++i) out[i].to = std::max(out[i + 1].from - 1, out[i].from);
        if (out.empty() || out.front().from > f.from) out.insert(out.begin(), {f.from, out.empty() ? f.to : out.front().from - 1, f.name, 0, f.low, f.high});
        return out;
    }

    void addRanges(Channel& channel, const Function& f) {
        const auto does = doesFor(f.attribute);
        const auto name = bare(f.attribute);
        Range whole;
        whole.from = f.from;
        whole.to = f.to;
        whole.is = "other";
        whole.low = f.low;
        whole.high = f.high;
        whole.label = tidy(f.name, 60);
        const auto put = [&](const Range& range) { if (channel.ranges.size() < 256) channel.ranges.push_back(range); };
        const auto still = [](float v) { return std::abs(v) < 1e-3f; };
        switch (does) {
            case Does::strobe:
                if (name.find("Strobe") != std::string::npos && !name.starts_with("StrobeMode")) {
                    whole.is = name.find("Random") != std::string::npos ? "random" : name.find("Pulse") != std::string::npos || name.find("Effect") != std::string::npos ? "pulses" : "flashes";
                    if (still(whole.low) && still(whole.high - 1.0f)) { whole.low = 1.0f; whole.high = 20.0f; }          // laissé à 0…1 : pas une cadence
                    whole.low = std::clamp(whole.low, 0.0f, 60.0f);
                    whole.high = std::clamp(whole.high, 0.0f, 60.0f);
                    put(whole);
                } else
                    for (const auto& part : partsOf(f)) {
                        auto range = whole;
                        range.from = part.from;
                        range.to = part.to;
                        range.label = tidy(part.name, 60);
                        range.low = 0.0f;
                        range.high = 1.0f;
                        const bool known = std::isfinite(part.low);
                        if (tells(part.name, {"clos", "black"})) range.is = "closed";
                        else if (tells(part.name, {"open", "max", "full"})) range.is = "open";
                        else if (known && part.low == part.high) range.is = part.low < 0.5f ? "closed" : "open";
                        else range.is = "value";
                        put(range);
                    }
                break;
            case Does::colorWheel: case Does::gobo: case Does::prism:
                if (name.find("Spin") != std::string::npos || name.find("Random") != std::string::npos || name.find("Shake") != std::string::npos || name.find("Audio") != std::string::npos) { put(whole); break; }
                for (const auto& part : partsOf(f)) {
                    auto range = whole;
                    range.from = part.from;
                    range.to = part.to;
                    range.low = 0.0f;
                    range.high = 1.0f;
                    const auto slot = slotAt(f.wheel, part.slot);
                    const auto label = part.name.empty() ? attribute(slot, "Name") : part.name;
                    range.label = tidy(label, 60);
                    const bool isOpen = tells(label, {"open", "no gobo", "no color", "prism off", "no prism"}) || lower(label) == "off";
                    if (isOpen) range.is = "open";
                    else if (does == Does::colorWheel && slot) {
                        range.color = colorOf(attribute(slot, "Color"));
                        range.is = std::min({range.color.r, range.color.g, range.color.b}) > 0.97f ? "open" : "color";
                        if (range.is == "color" && profile.wheel.size() < 100 && std::find(profile.wheel.begin(), profile.wheel.end(), range.color) == profile.wheel.end()) profile.wheel.push_back(range.color);
                    } else if (does == Does::gobo && slot) {
                        if (attribute(slot, "MediaFileName").empty() && part.slot == 1) range.is = "open";
                        else {
                            const auto key = f.wheel + "/" + std::to_string(part.slot);
                            if (!gobos.contains(key)) gobos[key] = addGobo(profile, label);
                            range.is = "gobo";
                            range.low = range.high = static_cast<float>(gobos[key]);
                        }
                    } else if (does == Does::prism) {
                        const auto facets = static_cast<float>(std::distance(slot.children("Facet").begin(), slot.children("Facet").end()));
                        range.is = "value";
                        range.low = range.high = std::clamp(facets < 2.0f ? 3.0f : facets, 2.0f, 12.0f);
                    }
                    put(range);
                }
                break;
            case Does::goboTurn: case Does::prismTurn:
                if (name.ends_with("Rotate")) {                                             // en degrés par seconde
                    const bool plain = std::abs(whole.low) <= 1.0f && std::abs(whole.high) <= 1.0f;
                    whole.low /= plain ? 1.0f : 360.0f;
                    whole.high /= plain ? 1.0f : 360.0f;
                    if (whole.low * whole.high < 0.0f) {                                    // d'un sens à l'autre, l'arrêt au milieu
                        const int middle = whole.from + static_cast<int>(static_cast<float>(whole.to - whole.from) * whole.low / (whole.low - whole.high));
                        auto first = whole, stop = whole, last = whole;
                        first.is = last.is = "turn";
                        stop.is = "stop";
                        first.high = last.low = stop.low = stop.high = 0.0f;
                        first.to = std::max(middle - 1, whole.from);
                        stop.from = stop.to = middle;
                        last.from = std::min(middle + 1, whole.to);
                        put(first);
                        put(stop);
                        put(last);
                        break;
                    }
                    whole.is = still(whole.low) && still(whole.high) ? "stop" : "turn";
                } else whole.is = "value";
                put(whole);
                break;
            case Does::temperature: case Does::iris: whole.is = "value"; put(whole); break;
            case Does::dimmer: whole.is = "value"; whole.low = std::clamp(whole.low > 1.0f ? whole.low * 0.01f : whole.low, 0.0f, 1.0f); whole.high = std::clamp(whole.high > 1.0f ? whole.high * 0.01f : whole.high, 0.0f, 1.0f); put(whole); break;
            default: put(whole); break;
        }
    }

    /// Les positions d'un canal que BBFx ne conduit pas, avec ce qu'en dit la fiche.
    static std::vector<Range> placesOf(const std::vector<Function>& functions) {
        std::vector<Range> places;
        for (const auto& f : functions)
            for (const auto& part : partsOf(f)) {
                Range place;
                place.from = part.from;
                place.to = part.to;
                place.label = tidy(part.name.empty() ? f.name : part.name, 60);
                if (f.attribute.ends_with("Reset") && !isHarmful(place.label) && !tells(place.label, {"no ", "off"})) place.label = tidy("Reset " + place.label, 60);
                else if (f.attribute == "NoFeature" && !isHarmful(place.label)) place.label = "No function";
                places.push_back(std::move(place));
            }
        return places;
    }

    Channel channelOf(const pugi::xml_node& node) {
        Channel channel;
        const auto functions = functionsOf(node);
        const auto first = attribute(node.child("LogicalChannel"), "Attribute");
        channel.label = tidy(first, 60);
        if (const auto geometry = attribute(node, "Geometry"); isForbidden(first) || isForbidden(geometry) || lasers.contains(geometry)) {
            if (!isForbidden(first)) channel.label = tidy((isForbidden(geometry) ? geometry : "Laser") + " " + first, 60);
            channel.does = Does::effect;
            settle(channel, placesOf(functions));
            return channel;
        }
        std::map<Does, int> share;
        for (const auto& f : functions) if (doesFor(f.attribute) != Does::fixed && doesFor(f.attribute) != Does::effect) share[doesFor(f.attribute)] += f.to - f.from + 1;
        if (share.contains(Does::dimmer) && share[Does::dimmer] >= 64) channel.does = Does::dimmer;
        else if (share.contains(Does::strobe)) channel.does = Does::strobe;
        else if (share.contains(Does::gobo)) channel.does = Does::gobo;
        else if (share.contains(Does::prism)) channel.does = Does::prism;
        else if (!share.empty()) channel.does = std::max_element(share.begin(), share.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
        else channel.does = doesFor(first);

        // ── Repos ── celui de la fonction d'office ; la norme 1.0 l'écrit sur le canal.
        const auto initial = attribute(node, "InitialFunction");
        const Function* start = functions.empty() ? nullptr : &functions.front();
        for (const auto& f : functions) if (!f.name.empty() && initial.ends_with("." + f.name)) { start = &f; break; }
        channel.rest = node.attribute("Default") ? dmxPart(attribute(node, "Default")) : start ? start->start : 0.0f;
        if (isIntensity(channel.does) || first.starts_with("ColorAdd_")) channel.rest = 0.0f;
        else if (channel.does == Does::effect || channel.does == Does::fixed) { settle(channel, placesOf(functions), channel.rest); return channel; }

        const Function* main = nullptr;
        for (const auto& f : functions) if (doesFor(f.attribute) == channel.does && (!main || f.to - f.from > main->to - main->from)) main = &f;
        if (main && main->to > main->from) {
            const bool backward = main->low > main->high;
            if (channel.does == Does::pan || channel.does == Does::tilt) {
                channel.inverted = backward;
                float& course = channel.does == Does::pan ? profile.moves.pan : profile.moves.tilt;
                const float whole = main->high - main->low;
                if (std::abs(whole) > 2.0f) course = std::max(course, std::abs(whole));
                if (channel.rest <= 0.0f) channel.rest = std::abs(whole) > 2.0f && main->low * main->high < 0.0f ? std::clamp(-main->low / whole, 0.0f, 1.0f) : 0.5f;     // l'angle nul
            } else if (channel.does == Does::zoom) {
                channel.inverted = backward;
                if (std::max(main->low, main->high) > 2.0f) { facts.narrow = std::min(main->low, main->high); facts.wide = std::max(main->low, main->high); }
            } else if (channel.does == Does::focus || channel.does == Does::frost || (channel.does == Does::dimmer && main->to - main->from >= 230)) channel.inverted = backward;
        }
        const bool plain = channel.does == Does::dimmer ? main && main->to - main->from >= 230 : (channel.does >= Does::red && channel.does <= Does::yellow) || channel.does == Does::pan || channel.does == Does::tilt
                         || channel.does == Does::zoom || channel.does == Does::focus || channel.does == Does::frost || channel.does == Does::speed || channel.does == Does::effect || channel.does == Does::fixed;
        if (!plain) for (const auto& f : functions) addRanges(channel, f);
        if (channel.does == Does::strobe || channel.does == Does::gobo || channel.does == Does::colorWheel || channel.does == Does::prism) channel.rest = middleOf(channel, "open", channel.rest);
        return channel;
    }

    // ── Modes ──
    struct Written { std::vector<std::pair<int, Slot>> slots; std::vector<Holder> holders; std::string name; };

    /// Où tombe un canal : une fois pour sa forme, ou une fois par exemplaire de la forme qu'un appareil répète.
    struct Spot { int offset = 0, copy = -1, number = 1; Ogre::Affine3 at = Ogre::Affine3::IDENTITY; };
    std::vector<Spot> spotsOf(const Shapes& shapes, const std::string& geometry, int number, bool overwrite) const {
        std::vector<Spot> out;
        if (const auto direct = shapes.named.find(geometry); direct != shapes.named.end())
            for (const auto& stop : direct->second) if (out.size() < kMostInstances) out.push_back({0, -1, number, stop.at});
        const auto around = holders.find(geometry);
        if (around == holders.end()) return out;
        for (const auto& top : around->second) {
            const auto list = shapes.copies.find(top);
            if (list == shapes.copies.end()) continue;
            for (const auto& copy : list->second) {
                if (out.size() >= kMostInstances) return out;
                // « Overwrite » : l'adresse de départ et le décalage sont ceux du dernier « Break » de l'exemplaire.
                Spot spot{0, copy.rank, number, copy.at};
                bool found = false;
                for (const auto one : copy.node.children("Break")) {
                    const auto written = attribute(one, "DMXOffset");
                    const auto dot = written.find('.');
                    const int value = dot == std::string::npos ? std::atoi(written.c_str()) : (std::clamp(std::atoi(written.c_str()), 1, 64) - 1) * 512 + std::clamp(std::atoi(written.c_str() + dot + 1), 1, 512);
                    const int start = std::clamp(one.attribute("DMXBreak").as_int(1), 1, 16);
                    if (!overwrite && (found || start != number)) continue;
                    spot.offset = std::clamp(value, 1, 512) - 1;
                    spot.number = start;
                    found = true;
                }
                out.push_back(spot);
            }
        }
        return out;
    }

    void takeModes() {
        struct Draft { std::string name; std::vector<Slot> slots; std::vector<Holder> of; };
        std::vector<Draft> drafts;
        std::map<std::pair<std::string, int>, Ogre::Affine3> places;
        std::size_t most = 0;
        std::vector<std::pair<std::string, int>> cells;
        for (const auto mode : type.child("DMXModes").children("DMXMode")) {
            if (drafts.size() >= 100) break;
            const auto root = tops.find(attribute(mode, "Geometry"));
            if (root == tops.end()) continue;
            const auto& shapes = shapesOf(root->first, root->second);
            std::map<int, std::vector<std::pair<int, std::pair<Slot, Holder>>>> breaks;     // adresse, canal
            int rank = 0;
            bool good = true;
            for (const auto channel : mode.child("DMXChannels").children("DMXChannel")) {
                if (++rank > 2048 || !good) break;
                const auto offsets = numbers(channel.attribute("Offset").value(), 4);
                if (offsets.empty() || offsets[0] < 1.0f) continue;                         // canal virtuel : rien sur le câble
                const auto geometry = attribute(channel, "Geometry");
                const auto written = attribute(channel, "DMXBreak");
                const bool overwrite = written == "Overwrite";
                const int number = overwrite ? 1 : std::clamp(std::atoi(written.c_str()), 1, 16);
                const auto what = channelOf(channel);
                if ((what.does == Does::pan || what.does == Does::tilt)) { auto& axis = what.does == Does::pan ? panAxis : tiltAxis; if (axis.empty()) axis = geometry; }
                auto spots = spotsOf(shapes, geometry, number, overwrite);
                if (spots.empty()) spots.push_back({0, -1, number});
                for (const auto& spot : spots) {
                    const Holder holder{geometry, spot.copy, spot.at};
                    Slot main;
                    main.channel = what;
                    main.name = std::to_string(rank) + "/" + std::to_string(spot.copy);
                    auto& list = breaks[spot.number];
                    if (list.size() >= 1024) { good = false; break; }                       // plus qu'un univers n'en porte
                    list.push_back({static_cast<int>(offsets[0]) + spot.offset, {main, holder}});
                    for (std::size_t i = 1; i < offsets.size(); ++i) {
                        if (offsets[i] < 1.0f) continue;                                    // un octet fin sans adresse n'est pas sur le câble
                        auto fine = still(what.label);
                        fine.fineOf = i == 1 ? main.name : "";
                        if (i > 1) fine.channel.does = Does::fixed;
                        fine.name = main.name + "/" + std::to_string(i);
                        list.push_back({static_cast<int>(offsets[i]) + spot.offset, {fine, holder}});
                    }
                }
            }
            // Un appareil à plusieurs adresses de départ se range d'un bloc, l'une derrière l'autre.
            Draft draft;
            draft.name = attribute(mode, "Name");
            for (auto& [number, list] : breaks) {
                int size = 0;
                for (const auto& [address, one] : list) size = std::max(size, address);
                const auto base = draft.slots.size();
                if (base + static_cast<std::size_t>(size) > 512) { good = false; break; }
                draft.slots.resize(base + static_cast<std::size_t>(size), still("", 0.0f, Does::fixed));
                draft.of.resize(draft.slots.size());
                for (std::size_t i = base; i < draft.slots.size(); ++i) draft.slots[i].name = "free " + std::to_string(i);
                for (auto& [address, one] : list) {
                    if (address < 1) continue;
                    const auto at = base + static_cast<std::size_t>(address) - 1;
                    draft.slots[at] = one.first;
                    draft.of[at] = one.second;
                }
            }
            if (!good || draft.slots.empty()) continue;
            // Les cellules : les formes qui portent chacune leur lumière, sans autre forme éclairée en dessous.
            std::vector<std::pair<std::string, int>> lit;
            for (std::size_t i = 0; i < draft.slots.size(); ++i) {
                if (!draft.slots[i].fineOf.empty() || !isIntensity(draft.slots[i].channel.does)) continue;
                const std::pair<std::string, int> key{draft.of[i].geometry, draft.of[i].copy};
                places[key] = draft.of[i].at;
                if (std::find(lit.begin(), lit.end(), key) == lit.end()) lit.push_back(key);
            }
            std::erase_if(lit, [&](const auto& key) {
                if (key.second >= 0) return false;
                return std::any_of(lit.begin(), lit.end(), [&](const auto& other) { return other != key && (other.second >= 0 || shapes.isWithin(key.first, other.first)); });
            });
            if (lit.size() > most) { most = lit.size(); cells = lit; }
            drafts.push_back(std::move(draft));
        }
        const auto order = arrange(cells, places);
        for (auto& draft : drafts) {
            for (std::size_t i = 0; i < draft.slots.size(); ++i) {
                const auto found = order.find({draft.of[i].geometry, draft.of[i].copy});
                draft.slots[i].channel.cell = found == order.end() ? -1 : found->second;
            }
            profile.modes.push_back(gather(draft.name, draft.slots));
        }
    }

    /// Range les cellules en grille, l'appareil vu de face : tête vers le bas, la gauche du spectateur est vers +X, le haut vers -Z.
    std::map<std::pair<std::string, int>, int> arrange(const std::vector<std::pair<std::string, int>>& cells, const std::map<std::pair<std::string, int>, Ogre::Affine3>& places) {
        std::map<std::pair<std::string, int>, int> order;
        if (cells.size() < 2) return order;
        const auto steps = [&](int axis) {
            std::vector<float> all;
            for (const auto& cell : cells) all.push_back(places.at(cell).getTrans()[axis]);
            std::sort(all.begin(), all.end());
            std::vector<float> out;
            for (const float v : all) if (out.empty() || v - out.back() > 0.004f) out.push_back(v);
            return out;
        };
        auto across = steps(0), down = steps(2);
        bool standing = false;                                                              // un mur dessiné debout, faisceaux tournés
        if (across.size() * down.size() != cells.size()) {
            const auto upright = steps(1);                                                  // une barre tenue debout
            if (across.size() == 1 && down.size() == 1 && upright.size() == cells.size()) down = upright;
            else if (down.size() == 1 && across.size() * upright.size() == cells.size()) { down = upright; standing = true; }
            else if (across.size() == cells.size()) down.resize(1);                         // une ligne brisée : l'ordre suffit
            else if (down.size() == cells.size()) across.resize(1);
            else { facts.irregular = true; return order; }
        }
        profile.cells.columns = static_cast<int>(across.size());
        profile.cells.rows = static_cast<int>(down.size());
        const auto step = [](const std::vector<float>& v) { return v.size() > 1 ? (v.back() - v.front()) / static_cast<float>(v.size() - 1) : 0.0f; };
        profile.cells.across = step(across);
        profile.cells.down = step(down);
        const auto rankOf = [](const std::vector<float>& v, float at) {
            const auto near = std::min_element(v.begin(), v.end(), [&](float a, float b) { return std::abs(a - at) < std::abs(b - at); });
            return static_cast<int>(near - v.begin());
        };
        std::set<int> used;
        const bool isDeep = steps(2).size() > 1;
        for (const auto& cell : cells) {
            const auto place = places.at(cell).getTrans();
            const int column = across.size() > 1 ? static_cast<int>(across.size()) - 1 - rankOf(across, place.x) : 0;
            const int row = standing ? static_cast<int>(down.size()) - 1 - rankOf(down, place.y) : down.size() > 1 ? rankOf(down, isDeep ? place.z : place.y) : 0;
            const int rank = row * profile.cells.columns + column;
            if (!used.insert(rank).second) { facts.irregular = true; return {}; }
            order[cell] = rank;
        }
        return order;
    }

    // ── Corps et faisceau ──
    void takeBody(std::vector<NamedPiece>* kept) {
        const auto root = tops.find(attribute(type.child("DMXModes").child("DMXMode"), "Geometry"));
        if (root == tops.end()) return;
        walked = 0;
        struct Piece { BodyPiece mesh; Ogre::Vector3 axis = Ogre::Vector3::ZERO; };
        std::array<Piece, 3> pieces;                                                        // embase, lyre, tête
        Ogre::Vector3 lens = Ogre::Vector3::ZERO, low = Ogre::Vector3::ZERO, high = Ogre::Vector3::ZERO;
        int lenses = 0;
        bool whole = BodyPiece::canRead();
        std::size_t files = 0;
        std::map<std::string, std::string> read;
        std::int64_t taken = 0;                                                             // de modèles 3D, en tout
        const auto visit = [&](const auto& self, const pugi::xml_node& node, const Ogre::Affine3& at, std::size_t piece, int depth) -> void {
            if (depth > kDeepest || ++walked > kMostSteps) return;
            const auto here = at * placeOf(node);
            const auto name = attribute(node, "Name");
            const bool turns = std::string_view(node.name()) == "Axis";
            if (turns && !panAxis.empty() && name == panAxis && piece < 1) { piece = 1; pieces[1].axis = here.getTrans(); if (tiltAxis.empty()) piece = 2; }
            if (turns && !tiltAxis.empty() && name == tiltAxis) { piece = 2; pieces[2].axis = here.getTrans(); }
            if (std::string_view(node.name()) == "GeometryReference") {
                if (const auto top = tops.find(attribute(node, "Geometry")); top != tops.end()) self(self, top->second, here, piece, depth + 1);
            }
            const bool isBeam = std::string_view(node.name()) == "Beam";
            const auto model = models.find(attribute(node, "Model"));
            if (model != models.end()) {
                const Ogre::Vector3 size(amount(model->second, "Length"), amount(model->second, "Height"), amount(model->second, "Width"));
                for (int k = 0; k < 8; ++k) {
                    const auto corner = here * (Ogre::Vector3(k & 1 ? 0.5f : -0.5f, k & 2 ? 0.5f : -0.5f, k & 4 ? 0.5f : -0.5f) * size);
                    low.makeFloor(corner);
                    high.makeCeil(corner);
                }
                const auto file = attribute(model->second, "File");
                if (kept && whole && !file.empty()) {
                    bool done = false;
                    for (const auto& [place, kind] : {std::pair{"models/gltf/", "glb"}, {"models/gltf_low/", "glb"}, {"models/3ds/", "3ds"}, {"models/3ds_low/", "3ds"}}) {
                        const auto* entry = box.find(std::string(place) + file + "." + kind);
                        if (!entry || taken + entry->size > kLargestModel) continue;
                        auto& bytes = read[entry->name];
                        if (bytes.empty()) { bytes = box.read(*entry, kLargestModel); taken += entry->size; }
                        done = pieces[piece].mesh.add(bytes, kind, size, here, isBeam);
                        if (done) { ++files; break; }
                    }
                    whole = done;
                } else if (file.empty() && !isBeam) {
                    // Une forme de la norme (« Base », « Yoke », « Head ») : autant prendre le corps de la maison.
                    const auto shape = attribute(model->second, "PrimitiveType");
                    if (!shape.empty() && shape != "Undefined" && shape != "Pigtail") whole = false;
                }
            }
            if (isBeam) {
                lens += here.getTrans();
                ++lenses;
                const float angle = amount(node, "BeamAngle"), field = amount(node, "FieldAngle");
                if (lenses == 1) {
                    if (facts.wide <= 0.0f) facts.narrow = facts.wide = angle > 0.0f ? angle : field;
                    facts.kelvins = amount(node, "ColorTemperature");
                    facts.bulb = attribute(node, "LampType");
                    profile.beam.lens = amount(node, "BeamRadius");
                    if (tells(attribute(node, "BeamType"), {"fresnel"})) facts.lens = "fresnel";
                    if (tells(attribute(node, "BeamType"), {"wash"})) facts.type += "wash";
                }
                flux += std::max(amount(node, "LuminousFlux"), 0.0f);
                power += std::max(amount(node, "PowerConsumption"), 0.0f);
            }
            for (const auto child : node.children()) if (isShape(child)) self(self, child, here, piece, depth + 1);
        };
        visit(visit, root->second, Ogre::Affine3::IDENTITY, 0, 0);
        if (lenses) lens /= static_cast<float>(lenses);
        profile.size = high - low;

        if (!kept || !whole || !files || (panAxis.empty() && tiltAxis.empty() && pieces[0].mesh.isEmpty())) return;
        // Un appareil sans moteur tient d'une pièce : c'est sa tête.
        if (panAxis.empty() && tiltAxis.empty()) std::swap(pieces[0].mesh, pieces[2].mesh);
        if (panAxis.empty()) pieces[1].axis = Ogre::Vector3::ZERO;
        if (tiltAxis.empty()) pieces[2].axis = pieces[1].axis;
        auto& body = profile.body;
        body.yokeDrop = -pieces[1].axis.y;
        body.headDrop = pieces[1].axis.y - pieces[2].axis.y;
        body.lensDrop = pieces[2].axis.y - lens.y;
        auto file = FixtureLibrary::idOf(profile.maker, profile.model) + "_" + stamp;
        std::replace(file.begin(), file.end(), '/', '_');
        const std::array<const char*, 3> names{"base", "yoke", "head"};
        const std::array<std::string*, 3> into{&body.base, &body.yoke, &body.head};
        for (std::size_t i = 0; i < 3; ++i) {
            if (pieces[i].mesh.isEmpty()) continue;
            pieces[i].mesh.shift(-Ogre::Vector3(pieces[i].axis.x, pieces[i].axis.y, pieces[i].axis.z));
            *into[i] = file + "_" + names[i] + ".mesh";
            kept->push_back({*into[i], std::move(pieces[i].mesh)});
        }
    }

    void takeAll(std::vector<NamedPiece>* kept) {
        profile.maker = attribute(type, "Manufacturer");
        profile.model = attribute(type, "LongName");
        if (profile.model.empty()) profile.model = attribute(type, "Name");
        if (profile.model.empty()) throw std::runtime_error(tr("the name of the fixture is missing"));
        profile.source = "GDTF";
        takeModes();
        takeBody(kept);
        profile.weight = std::clamp(amount(type.child("PhysicalDescriptions").child("Properties").child("Weight"), "Value"), 0.0f, 5000.0f);
        profile.watts = std::clamp(power, 0.0f, 100000.0f);
        facts.lumens = flux;
        const auto body = profile.body;
        const float lens = profile.beam.lens;
        finish(profile, facts);
        if (!body.base.empty() || !body.head.empty()) { const auto like = profile.body.like; profile.body = body; profile.body.like = like; }
        if (lens > 0.002f && lens < 0.5f) profile.beam.lens = lens;
    }
};

std::string readXml(const ZipBox& box, const char* name) {
    const auto* entry = box.find(name);
    if (!entry) throw std::runtime_error(trWith("The archive holds no {}.", name));
    return box.read(*entry, kLargestText);
}
FixtureProfile fromBox(const ZipBox& box, std::vector<NamedPiece>* pieces) {
    const auto xml = readXml(box, "description.xml");
    pugi::xml_document document;
    const auto parsed = document.load_buffer(xml.data(), xml.size());                       // ni entité externe ni DTD : pugixml les ignore
    const auto type = document.child("GDTF").child("FixtureType");
    if (!parsed || !type) throw std::runtime_error(tr("This is not a GDTF fixture."));
    Reader reader(type, box);
    std::uint32_t mix = 2166136261u;
    for (const char c : xml) mix = (mix ^ static_cast<unsigned char>(c)) * 16777619u;
    char stamp[9];
    std::snprintf(stamp, sizeof(stamp), "%08x", static_cast<unsigned>(mix));
    reader.stamp = stamp;
    reader.takeAll(pieces);
    return std::move(reader.profile);
}

// ── MVR ──

struct Scene {
    const ZipBox& box;
    Arrived& arrived;
    std::map<std::string, std::string> known;                                               // fichier GDTF : fiche

    static Ogre::Affine3 matrixOf(const pugi::xml_node& node) {
        const auto n = numbers(node.child_value("Matrix"), 16);
        // Trois colonnes de repère puis l'origine, en millimètres ; quatre nombres par ligne dans certains fichiers.
        const std::size_t w = n.size() == 16 ? 4 : 3;
        if (n.size() != w * 4) return Ogre::Affine3::IDENTITY;
        const Ogre::Matrix3 turn(n[0], n[w], n[2 * w], n[1], n[w + 1], n[2 * w + 1], n[2], n[w + 2], n[2 * w + 2]);
        return joined(turned(turn), toScene({n[3 * w], n[3 * w + 1], n[3 * w + 2]}) * (0.001f * kMetre));
    }
    std::string profileFor(std::string file) {
        if (file.empty()) return {};
        if (const auto found = known.find(file); found != known.end()) return found->second;
        auto& id = known[file];
        id = file.front() == '#' ? "@" + file : file;                                       // d'office, le nom : la bibliothèque la connaît peut-être
        const auto* entry = box.find(file);
        if (!entry) entry = box.find(file + ".gdtf");
        if (!entry || known.size() > 256) return id;
        try {
            auto profile = fromBox(ZipBox(ZipBox::Bytes{box.read(*entry, kLargestFixture)}), &arrived.pieces);
            id = "#" + std::to_string(arrived.profiles.size());
            arrived.profiles.push_back(std::move(profile));
        } catch (const std::exception& e) {
            arrived.notes.push_back(trWith("{}: {}", file, e.what()));
        }
        return id;
    }
    void take(const pugi::xml_node& list, const Ogre::Affine3& at, int depth) {
        if (depth > kDeepest) return;
        for (const auto node : list.children()) {
            const std::string_view kind = node.name();
            const auto here = at * matrixOf(node);
            if (kind == "Fixture" && arrived.placed.size() < kMostPlaced) {
                PlacedFixture one;
                one.name = attribute(node, "name");
                one.profile = profileFor(text(node.child_value("GDTFSpec")));
                one.mode = text(node.child_value("GDTFMode"));
                one.place = here.getTrans();
                Ogre::Radian x, y, z;
                const auto turn = here.linear().orthonormalised();
                turn.ToEulerAnglesYXZ(y, x, z);
                one.turn = {x.valueDegrees(), y.valueDegrees(), z.valueDegrees()};
                for (const auto address : node.child("Addresses").children("Address")) {
                    const auto written = text(address.child_value());
                    int absolute = std::atoi(written.c_str());
                    if (const auto dot = written.find('.'); dot != std::string::npos) absolute = (absolute - 1) * 512 + std::atoi(written.c_str() + dot + 1);
                    if (absolute < 1 || absolute > 63999 * 512) continue;
                    one.universe = 1 + (absolute - 1) / 512;
                    one.channel = 1 + (absolute - 1) % 512;
                    break;
                }
                arrived.placed.push_back(std::move(one));
            }
            if (const auto inside = node.child("ChildList")) take(inside, here, depth + 1);
        }
    }
};

} // namespace

FixtureProfile fromGdtf(const std::string& path, std::vector<NamedPiece>* pieces) { return fromBox(ZipBox(std::filesystem::path(path)), pieces); }

namespace {

Arrived readRig(const std::string& path) {
    const ZipBox box{std::filesystem::path(path)};
    const auto xml = readXml(box, "GeneralSceneDescription.xml");
    pugi::xml_document document;
    const auto parsed = document.load_buffer(xml.data(), xml.size());
    const auto layers = document.child("GeneralSceneDescription").child("Scene").child("Layers");
    if (!parsed || !layers) throw std::runtime_error(tr("This is not an MVR rig."));
    Arrived arrived;
    Scene scene{box, arrived, {}};
    scene.take(layers, Ogre::Affine3::IDENTITY, 0);
    return arrived;
}

} // namespace

std::vector<PlacedFixture> rigFromMvr(const std::string& path, std::vector<FixtureProfile>& profiles) {
    auto arrived = readRig(path);
    FixtureLibrary::instance().name(arrived);
    std::move(arrived.profiles.begin(), arrived.profiles.end(), std::back_inserter(profiles));
    return std::move(arrived.placed);
}

/// Les lampes que rien n'éteint : elles se posent, mais il faut le savoir.
static Arrived warned(Arrived arrived) {
    for (const auto& profile : arrived.profiles)
        if (std::none_of(profile.modes.begin(), profile.modes.end(), goesDark))
            arrived.notes.push_back(trWith("BBFx cannot turn {} off: it has no dimmer, no colors and no shutter that closes.", profile.model));
    return arrived;
}

Arrived readFixtures(const std::string& path) {
    const std::filesystem::path file(path);
    const auto end = lower(file.extension().string());
    Arrived arrived;
    if (end == ".gdtf") arrived.profiles.push_back(fromGdtf(path, &arrived.pieces));
    else if (end == ".mvr") return warned(readRig(path));
    else if (end == ".qxf" || end == ".json") {
        std::error_code ec;
        const auto size = std::filesystem::file_size(file, ec);
        std::ifstream in(file, std::ios::binary);
        if (ec || !in) throw std::runtime_error(tr("The file cannot be opened."));
        if (size > (8u << 20)) throw std::runtime_error(tr("The fixture file is too large."));
        std::string text(static_cast<std::size_t>(size), '\0');
        in.read(text.data(), static_cast<std::streamsize>(text.size()));
        if (end == ".qxf") arrived.profiles.push_back(fromQlcPlus(text));
        else {
            if (text.size() > (1u << 20)) throw std::runtime_error(tr("The fixture file is too large."));
            const auto json = nlohmann::json::parse(text, nullptr, false);
            if (json.is_discarded()) profileFromJson(text);         // une faute de frappe : l'erreur dit la ligne
            if (!json.is_object()) throw std::runtime_error(tr("This is not a fixture BBFx can read."));
            const auto word = [&](const char* name) { const auto at = json.find(name); return at != json.end() && at->is_string() ? at->get<std::string>() : std::string(); };
            if (json.contains("availableChannels") || json.contains("templateChannels") || json.contains("matrix") || json.contains("categories")) {
                // Sa marque est dans le fichier, sinon c'est le nom du dossier qui le range.
                const auto maker = word("manufacturerKey");
                arrived.profiles.push_back(fromOpenFixtureLibrary(text, titled(maker.empty() ? file.parent_path().filename().string() : maker), file.stem().string()));
            } else if (json.contains("model") && json.contains("modes")) arrived.profiles.push_back(profileFromJson(text));
            else throw std::runtime_error(tr("This is not a fixture BBFx can read."));
        }
    } else throw std::runtime_error(tr("BBFx reads .gdtf, .mvr, .qxf and .json lamp files."));
    return warned(std::move(arrived));
}

} // namespace bbfx::light
