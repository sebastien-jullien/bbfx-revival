#include "PresetLoader.h"
#include "../core/Language.h"
#include "nodes/SceneNode.h"
#include "ResourceEnumerator.h"
#include "SceneCode.h"
#include "../bindings/LuaJson.h"
#include "ToastSystem.h"
#include "../plugin/PluginManager.h"

#include "commands/CommandManager.h"
#include "commands/GraphCommands.h"
#include "commands/LinkCommands.h"
#include "commands/NodeCommands.h"
#include "../core/Animator.h"
#include "../core/KnownCode.h"
#include "../core/PrimitiveNodes.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <sol/sol.hpp>

namespace bbfx {

namespace {

// Valeur d'un paramètre de preset, détachée de Lua : une commande gardée dans
// l'historique ne doit pas retenir d'objet Lua.
struct PresetValue {
    enum class Kind { Number, Text, Flag, Parts };
    std::string name;
    Kind kind = Kind::Number;
    float number = 0.0f;
    std::string text;
    bool flag = false;
    std::vector<float> parts;       // une couleur ou un vecteur
};
using PresetValues = std::vector<PresetValue>;

struct PresetNode {
    std::string type;
    std::string localName;      // vide pour un preset à un seul nœud
    nlohmann::json creation = nlohmann::json::object();   // réglages donnés à la fabrique
    nlohmann::json state;                                 // nœud enregistré depuis le Studio
    PresetValues values;                                  // posé une fois les nœuds créés
    std::string scene;                                    // scène du même preset où il vit ; vide : décor commun
};

struct PresetLink { std::string from, fromPort, to, toPort; };

struct PresetGraph {
    std::vector<PresetNode> nodes;
    std::vector<PresetLink> links;
    std::string primary;
};

std::map<int, PresetLoader::Instance> sInstances;
std::map<std::string, int> sOwners;     // nom de nœud → copie
int sNextId = 1;
constexpr std::size_t kMaxRemembered = 512;

PresetValues readValues(const sol::table& table) {
    PresetValues out;
    for (const auto& [key, val] : table) {
        if (key.get_type() != sol::type::string) continue;
        PresetValue v;
        v.name = key.as<std::string>();
        switch (val.get_type()) {
            case sol::type::number:  v.kind = PresetValue::Kind::Number; v.number = val.as<float>(); break;
            case sol::type::string:  v.kind = PresetValue::Kind::Text;   v.text = val.as<std::string>(); break;
            case sol::type::boolean: v.kind = PresetValue::Kind::Flag;   v.flag = val.as<bool>(); break;
            case sol::type::table: {
                v.kind = PresetValue::Kind::Parts;
                const auto list = val.as<sol::table>();
                for (std::size_t i = 1; i <= list.size() && i <= 4; ++i)
                    if (const sol::object part = list[i]; part.get_type() == sol::type::number) v.parts.push_back(part.as<float>());
                if (v.parts.size() < 3) continue;
                break;
            }
            default: continue;
        }
        out.push_back(std::move(v));
    }
    // L'ordre d'une table Lua n'est pas défini : on le fixe.
    std::sort(out.begin(), out.end(),
              [](const PresetValue& a, const PresetValue& b) { return a.name < b.name; });
    return out;
}

sol::table toLua(sol::state& lua, const PresetValues& values) {
    sol::table t = lua.create_table();
    for (const auto& v : values) {
        if (v.kind == PresetValue::Kind::Number)    t[v.name] = v.number;
        else if (v.kind == PresetValue::Kind::Text) t[v.name] = v.text;
        else if (v.kind == PresetValue::Kind::Flag) t[v.name] = v.flag;
        else                                        t[v.name] = sol::as_table(v.parts);
    }
    return t;
}

void addTo(nlohmann::json& params, const PresetValues& values) {
    for (const auto& v : values) {
        if (v.kind == PresetValue::Kind::Number)    params[v.name] = v.number;
        else if (v.kind == PresetValue::Kind::Text) params[v.name] = v.text;
        else if (v.kind == PresetValue::Kind::Flag) params[v.name] = v.flag;
        else                                        params[v.name] = v.parts;
    }
}

const std::string* textOf(const PresetValues& values, const std::string& name) {
    for (const auto& v : values)
        if (v.name == name && v.kind == PresetValue::Kind::Text && !v.text.empty()) return &v.text;
    return nullptr;
}

/// Pose les valeurs sur l'entrée et le réglage du même nom. Rend les noms que le nœud n'a pas.
std::vector<std::string> applyValues(AnimationNode& node, const PresetValues& values) {
    std::vector<std::string> unknown;
    auto* spec = node.getParamSpec();
    auto& inputs = node.getInputs();
    for (const auto& v : values) {
        if (v.kind == PresetValue::Kind::Parts) {
            // Une couleur ou un vecteur : son réglage, et ses entrées `.r .g .b` ou `.x .y .z`.
            auto* param = spec ? spec->getParam(v.name) : nullptr;
            const bool color = param && param->type == ParamType::COLOR, vector = param && param->type == ParamType::VEC3;
            for (std::size_t i = 0; i < 3 && (color || vector); ++i) (color ? param->colorVal[i] : param->vec3Val[i]) = v.parts[i];
            bool known = color || vector;
            for (const std::string names : {"rgba", "xyz"})
                for (std::size_t i = 0; i < std::min(v.parts.size(), names.size()); ++i)
                    if (const auto part = inputs.find(v.name + "." + names[i]); part != inputs.end()) {
                        part->second->setValue(v.parts[i]);
                        known = true;
                    }
            if (!known) unknown.push_back(v.name);
            continue;
        }
        const float asNumber = v.kind == PresetValue::Kind::Flag ? (v.flag ? 1.0f : 0.0f) : v.number;
        const auto input = inputs.find(v.name);
        if (input != inputs.end() && v.kind != PresetValue::Kind::Text) input->second->setValue(asNumber);
        auto* param = spec ? spec->getParam(v.name) : nullptr;
        if (!param) {
            if (input == inputs.end()) unknown.push_back(v.name);
            continue;
        }
        if (v.kind == PresetValue::Kind::Text) {
            param->stringVal = v.text;
            if (param->type == ParamType::ENUM) node.portsFollow(*param);
        } else if (v.kind == PresetValue::Kind::Flag) {
            if (param->type == ParamType::BOOL) param->boolVal = v.flag;
        } else if (param->type == ParamType::INT) {
            param->intVal = static_cast<int>(v.number);
        } else if (param->type == ParamType::BOOL) {
            param->boolVal = v.number >= 0.5f;
        } else {
            param->floatVal = v.number;
        }
    }
    return unknown;
}

/// Table d'un preset : celle d'un plugin, sinon celle de son fichier. Vide, avec la raison, en cas d'échec.
std::optional<sol::table> findPreset(sol::state& lua, const std::string& name, std::string& error) {
    if (auto provided = PluginManager::instance().preset(name)) return provided;
    const std::string path = ResourceEnumerator::presetFile(name);
    if (path.empty()) {
        error = tr("a preset is asked by its name, not by a path");
        return std::nullopt;
    }
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        error = trWith("file not found: {}", path);
        return std::nullopt;
    }
    return SceneCode::open(lua, path, error);
}

/// Traduit le preset en liste de nœuds et de liens.
bool readPreset(sol::state& lua, const std::string& name, PresetGraph& graph, std::string& error) try {
    const auto found = findPreset(lua, name, error);
    if (!found) return false;
    const sol::table& preset = *found;

    PresetValues defaults;
    if (sol::optional<sol::table> spec = preset["params"])
        if (sol::optional<sol::table> values = (*spec)["_values"]) defaults = readValues(*values);

    sol::table built = preset;   // nœuds donnés tels quels
    if (const sol::object build = preset["build"]; build.get_type() == sol::type::function) {
        const auto br = build.as<sol::protected_function>()(toLua(lua, defaults));
        if (!br.valid()) {
            error = br.get<sol::error>().what();
            return false;
        }
        if (br.get_type() != sol::type::table) {
            error = tr("build() does not return a table");
            return false;
        }
        built = br;
    } else if (sol::object(preset["nodes"]).get_type() != sol::type::table) {
        error = tr("no build() function and no nodes list");
        return false;
    }

    // Preset enregistré depuis le Studio : le nœud entier, tel qu'il était.
    if (sol::object state = built["state"]; state.get_type() == sol::type::table) {
        PresetNode node;
        node.state = luaToJson(state);
        node.type = node.state.is_object() ? node.state.value("type", std::string()) : std::string();
        if (node.type.empty()) {
            error = tr("a node has no type");
            return false;
        }
        graph.nodes.push_back(std::move(node));
        return true;
    }

    sol::optional<sol::table> nodes = built["nodes"];
    if (!nodes) {
        // Preset à un seul nœud : il porte le nom du preset.
        PresetNode node;
        node.type = built.get_or("type", std::string("LuaAnimationNode"));
        node.values = defaults;
        if (sol::optional<sol::table> params = built["params"]) {
            for (auto& v : readValues(*params)) node.values.push_back(std::move(v));
        }
        addTo(node.creation, node.values);
        graph.nodes.push_back(std::move(node));
        return true;
    }

    for (std::size_t i = 1; i <= nodes->size(); ++i) {
        sol::optional<sol::table> spec = (*nodes)[i];
        if (!spec) continue;
        sol::optional<std::string> localName = (*spec)["name"];
        sol::optional<std::string> type = (*spec)["type"];
        if (!localName || !type) continue;
        // « time » est l'horloge de BBFx (voir fullName) : un lien peut en partir, un nœud ne peut pas s'appeler ainsi.
        if (*localName == "time") {
            if (*type == "RootTimeNode") continue;
            error = tr("the name \"time\" is kept for the clock: choose another one");
            return false;
        }
        PresetNode node;
        node.type = *type;
        node.localName = *localName;
        // Effets et scènes du pack : réglages sous leur forme courte (voir NodeState).
        if (const sol::object settings = (*spec)["settings"]; settings.get_type() == sol::type::table) {
            node.state = {{"type", node.type}, {"settings", luaToJson(settings)}};
            node.scene = spec->get_or("scene", std::string());
            graph.nodes.push_back(std::move(node));
            continue;
        }
        if (sol::optional<sol::table> params = (*spec)["params"]) node.values = readValues(*params);
        addTo(node.creation, node.values);
        if (node.type == "ShaderFxNode") {
            // Les programmes choisis dans les réglages généraux du preset l'emportent sur
            // ceux du nœud.
            for (const char* key : {"vert_shader", "frag_shader"})
                if (const std::string* text = textOf(defaults, key)) node.creation[key] = *text;
        }
        graph.nodes.push_back(std::move(node));
    }
    if (sol::optional<sol::table> links = built["links"]) {
        for (std::size_t i = 1; i <= links->size(); ++i) {
            sol::optional<sol::table> lk = (*links)[i];
            if (!lk) continue;
            const auto text = [&](const char* key, const char* other) { return lk->get_or(key, lk->get_or(other, std::string())); };
            PresetLink link{text("from", "src"), text("fromPort", "srcPort"), text("to", "dst"), text("toPort", "dstPort")};
            if (link.from.empty() || link.fromPort.empty() || link.to.empty() || link.toPort.empty()) continue;
            graph.links.push_back(std::move(link));
        }
    }
    graph.primary = built.get_or("primary", std::string());
    // Les réglages généraux du preset vont au nœud principal, sauf ceux qu'il fixe lui-même.
    if (sol::optional<sol::table> params = built["params"]) {
        const auto primary = std::find_if(graph.nodes.begin(), graph.nodes.end(),
                                          [&](const PresetNode& n) { return n.localName == graph.primary; });
        if (primary != graph.nodes.end())
            for (auto& v : readValues(*params)) {
                const bool fixed = std::any_of(primary->values.begin(), primary->values.end(),
                                               [&](const PresetValue& own) { return own.name == v.name; });
                if (!fixed && !primary->creation.contains(v.name)) primary->values.push_back(std::move(v));
            }
    }
    if (graph.nodes.empty()) {
        error = tr("no nodes");
        return false;
    }
    return true;
} catch (const std::exception& e) {      // une table qui se contient, une valeur illisible
    error = e.what();
    return false;
}

std::string fullName(const std::string& prefix, const std::string& localName) {
    if (localName == "time") return localName;      // l'horloge du projet, commune à tous
    return localName.empty() ? prefix : prefix + "_" + localName;
}

/// Premier préfixe dont aucun nom de nœud n'est déjà pris : `nom`, `nom_2`, `nom_3`…
std::string freePrefix(const Animator& animator, const std::string& name, const PresetGraph& graph) {
    std::string prefix = name;
    for (int i = 2;; ++i) {
        const bool taken = std::any_of(graph.nodes.begin(), graph.nodes.end(), [&](const PresetNode& n) {
            // Un nom qui ne dépend pas du préfixe ne dit rien de lui, et resterait pris sans fin.
            return n.localName != "time" && animator.getRegisteredNode(fullName(prefix, n.localName)) != nullptr;
        });
        if (!taken) return prefix;
        prefix = name + "_" + std::to_string(i);
    }
}

void setOwners(int id, const std::vector<std::string>& nodes, bool owned) {
    for (const auto& n : nodes) {
        if (owned) sOwners[n] = id;
        else {
            auto it = sOwners.find(n);
            if (it != sOwners.end() && it->second == id) sOwners.erase(it);
        }
    }
}

} // namespace

