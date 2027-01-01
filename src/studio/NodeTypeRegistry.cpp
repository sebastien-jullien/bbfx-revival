#include "NodeTypeRegistry.h"

#include "../core/Animator.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Stage.h"
#include "../plugin/PluginRegistry.h"
#include "../core/LuaAnimationNode.h"

#include <iostream>
#include <utility>

namespace bbfx {

NodeTypeRegistry& NodeTypeRegistry::instance() {
    static NodeTypeRegistry reg;
    return reg;
}

void NodeTypeRegistry::registerType(const NodeTypeInfo& info) {
    mTypes[info.typeName] = info;
}

void NodeTypeRegistry::registerTypeFromPlugin(const std::string& pluginId,
                                               const NodeTypeInfo& info) {
    NodeTypeInfo copy = info;
    copy.pluginId = pluginId;
    mTypes[copy.typeName] = std::move(copy);
    PluginRegistry::instance().trackNodeType(pluginId, info.typeName);
}

void NodeTypeRegistry::unregisterByPlugin(const std::string& pluginId) {
    // Collect first to avoid iterator invalidation.
    std::vector<std::string> toErase;
    for (const auto& [name, info] : mTypes) {
        if (info.pluginId == pluginId) toErase.push_back(name);
    }
    for (const auto& n : toErase) {
        mTypes.erase(n);
    }
}

bool NodeTypeRegistry::unregisterType(const std::string& typeName) {
    return mTypes.erase(typeName) > 0;
}

const NodeTypeInfo* NodeTypeRegistry::getType(const std::string& typeName) const {
    auto it = mTypes.find(typeName);
    return it != mTypes.end() ? &it->second : nullptr;
}

std::map<std::string, std::vector<const NodeTypeInfo*>> NodeTypeRegistry::getByCategory() const {
    std::map<std::string, std::vector<const NodeTypeInfo*>> result;
    for (auto& [name, info] : mTypes) {
        result[info.category].push_back(&info);
    }
    return result;
}

std::vector<std::string> NodeTypeRegistry::getTypeNames() const {
    std::vector<std::string> names;
    names.reserve(mTypes.size());
    for (auto& [name, info] : mTypes) {
        names.push_back(name);
    }
    return names;
}

AnimationNode* NodeTypeRegistry::create(const std::string& typeName,
                                         const std::string& nodeName,
                                         sol::state& lua,
                                         const nlohmann::json& saved) {
    auto it = mTypes.find(typeName);
    if (it == mTypes.end()) return nullptr;
    if (!it->second.factory) return nullptr;
    // Un nom déjà pris est changé avant la construction : le nœud nomme d'après lui ses
    // objets 3D, ses textures et ses matériaux, qui se heurteraient à ceux du premier.
    std::string name = nodeName;
    auto* animator = Animator::instance();
    if (animator && typeName != "RootTimeNode") {
        name = animator->uniqueNodeName(nodeName);
        if (name != nodeName) {
            std::cerr << "[Nodes] The name '" << nodeName << "' is already used: the new node is called '"
                      << name << "'" << std::endl;
        }
    }
    // Copies : une fabrique ou un compagnon peut créer un autre nœud, ou changer le catalogue.
    const NodeTypeInfo info = it->second;
    AnimationNode* node = nullptr;
    {
        struct Restore {
            nlohmann::json& state;
            nlohmann::json previous;
            ~Restore() { state = std::move(previous); }
        } restore{mCreationState, std::exchange(mCreationState, saved)};
        // Une scène ne vit pas dans une autre : elle doit rester calculée quand elles dorment.
        const auto stage = typeName == "SceneNode" ? Stage::common() : Stage::current();
        const StageScope scope(stage);
        node = info.factory(name, lua);
    }
    if (!node) return nullptr;
    if (auto* luaNode = dynamic_cast<LuaAnimationNode*>(node)) {
        luaNode->setTypeName(typeName);
        // Son code n'est pas dans le projet : la marque reste, pour le redire à chaque ouverture.
        luaNode->setScripted(saved.is_object() && saved.contains("scripted") && saved["scripted"].is_boolean() && saved["scripted"].get<bool>());
    }
    if (saved.is_object() && saved.contains("params") && node->getParamSpec()) {
        node->getParamSpec()->fromJson(saved["params"]);
        node->rebuildFromParams();
    }
    if (info.complete && mWithoutCompanions == 0) info.complete(*node, lua);
    return node;
}

std::string NodeTypeRegistry::creationText(const std::string& param, const std::string& fallback) const {
    if (!mCreationState.is_object() || !mCreationState.contains("params")) return fallback;
    const auto& params = mCreationState["params"];
    const auto it = params.is_object() ? params.find(param) : params.end();
    if (it == params.end() || !it->is_string()) return fallback;
    const auto text = it->get<std::string>();
    return text.empty() ? fallback : text;
}

void NodeTypeRegistry::completeAll(sol::state& lua) {
    auto* animator = Animator::instance();
    if (!animator) return;
    for (const auto& name : animator->getRegisteredNodeNames()) {
        auto* node = animator->getRegisteredNode(name);
        const auto* info = node ? getType(node->getTypeName()) : nullptr;
        if (info && info->complete) info->complete(*node, lua);
    }
}

} // namespace bbfx
