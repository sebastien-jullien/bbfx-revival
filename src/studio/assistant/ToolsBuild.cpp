#include "Building.h"
#include "../LearnBindingManager.h"
#include "../NodeTypeRegistry.h"
#include "../PresetLoader.h"
#include "../ResourceEnumerator.h"
#include "../ShowCamera.h"
#include "../StudioApp.h"
#include "../ToastSystem.h"
#include "../commands/EditCommands.h"
#include "../commands/GraphCommands.h"
#include "../commands/LinkCommands.h"
#include "../commands/NodeCommands.h"
#include "../nodes/CameraNode.h"
#include "../nodes/ControlsNode.h"
#include "../nodes/PostProcessNode.h"
#include "../nodes/SceneNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../nodes/ShotNode.h"
#include "../project/NodeState.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"
#include "../../core/Stage.h"
#include "../../fx/Look.h"
#include "../../input/InputManager.h"
#include "../../light/FixtureLibrary.h"
#include "../../media/MeshImporter.h"
#include "../../midi/MidiLearnManager.h"

#include <OgreMaterialManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTextureManager.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace bbfx::assistant {

using nlohmann::json;
using Clock = std::chrono::steady_clock;

namespace {

Animator& graph() { return *Animator::instance(); }

} // namespace

std::string sceneOf(const AnimationNode& node) { return node.getStage() ? node.getStage()->getName() : std::string(); }

std::string shownScene() {
    const auto& shown = Stages::instance().getMix().to;
    return shown ? shown->getName() : std::string();
}

namespace {

/// « crystal (Objet 3D) » pour un nœud qui n'existe pas encore.
std::string shownNew(const std::string& name, const std::string& type) { return name + " (" + Language::instance().nodeName(type) + ")"; }

std::string cut(const std::string& text, std::size_t most = 90) {
    return text.size() <= most ? text : beginningOf(text, most) + "...";
}

/// Les réglages demandés ; aucun si l'appel n'en donne pas.
const json& valuesOf(const json& args) {
    static const json kNone = json::object();
    const auto at = args.find("values");
    return at == args.end() ? kNone : *at;
}

} // namespace

std::string readable(const json& value) {
    if (value.is_string()) return cut(value.get<std::string>());
    if (value.is_number()) return shortNumber(value.get<double>());
    if (value.is_boolean()) return value.get<bool>() ? tr("yes") : tr("no");
    std::string out;
    for (const auto& one : value) out += (out.empty() ? "" : ", ") + readable(one);
    return out;
}

Outcome checked(std::vector<std::string> names, Reply reply) {
    return Later([names = std::move(names), reply = std::move(reply), frames = 0]() mutable -> std::optional<Reply> {
        if (++frames < 4) return std::nullopt;
        for (const auto& name : names) {
            const auto* node = graph().getRegisteredNode(name);
            if (!node) continue;
            if (!node->getErrorText().empty()) addLine(reply.text, "WARNING: \"" + name + "\" is now in error: " + node->getErrorText());
            for (const auto& what : missingResources(*node)) addLine(reply.text, "WARNING: \"" + name + "\": " + what);
        }
        return reply;
    });
}