int PresetLoader::adopt(const std::string& presetName, const std::vector<std::string>& nodes) {
    const int id = reserve(presetName);
    auto& copy = sInstances[id];
    copy.state = State::Loaded;
    for (const auto& name : nodes)
        if (Animator::instance()->getRegisteredNode(name)) {
            copy.nodes.push_back(name);
            sOwners[name] = id;
        }
    return id;
}

int PresetLoader::reserve(const std::string& presetName, const std::string& object) {
    const int id = sNextId++;
    Instance inst;
    inst.id = id;
    inst.presetName = presetName;
    inst.object = object;
    sInstances[id] = std::move(inst);
    // Oublie les plus anciennes copies qui n'ont plus de nœud.
    for (auto it = sInstances.begin(); sInstances.size() > kMaxRemembered && it != sInstances.end();) {
        const bool used = it->second.state == State::Pending
            || std::any_of(sOwners.begin(), sOwners.end(), [&](const auto& o) { return o.second == it->first; });
        it = used ? std::next(it) : sInstances.erase(it);
    }
    return id;
}

bool PresetLoader::load(int id, sol::state& lua) {
    auto found = sInstances.find(id);
    auto* animator = Animator::instance();
    if (found == sInstances.end() || !animator) return false;
    Instance& inst = found->second;
    if (inst.state != State::Pending) return false;

    const auto fail = [&](const std::string& why) {
        inst.state = State::Failed;
        std::cerr << "[Preset] '" << inst.presetName << "' not loaded: " << why << std::endl;
        ToastSystem::instance().toast(trWith("Preset {}: {}", inst.presetName, why), ToastSeverity::Error, 8.0f);
        return false;
    };
    // Une scène gardée dans un fichier n'a pas de script : ses nœuds se posent tels qu'ils étaient.
    if (const auto file = ResourceEnumerator::presetFile(inst.presetName);
        file.ends_with(".bbfx-scene") && !PluginManager::instance().preset(inst.presetName)) {
        try {
            std::ifstream text(file, std::ios::binary);
            inst.primary = inst.prefix = addSceneFile(nlohmann::json::parse(text), lua, &inst.problems, &inst.nodes);
        } catch (const std::exception& e) {
            return fail(e.what());
        }
        setOwners(id, inst.nodes, true);
        inst.state = State::Loaded;
        return true;
    }
    PresetGraph graph;
    std::string error;
    if (!readPreset(lua, inst.presetName, graph, error)) return fail(error);

    // Un preset livré ou enregistré ici est déjà un programme de confiance. Celui d'un plugin, ou d'une scène écrite
    // en Lua, ne l'est pas : son code attend un accord.
    if (!PluginManager::instance().preset(inst.presetName) && !SceneCode::isWritten(ResourceEnumerator::presetFile(inst.presetName)))
        for (const auto& node : graph.nodes)
            for (const auto* from : {&node.state, &node.creation})
                if (from->is_object() && from->contains("source") && (*from)["source"].is_string())
                    KnownCode::instance().learn((*from)["source"].get<std::string>());

    // Un preset de plugin s'appelle « auteur.plugin.nom » : ses nœuds portent le nom seul. Ailleurs, un point fait partie du nom.
    const bool plugged = PluginManager::instance().preset(inst.presetName).has_value();
    inst.prefix = freePrefix(*animator, plugged ? inst.presetName.substr(inst.presetName.rfind('.') + 1) : inst.presetName, graph);
    auto compound = std::make_unique<CompoundCommand>(trWith("Preset '{}'", inst.prefix));
    const auto scene = std::find_if(graph.nodes.begin(), graph.nodes.end(), [](const PresetNode& n) { return n.type == "SceneNode"; });
    std::unique_ptr<Command> showsScene;
    if (scene != graph.nodes.end()) {
        auto [before, after] = showAddedScene([name = fullName(inst.prefix, scene->localName)] { return name; });
        compound->add(std::move(before));
        showsScene = std::move(after);
    }
        // Un preset qui apporte ses scènes dit où va chaque nœud ; les autres vont dans la scène à l'image.
    const bool ownScenes = std::any_of(graph.nodes.begin(), graph.nodes.end(), [](const PresetNode& n) { return n.type == "SceneNode"; });
    for (auto& n : graph.nodes) {
        const std::string name = fullName(inst.prefix, n.localName);
        inst.nodes.push_back(name);
        if (ownScenes && n.state.is_object()) n.state["scene"] = n.scene.empty() ? std::string() : fullName(inst.prefix, n.scene);
        // Le porteur d'un objet est un nœud de l'effet : son nom reçoit le même préfixe.
        const auto carried = [&](nlohmann::json& settings) {
            if (!settings.is_object()) return;
            const auto carrier = settings.find("parent_node");
            if (carrier == settings.end() || !carrier->is_string()) return;
            const auto wanted = carrier->get<std::string>();
            if (std::any_of(graph.nodes.begin(), graph.nodes.end(), [&](const PresetNode& one) { return one.localName == wanted; }))
                *carrier = fullName(inst.prefix, wanted);
        };
        carried(n.creation);
        if (n.state.is_object())
            for (const char* part : {"settings", "params"}) if (n.state.contains(part)) carried(n.state[part]);
        compound->add(std::make_unique<CreateNodeCommand>(n.type, name, lua,
            n.state.is_object() ? n.state : nlohmann::json{{"params", n.creation}}));
    }
    for (std::size_t i = 0; i < graph.nodes.size(); ++i) {
        if (graph.nodes[i].values.empty()) continue;
        const std::string name = inst.nodes[i];
        const PresetValues values = graph.nodes[i].values;
        compound->add(std::make_unique<LambdaCommand>(tr("Preset settings"),
            [id, name, values]() {
                auto* a = Animator::instance();
                auto* node = a ? a->getRegisteredNode(name) : nullptr;
                if (!node) return;
                const auto unknown = applyValues(*node, values);
                const auto inst = sInstances.find(id);
                if (inst == sInstances.end() || inst->second.state != State::Pending) return;
                for (const auto& setting : unknown)
                    inst->second.problems.push_back(trWith("node '{}' has no setting '{}'", name, setting));
            }, nullptr));
    }
    // Un lien peut partir de l'horloge de BBFx, qui n'appartient à aucun preset.
    const auto realName = [&](const std::string& localName) {
        const bool own = std::any_of(graph.nodes.begin(), graph.nodes.end(), [&](const PresetNode& n) { return n.localName == localName; });
        const auto* clock = RootTimeNode::instance();
        return !own && clock && localName == clock->getName() ? localName : fullName(inst.prefix, localName);
    };
    for (const auto& lk : graph.links)
        compound->add(std::make_unique<CreateLinkCommand>(realName(lk.from), lk.fromPort, realName(lk.to), lk.toPort));
    // Sans objet 3D à lui, un preset habille celui qu'on a choisi ou visé.
    bool waiting = false;
    if (std::none_of(graph.nodes.begin(), graph.nodes.end(), [](const PresetNode& n) { return n.type == "SceneObjectNode"; })) {
        const auto* object = animator->getRegisteredNode(inst.object);
        const bool worn = object && object->getTypeName() == "SceneObjectNode";
        static const std::set<std::string> garments = {"ColorShiftNode", "TextureNode", "MaterialNode", "ShaderFxNode", "PerlinFxNode",
                                                       "WaveVertexShader", "MaterialBridgeNode", "FacesNode"};
        for (const auto& n : graph.nodes) {
            const bool linked = std::any_of(graph.links.begin(), graph.links.end(),
                                            [&](const PresetLink& l) { return l.to == n.localName && l.toPort == "entity"; });
            if (!garments.count(n.type) || linked) continue;
            if (worn) compound->add(std::make_unique<CreateLinkCommand>(inst.object, "entity", fullName(inst.prefix, n.localName), "entity"));
            else waiting = true;
        }
    }
    const std::vector<std::string> nodes = inst.nodes;
    compound->add(std::make_unique<LambdaCommand>(tr("Preset copy"),
        [id, nodes]() { setOwners(id, nodes, true); },
        [id, nodes]() { setOwners(id, nodes, false); }));

    if (showsScene) compound->add(std::move(showsScene));       // une scène de la bibliothèque passe à l'image dès qu'elle est prête
    const auto before = CommandManager::instance().revision();
    CommandManager::instance().execute(std::move(compound));

    inst.primary = fullName(inst.prefix, graph.primary);
    if (!animator->getRegisteredNode(inst.primary)) inst.primary = inst.nodes.front();
    // Liens demandés que le graphe n'a pas.
    const auto links = animator->getLinks();
    for (const auto& lk : graph.links) {
        const std::string from = realName(lk.from), to = realName(lk.to);
        if (std::none_of(links.begin(), links.end(), [&](const auto& l) {
                return l.fromNode == from && l.fromPort == lk.fromPort && l.toNode == to && l.toPort == lk.toPort; }))
            inst.problems.push_back(trWith("link {}.{} -> {}.{} not created", from, lk.fromPort, to, lk.toPort));
    }
    std::vector<std::string> missing;
    for (const auto& n : inst.nodes)
        if (!animator->getRegisteredNode(n)) missing.push_back(n);
    inst.state = missing.size() == inst.nodes.size() ? State::Failed : State::Loaded;
    if (inst.state == State::Failed) CommandManager::instance().withdraw(before);       // rien n'est venu : rien à annuler
    for (const auto& n : missing) inst.problems.push_back(trWith("node '{}' not created", n));
    for (std::size_t i = 0; i < graph.nodes.size(); ++i) {
        const auto* node = graph.nodes[i].state.is_object() ? animator->getRegisteredNode(inst.nodes[i]) : nullptr;
        if (node && !node->getErrorText().empty()) inst.problems.push_back(trWith("node '{}': {}", inst.nodes[i], node->getErrorText()));
    }
    for (const auto& problem : inst.problems)
        std::cerr << "[Preset] '" << inst.prefix << "': " << problem << std::endl;
    if (!inst.problems.empty())
        ToastSystem::instance().toast(trWith("Preset {}: {}", inst.presetName, inst.problems.front()), ToastSeverity::Warning, 6.0f);
    if (waiting && inst.problems.empty())
        ToastSystem::instance().toast(trWith("Preset {} needs an object: link one to its 'entity' input", inst.presetName), ToastSeverity::Info, 6.0f);
    if (inst.state == State::Loaded)
        std::cout << "[Preset] '" << inst.presetName << "' loaded as '" << inst.prefix << "' ("
                  << inst.nodes.size() << " nodes, main one " << inst.primary << ")" << std::endl;
    return inst.state == State::Loaded;
}

