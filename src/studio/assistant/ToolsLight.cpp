#include "Building.h"
#include "../LightConsent.h"
#include "../LightLooks.h"
#include "../LightPatch.h"
#include "../LightRig.h"
#include "../StudioApp.h"
#include "../nodes/FixtureNode.h"
#include "../nodes/SceneNode.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../fx/Picture.h"
#include "../../light/Desk.h"
#include "../../light/DmxUniverses.h"
#include "../../light/FixtureLibrary.h"
#include "../../light/LampLayout.h"

#include <sol/sol.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <format>
#include <map>
#include <numeric>
#include <optional>
#include <set>

/// Les outils de lumière. Aucun n'allume l'envoi aux vraies lampes, ne choisit un boîtier ni ne lève la limite d'éclats :
/// ces trois gestes restent à la main de l'utilisateur, et chaque réponse dit où il les fait.
namespace bbfx::assistant {

using light::DmxUniverses;
using light::FixtureLibrary;
using light::FixtureProfile;
using nlohmann::json;

namespace {

Animator& graph() { return *Animator::instance(); }

// ── Ce que disent plusieurs outils ──

/// Un libellé de l'écran, en anglais puis comme l'utilisateur le voit.
std::string shownLabel(const char* label) {
    const std::string shown = tr(label);
    return std::string("\"") + label + '"' + (shown == label ? "" : " (\"" + shown + "\" on screen)");
}

/// Ce qui arrive aux vraies lampes, et le seul endroit où l'accord se donne.
std::string sendingText() {
    const auto& consent = LightConsent::instance();
    if (!consent.getHolder().empty()) return "Real lamps: another PC, " + consent.getHolder() + ", drives them; this one sends nothing.";
    if (light::Desk::instance().isSending()) {
        const auto why = consent.whyNot();
        if (why.empty()) return "Real lamps: ON, they do what the picture shows.";
        return consent.isReaching() ? "Real lamps: ON, but not all of them follow (" + why + ")." : "Real lamps: sending is on, but nothing arrives (" + why + ").";
    }
    std::string out = "Real lamps: off, nothing leaves BBFx. No tool turns them on: only the user can, in the panel " + shownLabel("Lights") + ", button " + shownLabel("Send to the lamps") + '.';
    if (!LightConsent::hasRoute()) out += " First they say which box plays each universe, in the tab " + shownLabel("Boxes") + " of that panel.";
    return out;
}

std::string addressText(const light::Address& at) { return std::format("{}.{}", at.universe, at.channel); }
std::string addressesText(const LightPatch::Line& line) {
    if (line.addresses.empty() || line.footprint < 1) return "no channel";
    return addressText(line.addresses.front()) + " to " + addressText(line.last()) + (line.automatic ? ", automatic" : ", fixed");
}
std::string rivalsText(const LightPatch::Line& line) {
    std::vector<std::string> names;
    for (const auto& one : line.rivals) names.push_back('"' + one + '"');
    return names.empty() ? std::string() : "CONFLICT: the same channels as " + joined(names) + ", they would light up together. light_address gives other ones.";
}

FixtureNode& lampsNamed(const std::string& name) {
    if (auto* node = Animator::isInternal(name) ? nullptr : dynamic_cast<FixtureNode*>(graph().getRegisteredNode(name))) return *node;
    std::vector<std::string> known;
    for (const auto* one : graph().nodesOf<FixtureNode>()) known.push_back(one->getName());
    throw std::invalid_argument(unknownName("No lamps are called", name, known));
}

void checkNewName(const std::string& name) {
    if (name.empty() || Animator::isInternal(name)) throw std::invalid_argument("\"" + name + "\" is not a possible name.");
    if (graph().getRegisteredNode(name)) throw std::invalid_argument("A node is already called \"" + name + "\": choose another name, or change that node with set.");
}

/// La scène demandée, sinon celle à l'image.
std::string sceneAsked(const json& args) {
    const auto scene = args.value("scene", shownScene());
    if (scene.empty() || SceneNode::find(scene)) return scene;
    std::vector<std::string> known;
    for (const auto& name : graph().getVisibleNodeNames())
        if (SceneNode::find(name)) known.push_back(name);
    throw std::invalid_argument(unknownName("No scene is called", scene, known));
}

// ── Bibliothèque ──

std::string lowered(std::string text) {
    text = withoutAccents(text);
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

/// Les genres d'appareils que ce mot désigne, en anglais ou en français ; aucun s'il n'en nomme pas.
std::set<std::string> kindsNamed(const std::string& word) {
    static const std::map<std::string, std::set<std::string>> kAlso = {
        {"lyre", {"beam", "spot", "wash"}}, {"moving", {"beam", "spot", "wash"}}, {"head", {"beam", "spot", "wash"}}, {"asservi", {"beam", "spot", "wash"}},
        {"panel", {"matrix"}}, {"panneau", {"matrix"}}, {"pannel", {"matrix"}}, {"dalle", {"matrix"}}, {"tile", {"matrix"}}, {"barre", {"bar"}}, {"batten", {"bar"}}, {"rampe", {"bar"}},
        {"decoupe", {"profile"}}, {"ellipsoidal", {"profile"}}, {"stroboscope", {"strobe"}}, {"gradateur", {"dimmer"}}, {"faisceau", {"beam"}}, {"neon", {"tube"}}, {"projecteur", {"par", "spot", "profile"}}};
    auto one = word;
    if (one.size() > 3 && (one.back() == 's' || one.back() == 'x')) one.pop_back();
    if (const auto at = kAlso.find(one); at != kAlso.end()) return at->second;
    for (const auto& kind : light::kindNames())
        if (kind == one) return {kind};
    return {};
}

/// Les fiches qui répondent à ces mots. Un mot peut nommer un genre : « lyre robe » cherche Robe parmi les lyres.
std::vector<FixtureLibrary::Entry> lampsMatching(const std::string& text, const std::string& kind) {
    auto& library = FixtureLibrary::instance();
    const auto ofKinds = [&](std::vector<FixtureLibrary::Entry> found, const std::set<std::string>& kinds) {
        std::erase_if(found, [&](const auto& one) { return (!kind.empty() && one.kind != kind) || (!kinds.empty() && !kinds.contains(one.kind)); });
        return found;
    };
    if (auto found = ofKinds(library.search(text), {}); !found.empty()) return found;
    static const std::set<std::string> kVague = {"lumiere", "lumieres", "light", "lights", "lampe", "lampes", "lamp", "lamps", "led", "leds", "scene", "stage", "concert", "une", "des", "les", "pour", "avec", "the", "for", "with", "some", "moteur", "motorise"};
    std::set<std::string> kinds;
    std::string rest, word;
    for (const char c : lowered(text) + ' ') {
        if (std::isalnum(static_cast<unsigned char>(c))) { word += c; continue; }
        if (const auto named = kindsNamed(word); !named.empty()) kinds.insert(named.begin(), named.end());
        else if (word.size() > 2 && !kVague.contains(word)) rest += word + ' ';               // ni « de », ni « un », ni un mot qui ne choisit rien
        word.clear();
    }
    return kinds.empty() ? std::vector<FixtureLibrary::Entry>{} : ofKinds(library.search(rest), kinds);
}

std::string size3(const Ogre::Vector3& size) { return std::format("{} x {} x {} m", shortNumber(size.x), shortNumber(size.y), shortNumber(size.z)); }

/// Ce que commandent les canaux d'un mode, sans redire chaque cellule.
std::string channelsText(const light::Mode& mode) {
    std::vector<std::string> names;
    for (const auto& channel : mode.channels) {
        auto name = light::doesNames()[static_cast<std::size_t>(channel.does)];
        if (channel.cell >= 0) name += " of each cell";
        if (std::find(names.begin(), names.end(), name) == names.end()) names.push_back(name);
    }
    return joined(names);
}

std::string lampText(const FixtureProfile& lamp) {
    const auto between = [](float a, float b, const char* unit) { return std::abs(a - b) < 0.05f ? shortNumber(a) + unit : shortNumber(a) + " to " + shortNumber(b) + unit; };
    std::string out;
    addLine(out, std::format("\"{}\": {} {}, kind {}. {}, {} kg, {} W.", lamp.id, lamp.maker, lamp.model, lamp.kind, size3(lamp.size), shortNumber(lamp.weight), shortNumber(lamp.watts)));
    if (lamp.isMoving()) addLine(out, std::format("It moves: pan {} degrees, tilt {} degrees, in {} s and {} s.", shortNumber(lamp.moves.pan), shortNumber(lamp.moves.tilt), shortNumber(lamp.moves.panSeconds), shortNumber(lamp.moves.tiltSeconds)));
    else addLine(out, "It does not move.");
    if (lamp.isMatrix())
        addLine(out, std::format("{} cells: {} across, {} down, {}.", lamp.cells.count(), lamp.cells.columns, lamp.cells.rows, lamp.cells.colored ? "each with its own color" : "each a single white of its own strength: it cannot take a color"));
    addLine(out, std::format("Beam {}{}, {} lumens, white of {} K{}{}.", between(lamp.beam.narrow, lamp.beam.wide, " degrees"), lamp.isMatrix() ? " for each cell" : "", shortNumber(lamp.beam.lumens),
                             shortNumber(lamp.beam.temperature), lamp.beam.warmUp > 0.0f ? ", a filament that takes " + shortNumber(lamp.beam.warmUp) + " s to heat up" : "", lamp.estimated ? " (estimated from its kind)" : ""));
    if (!lamp.gobos.empty()) addLine(out, std::format("{} gobos: set \"gobo\" from 1 to {}.", lamp.gobos.size(), lamp.gobos.size()));
    if (!lamp.wheel.empty()) addLine(out, std::format("A wheel of {} colors: it shows the nearest one.", lamp.wheel.size()));
    addLine(out, "Modes, the first one by default; it must be the same as on the menu of the real lamp:");
    for (const auto& mode : lamp.modes) {
        std::string line = std::format("- \"{}\": {} channels ({})", mode.name, mode.footprint(), channelsText(mode));
        if (mode.block > 0) line += std::format("; one power supply feeds {} channels, {} supplies in a universe", mode.block, 512 / mode.block);
        if (mode.shared > 1) line += std::format("; {} lamps in a row share the same channels", mode.shared);
        addLine(out, line);
    }
    return out;
}

/// La fiche de ce nom exact, ou une exception qui donne celles qui lui ressemblent.
std::shared_ptr<const FixtureProfile> lampNamed(const std::string& id) {
    std::string error;
    if (auto lamp = FixtureLibrary::instance().get(id, &error)) return lamp;
    auto words = id;
    std::replace(words.begin(), words.end(), '/', ' ');
    std::replace(words.begin(), words.end(), '-', ' ');
    auto close = lampsMatching(words, {});
    if (close.empty()) close = lampsMatching(words.substr(words.find_last_of(' ') + 1), {});
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < close.size() && i < 8; ++i) ids.push_back('"' + close[i].id + '"');
    throw std::invalid_argument("The library has no lamp \"" + id + "\"." + (ids.empty() ? " Search it with light_library, and use the exact id it gives." : " Close ones: " + joined(ids) + "."));
}

Outcome library(const Desk&, const json& args) {
    if (args.contains("lamp")) return Reply::done(lampText(*lampNamed(args["lamp"])));
    // La liste se lit dans un autre fil, la première fois qu'on la demande.
    return Later([text = args.value("text", std::string()), kind = args.value("kind", std::string())]() -> std::optional<Reply> {
        if (!FixtureLibrary::instance().isReady()) return std::nullopt;
        const auto found = lampsMatching(text, kind);
        if (found.empty())
            return Reply::done("No lamp matches \"" + text + "\"" + (kind.empty() ? "" : " among the kind \"" + kind + "\"") +
                               ". Try the maker or the model alone, or a generic one of the maker bbfx. The user can also import the file of a lamp (GDTF, QLC+, Open Fixture Library): panel " + shownLabel("Lights") + ", button " +
                               shownLabel("Import a file") + '.');
        std::string out = std::format("{} found (exact id, maker and model, kind):\n", found.size());
        std::size_t given = 0;
        for (; given < found.size() && given < 60 && out.size() < 7400; ++given) addLine(out, std::format("- \"{}\": {} {}, {}{}", found[given].id, found[given].maker, found[given].model, found[given].kind, found[given].own ? ", added by the user" : ""));
        if (found.size() > given) addLine(out, std::format("and {} more: add words to see them.", found.size() - given));
        addLine(out, "Read one with lamp before placing it. The maker bbfx has generic models that fit any show.");
        return Reply::done(out);
    });
}

// ── État du parc ──

/// Les couches posées sur ces lampes, dans l'ordre où elles se couvrent.
std::string layersOn(const FixtureNode& lamps) {
    std::vector<std::string> names;
    for (const auto* one : graph().getSourceNodes(lamps.getInputs().at("light"))) names.push_back('"' + one->getName() + '"');
    return joined(names, ", then ");
}

/// Un univers du projet : à qui sont ses canaux, et ce qu'ils valent en ce moment.
std::string universeText(const LightPatch& patch, int universe) {
    const auto values = DmxUniverses::instance().shown(universe);
    const auto cells = patch.cellsOf(universe);
    std::string out;
    int taken = 0, told = 0;
    for (std::size_t at = 0; at < cells.size();) {
        const auto cell = cells[at];
        if (cell.line < 0) { ++at; continue; }
        auto end = at;
        while (end < cells.size() && cells[end].line == cell.line && cells[end].lamp == cell.lamp) ++end;
        const auto& line = patch.lines[static_cast<std::size_t>(cell.line)];
        taken += static_cast<int>(end - at);
        if (++told <= 48) {
            std::string text = std::format("- {} to {}: \"{}\", lamp {}: ", at + 1, end, line.name, cell.lamp + 1);
            const auto* node = dynamic_cast<const FixtureNode*>(graph().getRegisteredNode(line.name));
            if (node && line.footprint <= 32) {
                const auto& channels = node->getMode().channels;
                const auto places = node->getMode().places();
                std::vector<std::string> parts;
                for (std::size_t i = 0; i < channels.size(); ++i)
                    if (const auto place = at + static_cast<std::size_t>(places[i]); place < end)
                        parts.push_back(light::doesNames()[static_cast<std::size_t>(channels[i].does)] + (channels[i].cell >= 0 ? " " + std::to_string(channels[i].cell + 1) : "") + " " + std::to_string(values[place]));
                text += joined(parts);
            } else {
                const auto first = values.begin() + static_cast<std::ptrdiff_t>(at), last = values.begin() + static_cast<std::ptrdiff_t>(end);
                const auto [low, high] = std::minmax_element(first, last);
                text += std::format("{} cells, from {} to {}, {} on average", end - at, *low, *high, std::accumulate(first, last, 0) / static_cast<int>(end - at));
            }
            addLine(out, text);
        }
        at = end;
    }
    if (told > 48) addLine(out, std::format("and {} more lamps", told - 48));
    if (!taken) return "Universe " + std::to_string(universe) + ": no lamp uses it.\n";
    return std::format("Universe {}: {} of 512 channels taken. Their values now, 0 to 255:\n", universe, taken) + out;
}

/// Un univers en une ligne : son nom, sa place prise, et s'il a un boîtier. Jamais l'adresse du boîtier.
std::string universeLine(const LightPatch& patch, int universe) {
    const auto cells = patch.cellsOf(universe);
    const auto taken = std::count_if(cells.begin(), cells.end(), [](const auto& one) { return one.line >= 0; });
    const auto& notes = LightRig::instance().universes;
    const auto note = notes.find(universe);
    const auto routes = DmxUniverses::instance().routes();
    const auto route = std::find_if(routes.begin(), routes.end(), [&](const light::Route& one) { return one.universe == universe && one.enabled && (!one.address.empty() || one.protocol == "sacn"); });
    return std::format("- universe {}{}: {} of 512 channels, {}", universe, note == notes.end() || note->second.name.empty() ? "" : " \"" + note->second.name + "\"", taken,
                       route == routes.end() ? "no box plays it on this PC" : std::string("a box plays it, by ") + (route->protocol == "sacn" ? "sACN" : "Art-Net"));
}

std::string deskText() {
    const auto& desk = light::Desk::instance();
    return std::format("Desk: master {} %, blackout {}, freeze {}, {}", std::lround(desk.master * 100.0f), desk.blackout ? "ON, every lamp is dark" : "off", desk.frozen ? "ON, the real lamps hold their last value" : "off",
                       desk.flashLimit > 0.0f ? "at most " + shortNumber(desk.flashLimit) + " flashes per second" : std::string("NO flash limit, by choice of the user"));
}

std::string looksText() {
    const auto names = LightLooks::instance().names();
    if (names.empty()) return "Looks kept: none.";
    std::vector<std::string> all;
    for (const auto& one : names) {
        const auto& travel = LightLooks::instance().getTravel(one);
        all.push_back('"' + one + '"' + (one == LightRig::instance().getLook() ? " (the last called)" : "") + (travel == "together" ? "" : " (its fade goes " + travel + ")"));
    }
    return "Looks kept: " + joined(all) + ". Fade: " + shortNumber(LightRig::instance().fade) + " beats.";
}

Outcome rig(const Desk&, const json& args) {
    const auto patch = LightPatch::read();
    std::string out;
    if (args.contains("universe")) return Reply::done(universeText(patch, args["universe"]) + deskText() + "\n" + sendingText());
    addLine(out, deskText());
    addLine(out, sendingText());
    if (patch.lines.empty()) {
        addLine(out, "No lamp in the project. Search a model with light_library, then place it with light_place.");
        return Reply::done(out + looksText());
    }
    addLine(out, std::format("{} lamps in {} groups, {} W, {} kg:", patch.lamps, patch.lines.size(), std::lround(patch.watts), std::lround(patch.weight)));
    for (const auto& line : patch.lines) {
        const auto& node = lampsNamed(line.name);
        std::string text = std::format("- \"{}\"{}: {} x {} (\"{}\"), mode \"{}\", {}", line.name, line.scene.empty() ? "" : " in scene \"" + line.scene + "\"", line.count, line.model, line.profile, line.mode, addressesText(line));
        if (!line.enabled) text += ", off";
        if (!line.known) text += ", MODEL NOT FOUND: a plain lamp stands in";
        if (line.network) text += ", driven by the network: a lighting desk leads it, not BBFx";
        if (const auto layers = layersOn(node); !layers.empty()) text += "; lit by " + layers;
        addLine(out, text);
        if (const auto rivals = rivalsText(line); !rivals.empty()) addLine(out, "  " + rivals);
    }
    // Ce qu'écrit un nœud DMX brut n'est pas dans le plan d'adresses, mais gêne tout autant.
    std::set<std::pair<std::string, std::string>> others;
    for (const auto& one : DmxUniverses::instance().clashes())
        if (!patch.find(one.first) || !patch.find(one.second)) others.emplace(one.first, one.second);
    for (const auto& [first, second] : others) addLine(out, "CONFLICT: \"" + first + "\" and \"" + second + "\" write the same channels.");
    addLine(out, "Universes:");
    for (const int universe : patch.universes) addLine(out, universeLine(patch, universe));
    addLine(out, looksText());
    return Reply::done(out);
}

// ── Poser ──

/// Les adresses de ces groupes une fois le parc rangé, et ce qui ne va pas.
void addAddresses(std::string& text, const std::vector<std::string>& names) {
    const auto patch = LightPatch::read();
    for (const auto& name : names)
        if (const auto* line = patch.find(name)) {
            addLine(text, "\"" + name + "\": addresses " + addressesText(*line) + ".");
            if (const auto rivals = rivalsText(*line); !rivals.empty()) addLine(text, rivals);
            if (static_cast<int>(line->count) < lampsNamed(name).getParamSpec()->getParam("count")->intVal)
                addLine(text, std::format("WARNING: only {} of them are lit: a scene holds {} lamps at most.", line->count, FixtureNode::kMostInScene));
        }
}

/// La réponse d'un changement du parc, quand les adresses ont été refaites.
Outcome patched(std::vector<std::string> names, Reply reply) {
    auto after = checked(names, std::move(reply));
    return Later([names = std::move(names), later = std::get<Later>(std::move(after.is))]() mutable {
        auto done = later();
        if (done) {
            done->text += '\n';
            addAddresses(done->text, names);
        }
        return done;
    });
}

Outcome place(const Desk& desk, const json& args) {
    const std::string name = args.at("name"), id = args.at("lamp");
    const int count = args.at("count");
    checkNewName(name);
    const auto lamp = lampNamed(id);
    const auto scene = sceneAsked(args);
    auto values = args.value("values", json::object());
    values["profile"] = id;
    values["count"] = count;
    for (const char* one : {"mode", "layout", "facing", "position", "spacing", "universe", "channel"})
        if (args.contains(one)) values[one] = args[one];
    if (values.contains("channel") && values["channel"].is_number_integer() && values["channel"].get<int>() > 0) {
        const auto* mode = light::modeOf(*lamp, values.value("mode", std::string()));
        if (const int last = 513 - (mode ? mode->footprint() : 1); values["channel"].get<int>() > last)
            throw std::invalid_argument(std::format("One of these lamps takes {} channels: in a universe of 512, the first one can start at {} at most.", mode->footprint(), last));
    }
    // La limite vaut pour une scène et le décor commun ensemble : sur le décor commun, c'est la scène la plus pleine qui compte.
    int common = 0, most = 0;
    std::map<std::string, int> inScene;
    for (const auto& line : LightPatch::read().lines) (line.scene.empty() ? common : inScene[line.scene]) += line.count;
    for (const auto& [one, lamps] : inScene) if (scene.empty() || one == scene) most = std::max(most, lamps);
    const int there = common + most;
    if (there + count > FixtureNode::kMostInScene) throw std::invalid_argument(std::format("A scene holds {} lamps at most, and {} are already there.", FixtureNode::kMostInScene, there));
    fillPlace(values, *lamp, count, scene);
    Builder builder(desk.lua, trWith("Add {}", name));
    const auto got = builder.node("FixtureNode", name, values, scene);
    if (got != name) throw std::invalid_argument("\"" + name + "\" is already taken; \"" + got + "\" is free.");
    if (args.contains("target")) {
        const std::string target = args["target"];
        if (!nodeNamed(target).getOutputs().contains("entity")) throw std::invalid_argument("\"" + target + "\" is not a 3D object: the lamps can only aim at one.");
        builder.link({target, "entity"}, {name, "target"});
    }
    builder.keep();
    std::string text = std::format("Placed \"{}\"{}: {} x {} {}, {}, facing {}, {} m apart, at {}. They light the picture now.", name, scene.empty() ? " on the common stage" : " in scene \"" + scene + "\"", count, lamp->maker, lamp->model,
                                   readable(values["layout"]), readable(values["facing"]), readable(values["spacing"]), values.contains("position") ? "(" + readable(values["position"]) + ")" : std::string("the place given"));
    text += lamp->isMoving() ? " Aim them with target, pan, tilt and fan; figure makes them move." : "";
    text += " light_layer puts a pattern or a picture on them.";
    for (const auto& note : builder.notes()) addLine(text, "\nNote: " + note + ".");
    return patched({name}, Reply::done(text, trWith("added {}", name)));
}

Told tellPlace(const Desk&, const json& args) {
    const auto lamp = lampNamed(args.at("lamp"));
    return {trWith("Add {}", args.value("name", "")), {trCounted(args.at("count").get<int>(), "%d lamp", "%d lamps") + ": " + lamp->maker + ' ' + lamp->model}};
}

// ── Adresser ──

Outcome address(const Desk& desk, const json& args) {
    const std::string action = args.at("action");
    if (action != "set") {
        std::vector<std::string> names;
        for (const auto& line : LightPatch::read().lines) names.push_back(line.name);
        if (names.empty()) throw std::invalid_argument("There is no lamp in the project: place some with light_place.");
        if (action == "in_a_row") LightPatch::numberFrom(args.value("universe", 1));
        else if (action == "keep") LightPatch::keepAddresses();
        else LightPatch::setAutomatic();
        return patched(names, Reply::done(action == "in_a_row" ? "Done: every group has fixed addresses, one after the other. The real lamps must be set to them."
                                          : action == "keep"  ? "Done: the addresses no longer move when a lamp is added."
                                                              : "Done: each group follows the one before; adding or removing lamps moves the addresses of the next ones.", tr("changed the addresses of the lamps")));
    }
    if (!args.contains("lamps") || !args.contains("channel")) throw std::invalid_argument("set: \"lamps\" and \"channel\" are needed.");
    auto& node = lampsNamed(args["lamps"]);
    const int channel = args["channel"], footprint = node.getMode().footprint();
    if (channel + footprint - 1 > 512) throw std::invalid_argument(std::format("One of these lamps takes {} channels: in a universe of 512, the first one can start at {} at most.", footprint, 513 - footprint));
    json values = {{"channel", channel}};
    if (args.contains("universe")) values["universe"] = args["universe"];
    const auto name = node.getName();
    auto done = applyValues(desk, node, values, trWith("Set {}", name), Reply::done("Done. The real lamps must be set to the same addresses.", tr("changed the addresses of the lamps")));
    return Later([name, later = std::get<Later>(std::move(done.is))]() mutable {
        auto reply = later();
        if (reply) {
            reply->text += '\n';
            addAddresses(reply->text, {name});
        }
        return reply;
    });
}

Told tellAddress(const Desk&, const json& args) {
    const std::string action = args.at("action");
    if (action != "set") return {tr(action == "in_a_row" ? trLater("Number the lamps in a row") : action == "keep" ? trLater("Keep the addresses") : trLater("Automatic addresses")), {}};
    return {trWith("Set {}", args.value("lamps", "")), {trWith("Universe {}", args.value("universe", 1)), trWith("{}: {}", tr("Channel"), args.value("channel", 0))}};
}

// ── Couches ──

/// La sortie d'un nœud qui donne une image. Une image rangée dans une suite a sa propre sortie : « bank.slot_1 ».
PortRef pictureFrom(const std::string& place) {
    const auto* whole = Animator::isInternal(place) ? nullptr : graph().getRegisteredNode(place);
    if (!whole) return outputNamed(place);
    for (const char* output : {"texture_ready", "material_ready", "texture_a_ready", "slot_0"})
        if (whole->getOutputs().contains(output)) return {place, output};
    if (const auto& outputs = whole->getOutputs(); !outputs.empty() && !pictureOf(*whole).empty()) return {place, outputs.begin()->first};
    throw std::invalid_argument("\"" + place + "\" (" + whole->getTypeName() + ") gives no picture: a video, a text, a fluid, a noise, a drawing or a camera does.");
}

Outcome layer(const Desk& desk, const json& args) {
    const std::string kind = args.at("kind");
    const auto names = args.at("lamps").get<std::vector<std::string>>();
    std::set<std::string> scenes;
    for (const auto& one : names) scenes.insert(sceneOf(lampsNamed(one)));
    scenes.erase("");
    if (scenes.size() > 1) throw std::invalid_argument("These lamps are in different scenes: make one layer for each scene.");
    const auto scene = scenes.empty() ? std::string() : *scenes.begin();
    const auto name = args.value("name", graph().uniqueNodeName(kind));
    checkNewName(name);
    auto values = args.value("values", json::object());
    if (args.contains("pattern")) {
        if (kind != "pattern") throw std::invalid_argument("\"pattern\" goes with the kind pattern.");
        values["pattern"] = args["pattern"];
    }
    if (args.contains("color")) values["color"] = args["color"];
    if (args.contains("blend")) values["blend"] = args["blend"];
    const auto asked = args.value("picture", std::string());
    if (kind == "picture" && asked.empty() && values.value("reads", json("picture")) != "scene")
        throw std::invalid_argument("picture: say what falls on the lamps, a node that gives a picture or a video given by find_content; or set reads to \"scene\" in values, and they take the colors of the show itself.");
    if (kind != "picture" && !asked.empty()) throw std::invalid_argument("\"picture\" goes with the kind picture.");
    static const std::map<std::string, const char*> kTypes = {{"pattern", "LightPatternNode"}, {"picture", "PictureLightsNode"}, {"group", "LightGroupNode"}};
    const std::string type = kTypes.at(kind);
    Builder builder(desk.lua, trWith("Add {}", name));
    const auto got = builder.node(type, name, values, scene);
    if (got != name) throw std::invalid_argument("\"" + name + "\" is already taken; \"" + got + "\" is free.");
    std::string text = "Added the layer \"" + name + "\" (" + type + ").";
    if (!asked.empty()) {
        const auto extension = lowered(std::filesystem::path(asked).extension().string());
        std::error_code ec;
        if (extension == ".ogg" || extension == ".ogv") {
            if (!std::filesystem::exists(asked, ec)) throw std::invalid_argument("There is no video \"" + asked + "\": use the exact name given by find_content.");
            const auto film = builder.node("TheoraClipNode", graph().uniqueNodeName(name + "_film"), {{"filename", asked}}, scene);
            builder.link(pictureFrom(film), {name, "picture"});
            text += " The film plays in \"" + film + "\".";
        } else builder.link(pictureFrom(asked), {name, "picture"});
    }
    for (const auto& one : names) builder.link({name, "light"}, {one, "light"});
    builder.keep();
    for (const auto& one : names) addLine(text, "\n\"" + one + "\" is lit by " + layersOn(lampsNamed(one)) + ".");
    text += "Each layer covers the ones before it, as its blend says. ";
    if (kind == "pattern") text += "The other settings (direction, size, tail, speed, spread, drive…) are in node_type LightPatternNode.";
    for (const auto& note : builder.notes()) addLine(text, "\nNote: " + note + ".");
    return checked(builder.names(), Reply::done(text, trWith("added {}", name)));
}

Told tellLayer(const Desk&, const json& args) {
    const auto names = args.at("lamps").get<std::vector<std::string>>();
    for (const auto& one : names) lampsNamed(one);
    const auto what = args.contains("pattern") ? args["pattern"].get<std::string>() : args.value("picture", args.value("name", args.value("kind", "")));
    return {trWith("Add {}", what), {trWith("On {}", joined(names))}};
}

// ── Looks ──

/// Ce nom, s'il désigne un look gardé.
std::string lookNamed(const std::string& name) {
    const auto known = LightLooks::instance().names();
    if (std::find(known.begin(), known.end(), name) == known.end()) throw std::invalid_argument(unknownName("No look is called", name, known));
    return name;
}

Outcome look(const Desk&, const json& args) {
    const std::string action = args.at("action");
    auto& rig = LightRig::instance();
    if (action == "keep") {
        if (graph().nodesOf<FixtureNode>().empty()) throw std::invalid_argument("There is no lamp in the project: a look keeps what the lamps do.");
        const auto name = args.value("name", LightRig::freeLookName());
        if (name.empty() || name.find_first_of("@:") != std::string::npos) throw std::invalid_argument("\"" + name + "\" is not a possible name for a look: no \"@\" and no \":\".");
        const auto known = LightLooks::instance().names();
        const bool again = std::find(known.begin(), known.end(), name) != known.end();
        rig.storeLook(name);
        if (args.contains("fade_way")) rig.setTravel(name, args["fade_way"]);
        return Reply::done((again ? "Kept again, in place of the look of the same name: \"" : "Kept: \"") + name + "\". It holds what every lamp and layer does now, except what a link drives. Call it with light_desk, or with the action \"look:" + name +
                               "\" on a pad or in the score.", trWith("kept the look {}", name));
    }
    if (!args.contains("name")) throw std::invalid_argument(action + ": \"name\" is missing.");
    const auto name = lookNamed(args["name"]);
    if (action == "rename") {
        const auto to = args.value("new_name", std::string());
        const auto known = LightLooks::instance().names();
        if (to.empty() || to.find_first_of("@:") != std::string::npos) throw std::invalid_argument("rename: \"new_name\" is missing, or holds \"@\" or \":\".");
        if (std::find(known.begin(), known.end(), to) != known.end()) throw std::invalid_argument("A look is already called \"" + to + "\".");
        rig.renameLook(name, to);
        return Reply::done("\"" + name + "\" is now called \"" + to + "\"; pads and score follow.", trWith("renamed {} to {}", name, to));
    }
    if (action == "fade") {
        if (!args.contains("fade_way")) throw std::invalid_argument("fade: \"fade_way\" is missing.");
        rig.setTravel(name, args["fade_way"]);
        return Reply::done("Done: the fade of \"" + name + "\" goes " + args["fade_way"].get<std::string>() + ".", trWith("set {}", name));
    }
    rig.removeLook(name);
    return Reply::done("Removed the look \"" + name + "\"; the lamps keep what they do.", trWith("removed {}", name));
}

Told tellLook(const Desk&, const json& args) {
    const std::string action = args.at("action"), name = args.value("name", std::string());
    if (action != "keep") lookNamed(name);
    return {trWith(action == "keep" ? trLater("Keep the look {}") : action == "rename" ? trLater("Rename the look {}") : action == "fade" ? trLater("Fade of the look {}") : trLater("Delete the look {}"),
                   name.empty() ? LightRig::freeLookName() : name), {}};
}

// ── Pupitre ──

Outcome drive(const Desk&, const json& args) {
    if (args.empty()) throw std::invalid_argument("give at least one of look, blackout, master, flash, freeze.");
    if (args.contains("beats") && !args.contains("look")) throw std::invalid_argument("\"beats\" goes with look: how long its fade lasts.");
    auto& rig = LightRig::instance();
    std::vector<std::string> actions, done;
    if (args.contains("look")) {
        const auto name = lookNamed(args["look"]);
        const double beats = args.value("beats", rig.fade);
        actions.push_back("look:" + name + "@" + std::format("{:g}", beats));
        done.push_back("\"" + name + "\" comes in " + shortNumber(beats) + " beats");
    }
    if (args.contains("master")) {
        actions.push_back(std::format("master:{:g}", args["master"].get<double>()));
        done.push_back("master at " + std::to_string(std::lround(args["master"].get<double>() * 100.0)) + " %");
    }
    if (args.contains("freeze")) {
        actions.push_back(args["freeze"].get<bool>() ? "freeze:on" : "freeze:off");
        done.push_back(args["freeze"].get<bool>() ? "the real lamps hold their last value, the picture goes on" : "the real lamps follow again");
    }
    if (args.contains("flash")) {
        actions.push_back(std::format("flash:{:g}", args["flash"].get<double>()));
        done.push_back("every lamp at full for " + shortNumber(args["flash"].get<double>()) + " beats");
    }
    if (args.contains("blackout")) {
        actions.push_back(args["blackout"].get<bool>() ? "blackout:on" : "blackout:off");
        done.push_back(args["blackout"].get<bool>() ? "blackout: every lamp is dark, in the picture too; the objects, films and other lights of the scene stay" : "the lamps are back");
    }
    // Comme à la main : une prise l'enregistre, les PC qui suivent le reçoivent.
    for (const auto& one : actions)
        if (!rig.byHand(one)) return Reply::refused("invalid", "\"" + one + "\" was not possible.");
    std::string text = "Done: " + joined(done, "; ") + ".\n";
    if (graph().nodesOf<FixtureNode>().empty()) addLine(text, "Note: there is no lamp in the project, so nothing shows.");
    else if (light::Desk::instance().blackout && !args.contains("blackout")) addLine(text, "Note: the blackout is still on, so nothing shows until it is lifted.");
    addLine(text, sendingText());
    return Reply::done(text, args.contains("look") ? trWith("called the look {}", args.value("look", "")) : args.contains("blackout") ? std::string(args["blackout"].get<bool>() ? tr("turned the lamps off") : tr("turned the lamps back on")) : tr("changed the lights"));
}

Told tellDrive(const Desk&, const json& args) {
    Told told{tr("Change the lights"), {}};
    if (args.contains("look")) told.lines.push_back(trWith("Call the look {}", lookNamed(args["look"])));
    if (args.contains("master")) told.lines.push_back(trWith("{}: {}", tr("Master"), std::to_string(std::lround(args["master"].get<double>() * 100.0)) + " %"));
    for (const auto& [name, label] : {std::pair{"blackout", trLater("Blackout")}, {"freeze", trLater("Freeze")}, {"flash", trLater("Flash")}})
        if (args.contains(name)) told.lines.push_back(trWith("{}: {}", tr(label), args[name].is_boolean() ? readable(args[name]) : trWith("{} beats", readable(args[name]))));
    return told;
}

} // namespace

// ── Ce que disent les autres outils ──

std::string lampsState() {
    const auto patch = LightPatch::read();
    const auto& desk = light::Desk::instance();
    if (patch.lines.empty() && !desk.isSending()) return {};
    return std::format("Lamps: {} in {} groups, on {} universes; {}{}real lamps {} (light_rig tells more)", patch.lamps, patch.lines.size(), patch.universes.size(), desk.blackout ? "BLACKOUT ON, " : "",
                       LightRig::instance().getLook().empty() ? "" : "look \"" + LightRig::instance().getLook() + "\", ", desk.isSending() ? "ON" : "off");
}

void addLampProblems(std::vector<Problem>& found) {
    const auto patch = LightPatch::read();
    const auto& desk = light::Desk::instance();
    if (!patch.lines.empty() && desk.blackout) found.push_back({"the blackout of the light desk is on: every lamp is dark", "light_desk with blackout = false brings them back"});
    else if (!patch.lines.empty() && desk.master < 0.02f) found.push_back({"the master of the light desk is at zero: every lamp is dark", "light_desk with master = 1 brings them back"});
    for (const auto& line : patch.lines)
        for (const auto& rival : line.rivals)
            if (line.name < rival) {
                const auto* other = patch.find(rival);
                found.push_back({"the lamps \"" + line.name + "\" (" + addressesText(line) + ") and \"" + rival + "\" (" + (other ? addressesText(*other) : std::string()) + ") use the same DMX channels",
                                 "light_address: in_a_row numbers them all again, set moves one group"});
            }
    if (!desk.isSending() || !LightConsent::instance().getHolder().empty()) return;
    const auto& consent = LightConsent::instance();
    const auto left = LightPatch::rangesOf(patch.unrouted());
    if (const auto why = consent.whyNot(); !why.empty() && (left.empty() || why != trWith("Universes that go to no box: {}", left)))
        found.push_back({(consent.isReaching() ? "the real lamps are on, but not all of them follow: " : "the real lamps are on, but nothing reaches them: ") + why, "the user checks the boxes in the panel Lights, tab Boxes"});
    if (!left.empty()) found.push_back({"universes without a box: " + left + "; their lamps stay dark for real", "the user adds a box in the panel Lights, tab Boxes"});
}

void addLighting(Works& works) {
    works["light_library"] = {library, {}};
    works["light_rig"] = {rig, {}};
    works["light_place"] = {place, tellPlace};
    works["light_address"] = {address, tellAddress};
    works["light_layer"] = {layer, tellLayer};
    works["light_look"] = {look, tellLook};
    works["light_desk"] = {drive, tellDrive};
}

} // namespace bbfx::assistant