namespace {

// ── Valeurs ──

/// Une couleur « #ff8000 » devient [1, 0.5, 0], et un oui ou un non le nombre qu'attend une entrée.
json plainValue(const json& value) {
    if (value.is_boolean()) return value.get<bool>() ? 1 : 0;
    if (!value.is_string()) return value;
    const auto text = value.get<std::string>();
    if (text.size() != 7 || text[0] != '#' || text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return value;
    json out = json::array();
    for (std::size_t i = 1; i < 7; i += 2) out.push_back(static_cast<double>(std::stoi(text.substr(i, 2), nullptr, 16)) / 255.0);
    return out;
}

/// Refuse un nom que BBFx ne connaît pas, avec ceux qui lui ressemblent.
void checkResource(ParamType type, const std::string& value, const std::string& what) {
    if (value.empty()) return;
    const std::vector<std::string>* known = nullptr;
    switch (type) {
        case ParamType::MESH:
            if (MeshImporter::isModelFile(value)) return;       // un modèle de l'utilisateur, par son chemin
            known = &ResourceEnumerator::listMeshes();
            break;
        case ParamType::SHADER:     known = &ResourceEnumerator::listShaders(); break;
        case ParamType::PARTICLE:   known = &ResourceEnumerator::listParticleTemplates(); break;
        case ParamType::COMPOSITOR: known = &ResourceEnumerator::listCompositors(); break;
        case ParamType::TEXTURE:
            if (Ogre::TextureManager::getSingleton().resourceExists(value, Ogre::RGN_AUTODETECT)) return;
            known = &ResourceEnumerator::listTextures();
            break;
        case ParamType::MATERIAL:
            if (Ogre::MaterialManager::getSingleton().resourceExists(value, Ogre::RGN_AUTODETECT)) return;
            known = &ResourceEnumerator::listMaterials();
            break;
        default: return;
    }
    // Un shader complémentaire (« passthrough.vert ») sert sans être proposé.
    if (type == ParamType::SHADER && value.starts_with("passthrough.")) return;
    if (std::find(known->begin(), known->end(), value) == known->end()) throw std::invalid_argument(unknownName(what + ": nothing is called", value, *known));
}

/// Une fiche d'appareil et ses modes : leurs listes arrivent après le nœud, la bibliothèque répond tout de suite.
/// `all` : les réglages demandés ensemble, où la fiche a pu changer elle aussi.
void checkFixture(const AnimationNode& node, const std::string& setting, const std::string& value, const json& all, const std::string& what) {
    auto& library = light::FixtureLibrary::instance();
    const auto asked = all.find("profile");
    const auto id = setting == "profile" ? value : asked != all.end() && asked->is_string() ? asked->get<std::string>() : node.getParamSpec()->getParam("profile")->stringVal;
    const auto profile = library.get(id);
    if (setting == "profile") {
        if (!profile) throw std::invalid_argument(what + ": the library has no lamp \"" + value + "\". Search it with light_library, and use the exact id it gives.");
        return;
    }
    if (value.empty() || !profile) return;
    std::vector<std::string> modes;
    for (const auto& one : profile->modes) modes.push_back(one.name);
    if (std::find(modes.begin(), modes.end(), value) == modes.end()) throw std::invalid_argument(unknownName("\"" + id + "\" has no mode called", value, modes));
}

/// Un réglage avec cette valeur, prise parmi celles de `all`. Lève une exception qui dit ce qui est attendu.
ParamValueSnapshot withValue(const AnimationNode& node, const ParamDef& param, const json& value, const json& all, std::vector<std::string>& notes) {
    const auto what = node.getName() + "." + param.name;
    const auto refuse = [&](const std::string& expected) { throw std::invalid_argument(what + ": " + expected + " is expected, not " + value.dump()); };
    if (param.readOnly && !param.creationOnly) throw std::invalid_argument(what + " is only shown: it cannot be set.");
    auto wanted = ParamValueSnapshot::of(param);
    const auto range = [&](double given) {
        if (given < param.minVal || given > param.maxVal) notes.push_back(what + " is outside its usual range, " + shortNumber(param.minVal) + " to " + shortNumber(param.maxVal));
    };
    const auto parts = [&](float* out, std::size_t most) {
        if (!value.is_array() || value.size() < 3 || value.size() > most || !std::all_of(value.begin(), value.end(), [](const json& one) { return one.is_number(); })) refuse("a list of 3 numbers");
        for (std::size_t i = 0; i < value.size(); ++i) out[i] = value[i].get<float>();
    };
    switch (param.type) {
        case ParamType::FLOAT:
            if (!value.is_number()) refuse("a number");
            wanted.f = value.get<float>();
            range(value.get<double>());
            break;
        case ParamType::INT:
            if (!value.is_number()) refuse("a whole number");
            wanted.i = static_cast<int>(std::lround(value.get<double>()));
            range(value.get<double>());
            break;
        case ParamType::BOOL:
            if (!value.is_number()) refuse("true or false");
            wanted.b = value.get<double>() >= 0.5;
            break;
        case ParamType::COLOR: parts(wanted.col, 4); break;
        case ParamType::VEC3:  parts(wanted.v3, 3); break;
        case ParamType::ENUM: {
            if (value.is_number() && value.get<double>() >= 0.0 && value.get<double>() < static_cast<double>(param.choices.size())) {
                wanted.s = param.choices[static_cast<std::size_t>(value.get<double>())];
                break;
            }
            if (!value.is_string()) refuse("one of " + joined(param.choices));
            wanted.s = value.get<std::string>();
            if (param.open) {
                if (node.getTypeName() == "FixtureNode") checkFixture(node, param.name, wanted.s, all, what);
                break;
            }
            if (std::find(param.choices.begin(), param.choices.end(), wanted.s) == param.choices.end()) throw std::invalid_argument(unknownName(what + " has no choice called", wanted.s, param.choices));
            break;
        }
        default:
            if (!value.is_string()) refuse("a text");
            wanted.s = value.get<std::string>();
            checkResource(param.type, wanted.s, what);
            // Choisir un boîtier est le geste d'une personne : ses lampes s'allumeraient.
            if (!wanted.s.empty() && (param.name == "dest_ip" || (param.name == "target_ip" && node.getTypeName() == "ArtnetVideoMapperNode")))
                throw std::invalid_argument(what + ": only the user types the address of a box. Leave it empty: the node then plays a universe of the project, and the user says where it goes in the panel Lights, tab Boxes.");
            break;
    }
    return wanted;
}

/// Ce que ce nœud propose à `set`.
std::vector<std::string> settable(const AnimationNode& node) {
    std::set<std::string> names;
    if (const auto* spec = node.getParamSpec())
        for (const auto& param : spec->getParams())
            if ((!param.readOnly || param.creationOnly) && !param.hidden) names.insert(param.name);
    for (const auto& [name, port] : node.getInputs())
        if (!port->isLinkOnly()) names.insert(name);
    return {names.begin(), names.end()};
}

/// Un changement de valeurs, prêt à être fait d'un seul geste.
struct Edit {
    std::unique_ptr<CompoundCommand> steps;
    json rebuilt = json::object();          ///< réglages choisis à la création : le nœud est refait
    std::vector<std::string> notes;
};

void addValue(Edit& edit, AnimationNode& node, const std::string& name, const json& given, const json& all) {
    const auto value = plainValue(given);
    const auto number = [&](const std::string& port, const json& one) {
        if (!one.is_number()) throw std::invalid_argument(node.getName() + "." + port + ": a number is expected, not " + given.dump());
        auto* input = node.getInputs().at(port);
        if (input->isLinkOnly()) throw std::invalid_argument(node.getName() + "." + port + " only takes a link: use link.");
        if (!graph().getSourcePorts(input).empty()) edit.notes.push_back(node.getName() + "." + port + " is driven by a link: the link keeps the last word until it is removed with unlink");
        if (const auto range = node.knownRange(port); range && (one.get<float>() < range->first || one.get<float>() > range->second))
            edit.notes.push_back(node.getName() + "." + port + " is outside its usual range, " + shortNumber(range->first) + " to " + shortNumber(range->second));
        edit.steps->add(std::make_unique<EditPortValueCommand>(node.getName(), port, input->getValue(), one.get<float>()));
    };
    if (name == "enabled") {
        if (!value.is_number()) throw std::invalid_argument(node.getName() + ".enabled: 0 or 1 is expected.");
        if (!graph().getSourcePorts(node.getInputs().at("enabled")).empty()) edit.notes.push_back(node.getName() + ".enabled is driven by a link, which keeps the last word");
        edit.steps->add(std::make_unique<SetEnabledCommand>(node.getName(), node.isEnabled(), value.get<double>() >= 0.5));
        return;
    }
    if (const auto* param = node.getParamSpec() ? node.getParamSpec()->getParam(name) : nullptr) {
        const auto wanted = withValue(node, *param, value, all, edit.notes);
        if (param->creationOnly) {
            edit.rebuilt[name] = value;
            return;
        }
        if (const auto input = node.getInputs().find(name); input != node.getInputs().end() && !graph().getSourcePorts(input->second).empty())
            edit.notes.push_back(node.getName() + "." + name + " is driven by a link: the link keeps the last word until it is removed with unlink");
        edit.steps->add(std::make_unique<EditParamCommand>(node.getName(), name, ParamValueSnapshot::of(*param), wanted));
        return;
    }
    if (node.getInputs().contains(name)) return number(name, value);
    for (const char* parts : {"xyz", "rgb"})
        if (node.getInputs().contains(name + '.' + parts[0])) {
            if (!value.is_array() || value.size() != 3) throw std::invalid_argument(node.getName() + "." + name + ": a list of 3 numbers is expected, not " + given.dump());
            for (int i = 0; i < 3; ++i) number(name + '.' + parts[i], value[static_cast<std::size_t>(i)]);
            return;
        }
    throw std::invalid_argument(unknownName("\"" + node.getName() + "\" (" + node.getTypeName() + ") has no input or setting called", name, settable(node)));
}

} // namespace

Outcome applyValues(const Desk& desk, AnimationNode& node, const json& values, const std::string& title, Reply reply) {
    if (values.empty()) throw std::invalid_argument("values is empty: nothing to change.");
    Edit edit{std::make_unique<CompoundCommand>(title), json::object(), {}};
    for (const auto& [name, value] : values.items()) addValue(edit, node, name, value, values);
    const auto name = node.getName();
    if (!edit.steps->empty()) CommandManager::instance().execute(std::move(edit.steps));
    if (!edit.rebuilt.empty())
        CommandManager::instance().execute(std::make_unique<RebuildNodesCommand>(title, std::set<std::string>{name}, [wanted = edit.rebuilt](json& all) {
            for (auto& one : all["nodes"])
                for (const auto& [setting, value] : wanted.items()) one["params"][setting] = value;
        }, desk.lua));
    for (const auto& note : edit.notes) addLine(reply.text, "Note: " + note + ".");
    return checked({name}, std::move(reply));
}

namespace {

// ── Liens ──

void checkLink(const PortRef& from, const PortRef& to) {
    const auto& source = *graph().getRegisteredNode(from.node);
    const auto& target = *graph().getRegisteredNode(to.node);
    const auto place = from.label() + " -> " + to.label();
    if (from.node == to.node) throw std::invalid_argument(place + ": a node cannot be linked to itself.");
    const bool reference = target.getInputs().at(to.port)->isLinkOnly();
    if (from.port == "entity" && !reference) throw std::invalid_argument(place + ": \"entity\" gives a 3D object, not a value; link it to an \"entity\" input.");
    if (to.port == "entity" && from.port != "entity") throw std::invalid_argument(place + ": this input takes a 3D object: link the \"entity\" output of a SceneObjectNode to it.");
    if (from.port == "entity" && to.port == "entity" && !canShareEntity(source, target))
        throw std::invalid_argument(place + ": the two nodes are not in the same scene (" + (sceneOf(source).empty() ? "common stage" : sceneOf(source)) + ", " + (sceneOf(target).empty() ? "common stage" : sceneOf(target)) +
                                    "): a 3D object cannot go from one to the other.");
}

/// Ce que ce lien va remplacer, dit en clair.
void noteReplaced(const PortRef& from, const PortRef& to, std::vector<std::string>& notes) {
    auto* input = findInput(to);
    if (!input || to.port == "entity" || input->isMultiLink()) return;
    for (const auto& link : graph().getLinks())
        if (link.toNode == to.node && link.toPort == to.port && (link.fromNode != from.node || link.fromPort != from.port))
            notes.push_back(to.label() + " was driven by " + link.fromNode + "." + link.fromPort + ": the new link takes its place");
}

bool isLinked(const PortRef& from, const PortRef& to) {
    const auto links = graph().getLinks();
    return std::any_of(links.begin(), links.end(), [&](const auto& l) { return l.fromNode == from.node && l.fromPort == from.port && l.toNode == to.node && l.toPort == to.port; });
}

} // namespace

// ── Un geste entier, ou rien ──

Builder::Builder(sol::state& lua, const std::string& title) : mLua(lua), mSteps(std::make_unique<CompoundCommand>(title)) {}

Builder::~Builder() {
    if (mSteps) mSteps->undo();
}

std::string Builder::node(const std::string& type, const std::string& name, const json& values, const std::string& scene) {
    json settings = json::object();
    for (const auto& [setting, value] : values.items())
        if (setting != "enabled") settings[setting] = plainValue(value);
    auto command = addNode(type, name, mLua, json{{"settings", settings}, {"scene", scene}});
    command->execute();
    const bool created = command->created();
    const auto got = command->nodeName();
    mSteps->add(std::move(command));
    if (!created) throw std::invalid_argument("\"" + name + "\" (" + type + ") could not be created; the Console says why.");
    mNames.push_back(got);
    auto& node = *graph().getRegisteredNode(got);
    for (const auto& [setting, value] : settings.items()) check(node, setting, value, settings);
    if (values.contains("enabled")) {
        const auto on = plainValue(values["enabled"]);
        run(std::make_unique<SetEnabledCommand>(got, node.isEnabled(), !on.is_number() || on.get<double>() >= 0.5));
    }
    return got;
}

void Builder::link(const PortRef& from, const PortRef& to) {
    checkLink(from, to);
    noteReplaced(from, to, mNotes);
    run(std::make_unique<CreateLinkCommand>(from.node, from.port, to.node, to.port));
}

void Builder::run(std::unique_ptr<Command> command) {
    command->execute();
    mSteps->add(std::move(command));
}

void Builder::keep() { CommandManager::instance().keep(std::move(mSteps)); }

void Builder::check(AnimationNode& node, const std::string& setting, const json& value, const json& all) {
    if (const auto* param = node.getParamSpec() ? node.getParamSpec()->getParam(setting) : nullptr) {
        withValue(node, *param, value, all, mNotes);
        return;
    }
    const auto& inputs = node.getInputs();
    const bool parts = inputs.contains(setting + ".x") || inputs.contains(setting + ".r");
    if (!inputs.contains(setting) && !parts) throw std::invalid_argument(unknownName("\"" + node.getName() + "\" (" + node.getTypeName() + ") has no input or setting called", setting, settable(node)));
    if (parts ? !value.is_array() || value.size() != 3 : !value.is_number())
        throw std::invalid_argument(node.getName() + "." + setting + ": " + (parts ? "a list of 3 numbers" : "a number") + " is expected, not " + value.dump());
}

namespace {

// ── Construire ──

Outcome build(const Desk& desk, const json& args) {
    const auto& nodes = args.at("nodes");
    const auto links = args.value("links", json::array());
    if (nodes.empty() && links.empty()) throw std::invalid_argument("nothing to build: nodes and links are empty.");
    const auto& registry = NodeTypeRegistry::instance();
    std::set<std::string> names, newScenes;
    std::vector<const json*> order;
    for (const auto& one : nodes) {
        const std::string name = one.at("name"), type = one.at("type");
        if (name.empty() || Animator::isInternal(name)) throw std::invalid_argument("\"" + name + "\" is not a possible name.");
        if (!registry.getType(type)) throw std::invalid_argument(unknownName("No node type is called", type, registry.getTypeNames()));
        if (type == "RootTimeNode") throw std::invalid_argument("The clock exists already: link from \"" + RootTimeNode::instance()->getName() + "\".");
        if (graph().getRegisteredNode(name)) throw std::invalid_argument("A node is already called \"" + name + "\": choose another name, or change that node with set.");
        if (!names.insert(name).second) throw std::invalid_argument("Two of the nodes are called \"" + name + "\".");
        if (type == "SceneNode") newScenes.insert(name), order.push_back(&one);
    }
    for (const auto& one : nodes)
        if (one.at("type") != "SceneNode") order.push_back(&one);           // une scène existe avant ses nœuds
    const auto scene = args.value("scene", shownScene());
    if (!scene.empty() && !SceneNode::find(scene) && !newScenes.contains(scene)) {
        std::vector<std::string> known;
        for (const auto& name : graph().getVisibleNodeNames())
            if (SceneNode::find(name)) known.push_back(name);
        throw std::invalid_argument(unknownName("No scene is called", scene, known));
    }
    Builder builder(desk.lua, trCounted(static_cast<long long>(nodes.size()), "Create %d node", "Create %d nodes"));
    for (const auto* one : order) {
        const std::string name = one->at("name");
        const auto got = builder.node(one->at("type"), name, one->value("values", json::object()), newScenes.contains(name) ? std::string() : scene);
        if (got != name) throw std::invalid_argument("\"" + name + "\" is already taken; \"" + got + "\" is free.");
    }
    for (const auto& one : links) builder.link(outputNamed(one.at("from")), inputNamed(one.at("to")));
    builder.keep();
    std::string text = std::format("Created {} nodes and {} links{}: {}.", nodes.size(), links.size(), scene.empty() ? " on the common stage" : " in scene \"" + scene + "\"", joined(builder.names()));
    for (const auto& note : builder.notes()) addLine(text, "\nNote: " + note + ".");
    return checked(builder.names(), Reply::done(text, nodes.empty() ? trCounted(static_cast<long long>(links.size()), "made %d link", "made %d links")
                                                                    : trCounted(static_cast<long long>(nodes.size()), "created %d node", "created %d nodes")));
}

Told tellBuild(const Desk&, const json& args) {
    const auto count = static_cast<long long>(args.at("nodes").size()), made = static_cast<long long>(args.value("links", json::array()).size());
    Told told{count ? trCounted(count, "Create %d node", "Create %d nodes") : trCounted(made, "Make %d link", "Make %d links"), {}};
    for (const auto& one : args.at("nodes")) told.lines.push_back(shownNew(one.value("name", ""), one.value("type", "")));
    if (count && made) told.lines.push_back(trCounted(made, "%d link", "%d links"));
    return told;
}

Outcome set(const Desk& desk, const json& args) {
    auto& node = nodeNamed(args.at("node"));
    const auto& values = args.at("values");
    std::vector<std::string> names;
    for (const auto& [name, value] : values.items()) names.push_back(name);
    return applyValues(desk, node, values, trWith("Set {}", node.getName()), Reply::done("Done: " + node.getName() + ", " + joined(names) + ".", trWith("set {}", shownNode(node))));
}

Told tellSet(const Desk&, const json& args) {
    const auto& node = nodeNamed(args.at("node"));
    Told told{trWith("Set {}", shownNode(node)), {}};
    for (const auto& [name, value] : args.at("values").items()) told.lines.push_back(Language::instance().portName(node.getTypeName(), name) + ": " + readable(value));
    return told;
}

Outcome link(const Desk& desk, const json& args) {
    const auto& links = args.at("links");
    Builder builder(desk.lua, trCounted(static_cast<long long>(links.size()), "Make %d link", "Make %d links"));
    std::vector<std::string> touched, already;
    int made = 0;
    for (const auto& one : links) {
        const auto from = outputNamed(one.at("from")), to = inputNamed(one.at("to"));
        if (isLinked(from, to)) {
            already.push_back(from.label() + " -> " + to.label());
            continue;
        }
        builder.link(from, to);
        touched.push_back(to.node);
        ++made;
    }
    if (!made) return Reply::done("Nothing to do: already linked.");
    builder.keep();
    std::string text = std::format("Made {} links.", made);
    if (!already.empty()) addLine(text, " Already there: " + joined(already) + ".");
    for (const auto& note : builder.notes()) addLine(text, "\nNote: " + note + ".");
    return checked(touched, Reply::done(text, trCounted(made, "made %d link", "made %d links")));
}

Told tellLinks(const json& args, const char* one, const char* many) {
    Told told{trCounted(static_cast<long long>(args.at("links").size()), one, many), {}};
    for (const auto& link : args.at("links")) told.lines.push_back(link.value("from", "") + " -> " + link.value("to", ""));
    return told;
}

Outcome unlink(const Desk&, const json& args) {
    const auto& links = args.at("links");
    auto steps = std::make_unique<CompoundCommand>(trCounted(static_cast<long long>(links.size()), "Remove %d link", "Remove %d links"));
    for (const auto& one : links) {
        const auto from = outputNamed(one.at("from")), to = inputNamed(one.at("to"));
        if (!isLinked(from, to)) {
            std::vector<std::string> sources;
            for (const auto& l : graph().getLinks())
                if (l.toNode == to.node && l.toPort == to.port) sources.push_back(l.fromNode + "." + l.fromPort);
            throw std::invalid_argument("No link goes from " + from.label() + " to " + to.label() + (sources.empty() ? ": this input has no link." : ": it is driven by " + joined(sources) + "."));
        }
        steps->add(std::make_unique<DeleteLinkCommand>(from.node, from.port, to.node, to.port));
    }
    CommandManager::instance().execute(std::move(steps));
    return Reply::done(std::format("Removed {} links.", links.size()), trCounted(static_cast<long long>(links.size()), "removed %d link", "removed %d links"));
}

Outcome remove(const Desk& desk, const json& args) {
    const auto names = args.at("nodes").get<std::vector<std::string>>();
    for (const auto& name : names)
        if (nodeNamed(name).getTypeName() == "RootTimeNode") throw std::invalid_argument("\"" + name + "\" is the clock of the project: it stays.");
    const auto all = withSceneMembers(names);
    deleteNodes(names, desk.lua);
    std::string text = std::format("Removed {} nodes: {}.", all.size(), joined(all));
    if (all.size() > names.size()) text += " A scene goes with its nodes.";
    return Reply::done(text, trCounted(static_cast<long long>(all.size()), "removed %d node", "removed %d nodes"));
}

Told tellRemove(const Desk&, const json& args) {
    const auto names = args.at("nodes").get<std::vector<std::string>>();
    for (const auto& name : names) nodeNamed(name);
    const auto all = withSceneMembers(names);
    Told told{trCounted(static_cast<long long>(all.size()), "Remove %d node", "Remove %d nodes"), {}};
    for (const auto& name : all) told.lines.push_back(shownNode(*graph().getRegisteredNode(name)));
    return told;
}

Outcome rename(const Desk&, const json& args) {
    const std::string from = args.at("node"), to = args.at("name");
    if (nodeNamed(from).getTypeName() == "RootTimeNode") throw std::invalid_argument("\"" + from + "\" is the clock of the project: it keeps its name.");
    if (to.empty() || Animator::isInternal(to)) throw std::invalid_argument("\"" + to + "\" is not a possible name.");
    if (graph().getRegisteredNode(to)) throw std::invalid_argument("A node is already called \"" + to + "\".");
    CommandManager::instance().execute(std::make_unique<RenameNodeCommand>(from, to));
    return Reply::done("\"" + from + "\" is now called \"" + to + "\"; its links follow.", trWith("renamed {} to {}", from, to));
}

Told tellRename(const Desk&, const json& args) { return {trWith("Rename {} to {}", args.value("node", ""), args.value("name", "")), {}}; }

// ── Contenus ──

Outcome addContent(const Desk& desk, const json& args) {
    const std::string kind = args.at("kind"), name = args.at("name");
    auto object = args.value("object", std::string());
    if (!object.empty() && nodeNamed(object).getTypeName() != "SceneObjectNode") {
        std::vector<std::string> objects;
        for (const auto* one : graph().nodesOf<SceneObjectNode>()) objects.push_back(one->getName());
        throw std::invalid_argument(unknownName("No 3D object is called", object, objects));
    }
    if (kind == "effect" || kind == "scene") {
        const auto known = ResourceEnumerator::listPresets();
        if (std::find(known.begin(), known.end(), name) == known.end()) throw std::invalid_argument(unknownName(kind == "effect" ? "No effect is called" : "No scene is called", name, known));
        if (object.empty()) object = desk.app.chosenObject();
        const int id = PresetLoader::reserve(name, object);
        const bool loaded = PresetLoader::load(id, desk.lua);
        const auto* made = PresetLoader::find(id);
        if (!loaded || !made) return Reply::refused("invalid", "\"" + name + "\" could not be added; the Console says why.");
        std::string text = std::format("Added \"{}\": {} nodes, {}.", name, made->nodes.size(), joined(made->nodes));
        if (!made->primary.empty()) text += " The main one is \"" + made->primary + "\".";
        // Ses commandes, avec le nom que montre l'écran : c'est d'elles que la réponse parlera.
        if (const auto* controls = dynamic_cast<const ControlsNode*>(graph().getRegisteredNode(made->primary))) {
            std::vector<std::string> knobs;
            for (const auto& knob : controls->getKnobs()) {
                const auto shown = Language::instance().portName(controls->getTypeName(), knob.id);
                knobs.push_back(shown == knob.id ? knob.id : knob.id + " (\"" + shown + "\" on screen)");
            }
            text += " Its commands: " + joined(knobs) + ".";
        }
        for (const auto& problem : made->problems) addLine(text, "\nWARNING: " + problem);
        return checked(made->nodes, Reply::done(text, trWith("added {}", name)));
    }
    static const std::map<std::string, std::pair<const char*, ParamType>> kTypes = {{"model", {"SceneObjectNode", ParamType::MESH}}, {"shader", {"ShaderFxNode", ParamType::SHADER}},
        {"material", {"MaterialNode", ParamType::MATERIAL}}, {"texture", {"TextureNode", ParamType::TEXTURE}}, {"video", {"TheoraClipNode", ParamType::STRING}}};
    const auto& [type, resource] = kTypes.at(kind);
    if (kind == "model") object.clear();
    else if (object.empty()) object = desk.app.chosenObject();
    if (object.empty() && (kind == "shader" || kind == "material" || kind == "texture")) throw std::invalid_argument("A " + kind + " needs an object to dress: give the name of a SceneObjectNode in \"object\".");
    checkResource(resource, name, kind);
    std::error_code ec;
    if (kind == "video" && !std::filesystem::exists(name, ec)) throw std::invalid_argument("There is no video \"" + name + "\": use the exact name given by find_content.");
    const auto made = desk.app.addContentNow(type, name, object);
    if (made.empty()) return Reply::refused("invalid", "\"" + name + "\" could not be added; the Console says why.");
    return checked({made}, Reply::done("Added \"" + made + "\" (" + type + ")" + (object.empty() ? "." : ", linked to \"" + object + "\"."), trWith("added {}", name)));
}

Told tellAddContent(const Desk&, const json& args) { return {trWith("Add {}", args.value("name", "")), args.contains("object") ? std::vector<std::string>{trWith("On {}", args.value("object", ""))} : std::vector<std::string>{}}; }

// ── Réagir ──

/// Une sortie qui donne de 0 à 1 : un coup, un niveau, un mouvement.
PortRef signalFor(Builder& builder, const std::string& to, const json& args, const std::string& stem, const std::string& scene) {
    static const std::map<std::string, std::pair<const char*, const char*>> kHeard = {{"kick", {"kick", "kick_fall"}}, {"snare", {"snare", "snare_fall"}}, {"hat", {"hat", "hat_fall"}},
                                                                                     {"bass", {"low", nullptr}}, {"mid", {"mid", nullptr}}, {"treble", {"high", nullptr}}, {"level", {"energy", nullptr}}};
    if (const auto heard = kHeard.find(to); heard != kHeard.end()) {
        const auto& [output, fall] = heard->second;
        const bool asked = fall && args.contains("fall");
        // Un nœud Music du décor commun, ou de la même scène, est calculé en même temps que la cible.
        for (const auto& name : graph().getVisibleNodeNames()) {
            const auto* node = graph().getRegisteredNode(name);
            if (node->getTypeName() != "MusicNode" || !node->isEnabled() || (!sceneOf(*node).empty() && sceneOf(*node) != scene)) continue;
            if (!asked || std::abs(node->getParamSpec()->getParam(fall)->floatVal - args["fall"].get<float>()) < 0.005f) return {name, output};
        }
        json values = json::object();
        if (asked) values[fall] = std::min(args["fall"].get<double>(), 2.0);
        return {builder.node("MusicNode", graph().uniqueNodeName("music"), values, {}), output};
    }
    const double beats = args.value("beats", 4.0);
    const auto name = graph().uniqueNodeName(stem + "_" + to);
    if (to == "beat" || to == "bar") {
        json values = {{"subdivision", to}};
        if (to == "beat") values["attack"] = 0.005, values["decay"] = std::min(args.value("fall", 0.2), 2.0);
        return {builder.node("BeatTriggerNode", name, values, scene), to == "beat" ? "envelope" : "phase"};
    }
    if (to == "chance") {
        // Le bruit donne de -1 à 1 ; le nœud qui suit le ramène de 0 à 1.
        const auto noise = builder.node("MathNode", name, {{"operation", "noise"}, {"b", 1.0 / beats}}, scene);
        builder.link({RootTimeNode::instance()->getName(), "beat"}, {noise, "a"});
        const auto level = builder.node("MapperNode", graph().uniqueNodeName(stem + "_level"), {{"in_min", -1.0}, {"in_max", 1.0}}, scene);
        builder.link({noise, "out"}, {level, "in"});
        return {level, "out"};
    }
    static const std::map<std::string, std::pair<int, double>> kWaves = {{"sine", {0, -0.25}}, {"triangle", {1, 0.0}}, {"ramp", {3, 0.0}}};
    const auto [wave, phase] = kWaves.at(to);
    return {builder.node("LFONode", name, {{"beat_sync", 1}, {"frequency", 1.0 / beats}, {"amplitude", 0.5}, {"offset", 0.5}, {"waveform", wave}, {"phase", phase}}, scene), "out"};
}

Outcome react(const Desk& desk, const json& args) {
    const std::string place = args.at("input"), to = args.at("to");
    const auto inputs = inputsNamed(place);
    const double amount = args.at("amount");
    const auto& node = *graph().getRegisteredNode(inputs.front().node);
    if (node.getInputs().at(inputs.front().port)->isLinkOnly()) throw std::invalid_argument(place + " only takes a link to another node: it has no value to move.");
    if (amount == 0.0) throw std::invalid_argument("amount is 0: nothing would move.");
    const auto scene = sceneOf(node);
    auto stem = place;
    std::replace_if(stem.begin(), stem.end(), [](char c) { return c == '.' || c == ' '; }, '_');
    Builder builder(desk.lua, trWith("Make {} react", place));
    const auto signal = signalFor(builder, to, args, stem, scene);
    std::map<double, std::string> drives;           // un seul calcul pour les axes partis de la même valeur
    std::string text;
    for (const auto& input : inputs) {
        auto* port = node.getInputs().at(input.port);
        const bool led = !graph().getSourcePorts(port).empty();
        const double base = led ? 0.0 : static_cast<double>(port->getValue());
        auto& drive = drives[base];
        if (drive.empty()) {
            drive = builder.node("MapperNode", graph().uniqueNodeName(stem + "_drive"), {{"in_min", 0.0}, {"in_max", 1.0}, {"out_min", base}, {"out_max", base + amount}}, scene);
            builder.link(signal, {drive, "in"});
        }
        if (!led) {
            builder.link({drive, "out"}, input);
            addLine(text, input.label() + " now goes from " + shortNumber(base) + " to " + shortNumber(base + amount) + " with " + to + ".");
            continue;
        }
        // Quelque chose conduit déjà cette entrée : le mouvement s'y ajoute.
        PortRef before;
        for (const auto& link : graph().getLinks())
            if (link.toNode == input.node && link.toPort == input.port) before = {link.fromNode, link.fromPort};
        const auto sum = builder.node("MixerNode", graph().uniqueNodeName(stem + "_sum"), {{"mode", "sum"}}, scene);
        builder.run(std::make_unique<CreateLinkCommand>(before.node, before.port, sum, "in_1"));
        builder.link({drive, "out"}, {sum, "in_2"});
        builder.run(std::make_unique<CreateLinkCommand>(sum, "out", input.node, input.port));
        addLine(text, input.label() + " was driven by " + before.label() + ": " + shortNumber(amount) + " is now added to it with " + to + ".");
    }
    std::vector<std::string> strengths;
    for (const auto& [base, drive] : drives) strengths.push_back('"' + drive + '"');
    builder.keep();
    addLine(text, " Nodes added: " + joined(builder.names()) + ". To change the strength, set out_max of " + joined(strengths) + ".");
    if (graph().getRegisteredNode(signal.node)->getTypeName() == "MusicNode") addLine(text, "It moves while the track plays, or with what the microphone hears.");
    return checked(builder.names(), Reply::done(text, trWith("made {} react", place)));
}

Told tellReact(const Desk&, const json& args) {
    const std::string place = args.at("input");
    inputsNamed(place);                 // un nom faux se dit avant toute question
    return {trWith("Make {} react", place), {args.value("to", "")}};
}

// ── Rendu final ──

Outcome look(const Desk& desk, const json& args) {
    auto& engine = *desk.app.getEngine();
    const auto values = args.value("values", json::object());
    const bool changes = args.contains("mood") || !values.empty();
    bool hdr = engine.isHdr();
    Look wanted = engine.getLook();
    if (values.contains("hdr")) hdr = plainValue(values["hdr"]).get<double>() >= 0.5;
    if (!hdr && (!changes || args.contains("mood") || values.size() > values.count("hdr")))
        return changes ? Reply::refused("invalid", "This project has the classic picture of BBFx 3.5, which has no such settings. {\"hdr\": 1} in values switches it to high dynamic range: ask the user first, the picture will change.")
                       : Reply::done("This project has the classic picture of BBFx 3.5: no mood, glow or exposure to set. {\"hdr\": 1} in values switches it to high dynamic range.");
    if (args.contains("mood")) {
        const std::string mood = args["mood"];
        const auto& all = moods();
        const auto it = std::find_if(all.begin(), all.end(), [&](const Mood& one) { return mood == one.id || mood == one.label || mood == tr(one.label); });
        if (it == all.end()) {
            std::vector<std::string> names;
            for (const auto& one : all) names.push_back(one.id);
            throw std::invalid_argument(unknownName("No mood is called", mood, names));
        }
        wanted.values["mood"] = static_cast<float>(it - all.begin());
    }
    std::vector<std::string> done;
    for (const auto& [name, given] : values.items()) {
        if (name == "hdr") continue;
        if (name == "table") {
            if (!given.is_string()) throw std::invalid_argument("table: the name of a .cube or .png file is expected.");
            const std::string table = given;                    // vide : plus de table
            if (auto& groups = Ogre::ResourceGroupManager::getSingleton(); !table.empty() && !groups.resourceExistsInAnyGroup(table)) {
                std::vector<std::string> known;
                for (const auto& group : groups.getResourceGroups()) {
                    const auto files = groups.findResourceNames(group, "*.cube");
                    known.insert(known.end(), files->begin(), files->end());
                }
                throw std::invalid_argument(unknownName("No colour table is called", table, known));
            }
            wanted.table = table;
            continue;
        }
        const auto* setting = findLookSetting(name);
        if (!setting) {
            std::vector<std::string> names;
            for (const auto& one : lookSettings()) names.push_back(one.name);
            throw std::invalid_argument(unknownName("The look has no setting called", name, names));
        }
        const auto value = plainValue(given);
        if (!value.is_number()) throw std::invalid_argument(name + ": a number is expected.");
        if (value.get<float>() < setting->low || value.get<float>() > setting->high)
            throw std::invalid_argument(name + ": " + value.dump() + " is out of range, " + shortNumber(setting->low) + " to " + shortNumber(setting->high) + ".");
        wanted.values[name] = value;
    }
    std::string text;
    if (changes) {
        const auto put = [&engine](bool on, Look values_) { return [&engine, on, kept = std::move(values_)] { engine.setHdr(on); engine.getLook() = kept; }; };
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Adjust the look"), put(hdr, wanted), put(engine.isHdr(), engine.getLook())));
        addLine(text, "Done.");
    }
    // Une scène peut avoir son propre rendu, qui remplace celui du projet.
    for (const auto* node : graph().nodesOf<PostProcessNode>())
        if (node->isEnabled() && node->getParamSpec()->getParam("compositor")->stringVal == "Look" && sceneOf(*node) == shownScene() && !shownScene().empty())
            addLine(text, "Note: the scene on screen has its own look, the node \"" + node->getName() + "\", used instead of this one: change it with set.");
    addLine(text, "The look now: mood \"" + std::string(moodAt(wanted.get("mood")).id) + "\"" + (wanted.table.empty() ? "" : ", colour table \"" + wanted.table + "\""));
    for (const auto& setting : lookSettings())
        if (std::string(setting.name) != "mood")
            addLine(text, std::string("- ") + setting.name + " = " + shortNumber(wanted.get(setting.name)) + " [" + shortNumber(setting.low) + " to " + shortNumber(setting.high) + "]: " + setting.tip);
    return Reply::done(text, changes ? tr("adjusted the look") : "");
}

Told tellLook(const Desk&, const json& args) {
    Told told;
    if (args.contains("mood")) told.lines.push_back(std::string(tr("Mood")) + ": " + args.value("mood", ""));
    for (const auto& [name, value] : valuesOf(args).items()) {
        const auto* setting = findLookSetting(name);
        told.lines.push_back((setting ? std::string(tr(setting->label)) : name) + ": " + readable(value));
    }
    if (!told.lines.empty()) told.title = tr("Adjust the look");
    return told;
}

// ── Effets d'image ──

std::string effectOf(const AnimationNode& node) { return node.getParamSpec()->getParam("compositor")->stringVal; }

Outcome imageEffects(const Desk& desk, const json& args) {
    const std::string action = args.at("action");
    auto& stack = *desk.app.getCompositorStackPanel();
    const auto chain = [&] {
        const auto names = stack.getStackOrder();
        std::string text = names.empty() ? "The chain is empty: no effect on the picture." : "The chain, first applied first:";
        int rank = 0;
        for (const auto& name : names) {
            const auto& node = *graph().getRegisteredNode(name);
            std::string line = std::format("\n{}. \"{}\": {}{}{}", ++rank, name, effectOf(node), node.isEnabled() ? "" : ", off", sceneOf(node).empty() ? "" : ", in scene \"" + sceneOf(node) + "\"");
            if (const auto* effect = dynamic_cast<const PostProcessNode*>(&node))
                for (const auto& [setting, value] : effect->getSettings()) line += ", " + setting + " " + shortNumber(node.getInputs().at(setting)->getValue());
            text += line;
        }
        return text + '\n';
    };
    if (action == "list") return Reply::done(chain());
    if (!args.contains("effect")) throw std::invalid_argument(action + ": \"effect\" is missing.");
    const std::string effect = args["effect"];
    const auto values = args.value("values", json::object());
    if (action == "add") {
        checkResource(ParamType::COMPOSITOR, effect, "image effect");
        auto settings = values;
        settings["compositor"] = effect;
        auto base = withoutAccents(effect);
        std::transform(base.begin(), base.end(), base.begin(), [](unsigned char c) { return std::isalnum(c) ? static_cast<char>(std::tolower(c)) : '_'; });
        Builder builder(desk.lua, trWith("Add {}", effect));
        const auto name = builder.node("PostProcessNode", graph().uniqueNodeName(base), settings, shownScene());
        builder.keep();
        if (args.contains("rank")) stack.move(name, args["rank"].get<int>() - 1);
        // La chaîne se range au calcul suivant : elle se lit quand la réponse part.
        auto later = std::get<Later>(checked({name}, Reply::done("Added \"" + name + "\".", trWith("added {}", effect))).is);
        return Later([later = std::move(later), chain]() mutable {
            auto reply = later();
            if (reply) reply->text += "\n" + chain();
            return reply;
        });
    }
    // Le nom du nœud, ou celui de l'effet s'il n'y en a qu'un.
    const auto names = stack.getStackOrder();
    std::vector<std::string> found;
    for (const auto& name : names)
        if (name == effect) found = {name};
    if (found.empty())
        for (const auto& name : names)
            if (effectOf(*graph().getRegisteredNode(name)) == effect) found.push_back(name);
    if (found.empty()) throw std::invalid_argument(unknownName("The chain has no effect called", effect, names));
    if (found.size() > 1) throw std::invalid_argument("Several nodes apply \"" + effect + "\": name one of " + joined(found) + ".");
    auto& node = *graph().getRegisteredNode(found.front());
    if (action == "set") return applyValues(desk, node, values, trWith("Set {}", node.getName()), Reply::done("Done.", trWith("set {}", shownNode(node))));
    if (action == "move") {
        if (!args.contains("rank")) throw std::invalid_argument("move: \"rank\" is missing.");
        stack.move(node.getName(), std::min(args["rank"].get<int>(), static_cast<int>(names.size())) - 1);
        return Later([chain, frames = 0]() mutable -> std::optional<Reply> {
            if (++frames < 4) return std::nullopt;                          // la chaîne se range au calcul suivant
            return Reply::done("Done.\n" + chain(), tr("changed the order of the image effects"));
        });
    }
    const auto name = node.getName();
    deleteNodes({name}, desk.lua);
    return Reply::done("Removed \"" + name + "\".", trWith("removed {}", name));
}

Told tellImageEffects(const Desk&, const json& args) {
    const std::string action = args.at("action"), effect = args.value("effect", "");
    if (action == "list") return {};
    Told told{trWith(action == "add" ? trLater("Add {}") : action == "remove" ? trLater("Remove {}") : action == "move" ? trLater("Move {}") : trLater("Set {}"), effect), {}};
    for (const auto& [name, value] : valuesOf(args).items()) told.lines.push_back(Language::instance().portName("PostProcessNode", name) + ": " + readable(value));
    return told;
}

// ── Caméra ──

/// Le plan en cours de la scène à l'image, sinon son premier plan, sinon sa caméra.
AnimationNode* cameraOfScene() {
    const auto& stage = Stages::instance().getMix().to;
    const auto scene = shownScene();
    for (auto* shot : graph().nodesOf<ShotNode>())
        if (sceneOf(*shot) == scene && ShowCamera::instance().getShot(shot->getScene()) == shot) return shot;
    for (auto* shot : graph().nodesOf<ShotNode>())
        if (shot->getStage() == stage) return shot;
    for (auto* camera : graph().nodesOf<CameraNode>())
        if (camera->getStage() == stage && camera->isEnabled()) return camera;
    return nullptr;
}

std::string settingsText(const AnimationNode& node) {
    std::string text;
    for (const auto& param : node.getParamSpec()->getParams())
        if (!param.hidden) text += (text.empty() ? "" : ", ") + param.name + " " + valueText(param);
    return text;
}

Outcome camera(const Desk& desk, const json& args) {
    auto values = args.value("values", json::object());
    auto* node = cameraOfScene();
    if (!args.contains("movement") && values.empty()) {
        if (!node) return Reply::done("The scene on screen has no camera node: the picture shows the view of the editor. Give a movement to create one.");
        return Reply::done("The camera of the scene on screen is \"" + node->getName() + "\" (" + node->getTypeName() + "): " + settingsText(*node) + ".");
    }
    if (args.contains("movement")) {
        const std::string movement = args["movement"];
        static const std::map<std::string, json> kMovements = {
            {"orbit", {{"kind", "orbit"}, {"after", "go on"}, {"ease", "even"}}},
            {"travel", {{"kind", "travel"}, {"after", "back and forth"}}},
            {"crane", {{"kind", "crane"}, {"height", -20}, {"height_end", 90}, {"after", "back and forth"}}},
            {"push", {{"kind", "travel"}, {"from", {0, 30, 220}}, {"to", {0, 15, 90}}, {"after", "stay"}}},
            {"handheld", {{"kind", "shoulder"}, {"wobble", 0.6}, {"after", "back and forth"}}},
            {"still", {{"kind", "orbit"}, {"turn", 0}, {"wobble", 0}, {"after", "stay"}}}};
        for (const auto& [name, value] : kMovements.at(movement).items())
            if (!values.contains(name)) values[name] = value;
        if (movement == "still" && !values.contains("height_end")) {
            const auto* shot = dynamic_cast<const ShotNode*>(node);
            values["height_end"] = values.contains("height") ? values["height"] : json(shot ? shot->getInputs().at("height")->getValue() : 25.0f);
        }
        if (movement == "orbit" && values.value("turn", 1.0) == 0.0) values["turn"] = 90;
        if (movement == "orbit" && !values.contains("turn"))
            if (const auto* shot = dynamic_cast<const ShotNode*>(node); shot && shot->getInputs().at("turn")->getValue() == 0.0f) values["turn"] = 90;
    }
    // La vue de l'éditeur garderait la main : on ne verrait rien changer.
    const auto seeIt = [](const std::string& name) {
        CameraNode::sEditorCameraActive = false;
        if (auto* shot = dynamic_cast<ShotNode*>(graph().getRegisteredNode(name))) ShowCamera::instance().launch(*shot, 0.0);
    };
    const std::string seen = std::string(" The view now shows this camera; the menu ") + tr("View") + " > " + tr("Use Editor Camera") + " gives the mouse its view back.";
    if (node && (node->getTypeName() == "ShotNode" || !args.contains("movement"))) {
        const auto name = node->getName();
        auto outcome = applyValues(desk, *node, values, tr("Move the camera"), Reply::done("Done, on \"" + name + "\"." + seen, tr("moved the camera")));
        seeIt(name);
        return outcome;
    }
    values["activate"] = 1;                     // à l'ouverture du projet, ce plan se lance seul
    Builder builder(desk.lua, tr("Move the camera"));
    const auto name = builder.node("ShotNode", graph().uniqueNodeName("camera"), values, shownScene());
    builder.keep();
    seeIt(name);
    return checked({name}, Reply::done("Created the shot \"" + name + "\"." + seen, tr("moved the camera")));
}

Told tellCamera(const Desk&, const json& args) {
    Told told;
    if (args.contains("movement")) told.lines.push_back(args["movement"]);
    for (const auto& [name, value] : valuesOf(args).items()) told.lines.push_back(Language::instance().portName("ShotNode", name) + ": " + readable(value));
    if (!told.lines.empty()) told.title = tr("Move the camera");
    return told;
}

// ── Partition ──

Outcome editScore(const Desk&, const json& args) {
    const std::string action = args.at("action"), section = args.at("section");
    auto& score = Score::instance();
    if (args.contains("scene") && !args["scene"].get<std::string>().empty() && !SceneNode::find(args["scene"])) {
        std::vector<std::string> known;
        for (const auto& name : graph().getVisibleNodeNames())
            if (SceneNode::find(name)) known.push_back(name);
        throw std::invalid_argument(unknownName("No scene is called", args["scene"], known));
    }
    if (args.contains("transition"))
        if (const auto& known = transitionNames(); std::find(known.begin(), known.end(), args["transition"].get<std::string>()) == known.end())
            throw std::invalid_argument(unknownName("No transition is called", args["transition"], known));
    const auto dress = [&](ScoreSection& one) {
        if (args.contains("scene")) one.scene = args["scene"];
        if (args.contains("transition")) one.transition = args["transition"];
        if (args.contains("transition_bars")) one.transitionBeats = std::min(args["transition_bars"].get<double>() * Score::kBeatsPerBar, 32.0);
        else if (args.contains("transition") && one.transition != "cut" && one.transitionBeats == 0.0) one.transitionBeats = Score::kBeatsPerBar;
        if (one.transition == "cut") one.transitionBeats = 0.0;
    };
    int index = score.find(section);
    if (action != "add" && index < 0) {
        std::vector<std::string> known;
        for (const auto& one : score.sections) known.push_back(one.name);
        throw std::invalid_argument(unknownName("No section is called", section, known));
    }
    if ((action == "add" || action == "change" || action == "duplicate") && args.value("transition_bars", 0.0) > 0.0) {
        const auto present = index >= 0 && action != "add" ? score.sections[static_cast<std::size_t>(index)].transition : ScoreSection().transition;
        if (args.value("transition", present) == "cut") throw std::invalid_argument("transition_bars: a cut has no length. Give a transition too, one of " + joined(transitionNames()) + ".");
    }
    int now = -1;
    if (action == "add") {
        ScoreTrack::edit(trWith("Add the section {}", section), [&](Score& all) {
            ScoreSection one;
            one.name = all.freeName(section);
            one.bars = args.value("bars", 8);
            one.bar = args.contains("bar") ? args["bar"].get<int>() - 1 : all.sections.empty() ? 0 : all.sections.back().bar + all.sections.back().bars;
            one.hue = static_cast<float>(all.sections.size()) * 0.13f - std::floor(static_cast<float>(all.sections.size()) * 0.13f);
            dress(one);
            now = all.insert(one);
        });
    } else if (action == "change") {
        ScoreTrack::edit(trWith("Change the section {}", section), [&](Score& all) {
            dress(all.sections[static_cast<std::size_t>(index)]);
            if (args.contains("name")) all.rename(index, all.freeName(args["name"], index));
            if (args.contains("bars") || args.contains("bar")) {
                const auto& one = all.sections[static_cast<std::size_t>(index)];
                all.place(index, args.contains("bar") ? args["bar"].get<int>() - 1 : one.bar, args.value("bars", one.bars));
            }
            now = index;
        });
    } else if (action == "move") {
        if (!args.contains("bar")) throw std::invalid_argument("move: \"bar\" is missing.");
        // Retirée puis remise : celles qui la gênent sont repoussées.
        ScoreTrack::edit(trWith("Move the section {}", section), [&](Score& all) {
            now = all.move(index, args["bar"].get<int>() - 1, args.value("bars", all.sections[static_cast<std::size_t>(index)].bars));
        });
    } else if (action == "duplicate") {
        ScoreTrack::edit(trWith("Duplicate the section {}", section), [&](Score& all) {
            now = all.duplicate(index, args.contains("bar") ? args["bar"].get<int>() - 1 : -1, args.value("bars", 0));
            if (args.contains("name")) all.rename(now, all.freeName(args["name"], now));
            dress(all.sections[static_cast<std::size_t>(now)]);
        });
    } else {
        ScoreTrack::edit(trWith("Remove the section {}", section), [&](Score& all) { all.erase(index); });
    }
    std::string text = now < 0 ? "Removed the section \"" + section + "\"." : "Done.";
    addLine(text, " The score now:");
    for (const auto& one : score.sections) addLine(text, std::format("- \"{}\": bar {} to {}{}", one.name, one.bar + 1, one.bar + one.bars, one.scene.empty() ? "" : ", scene \"" + one.scene + "\""));
    return Reply::done(text, trWith("changed the score: {}", section));
}

Told tellEditScore(const Desk&, const json& args) {
    const std::string action = args.at("action"), section = args.at("section");
    Told told{trWith(action == "add" ? trLater("Add the section {}") : action == "move" ? trLater("Move the section {}") : action == "duplicate" ? trLater("Duplicate the section {}")
                     : action == "remove" ? trLater("Remove the section {}") : trLater("Change the section {}"), section), {}};
    if (args.contains("bar")) told.lines.push_back(trWith("Bar {}", args["bar"].get<int>()));
    if (args.contains("bars")) told.lines.push_back(trCounted(args["bars"].get<int>(), "%d bar", "%d bars"));
    for (const char* name : {"scene", "transition", "name"})
        if (args.contains(name)) told.lines.push_back(args[name]);
    return told;
}

Outcome undoAnswer(const Desk& desk, const json&) {
    switch (desk.tools.undoLast(desk.call)) {
        case Tools::Undone::Yes:
            return Reply::done(desk.call.conversation.empty() ? "Your last change is undone, and only that one: call undo_answer again for the one before. The user can redo it with Ctrl+Y."
                                                              : "Everything done since the user's last message is undone. The user can redo it with Ctrl+Y.", tr("undid its changes"));
        case Tools::Undone::Part:
            return Reply::done("Your latest changes are undone, but not the earlier ones: the user changed the project in between. Ask them to use the Undo History panel for the rest.", tr("undid its changes"));
        case Tools::Undone::Covered: return Reply::refused("invalid", "The user has changed the project since: undoing would touch their work. Ask them to use the Undo History panel.");
        default:                     return Reply::done("There is nothing to undo.");
    }
}

// ── Contrôleurs ──

/// Où va une commande : une entrée, un fader ou un pad.
struct Aim {
    std::string shown;                  ///< pour l'utilisateur
    MidiLearnTarget midi;
    PortRef port;                       ///< pour une manette
    float low = 0.0f, high = 1.0f;
};

Aim aimOf(const json& args) {
    const auto& to = args.at("to");
    if (to.size() != 1) throw std::invalid_argument("to: give exactly one of input, fader, pad.");
    Aim aim;
    if (to.contains("input")) {
        aim.port = inputNamed(to["input"]);
        const auto& node = *graph().getRegisteredNode(aim.port.node);
        if (node.getInputs().at(aim.port.port)->isLinkOnly()) throw std::invalid_argument(aim.port.label() + " only takes a link to another node.");
        if (!graph().getSourcePorts(node.getInputs().at(aim.port.port)).empty()) throw std::invalid_argument(aim.port.label() + " is driven by a link, which would win over the control: unlink it first, or bind what drives it.");
        aim.midi = {"port", -1, aim.port.node, aim.port.port};
        std::tie(aim.low, aim.high) = node.inputRange(aim.port.port);
        aim.shown = aim.port.label();
    } else {
        const bool fader = to.contains("fader");
        const int number = fader ? to["fader"] : to["pad"];
        aim.midi = {fader ? "fader" : "trigger", number - 1, {}, {}};
        aim.port = {LearnBindingManager::kPerformance, (fader ? "fader" : "pad") + std::to_string(number)};
        aim.shown = trWith(fader ? trLater("fader {}") : trLater("pad {}"), number);
    }
    aim.low = args.value("low", aim.low);
    aim.high = args.value("high", aim.high);
    return aim;
}

// ── Une liaison, et ce qu'elle a remplacé ──

using Learned = LearnBindingManager;

bool same(const MidiBinding& a, const MidiBinding& b) {
    return std::tie(a.deviceId, a.channel, a.midiType, a.number, a.target, a.min, a.max) == std::tie(b.deviceId, b.channel, b.midiType, b.number, b.target, b.min, b.max);
}
bool same(const Learned::Binding& a, const Learned::Binding& b) {
    return std::tie(a.target, a.sourceType, a.sourceId, a.channel, a.deviceId, a.scale, a.offset, a.invert) == std::tie(b.target, b.sourceType, b.sourceId, b.channel, b.deviceId, b.scale, b.offset, b.invert);
}

/// Deux liaisons qui se gênent : la même cible, ou la même commande.
bool clash(const MidiBinding& a, const MidiBinding& b) {
    return a.target == b.target || (a.midiType == b.midiType && a.number == b.number && (a.channel == 0 || b.channel == 0 || a.channel == b.channel) && (a.deviceId < 0 || b.deviceId < 0 || a.deviceId == b.deviceId));
}
bool clash(const Learned::Binding& a, const Learned::Binding& b) {
    return a.target == b.target || (a.sourceType == b.sourceType && a.sourceId == b.sourceId && (a.channel == 0 || b.channel == 0 || a.channel == b.channel) && (a.deviceId < 0 || b.deviceId < 0 || a.deviceId == b.deviceId));
}

/// Celles de `from` que `to` n'a pas.
template <class Binding>
std::vector<Binding> without(const std::vector<Binding>& from, const std::vector<Binding>& to) {
    std::vector<Binding> out;
    for (const auto& one : from)
        if (std::none_of(to.begin(), to.end(), [&](const Binding& other) { return same(one, other); })) out.push_back(one);
    return out;
}

/// Retire les unes et remet les autres. Ce que l'utilisateur a relié depuis reste, même à la place d'une ancienne.
template <class Binding>
void replaceIn(std::vector<Binding>& all, const std::vector<Binding>& gone, const std::vector<Binding>& back) {
    std::erase_if(all, [&](const Binding& one) { return std::any_of(gone.begin(), gone.end(), [&](const Binding& other) { return same(one, other); }); });
    const auto taken = all;
    for (const auto& one : back)
        if (std::none_of(taken.begin(), taken.end(), [&](const Binding& other) { return clash(one, other); })) all.push_back(one);
}

/// Pose une liaison, d'un geste annulable. Rend, pour le modèle, ce qui n'est plus conduit.
std::string keepBinding(const Aim& aim, const std::function<void()>& change) {
    const auto midiBefore = std::as_const(MidiLearnManager::instance()).getBindings();
    const auto learnedBefore = std::as_const(Learned::instance()).getBindings();
    change();
    const auto& midiNow = std::as_const(MidiLearnManager::instance()).getBindings();
    const auto& learnedNow = std::as_const(Learned::instance()).getBindings();
    const auto midiOld = without(midiBefore, midiNow), midiNew = without(midiNow, midiBefore);
    const auto learnedOld = without(learnedBefore, learnedNow), learnedNew = without(learnedNow, learnedBefore);
    const auto put = [](const auto& midiGone, const auto& midiBack, const auto& learnedGone, const auto& learnedBack) {
        return [=] {
            replaceIn(MidiLearnManager::instance().getBindings(), midiGone, midiBack);
            replaceIn(Learned::instance().getBindings(), learnedGone, learnedBack);
        };
    };
    CommandManager::instance().keep(std::make_unique<LambdaCommand>(trWith("Bind {}", aim.shown), put(midiOld, midiNew, learnedOld, learnedNew), put(midiNew, midiOld, learnedNew, learnedOld)));
    std::vector<std::string> lost;
    for (const auto& one : midiOld)
        if (one.target != aim.midi) lost.push_back(midiPlace(one.target));
    for (const auto& one : learnedOld)
        if (!(one.target == aim.port)) lost.push_back(one.target.label());
    return lost.empty() ? std::string() : " It no longer moves " + joined(lost) + ", which it moved before: tell the user.";
}

/// Une cible n'a qu'une commande : ses liaisons d'avant s'en vont.
void release(const Aim& aim) {
    MidiLearnManager::instance().removeBindings(aim.midi);
    auto& learned = Learned::instance();
    for (std::size_t i = learned.bindingCount(); i-- > 0;)
        if (learned.getBinding(i).target == aim.port) learned.removeBindingAt(i);
}

std::string bindMidi(const Aim& aim, bool control, int number, int channel, int device) {
    return keepBinding(aim, [&] {
        release(aim);
        MidiBinding one;
        one.deviceId = device, one.channel = channel, one.midiType = control ? "cc" : "note", one.number = number;
        one.target = aim.midi, one.min = aim.low, one.max = aim.high;
        MidiLearnManager::instance().addBinding(one);
    });
}

std::string bindGamepad(const Aim& aim, const GamepadControl& control) {
    return keepBinding(aim, [&] {
        release(aim);
        auto& all = Learned::instance();
        Learned::Binding one;
        one.target = aim.port;
        one.sourceType = control.button ? Learned::SourceType::GamepadButton : Learned::SourceType::GamepadAxis;
        one.sourceId = control.id;
        for (std::size_t i = all.bindingCount(); i-- > 0;)
            if (all.getBinding(i).sourceType == one.sourceType && all.getBinding(i).sourceId == one.sourceId) all.removeBindingAt(i);
        // Un stick va de -1 à 1, un bouton ou une gâchette de 0 à 1.
        const bool stick = !control.button && std::string(control.name).find("Stick") != std::string::npos;
        one.scale = stick ? (aim.high - aim.low) * 0.5f : aim.high - aim.low;
        one.offset = stick ? (aim.high + aim.low) * 0.5f : aim.low;
        all.addBinding(one);
    });
}

std::string boundText(const std::string& control, const Aim& aim) {
    std::string text = control + " now moves " + (aim.midi.type == "port" ? aim.port.label() : aim.midi.type == "fader" ? "fader " + std::to_string(aim.midi.index + 1) : "pad " + std::to_string(aim.midi.index + 1)) +
                       ", from " + shortNumber(aim.low) + " to " + shortNumber(aim.high) + ".";
    if (aim.midi.type != "port") text += " Faders and pads only answer in Performance mode, F5.";
    return text;
}

Outcome bindControl(const Desk&, const json& args) {
    const auto aim = aimOf(args);
    const auto& control = args.at("control");
    const std::string kind = control.at("kind");
    if (kind == "gamepad") {
        const std::string name = control.value("button", std::string());
        const auto* found = findGamepadControl(name);
        if (!found) {
            std::vector<std::string> known;
            for (const auto& one : gamepadControls()) known.push_back(one.name);
            throw std::invalid_argument(unknownName("No gamepad control is called", name, known));
        }
        const auto lost = bindGamepad(aim, *found);
        return Reply::done(boundText(std::string("gamepad ") + found->name, aim) + lost, trWith("bound {}", aim.shown));
    }
    if (!control.contains("number")) throw std::invalid_argument("control: \"number\" is missing.");
    const int number = control["number"], channel = control.value("channel", 0);
    const auto lost = bindMidi(aim, kind == "midi_cc", number, channel, -1);
    return Reply::done(boundText(kind + " " + std::to_string(number), aim) + lost, trWith("bound {}", aim.shown));
}

Outcome learnControl(const Desk&, const json& args) {
    const auto aim = aimOf(args);
    auto& midi = MidiLearnManager::instance();
    if (midi.isLearning()) throw std::invalid_argument("BBFx is already waiting for a control.");
    struct Waiting {
        std::optional<MidiMessage> heard;
        GamepadListener gamepad;
        unsigned learning = 0;
        std::string told;
        ~Waiting() {                                            // personne n'attend plus : l'apprentissage et son message s'arrêtent aussi
            MidiLearnManager::instance().cancelLearn(learning);
            ToastSystem::instance().dismiss(told);
        }
    };
    auto waiting = std::make_shared<Waiting>();
    waiting->told = trWith("Move the control for {}", aim.shown);
    waiting->learning = midi.startLearn(aim.midi, [weak = std::weak_ptr(waiting)](const MidiMessage& message) {
        if (const auto one = weak.lock()) one->heard = message;
    });
    if (auto* input = InputManager::instance()) waiting->gamepad.start(input->getJoystick());
    ToastSystem::instance().toast(waiting->told, ToastSeverity::Info, 30.0f);
    return Later([waiting, args, since = Clock::now()]() -> std::optional<Reply> {
        const auto aim = aimOf(args);                           // le nœud a pu partir ou être relié entre-temps : l'erreur le dit
        if (const auto& heard = waiting->heard) {
            const bool control = heard->type() == MidiMessage::ControlChange;
            const auto lost = bindMidi(aim, control, heard->data1, heard->channel(), heard->deviceId);
            return Reply::done(boundText(std::format("{} {} on channel {}", control ? "midi_cc" : "midi_note", heard->data1, heard->channel()), aim) + lost, trWith("bound {}", aim.shown));
        }
        if (auto* input = InputManager::instance(); input && input->getJoystick().getCount() > 0)
            if (const auto* moved = waiting->gamepad.moved(input->getJoystick())) {
                const auto lost = bindGamepad(aim, *moved);
                return Reply::done(boundText(std::string("gamepad ") + moved->name, aim) + lost, trWith("bound {}", aim.shown));
            }
        if (Clock::now() - since < std::chrono::seconds(30)) return std::nullopt;
        return Reply::refused("expired", "No control was moved in 30 seconds. controllers tells what is plugged in.");
    });
}

Told tellBind(const Desk&, const json& args) { return {trWith("Bind {}", aimOf(args).shown), {}}; }

} // namespace

void addBuilding(Works& works) {
    works["build"] = {build, tellBuild};
    works["set"] = {set, tellSet};
    works["link"] = {link, [](const Desk&, const json& args) { return tellLinks(args, "Make %d link", "Make %d links"); }};
    works["unlink"] = {unlink, [](const Desk&, const json& args) { return tellLinks(args, "Remove %d link", "Remove %d links"); }};
    works["remove"] = {remove, tellRemove};
    works["rename"] = {rename, tellRename};
    works["add_content"] = {addContent, tellAddContent};
    works["react"] = {react, tellReact};
    works["look"] = {look, tellLook};
    works["image_effects"] = {imageEffects, tellImageEffects};
    works["camera"] = {camera, tellCamera};
    works["edit_score"] = {editScore, tellEditScore};
    works["undo_answer"] = {undoAnswer, [](const Desk&, const json&) { return Told{tr("Undo the changes of the assistant"), {}}; }};
    works["bind_control"] = {bindControl, tellBind};
    works["learn_control"] = {learnControl, tellBind};
}

} // namespace bbfx::assistant
