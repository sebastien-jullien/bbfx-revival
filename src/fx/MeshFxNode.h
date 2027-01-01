#pragma once

#include "../core/AnimationNode.h"
#include "../core/ParamSpec.h"
#include "SoftwareVertexShader.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Un nœud qui déforme les objets reliés à son entrée `entity`. Chacun est remplacé à l'image par une copie de son
/// maillage, qui suit sa place, sa matière et sa visibilité ; la sous-classe dit comment la copie se déforme.
class MeshFxNode : public AnimationNode {
public:
    void setEnabled(bool en) override;
    void cleanup() override;
    void onLinkChanged() override;
    void enable();
    void disable();
    /// Usage par script, sans objet du graphe : déforme une copie du maillage sous le nom donné
    /// à la construction. Le script crée lui-même l'objet qui la montre.
    void deformOwnCopy();
    /// Maillage montré à la place d'un objet relié ; vide s'il n'est pas déformé.
    std::string shownFor(const std::string& object) const {
        const auto found = mClones.find(object);
        return isEnabled() && found != mClones.end() && found->second.worn ? found->second.cloneMeshName : std::string();
    }

protected:
    /// `fallbackMesh` sert si l'objet ne nomme pas de maillage ; `prefix` commence le nom des copies.
    MeshFxNode(const std::string& name, std::string fallbackMesh, std::string prefix);
    /// Ajoute l'entrée `entity` et son miroir : à appeler à la fin du constructeur.
    void declareTarget();
    /// Tient les copies à jour ; à appeler au début de chaque calcul.
    void follow();
    virtual std::unique_ptr<SoftwareVertexShader> makeShader(const std::string& mesh, const std::string& clone) = 0;
    /// Le modèle à copier : celui de l'objet relié.
    virtual std::string meshOf(const std::string& targetName);
    /// La copie porte les matières de l'objet relié ; sinon elle garde celles de son modèle.
    virtual bool wearsTarget() const { return true; }

    struct FxClone {
        std::unique_ptr<SoftwareVertexShader> shader;
        std::string sourceMesh, cloneMeshName, entityName, sceneNodeName;
        Ogre::ResourceHandle sourceHandle = 0;      // un modèle refait sous le même nom se recopie
        bool entityCreated = false;
        bool worn = false;          // elle remplace l'objet à l'écran
        bool shown = true;          // elle se voit : sinon rien à calculer
    };
    std::map<std::string, FxClone> mClones;     // par nom de l'objet déformé
    std::string mFallbackMesh, mPrefix;
    ParamSpec mSpec;

private:
    void linkedObjects();
    void makeClones();
    void createDeferredEntities();
    void placeClones();
    /// Une seule déformation habille un objet : la dernière reliée parmi celles qui sont allumées et prêtes.
    bool wins(const std::string& object) const;
    void addCloneForTarget(const std::string& targetName, const std::string& mesh);
    void removeClone(const std::string& targetName);
    void setCloneVisible(const std::string& targetName, bool vis);
    class SceneObjectNode* findTargetSceneObj(const std::string& targetName);

    std::vector<std::string> mTargetNodeNames;
    std::map<std::string, unsigned> mRanks;         // rang de chaque liaison : le plus grand est le dernier relié
    std::map<std::string, std::string> mRefused;    // modèle qui n'a pas pu être copié, par objet
    std::string mSaid;                              // dernière erreur dite par `follow`
    bool mOther = false;                            // un nœud relié n'est pas un objet 3D
};

} // namespace bbfx
