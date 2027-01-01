#include "ProjectSerializer.h"
#include "../../core/Language.h"

#include "NodeState.h"
#include "../NodeTypeRegistry.h"
#include "../../core/AnimationNode.h"
#include "../../core/AnimationPort.h"
#include "../../core/Animator.h"
#include "../../core/KnownCode.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/UserPaths.h"
#include "../../core/Version.h"
#include "../../fx/Look.h"
#include "../../light/DmxTape.h"
#include "../nodes/PostProcessNode.h"
#include "../../core/LuaAnimationNode.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>

#include <sol/sol.hpp>

using json = nlohmann::json;

namespace bbfx {

namespace {

/// Les nœuds « shell/<n> » vivent le temps d'une connexion au port de commande.
bool isRuntimeNode(const std::string& name) { return name.rfind("shell/", 0) == 0; }

/// Recopie dans `to` les champs de `from` qui ne sont ni connus de cette version ni déjà écrits.
void keepUnknown(json& to, const json& from, const std::set<std::string>& known) {
    if (!to.is_object() || !from.is_object()) return;
    for (const auto& [key, value] : from.items())
        if (!known.count(key) && !to.contains(key)) to[key] = value;
}

const json& member(const json& object, const char* key) {
    static const json none;
    if (!object.is_object()) return none;
    const auto it = object.find(key);
    return it == object.end() ? none : *it;
}

[[noreturn]] void invalid(const std::string& where, const std::string& what) {
    throw std::runtime_error(where + ": " + what);
}

/// Lit une partie du document ; une erreur dit laquelle.
template <class Read>
void section(const std::string& name, Read&& read) {
    try { read(); }
    catch (const std::exception& e) { invalid(name, e.what()); }
}

/// Partie absente (nulle) ou du type attendu.
const json& expect(const json& object, const char* key, json::value_t type) {
    const json& value = member(object, key);
    if (!value.is_null() && value.type() != type)
        invalid(key, type == json::value_t::array ? tr("a list is expected") : tr("an object is expected"));
    return value;
}

std::array<int, 3> versionNumbers(const std::string& version) {
    std::array<int, 3> n{};
    std::sscanf(version.c_str(), "%d.%d.%d", &n[0], &n[1], &n[2]);
    return n;
}

/// La version écrite dans un projet, réduite à ce qui peut nommer un fichier ; un outil a pu l'écrire comme un nombre.
std::string versionOf(const json& root) {
    const auto& given = member(root, "version");
    auto version = given.is_string() ? given.get<std::string>() : given.is_number() ? given.dump() : std::string("3.0");
    std::erase_if(version, [](unsigned char c) { return !std::isalnum(c) && c != '.' && c != '-'; });
    return version.substr(0, 40);
}

bool isOlder(const std::string& version, const char* than) { return versionNumbers(version) < versionNumbers(than); }

/// Jusqu'à la 3.5.2, les nœuds de signal écrits en Lua étaient enregistrés comme des
/// LuaAnimationNode sans code, et les vagues sous le type de base : leurs ports les désignent.
void recoverType(json& node) {
    const auto type = node["type"].get<std::string>();
    if (type != "AnimationNode" && (type != "LuaAnimationNode" || !node.value("source", std::string()).empty())) return;
    std::set<std::string> inputs;
    for (const auto& name : member(node, "inputNames")) if (name.is_string()) inputs.insert(name.get<std::string>());
    static const struct { const char* from; const char* type; std::vector<const char*> ports; } kSignatures[] = {
        {"LuaAnimationNode", "LFONode",              {"waveform", "frequency", "amplitude", "phase", "beat_sync"}},
        {"LuaAnimationNode", "RampNode",             {"target", "rate", "beat_sync"}},
        {"LuaAnimationNode", "DelayNode",            {"in", "delay_time"}},
        {"LuaAnimationNode", "EnvelopeFollowerNode", {"in", "attack", "release"}},
        {"AnimationNode",    "WaveVertexShader",     {"amplitude", "frequency", "speed", "axis", "entity"}},
    };
    for (const auto& s : kSignatures)
        if (type == s.from && std::all_of(s.ports.begin(), s.ports.end(), [&](const char* p) { return inputs.count(p) > 0; })) {
            node["type"] = s.type;
            return;
        }
}

/// Réglages dont le sens a changé avec la 3.5.3.
void convertSettings(json& node) {
    const auto type = node["type"].get<std::string>();
    if (type == "BeatDetectorNode") {
        // Le nœud réagissait d'autant moins que sa sensibilité était grande.
        if (const auto ports = node.find("ports"); ports != node.end() && ports->contains("sensitivity") && (*ports)["sensitivity"].is_number())
            (*ports)["sensitivity"] = 1.0f - (*ports)["sensitivity"].get<float>();
    } else if (type == "SceneObjectNode") {
        // Cette valeur d'office s'affichait sans être appliquée : l'objet gardait les matières de son maillage.
        if (const auto params = node.find("params"); params != node.end() && params->value("material", json()) == "BaseWhiteNoLighting")
            (*params)["material"] = "";
    }
}

/// La caméra visait le centre du décor, et deux de ses modes avaient une distance fixe. Un ancien projet garde tout cela.
void keepCameraDistances(json& node) {
    if (node["type"] != "CameraNode") return;
    if (const auto params = node.find("params"); params != node.end() && params->is_object() && !params->contains("look_at")) (*params)["look_at"] = "scene";
    for (const auto& [name, value] : {std::pair{"track_distance", 20.0f}, {"crane_radius", 25.0f}})
        for (const char* part : {"params", "ports"})
            if (const auto held = node.find(part); held != node.end() && held->is_object() && !held->contains(name)) (*held)[name] = value;
}

/// Jusqu'à la 3.6.1, la projection comptait depuis le bas, un débit de particules à 0 ne changeait rien et la vague
/// montrait une tête d'ogre à la place de l'objet relié : ces nœuds gardent l'image de leur projet.
void keepOldSense(json& node) {
    if (node["type"] == "WarpNode" || node["type"] == "BlendNode") node["params"]["counted_from"] = "bottom";
    if (node["type"] == "ParticleNode") node["params"]["rate_zero"] = "ignored";
    if (node["type"] == "WaveVertexShader") node["params"]["model"] = "ogre_head";
}

/// Jusqu'à la 3.8, le blanc des LED s'ajoutait aux trois couleurs, l'Art-Net allait d'office à une adresse, et un sol
/// réfléchissant montrait les éclats des lampes un peu à côté de leur place.
void keepOldLamps(json& node) {
    if (node["type"] == "EnvironmentNode") node["params"]["floor_shine"] = "shifted";
    const bool wall = node["type"] == "ArtnetVideoMapperNode";
    if (!wall && node["type"] != "ArtnetOutputNode") return;
    auto& params = node["params"];
    for (const auto& [name, value] : {std::pair{wall ? "target_ip" : "dest_ip", json(wall ? "255.255.255.255" : "2.0.0.1")}, {wall ? "start_universe" : "universe", json(0)}})
        if (!params.contains(name)) params[name] = value;
    if (wall && !params.contains("white")) params["white"] = "brightest";
}

/// Jusqu'à la 3.8, une animation reliée à plusieurs objets n'en faisait bouger qu'un, ColorShift teintait tous les objets de
/// même matière, le spectre serrait les graves, le bruit de Perlin se cassait au bord de ses cases et une suite d'images
/// attendait la fin du passage pour changer d'un coup.
void keepOldEffects(json& node) {
    if (node["type"] == "ColorShiftNode") node["params"]["scope"] = "every_object";
    if (node["type"] == "SpectrogramTextureNode") node["params"]["low_notes"] = "narrow";
    if (node["type"] == "PerlinFxNode" || node["type"] == "DeformNode") node["params"]["noise"] = "creased";
    if (node["type"] == "AnimationStateNode") node["params"]["animated_objects"] = "first";
    if (node["type"] == "TextureCycleNode" || node["type"] == "TextureSetNode") node["params"]["transition"] = "cut";
}

/// Jusqu'à la 3.8, le rendu haute dynamique dessinait la brume « exp2 » comme « exp ».
void keepOldMist(json& node) {
    if (node["type"] == "FogNode" && node.contains("params") && member(node["params"], "fog_type") == "exp2") node["params"]["fog_type"] = "exp";
}

/// Jusqu'à la 3.8, une taille, une vitesse ou une durée de particules à 0 rendait la valeur du modèle.
void keepOldGrains(json& node) {
    if (node["type"] == "ParticleNode") node["params"]["size_zero"] = "ignored";
}

/// Jusqu'à la 3.8, quatre effets d'image suivaient les proportions de l'écran, et la pente des franges ne changeait que leur
/// force : ces nœuds gardent l'image de leur projet.
void keepOldPictures(json& node) {
    const auto type = node["type"].get<std::string>();
    const auto chosen = [&node](const char* name) {
        const auto params = node.find("params");
        if (params == node.end() || !params->is_object()) return std::string();
        const auto held = params->find(name);
        return held != params->end() && held->is_string() ? held->get<std::string>() : std::string();
    };
    const auto keep = [&node](const char* part, const char* name, const json& value) { if (!node[part].contains(name)) node[part][name] = value; };
    if ((type == "PostProcessNode" || type == "CompositorNode") && PostProcessNode::changedIn39(chosen("compositor"))) keep("params", "calculation", "before_3_9");
    static const std::set<std::string> kShaders = {"pixelate.frag", "halftone.frag", "kaleidoscope.frag", "feedback_zoom.frag", "chromatic_aberration.frag"};
    if (type == "ShaderFxNode" && kShaders.count(chosen("frag_shader")) > 0) keep("ports", "as_before", 1.0f);
}

/// Entrées connues du document : sert à redécouper les anciens noms « nœud.port ».
PortRef::Exists portsOf(const json& nodes) {
    std::map<std::string, std::set<std::string>> known;
    for (const auto& node : nodes) {
        auto& ports = known[node["id"].get<std::string>()];
        for (const auto& name : member(node, "inputNames")) if (name.is_string()) ports.insert(name.get<std::string>());
        for (const auto& [name, value] : member(node, "ports").items()) ports.insert(name);
    }
    return [known = std::move(known)](const PortRef& ref) {
        const auto it = known.find(ref.node);
        return it != known.end() && (ref.port.empty() || it->second.count(ref.port) > 0);
    };
}

} // namespace

void ProjectSerializer::checkGraph(json& graph, std::vector<NodePosition>& positions) {
    if (!graph.is_object()) invalid("graph", tr("an object with nodes and links is expected"));
    expect(graph, "nodes", json::value_t::array);
    expect(graph, "links", json::value_t::array);
    if (!graph.contains("nodes") || graph["nodes"].is_null()) graph["nodes"] = json::array();
    if (!graph.contains("links") || graph["links"].is_null()) graph["links"] = json::array();

    for (std::size_t i = 0; i < graph["nodes"].size(); ++i) {
        auto& node = graph["nodes"][i];
        section(trWith("node {}", i + 1), [&] {
            if (!node.is_object()) throw std::runtime_error(tr("an object is expected"));
            const auto id = node.at("id").get<std::string>();
            const auto type = node.at("type").get<std::string>();
            if (id.empty() || type.empty()) throw std::runtime_error(tr("empty name or type"));
            expect(node, "ports", json::value_t::object);
            expect(node, "params", json::value_t::object);
            expect(node, "inputNames", json::value_t::array);
            expect(node, "outputNames", json::value_t::array);
            // Lus pendant la construction : un mauvais type se refuse ici, la scène ouverte reste en place.
            for (const char* key : {"scene", "scripted", "offsets"})
                if (node.contains(key) && node[key].is_null()) node.erase(key);
            if (node.contains("scene") && !node["scene"].is_string()) invalid("scene", tr("a text is expected"));
            if (node.contains("scripted") && !node["scripted"].is_boolean()) invalid("scripted", tr("true or false is expected"));
            if (const auto& offsets = expect(node, "offsets", json::value_t::object); !offsets.is_null())
                for (const auto& [part, value] : offsets.items()) {
                    if (part == "dagPriority" && !value.is_boolean()) invalid("offsets." + part, tr("true or false is expected"));
                    if (part != "dagPriority" && !value.is_number()) invalid("offsets." + part, tr("a number is expected"));
                }
            recoverType(node);
            if (const auto& p = expect(node, "position", json::value_t::object); !p.is_null())
                positions.push_back({id, p.value("x", 0.0f), p.value("y", 0.0f)});
        });
    }
    for (std::size_t i = 0; i < graph["links"].size(); ++i)
        section("link " + std::to_string(i + 1), [&] {
            for (const char* key : {"from_node", "from_port", "to_node", "to_port"})
                (void)graph["links"][i].at(key).get<std::string>();
        });
}

namespace {

void readPerformance(const json& perf, const PortRef::Exists& exists, ProjectSerializer::ProjectState& state) {
    if (const auto& pages = expect(perf, "triggerPages", json::value_t::array); !pages.is_null()) {
        for (const auto& pageJson : pages) {
            auto& page = state.triggerPages.emplace_back();
            for (const auto& s : pageJson) {
                auto& slot = page.emplace_back();
                slot.label = s.value("label", "");
                slot.action = s.value("action", "");
                slot.momentary = s.value("momentary", false);
                slot.hue = s.value("hue", 0.0f);
                for (const auto& action : member(s, "macroActions")) slot.macroActions.push_back(action.get<std::string>());
            }
        }
    } else if (const auto& triggers = expect(perf, "triggers", json::value_t::array); !triggers.is_null()) {
        // Jusqu'à la 3.2.3 : seize noms d'accords.
        auto& page = state.triggerPages.emplace_back(16);
        for (std::size_t i = 0; i < std::min<std::size_t>(16, triggers.size()); ++i) {
            page[i].label = triggers[i].get<std::string>();
            if (!page[i].label.empty()) page[i].action = "chord:" + page[i].label;
        }
    }
    for (const auto& name : expect(perf, "compositorStack", json::value_t::array)) state.compositorStack.push_back(name.get<std::string>());
    for (const auto& name : expect(perf, "wheel", json::value_t::array)) state.wheelPresets.push_back(name.get<std::string>());
    state.crossfadeJson = expect(perf, "crossfader", json::value_t::object);
    const auto& faders = expect(perf, "faders", json::value_t::array);
    for (std::size_t i = 0; i < std::min<std::size_t>(8, faders.size()); ++i)
        state.faders[i] = {faders[i].value("nodeName", ""), faders[i].value("portName", ""),
                           faders[i].value("minVal", 0.0f), faders[i].value("maxVal", 1.0f)};
    if (const auto& snapshots = expect(perf, "chordSnapshots", json::value_t::object); !snapshots.is_null())
        for (const auto& [name, values] : snapshots.items()) state.chordSnapshots[name] = portValuesFromJson(values, exists);
    state.chordZoneSnapshotsJson = expect(perf, "chordZoneSnapshots", json::value_t::object);
}

} // namespace

// ── Lecture ──────────────────────────────────────────────────────────────────

bool ProjectSerializer::read(const std::string& path, Document& document) {
    try {
        std::ifstream file(path, std::ios::binary);
        if (!file) throw std::runtime_error(std::filesystem::exists(path) ? tr("the file cannot be opened") : tr("the file does not exist"));
        // Copier un document s'appelle lui-même à chaque niveau : au-delà, la pile déborderait. Un vrai projet en a une dizaine.
        const auto shallow = [](int depth, json::parse_event_t, json&) {
            if (depth > 200) throw std::runtime_error(tr("this is not a BBFx project"));
            return true;
        };
        return read(json::parse(file, shallow), document);
    } catch (const std::exception& e) {
        mLastError = e.what();
        return false;
    }
}

bool ProjectSerializer::read(json given, Document& document) {
    try {
        document = {};
        auto& root = document.root;
        root = std::move(given);
        if (!root.is_object()) throw std::runtime_error(tr("this is not a BBFx project"));
        auto& state = document.state;
        document.version = versionOf(root);

        if (!root["graph"].is_object()) invalid("graph", tr("this is not a BBFx project"));
        checkGraph(root["graph"], state.nodePositions);
        // Forme courte d'un nœud écrit à la main, recopiée jusqu'à la 3.8.0 à côté des vrais réglages. Seul BBFx écrit `inputNames`.
        for (auto& node : root["graph"]["nodes"])
            if (node.contains("inputNames")) node.erase("settings");
        if (isOlder(document.version, "3.5.3"))
            section("graph", [&] {
                for (auto& node : root["graph"]["nodes"]) convertSettings(node);
                // Cette entrée de l'incrustation plein écran n'a jamais agi.
                auto& links = root["graph"]["links"];
                for (auto it = links.begin(); it != links.end();)
                    it = it->is_object() && it->value("to_port", std::string()) == "camera_target" ? links.erase(it) : std::next(it);
            });
        if (isOlder(document.version, "3.6.0"))
            section("graph", [&] { for (auto& node : root["graph"]["nodes"]) keepCameraDistances(node); });
        if (isOlder(document.version, "3.6.1"))
            section("graph", [&] { for (auto& node : root["graph"]["nodes"]) keepOldSense(node); });
        if (isOlder(document.version, "3.9.0"))
            section("graph", [&] {
                const auto& render = member(root, "render");
                const bool hdr = render.is_object() && member(render, "pipeline") == "hdr";
                for (auto& node : root["graph"]["nodes"]) {
                    keepOldLamps(node);
                    keepOldGrains(node);
                    keepOldEffects(node);
                    keepOldPictures(node);
                    if (hdr) keepOldMist(node);
                }
            });
        const auto exists = portsOf(root["graph"]["nodes"]);
        section("chords", [&] {
            for (const auto& c : expect(root, "chords", json::value_t::array)) {
                ChordData chord{c.value("name", ""), c.value("startBeat", 0.0f), c.value("endBeat", 4.0f), c.value("hue", 0.0f)};
                chord.transitionBeats = c.value("transitionBeats", 1.0f);
                chord.snapshot = portValuesFromJson(member(c, "snapshot"), exists);
                state.chords.push_back(std::move(chord));
            }
        });
        section("timeline", [&] {
            if (const auto& t = expect(root, "timeline", json::value_t::object); !t.is_null()) {
                state.bpm = t.value("bpm", 120.0f);
                state.timeSignature = t.value("time_signature", "4/4");
            }
            // Jusqu'à la 3.5.2, ce champ valait toujours 120 : le tempo réglé est celui du nœud.
            if (isOlder(document.version, "3.5.3"))
                for (const auto& node : root["graph"]["nodes"])
                    if (node["type"] == "RootTimeNode")
                        if (const auto& bpm = member(member(node, "ports"), "bpm"); bpm.is_number() && bpm.get<float>() > 0.0f) state.bpm = bpm.get<float>();
        });
        section("performance", [&] {
            if (const auto& p = expect(root, "performance", json::value_t::object); !p.is_null()) readPerformance(p, exists, state);
        });
        section("automation", [&] {
            if (const auto& a = expect(root, "automation", json::value_t::object); !a.is_null()) state.automation.fromJson(a);
        });
        state.outputsJson = expect(root, "outputs", json::value_t::array);
        state.musicJson = expect(root, "music", json::value_t::object);
        state.scoreJson = expect(root, "score", json::value_t::object);
        state.renderJson = expect(root, "render", json::value_t::object);
        if (const auto& pipeline = member(state.renderJson, "pipeline"); !pipeline.is_null() && !pipeline.is_string()) invalid("render.pipeline", tr("a text is expected"));
        state.rigJson = expect(root, "rig", json::value_t::object);
        if (const auto& extra = expect(root, "extra", json::value_t::object); !extra.is_null()) state.extraJson = extra;
        // Écrites deux fois jusqu'à la 3.5.2.
        for (const json* midi : {&expect(root, "midi_mappings", json::value_t::array), &member(state.extraJson, "midiBindings")})
            if (midi->is_array() && !midi->empty()) { state.midiMappings = *midi; break; }
        return true;
    } catch (const std::exception& e) {
        mLastError = e.what();
        return false;
    }
}

std::map<std::string, std::string> ProjectSerializer::buildGraph(const json& graph, sol::state& lua) {
    // Le nom obtenu peut différer du nom demandé s'il est déjà pris.
    std::map<std::string, std::string> actual;
    {
        // Le projet contient déjà ses nœuds voisins : les fabriques n'en ajoutent pas.
        NodeTypeRegistry::WithoutCompanions scope;
        // Les scènes d'abord : les autres nœuds se créent dedans.
        std::vector<const json*> order;
        for (const auto& saved : graph["nodes"]) order.push_back(&saved);
        std::stable_partition(order.begin(), order.end(), [](const json* n) { return (*n)["type"] == "SceneNode"; });
        for (const auto* entry : order) {
            const auto id = (*entry)["id"].get<std::string>();
            json renamed;
            if (const auto it = actual.find(entry->value("scene", std::string())); it != actual.end() && it->first != it->second) {
                renamed = *entry;
                renamed["scene"] = it->second;
            }
            const json& saved = renamed.is_null() ? *entry : renamed;
            if (isRuntimeNode(id)) continue;   // projets d'avant la 3.5.2
            if (saved["type"] == "RootTimeNode") {
                if (auto* time = RootTimeNode::instance()) {
                    applyNodeState(*time, saved);
                    actual[id] = time->getName();
                }
                continue;
            }
            std::string problem;
            const auto* node = restoreNode(saved, id, lua, problem);
            if (actual.count(id)) problem = tr("this name appears twice in the file");
            else actual[id] = node->getName();
            if (!problem.empty()) addProblem(trWith("Node '{}': {}", id, problem));
            else if (!node->getErrorText().empty()) addProblem(trWith("Node '{}': {}", id, node->getErrorText()));
            if (saved.value("scripted", false))
                addProblem(trWith("Node '{}': its code belongs to the script that created it, the project does not have it", id));
        }
    }
    const auto name = [&](const json& link, const char* key) {
        const auto id = link[key].get<std::string>();
        const auto it = actual.find(id);
        return it == actual.end() ? id : it->second;
    };
    for (const auto& link : graph["links"]) {
        const auto from = link["from_node"].get<std::string>(), to = link["to_node"].get<std::string>();
        if (isRuntimeNode(from) || isRuntimeNode(to)) continue;
        const auto fromPort = link["from_port"].get<std::string>(), toPort = link["to_port"].get<std::string>();
        if (!restoreLink(name(link, "from_node"), fromPort, name(link, "to_node"), toPort))
            addProblem(trWith("Link '{}.{}' to '{}.{}': one of the ports no longer exists", from, fromPort, to, toPort));
    }
    // Un objet nomme celui qui le porte : si ce dernier a changé de nom, le réglage suit.
    for (const auto& [id, given] : actual) {
        auto* node = Animator::instance()->getRegisteredNode(given);
        auto* carrier = node && node->getParamSpec() ? node->getParamSpec()->getParam("parent_node") : nullptr;
        const auto it = carrier ? actual.find(carrier->stringVal) : actual.end();
        if (it != actual.end()) carrier->stringVal = it->second;
    }
    return actual;
}

void ProjectSerializer::build(Document& document, sol::state& lua) {
    auto* animator = Animator::instance();
    if (!animator) return;
    if (isOlder(BBFX_VERSION_STRING, document.version.c_str()))
        addProblem(trWith("Saved by BBFx {}, newer than this one ({}).", document.version, BBFX_VERSION_STRING));

    const auto actual = buildGraph(document.root["graph"], lua);
    std::erase_if(document.state.nodePositions, [&](NodePosition& p) {
        const auto it = actual.find(p.name);
        if (it == actual.end()) return true;
        p.name = it->second;
        return false;
    });

    if (isOlder(document.version, "3.5.3")) {
        // Les liens vers les objets 3D et vers le son n'étaient pas toujours écrits.
        const auto linkEntity = [&](const std::string& scene, const std::string& target) {
            for (const auto& l : animator->getLinks())
                if (l.fromNode == scene && l.fromPort == "entity" && l.toNode == target && l.toPort == "entity") return;
            restoreLink(scene, "entity", target, "entity");
        };
        const auto hasEntity = [&](const std::string& node, bool output) {
            auto* n = animator->getRegisteredNode(node);
            return n && (output ? n->getOutputs() : n->getInputs()).count("entity") > 0;
        };
        for (const auto& l : animator->getLinks()) {
            if (l.fromPort == "entity" || l.toPort == "entity") continue;
            if (hasEntity(l.toNode, true) && hasEntity(l.fromNode, false)) linkEntity(l.toNode, l.fromNode);
            else if (hasEntity(l.fromNode, true) && hasEntity(l.toNode, false)) linkEntity(l.fromNode, l.toNode);
        }
        // Un nœud Lua dont le code nomme un objet 3D agit sur lui.
        const auto names = animator->getRegisteredNodeNames();
        for (const auto& lname : names) {
            const auto* luaNode = dynamic_cast<LuaAnimationNode*>(animator->getRegisteredNode(lname));
            if (!luaNode || luaNode->getSource().empty() || !hasEntity(lname, false)) continue;
            for (const auto& other : names)
                if (other != lname && hasEntity(other, true) && luaNode->getSource().find(other) != std::string::npos)
                    linkEntity(other, lname);
        }
        NodeTypeRegistry::instance().completeAll(lua);
    }

    mOriginal = document.root;
}

void ProjectSerializer::addProblem(std::string problem) {
    std::cerr << "[Project] " << problem << std::endl;
    mProblems.push_back(std::move(problem));
}

void ProjectSerializer::renameNode(const std::string& from, const std::string& to) {
    const nlohmann::json::json_pointer nodes("/graph/nodes");
    if (!mOriginal.contains(nodes) || !mOriginal[nodes].is_array()) return;
    for (auto& node : mOriginal[nodes])
        if (node.is_object() && node.value("id", std::string()) == from) node["id"] = to;
}

void ProjectSerializer::forgetDocument() {
    mOriginal = nullptr;
    mProblems.clear();
}

// ── Écriture ─────────────────────────────────────────────────────────────────

json ProjectSerializer::stateToJson(const ProjectState& state) {
    json j;
    json chords = json::array();
    for (const auto& cb : state.chords) {
        json c = {{"name", cb.name}, {"startBeat", cb.startBeat}, {"endBeat", cb.endBeat}, {"hue", cb.hue}};
        if (!cb.snapshot.empty()) c["snapshot"] = toJson(cb.snapshot);
        if (cb.transitionBeats != 1.0f) c["transitionBeats"] = cb.transitionBeats;
        chords.push_back(std::move(c));
    }
    j["chords"] = std::move(chords);
    j["timeline"] = {{"bpm", state.bpm}, {"time_signature", state.timeSignature}};
    j["automation"] = state.automation.toJson();

    json pages = json::array();
    for (const auto& page : state.triggerPages) {
        json p = json::array();
        for (const auto& slot : page) {
            json s = {{"label", slot.label}, {"action", slot.action}, {"momentary", slot.momentary}, {"hue", slot.hue}};
            if (!slot.macroActions.empty()) s["macroActions"] = slot.macroActions;
            p.push_back(std::move(s));
        }
        pages.push_back(std::move(p));
    }
    auto& perf = j["performance"];
    perf["triggerPages"] = std::move(pages);
    perf["compositorStack"] = state.compositorStack;
    if (!state.wheelPresets.empty()) perf["wheel"] = state.wheelPresets;
    if (!state.crossfadeJson.is_null()) perf["crossfader"] = state.crossfadeJson;
    perf["faders"] = json::array();
    for (const auto& f : state.faders)
        perf["faders"].push_back({{"nodeName", f.nodeName}, {"portName", f.portName}, {"minVal", f.minVal}, {"maxVal", f.maxVal}});
    perf["chordSnapshots"] = json::object();
    for (const auto& [name, values] : state.chordSnapshots) perf["chordSnapshots"][name] = toJson(values);
    if (!state.chordZoneSnapshotsJson.empty()) perf["chordZoneSnapshots"] = state.chordZoneSnapshotsJson;

    j["midi_mappings"] = state.midiMappings;
    if (state.outputsJson.is_array()) j["outputs"] = state.outputsJson;
    if (state.musicJson.is_object()) j["music"] = state.musicJson;
    if (state.scoreJson.is_object()) j["score"] = state.scoreJson;
    if (state.renderJson.is_object()) j["render"] = state.renderJson;
    if (state.rigJson.is_object()) j["rig"] = state.rigJson;
    j["extra"] = state.extraJson;
    return j;
}

json ProjectSerializer::captureGraph(const std::vector<NodePosition>& known, const std::set<std::string>* only, bool touching) {
    auto* animator = Animator::instance();
    std::map<std::string, const NodePosition*> positions;
    for (const auto& p : known) positions[p.name] = &p;
    const auto wanted = [&](const std::string& name) { return !isRuntimeNode(name) && (!only || only->count(name) > 0); };
    const auto isClock = [&](const std::string& name) {
        return RootTimeNode::instance() && RootTimeNode::instance()->getName() == name;
    };

    json nodes = json::array(), links = json::array();
    for (const auto& name : animator->getRegisteredNodeNames()) {
        const auto* node = animator->getRegisteredNode(name);
        if (!node || !wanted(name)) continue;
        json n = captureNode(*node);
        if (const auto it = positions.find(name); it != positions.end())
            n["position"] = {{"x", it->second->x}, {"y", it->second->y}};
        nodes.push_back(std::move(n));
    }
    std::set<std::array<std::string, 4>> seen;
    for (const auto& l : animator->getLinks()) {
        if (touching ? !wanted(l.toNode) && !wanted(l.fromNode)
                     : !wanted(l.toNode) || !(wanted(l.fromNode) || isClock(l.fromNode))) continue;
        if (!seen.insert({l.fromNode, l.fromPort, l.toNode, l.toPort}).second) continue;
        links.push_back({{"from_node", l.fromNode}, {"from_port", l.fromPort}, {"to_node", l.toNode}, {"to_port", l.toPort}});
    }
    return {{"nodes", std::move(nodes)}, {"links", std::move(links)}};
}

/// Les vidéos, les shaders et les enregistrements DMX des nœuds : ce qu'il faut emporter avec le projet.
static json mediaUsed() {
    std::set<std::string> videos, shaders, recordings;
    for (const auto& name : Animator::instance()->getRegisteredNodeNames()) {
        auto* node = Animator::instance()->getRegisteredNode(name);
        const auto* spec = node && !isRuntimeNode(name) ? node->getParamSpec() : nullptr;
        if (!spec) continue;
        for (const auto& param : spec->getParams()) {
            if (param.stringVal.empty()) continue;
            if (param.type == ParamType::SHADER) shaders.insert(param.stringVal);
            else if (param.fileFilter && std::string_view(param.fileFilter).find(".ogv") != std::string_view::npos) videos.insert(param.stringVal);
            else if (param.fileFilter && std::string_view(param.fileFilter).find(light::DmxTape::kExtension) != std::string_view::npos) recordings.insert(param.stringVal);
        }
    }
    json used = {{"videos", videos}, {"shaders", shaders}};
    if (!recordings.empty()) used["recordings"] = recordings;
    return used;
}

json ProjectSerializer::buildDocument(const ProjectState& state) const {
    json j = stateToJson(state);
    j["version"] = BBFX_VERSION_STRING;
    const auto now = std::time(nullptr);
    std::ostringstream stamp;
    stamp << std::put_time(std::gmtime(&now), "%FT%TZ");
    j["modified"] = stamp.str();
    j["created"] = mOriginal.is_object() && mOriginal.contains("created") ? mOriginal["created"] : j["modified"];
    j["media"] = mediaUsed();

    // ── Graphe ──
    j["graph"] = captureGraph(state.nodePositions);
    static const std::set<std::string> kNodeFields = {"id", "type", "position", "ports", "inputNames", "outputNames",
        "params", "source", "scripted", "offsets", "visible", "locked", "scene", "settings"};
    std::map<std::string, const json*> originals;
    for (const auto& n : member(member(mOriginal, "graph"), "nodes")) originals[n.value("id", std::string())] = &n;
    for (auto& n : j["graph"]["nodes"]) {
        if (const auto it = originals.find(n["id"].get<std::string>()); it != originals.end() && n["type"] == it->second->value("type", std::string())) {
            const json& original = *it->second;
            if (!n.contains("position") && original.contains("position")) n["position"] = original["position"];
            if (n.contains("params")) keepUnknown(n["params"], member(original, "params"), {});
            keepUnknown(n, original, kNodeFields);
        }
        if (!n.contains("position")) n["position"] = {{"x", 0}, {"y", 0}};
    }

    // ── Champs que cette version ne connaît pas ──
    for (const char* part : {"graph", "timeline", "automation"}) keepUnknown(j[part], member(mOriginal, part), {});
    keepUnknown(j["performance"], member(mOriginal, "performance"), {"chordZoneSnapshots", "wheel", "crossfader"});
    // Un champ connu et absent a été retiré : il ne revient pas.
    keepUnknown(j["extra"], member(mOriginal, "extra"), {"midiBindings", "materials", "assetManifest"});
    if (j.contains("music")) keepUnknown(j["music"], member(mOriginal, "music"), {"path", "sha256", "latency_ms", "volume", "live", "grid"});
    if (j.contains("score")) keepUnknown(j["score"], member(mOriginal, "score"), {});
    if (j.contains("render")) {
        std::set<std::string> known = {"pipeline", "table", "grade"};
        for (const auto& setting : lookSettings()) known.insert(setting.name);      // remis d'office, il n'est pas écrit
        keepUnknown(j["render"], member(mOriginal, "render"), known);
    }
    json rig = j.value("rig", json::object());
    keepUnknown(rig, member(mOriginal, "rig"), {"profiles", "looks", "lookPictures", "universes", "fade", "flashLimit"});
    if (!rig.empty()) j["rig"] = std::move(rig);
    keepUnknown(j, mOriginal, {"outputs", "music", "score", "render", "rig"});
    for (auto& chord : j["chords"])
        for (const auto& original : member(mOriginal, "chords"))
            if (chord["name"] == original.value("name", std::string())) {
                keepUnknown(chord, original, {"snapshot", "transitionBeats"});
                break;
            }
    return j;
}

bool ProjectSerializer::save(const std::string& path, const ProjectState& state, SaveKind kind) {
    namespace fs = std::filesystem;
    const std::string temporary = path + ".tmp";
    try {
        if (!Animator::instance()) throw std::runtime_error(tr("the graph is not ready"));
        json j = buildDocument(state);
        // Un nouveau fichier est un nouveau projet, même né d'un autre.
        if (kind == SaveKind::Project && !fs::exists(path)) j["created"] = j["modified"];
        {
            std::ofstream file(temporary, std::ios::binary);
            if (!file) throw std::runtime_error(fs::is_directory(fs::absolute(path).parent_path())
                                                    ? tr("the folder cannot be written to") : tr("the folder does not exist"));
            // Un texte mal codé (fichier d'un autre système) ne doit pas empêcher d'enregistrer.
            file << j.dump(2, ' ', false, json::error_handler_t::replace);
            file.flush();
            if (!file) throw std::runtime_error(tr("the file could not be written entirely (disk full?)"));
        }
        if (kind == SaveKind::Project && fs::exists(path)) {
            // Le fichier en place peut ne pas être un projet lisible : il est alors remplacé.
            std::ifstream current(path, std::ios::binary);
            const json previous = json::parse(current, nullptr, false);
            const std::string version = previous.is_object() ? versionOf(previous) : "";
            const fs::path backup = path + "." + version + ".bak";
            if (!version.empty() && version != BBFX_VERSION_STRING && !fs::exists(backup)) fs::copy_file(path, backup);
        }
        UserPaths::putInPlace(temporary, path);
        if (kind == SaveKind::Project) mOriginal = std::move(j);
        KnownCode::instance().keep();
        return true;
    } catch (const fs::filesystem_error& e) {
        mLastError = e.code().message();
    } catch (const std::exception& e) {
        mLastError = e.what();
    }
    std::error_code ignored;
    fs::remove(temporary, ignored);
    return false;
}

} // namespace bbfx
