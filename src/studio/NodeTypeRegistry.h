#pragma once

#include <string>
#include <map>
#include <vector>
#include <functional>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

namespace bbfx {

class AnimationNode;

struct NodeTypeInfo {
    std::string typeName;
    std::string category;
    ImVec4 color;
    std::function<AnimationNode*(const std::string& name, sol::state& lua)> factory;
    /// Complète un nœud qui ne marche pas seul (analyseur sans capture…) : relie ce qui
    /// existe déjà, crée et relie ce qui manque. Appelé après la fabrique, sauf quand
    /// les nœuds voisins sont rétablis à part (ouverture d'un projet, annulation).
    std::function<void(AnimationNode& node, sol::state& lua)> complete;
    std::string pluginId;  // empty for builtins; set by registerTypeFromPlugin
};

class NodeTypeRegistry {
public:
    static NodeTypeRegistry& instance();

    void registerType(const NodeTypeInfo& info);

    // Convenience wrapper used by plugin sandboxes: stamps `pluginId` on the
    // registered type and tracks it in PluginRegistry so unregisterByPlugin
    // knows what to tear down.
    void registerTypeFromPlugin(const std::string& pluginId, const NodeTypeInfo& info);

    // Remove every node type that was contributed by `pluginId`. Used by
    // PluginManager at disable/unload to avoid dangling factories referencing
    // destroyed sol::environments.
    void unregisterByPlugin(const std::string& pluginId);

    // Drop a specific type by name. Returns true if the type existed.
    bool unregisterType(const std::string& typeName);

    const NodeTypeInfo* getType(const std::string& typeName) const;
    std::map<std::string, std::vector<const NodeTypeInfo*>> getByCategory() const;
    std::vector<std::string> getTypeNames() const;
    /// Crée un nœud. Si `nodeName` est déjà pris, le nœud reçoit un nom libre : lire
    /// `getName()` sur le résultat plutôt que supposer le nom demandé.
    ///
    /// `saved` est l'état du nœud à obtenir, sous la forme écrite dans les projets
    /// (`params`, `inputNames`, `source`…), même incomplet. La fabrique le lit pendant la
    /// construction par creationState(), puis les réglages sont posés et les ports variables
    /// créés : le nœud rendu peut recevoir ses liens (OBJ-353-302, OBJ-353-306).
    AnimationNode* create(const std::string& typeName, const std::string& nodeName,
                          sol::state& lua, const nlohmann::json& saved = nullptr);

    /// État demandé pour le nœud en cours de construction (nul s'il n'y en a pas).
    const nlohmann::json& creationState() const { return mCreationState; }
    /// Réglage texte demandé pour ce nœud, ou `fallback` s'il est absent ou vide.
    std::string creationText(const std::string& param, const std::string& fallback) const;

    /// Tant qu'il vit, create() ne complète pas les nœuds.
    class WithoutCompanions {
    public:
        WithoutCompanions() { ++instance().mWithoutCompanions; }
        ~WithoutCompanions() { --instance().mWithoutCompanions; }
        WithoutCompanions(const WithoutCompanions&) = delete;
        WithoutCompanions& operator=(const WithoutCompanions&) = delete;
    };
    /// Complète après coup les nœuds inscrits qui en ont besoin (fin d'ouverture).
    void completeAll(sol::state& lua);

private:
    int mWithoutCompanions = 0;
    nlohmann::json mCreationState;
    NodeTypeRegistry() = default;
    std::map<std::string, NodeTypeInfo> mTypes;
};

} // namespace bbfx
