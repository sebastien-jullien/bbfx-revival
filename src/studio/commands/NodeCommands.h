#pragma once

#include "CommandManager.h"
#include <nlohmann/json.hpp>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <sol/forward.hpp>

namespace bbfx {

/// Deferred deletion queue — filled by DeleteNodeCommand, processed by StudioApp::renderFrame()
extern std::vector<std::string> gPendingDeletes;

class AnimationNode;   // forward
class NodeEditorPanel; // forward

/// Appelé juste avant la destruction d'un nœud, pour que l'interface oublie ses
/// références (sélection, gizmo, caméra, éditeur de nœuds). nullptr pour l'ôter.
void setNodeDestroyHook(std::function<void(AnimationNode&)> hook);

/// Détruit tout de suite un nœud inscrit. Rend false s'il n'existe pas.
bool destroyNodeNow(const std::string& name);

/// Détruit les nœuds en attente de suppression. Rend leur nombre.
int flushPendingDeletes();

void setNodeEditorForCommands(NodeEditorPanel* panel);
NodeEditorPanel* nodeEditorForCommands();

/// Ces nœuds, et ceux des scènes qui s'y trouvent.
std::vector<std::string> withSceneMembers(const std::vector<std::string>& names);

/// Supprime ces nœuds en une seule commande annulable. L'horloge, unique, reste. Une scène
/// part avec ses nœuds.
void deleteNodes(const std::vector<std::string>& names, sol::state& lua);

/// Copie ces nœuds en une seule commande annulable ; un objet de la scène arrive à côté de
/// son modèle. Rend le nom de chaque copie, dans l'ordre des nœuds copiés.
std::vector<std::pair<std::string, std::string>> duplicateNodes(const std::vector<std::string>& names, sol::state& lua);

/// Montre ou cache ces nœuds, selon l'état du premier. Annulable.
void toggleNodesVisible(const std::vector<std::string>& names);
/// Verrouille ou libère ces nœuds, selon l'état du premier. Annulable.
void toggleNodesLocked(const std::vector<std::string>& names);

class CreateNodeCommand : public Command {
public:
    /// `saved` : état du nœud à obtenir (voir captureNode), même incomplet. S'il ne nomme pas
    /// de scène, le nœud va dans celle qui est à l'image : ce qu'on voit est ce qu'on modifie.
    CreateNodeCommand(const std::string& typeName, const std::string& nodeName,
                      sol::state& lua, nlohmann::json saved = nullptr);
    void execute() override;
    void undo() override;
    std::string description() const override;
    /// Crée le nœud sans sa chaîne audio : elle arrive avec lui, par d'autres commandes.
    void alone() { mAlone = true; }
    /// Nom réel du nœud, connu après execute() (différent du nom demandé s'il était pris).
    const std::string& nodeName() const { return mNodeName; }
    /// Vrai si le dernier execute() a bien créé un nœud.
    bool created() const { return mCreated; }
private:
    std::string mTypeName;
    std::string mNodeName;
    sol::state& mLua;
    nlohmann::json mSaved;
    std::string mScene;                   // vide : décor commun
    bool mCreated = false;
    bool mAlone = false;
    std::vector<std::string> mCompanions; // nœuds créés avec lui (chaîne audio)
    float mSavedPosX = 0, mSavedPosY = 0;
    bool mHasSavedPos = false;
};

/// Le geste qui ajoute un nœud neuf, à la main ou par l'assistant. Une lampe arrive en haut à droite, devant
/// l'objet, et vise le centre : à sa place d'office, elle serait dedans. Un tunnel arrive autour de la vue. Projets, contenus et scripts n'y passent pas.
std::unique_ptr<CreateNodeCommand> addNode(const std::string& type, const std::string& name, sol::state& lua, nlohmann::json saved = nullptr);

class DeleteNodeCommand : public Command {
public:
    DeleteNodeCommand(const std::string& nodeName, sol::state& lua);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mNodeName;
    sol::state& mLua;
    nlohmann::json mSaved;   // état du nœud, voir captureNode
    nlohmann::json mAnnotations;     // groupes, note et repli, voir takeAnnotations
    struct SavedLink { std::string fromNode, fromPort, toNode, toPort; };
    std::vector<SavedLink> mSavedLinks;
    std::map<std::string, std::vector<std::string>> mOver;      // par objet : ce qui l'habillait par-dessus ce nœud
    bool mWasShown = false;                                     // une scène, et elle était à l'image
    float mSavedPosX = 0, mSavedPosY = 0;
    bool mHasSavedPos = false;
};

} // namespace bbfx
