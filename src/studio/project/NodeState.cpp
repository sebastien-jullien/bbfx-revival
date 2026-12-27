#include "NodeState.h"

#include "../NodeTypeRegistry.h"
#include "../nodes/MissingNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"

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
            case ParamType::MESH:     what = "mesh";     found = known(Ogre::MeshManager::getSingleton()); break;
            case ParamType::TEXTURE:  what = "texture";  found = known(Ogre::TextureManager::getSingleton()); break;
            case ParamType::MATERIAL: what = "material"; found = Ogre::MaterialManager::getSingleton().resourceExists(name, Ogre::RGN_AUTODETECT)
                                                              || known(Ogre::TextureManager::getSingleton()); break;
            case ParamType::PARTICLE: what = "particle template";
                                      found = Ogre::ParticleSystemManager::getSingleton().getTemplate(name) != nullptr; break;
            case ParamType::SHADER:   what = "shader";   found = groups.resourceExistsInAnyGroup(name); break;
            default: break;
        }
        if (!found) missing.push_back(std::string(what) + " '" + name + "' not found");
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
    if (const auto* luaNode = dynamic_cast<const LuaAnimationNode*>(&node)) {
        if (!luaNode->getSource().empty()) n["source"] = luaNode->getSource();
        if (luaNode->isScripted()) n["scripted"] = true;
    }
    if (const auto* object = dynamic_cast<const SceneObjectNode*>(&node))
        if (json offsets = captureOffsets(*object); !offsets.is_null()) n["offsets"] = std::move(offsets);
    if (!node.isUserVisible()) n["visible"] = false;
    if (node.isLocked()) n["locked"] = true;
    return n;
}

void applyNodeState(AnimationNode& node, const json& saved) {
    if (const auto ports = saved.find("ports"); ports != saved.end() && ports->is_object()) {
        auto& inputs = node.getInputs();
        for (const auto& [name, value] : ports->items()) {
            const auto it = inputs.find(name);
            if (it != inputs.end() && value.is_number()) it->second->setValue(value.get<float>());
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

AnimationNode* createNode(const json& saved, const std::string& name, sol::state& lua) {
    auto* node = NodeTypeRegistry::instance().create(saved.value("type", std::string()), name, lua, saved);
    if (node) applyNodeState(*node, saved);
    return node;
}

AnimationNode* restoreNode(const json& saved, const std::string& name, sol::state& lua, std::string& problem) {
    problem.clear();
    try {
        if (auto* node = createNode(saved, name, lua)) return node;
        const auto type = saved.value("type", std::string());
        problem = NodeTypeRegistry::instance().getType(type) ? "could not be created"
                                                             : "unknown node type '" + type + "'";
    } catch (const std::exception& e) {
        problem = e.what();
    } catch (...) {
        problem = "could not be created";
    }
    auto* animator = Animator::instance();
    auto* node = new MissingNode(animator ? animator->uniqueNodeName(name) : name, saved, problem);
    if (animator) {
        node->setListener(animator);
        for (auto& [port, p] : node->getInputs()) animator->add(p);
        for (auto& [port, p] : node->getOutputs()) animator->add(p);
        animator->registerNode(node);
    }
    return node;
}

bool restoreLink(const std::string& fromNode, const std::string& fromPort,
                 const std::string& toNode, const std::string& toPort) {
    auto* animator = Animator::instance();
    auto* from = animator ? animator->getRegisteredNode(fromNode) : nullptr;
    auto* to = animator ? animator->getRegisteredNode(toNode) : nullptr;
    if (!from || !to) return false;
    const auto out = from->getOutputs().find(fromPort);
    const auto in = to->getInputs().find(toPort);
    if (out == from->getOutputs().end() || in == to->getInputs().end()) return false;
    animator->link(out->second, in->second);
    if (fromPort == "entity" && toPort == "entity") to->onLinkChanged();
    return true;
}

} // namespace bbfx
