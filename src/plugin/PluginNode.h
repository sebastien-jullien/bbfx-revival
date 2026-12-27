#pragma once

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "core/PrimitiveNodes.h"

namespace bbfx {

class PluginNode;

/// Ce qu'un plugin a déclaré pour un type de nœud. Tous les nœuds de ce type le partagent :
/// quand le plugin est désactivé ils s'arrêtent là où ils sont, avec leurs valeurs et leurs
/// liens ; quand il revient, ils repartent avec sa nouvelle déclaration (OBJ-353-604).
struct PluginNodeType {
    struct Setting { float fallback = 0.0f, min = 0.0f, max = 1.0f; };

    std::string pluginId;
    std::string typeName;                    // <plugin>.<type>
    std::vector<std::string> inputs, outputs;
    std::map<std::string, Setting> settings;
    sol::function process;                   // process(self, ports, state) ; absent si le nœud ne calcule rien
    lua_State* lua = nullptr;
    bool active = false;
    std::string idleReason;                  // pourquoi le type ne travaille pas
    std::set<PluginNode*> nodes;             // nœuds vivants de ce type
};

/// Nœud décrit par un plugin (OBJ-353-602, 603, 605).
///
/// `process` reçoit le nœud, une table `ports` remplie avec les entrées et où il range les
/// sorties, et une table `state` propre à ce nœud. Une sortie nombre va au port ; une sortie
/// texte (nom de maillage, de texture) est publiée comme réglage en lecture seule du même nom.
/// Après dix erreurs de suite le nœud s'arrête ; le désactiver puis le réactiver le relance.
class PluginNode : public LuaAnimationNode {
public:
    static constexpr int kMaxErrors = 10;

    PluginNode(const string& name, std::shared_ptr<PluginNodeType> type);
    ~PluginNode() override;

    void update() override;
    void setEnabled(bool en) override;
    void rebuildFromParams() override;

    /// Ce qu'un plugin peut faire de son nœud, `self` : le lire et trouver ses objets reliés. Rien de
    /// `LuaAnimationNode`, dont `setSource` exécute du texte hors du bac à sable.
    static void bind(sol::state& lua);

    /// Type déclaré sous ce nom, créé s'il n'existe pas encore.
    static std::shared_ptr<PluginNodeType> type(const std::string& typeName);
    /// Le type vient d'être déclaré, ou déclaré de nouveau : ses nœuds repartent.
    static void start(PluginNodeType& type);
    /// Arrête tous les types d'un plugin et lâche ses fonctions.
    static void stop(const std::string& pluginId, const std::string& reason);

protected:
    std::string runHook() override;

private:
    std::shared_ptr<PluginNodeType> mType;
    sol::table mPorts, mState;
    int mErrors = 0;
    bool mSuspended = false;

    void adopt();
    void idle();
    void publish(const std::string& output, const std::string& text);
};

} // namespace bbfx
