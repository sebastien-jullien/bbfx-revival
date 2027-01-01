#include "NodeState.h"
#include "../../core/Language.h"

#include "../NodeTypeRegistry.h"
#include "../nodes/ControlsNode.h"
#include "../../fx/MeshFxNode.h"
#include "../../fx/ShaderFxNode.h"
#include "../nodes/Covering.h"
#include "../nodes/FacesNode.h"
#include "../nodes/MaterialBridgeNode.h"
#include "../nodes/MissingNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../../core/Animator.h"
#include "../../core/ContentPlace.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Stage.h"
#include "../../media/MeshImporter.h"
#include "../../core/LuaAnimationNode.h"

#include <OgreMaterialManager.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreParticleSystemManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTextureManager.h>

namespace bbfx {

using json = nlohmann::json;

namespace {

json captureOffsets(const SceneObjectNode& object) {
    const auto& p = object.getOffsetPos();
    const auto& r = object.getOffsetRot();
    const auto& s = object.getOffsetScale();
    if (p == Ogre::Vector3::ZERO && r == Ogre::Vector3::ZERO && s == Ogre::Vector3::UNIT_SCALE
        && object.isDAGPriority()) return nullptr;
    return {{"px", p.x}, {"py", p.y}, {"pz", p.z}, {"rx", r.x}, {"ry", r.y}, {"rz", r.z},
            {"sx", s.x}, {"sy", s.y}, {"sz", s.z}, {"dagPriority", object.isDAGPriority()}};
}

void applyOffsets(SceneObjectNode& object, const json& o) {
    object.setOffsetPos({o.value("px", 0.0f), o.value("py", 0.0f), o.value("pz", 0.0f)});
    object.setOffsetRot({o.value("rx", 0.0f), o.value("ry", 0.0f), o.value("rz", 0.0f)});
    object.setOffsetScale({o.value("sx", 1.0f), o.value("sy", 1.0f), o.value("sz", 1.0f)});
    object.setDAGPriority(o.value("dagPriority", true));
}

} // namespace

std::vector<std::string> missingResources(const AnimationNode& node) {
    std::vector<std::string> missing;
    if (!node.getParamSpec()) return missing;
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    for (const auto& p : node.getParamSpec()->getParams()) {
        if (p.readOnly || p.stringVal.empty()) continue;
        const auto& name = p.stringVal;
        // Un chargement raté laisse derrière lui une ressource vide du même nom.
        const auto known = [&](auto& manager) {
            const auto resource = manager.getByName(name);
            return (resource && (resource->isLoaded() || resource->isManuallyLoaded())) || groups.resourceExistsInAnyGroup(name);
        };
        bool found = true;
        const char* what = "";
        switch (p.type) {
            case ParamType::MESH:     what = trLater("mesh '{}' not found");     found = known(Ogre::MeshManager::getSingleton()) || MeshImporter::isModelFile(name); break;
            case ParamType::TEXTURE:  what = trLater("texture '{}' not found");  found = known(Ogre::TextureManager::getSingleton()); break;
            case ParamType::MATERIAL: what = trLater("material '{}' not found"); found = Ogre::MaterialManager::getSingleton().resourceExists(name, Ogre::RGN_AUTODETECT)
                                                              || known(Ogre::TextureManager::getSingleton()); break;
            case ParamType::PARTICLE: what = trLater("particle template '{}' not found");
                                      found = Ogre::ParticleSystemManager::getSingleton().getTemplate(name) != nullptr; break;
            case ParamType::SHADER:   what = trLater("shader '{}' not found");   found = contentExists(name); break;
            default: break;
        }
        if (!found) missing.push_back(trWith(what, name));
    }
    return missing;
}

json captureNode(const AnimationNode& node) {
    if (const auto* missing = dynamic_cast<const MissingNode*>(&node)) return missing->savedState();

    json n;
    n["id"] = node.getName();
    n["type"] = node.getTypeName();
    json ports = json::object(), inputs = json::array(), outputs = json::array();
    for (const auto& [name, port] : node.getInputs()) {
        ports[name] = port->getValue();
        inputs.push_back(name);
    }
    for (const auto& [name, port] : node.getOutputs()) outputs.push_back(name);
    n["ports"] = std::move(ports);
    n["inputNames"] = std::move(inputs);
    n["outputNames"] = std::move(outputs);
    if (const auto* spec = node.getParamSpec(); spec && !spec->empty()) n["params"] = spec->toJson();
    if (const auto* own = MaterialBridgeNode::lentOver(node)) n["params"]["material"] = *own;       // une matière prêtée n'est pas celle du plan
    if (const auto* luaNode = dynamic_cast<const LuaAnimationNode*>(&node)) {
        if (!luaNode->getSource().empty()) n["source"] = luaNode->getSource();
        if (luaNode->isScripted()) n["scripted"] = true;
    }
    if (const auto* object = dynamic_cast<const SceneObjectNode*>(&node))
        if (json offsets = captureOffsets(*object); !offsets.is_null()) n["offsets"] = std::move(offsets);
    if (!node.isUserVisible()) n["visible"] = false;
    if (node.isLocked()) n["locked"] = true;
    if (const auto& stage = node.getStage()) n["scene"] = stage->getName();
    return n;
}

void applyNodeState(AnimationNode& node, const json& saved) {
    if (const auto ports = saved.find("ports"); ports != saved.end() && ports->is_object()) {
        auto& inputs = node.getInputs();
        auto* controls = dynamic_cast<ControlsNode*>(&node);
        for (const auto& [name, value] : ports->items()) {
            if (!value.is_number()) continue;
            if (const auto it = inputs.find(name); it != inputs.end()) it->second->setValue(value.get<float>());
            else if (controls) controls->remember(name, value.get<float>());
        }
    }
    node.syncEnabledFromPort();
    if (const auto offsets = saved.find("offsets"); offsets != saved.end() && offsets->is_object())
        if (auto* object = dynamic_cast<SceneObjectNode*>(&node)) applyOffsets(*object, *offsets);
    const auto flag = [&](const char* key, bool fallback) {
        const auto it = saved.find(key);
        return it != saved.end() && it->is_boolean() ? it->get<bool>() : fallback;
    };
    if (!flag("visible", true)) node.setUserVisible(false);
    if (flag("locked", false)) node.setLocked(true);
}

/// Décor où refaire un nœud : le sien ; celui en cours s'il n'en dit rien ou si sa scène n'existe plus.
/// Un nom vide désigne le décor commun.
static std::shared_ptr<Stage> stageOf(const json& saved) {
    const auto it = saved.find("scene");
    if (it == saved.end() || !it->is_string()) return Stage::current();
    if (it->get<std::string>().empty()) return nullptr;
    const auto wanted = Stages::instance().find(it->get<std::string>());
    return wanted ? wanted : Stage::current();
}

/// Forme courte des nœuds écrits à la main : `settings = { size = 10, position = {0, 5, 0} }`.
/// Chaque nom désigne un réglage, une entrée, ou ses parties `.x .y .z` ou `.r .g .b`.
static json withSettings(json saved) {
    for (const auto& [name, value] : saved["settings"].items()) {
        saved["params"][name] = value;
        if (value.is_number()) saved["ports"][name] = value;
        else if (value.is_boolean()) saved["ports"][name] = value.get<bool>() ? 1.0 : 0.0;
        if (!value.is_array() || value.size() < 3) continue;
        for (int i = 0; i < 3; ++i)
            for (const char* parts : {"xyz", "rgb"}) saved["ports"][name + '.' + parts[i]] = value[i];
    }
    return saved;
}

static void checkSettings(const AnimationNode& node, const json& settings) {
    const auto* spec = node.getParamSpec();
    for (const auto& [name, value] : settings.items()) {
        const auto* param = spec ? spec->getParam(name) : nullptr;
        if (param && param->type == ParamType::ENUM && !param->open && value.is_string()
            && std::find(param->choices.begin(), param->choices.end(), value.get<std::string>()) == param->choices.end())
            throw std::runtime_error(trWith("\"{}\" cannot be \"{}\"", name, value.get<std::string>()));
        if (param) continue;
        const auto& inputs = node.getInputs();
        if (!inputs.count(name) && !inputs.count(name + ".x") && !inputs.count(name + ".r"))
            throw std::runtime_error(trWith("it has no setting called \"{}\"", name));
    }
}

AnimationNode* createNode(const json& saved, const std::string& name, sol::state& lua) {
    if (const auto settings = saved.find("settings"); settings != saved.end() && settings->is_object()) {
        const auto full = withSettings(saved);
        const auto stage = stageOf(full);
        const StageScope scope(stage);
        auto* node = NodeTypeRegistry::instance().create(full.value("type", std::string()), name, lua, full);
        if (!node) return nullptr;
        applyNodeState(*node, full);
        // Un choix, par son nom ou son numéro, et une case cochée valent pour le réglage et pour l'entrée du même nom.
        if (auto* spec = node->getParamSpec())
            for (const auto& [setting, value] : settings->items())
                if (auto* param = spec->getParam(setting)) {
                    if (value.is_number() && param->type == ParamType::BOOL) param->boolVal = value.get<float>() >= 0.5f;
                    if (value.is_number() && param->type == ParamType::ENUM)
                        if (const auto place = value.get<std::size_t>(); place < param->choices.size()) param->stringVal = param->choices[place];
                    node->portsFollow(*param);
                }
        node->syncEnabledFromPort();
        try { checkSettings(*node, *settings); }
        catch (const std::exception& e) { node->setErrorText(e.what()); }
        return node;
    }
    const auto stage = stageOf(saved);
    const StageScope scope(stage);
    auto* node = NodeTypeRegistry::instance().create(saved.value("type", std::string()), name, lua, saved);
    if (node) applyNodeState(*node, saved);
    return node;
}

AnimationNode* restoreNode(const json& saved, const std::string& name, sol::state& lua, std::string& problem) {
    problem.clear();
    try {
        if (auto* node = createNode(saved, name, lua)) return node;
        const auto type = saved.value("type", std::string());
        problem = NodeTypeRegistry::instance().getType(type) ? std::string(tr("could not be created"))
                                                             : trWith("unknown node type '{}'", type);
    } catch (const std::exception& e) {
        problem = e.what();
    } catch (...) {
        problem = tr("could not be created");
    }
    auto* animator = Animator::instance();
    const auto stage = stageOf(saved);
    const StageScope scope(stage);
    auto* node = new MissingNode(animator ? animator->uniqueNodeName(name) : name, saved, problem);
    if (animator) {
        node->setListener(animator);
        for (auto& [port, p] : node->getInputs()) animator->add(p);
        for (auto& [port, p] : node->getOutputs()) animator->add(p);
        animator->registerNode(node);
    }
    return node;
}

bool canShareEntity(const AnimationNode& a, const AnimationNode& b) { return a.getStage() == b.getStage(); }

bool restoreLink(const std::string& fromNode, const std::string& fromPort,
                 const std::string& toNode, const std::string& toPort) {
    auto* animator = Animator::instance();
    auto* from = animator ? animator->getRegisteredNode(fromNode) : nullptr;
    auto* to = animator ? animator->getRegisteredNode(toNode) : nullptr;
    if (!from || !to) return false;
    // Un bouton renommé ou retiré de la liste, qu'un lien tient encore.
    if (auto* controls = dynamic_cast<ControlsNode*>(from)) controls->keep(fromPort);
    if (auto* controls = dynamic_cast<ControlsNode*>(to)) controls->keep(toPort);
    const auto out = from->getOutputs().find(fromPort);
    const auto in = to->getInputs().find(toPort);
    if (out == from->getOutputs().end() || in == to->getInputs().end()) return false;
    if (fromPort == "entity" && toPort == "entity" && !canShareEntity(*from, *to)) return false;
    animator->link(out->second, in->second);
    if (fromPort == "entity" && toPort == "entity") {
        try { to->onLinkChanged(); }
        catch (const std::exception& e) { to->setErrorText(e.what()); }     // un nœud malade n'empêche pas d'ouvrir le projet
    }
    return true;
}

std::vector<std::string> wornOver(const std::string& object, const std::string& node) {
    auto* animator = Animator::instance();
    std::vector<std::string> over;
    if (!animator) return over;
    bool passed = false;
    for (const auto& l : animator->getLinks()) {
        if (l.fromNode != object || l.fromPort != "entity" || l.toPort != "entity") continue;
        const auto* one = animator->getRegisteredNode(l.toNode);
        if (l.toNode == node) passed = true;
        else if (passed && (dynamic_cast<const Covering*>(one) || dynamic_cast<const ShaderFxNode*>(one) || dynamic_cast<const FacesNode*>(one) || dynamic_cast<const MeshFxNode*>(one))) over.push_back(l.toNode);
    }
    return over;
}

void wearAgain(const std::string& object, const std::vector<std::string>& over) {
    auto* animator = Animator::instance();
    for (const auto& name : over) {
        auto* from = animator ? animator->getRegisteredNode(object) : nullptr;
        auto* to = animator ? animator->getRegisteredNode(name) : nullptr;
        if (!from || !to || !from->getOutputs().count("entity") || !to->getInputs().count("entity")) continue;
        animator->unlink(from->getOutputs().at("entity"), to->getInputs().at("entity"));
        to->onLinkChanged();
        restoreLink(object, "entity", name, "entity");
    }
}

} // namespace bbfx