const PresetLoader::Instance* PresetLoader::find(int id) {
    auto it = sInstances.find(id);
    return it != sInstances.end() ? &it->second : nullptr;
}

const PresetLoader::Instance* PresetLoader::ownerOf(const std::string& nodeName) {
    auto it = sOwners.find(nodeName);
    return it != sOwners.end() ? find(it->second) : nullptr;
}

namespace {

/// Nœuds d'une copie encore présents dans le graphe.
std::vector<std::string> presentNodes(int id) {
    std::vector<std::string> present;
    const auto* inst = PresetLoader::find(id);
    auto* animator = Animator::instance();
    if (!inst || !animator) return present;
    for (const auto& n : inst->nodes) {
        const auto owner = sOwners.find(n);
        if (owner != sOwners.end() && owner->second == id && animator->getRegisteredNode(n)) present.push_back(n);
    }

    // Les effets partent avant les objets qu'ils déforment : ils rendent leurs copies
    // de maillage tant que l'objet existe encore.
    std::stable_partition(present.begin(), present.end(), [&](const std::string& n) {
        return animator->getRegisteredNode(n)->getTypeName() != "SceneObjectNode";
    });
    return present;
}

} // namespace

std::unique_ptr<Command> PresetLoader::unloadCommand(int id, sol::state& lua) {
    const auto present = presentNodes(id);
    if (present.empty()) return nullptr;
    auto compound = std::make_unique<CompoundCommand>(trWith("Remove preset '{}'", find(id)->prefix));
    compound->add(std::make_unique<LambdaCommand>(tr("Preset copy"),
        [id, present]() { setOwners(id, present, false); },
        [id, present]() { setOwners(id, present, true); }));
    for (const auto& n : present) compound->add(std::make_unique<DeleteNodeCommand>(n, lua));
    return compound;
}

int PresetLoader::unload(int id, sol::state& lua) {
    const auto count = static_cast<int>(presentNodes(id).size());
    if (auto command = unloadCommand(id, lua)) CommandManager::instance().execute(std::move(command));
    return count;
}

void PresetLoader::cancel(int id) {
    auto it = sInstances.find(id);
    if (it != sInstances.end() && it->second.state == State::Pending) it->second.state = State::Failed;
}

void PresetLoader::renameNode(const std::string& from, const std::string& to) {
    const auto owner = sOwners.find(from);
    if (owner == sOwners.end()) return;
    auto& copy = sInstances[owner->second];
    std::replace(copy.nodes.begin(), copy.nodes.end(), from, to);
    if (copy.primary == from) copy.primary = to;
    sOwners[to] = owner->second;
    sOwners.erase(from);
}

void PresetLoader::clear() {
    sOwners.clear();
}

} // namespace bbfx
