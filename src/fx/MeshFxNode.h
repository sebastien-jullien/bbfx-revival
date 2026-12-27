#pragma once

#include "../core/AnimationNode.h"
#include "../core/ParamSpec.h"
#include "SoftwareVertexShader.h"

#include <map>
#include <memory>
#include <string>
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

protected:
    /// `fallbackMesh` sert si l'objet ne nomme pas de maillage ; `prefix` commence le nom des copies.
    MeshFxNode(const std::string& name, std::string fallbackMesh, std::string prefix);
    /// Ajoute l'entrée `entity` et son miroir : à appeler à la fin du constructeur.
    void declareTarget();
    /// Tient les copies à jour ; à appeler au début de chaque calcul.
    void follow();
    virtual std::unique_ptr<SoftwareVertexShader> makeShader(const std::string& mesh, const std::string& clone) = 0;

    struct FxClone {
        std::unique_ptr<SoftwareVertexShader> shader;
        std::string cloneMeshName, entityName, sceneNodeName;
        bool entityCreated = false;
    };
    std::map<std::string, FxClone> mClones;     // par nom de l'objet déformé
    std::string mFallbackMesh, mPrefix;
    ParamSpec mSpec;

private:
    void createDeferredEntities();
    void resolveTargets();
    void addCloneForTarget(const std::string& targetName);
    void removeClone(const std::string& targetName);
    void setCloneVisible(const std::string& targetName, bool vis);
    class SceneObjectNode* findTargetSceneObj(const std::string& targetName);

    std::vector<std::string> mTargetNodeNames;
};

} // namespace bbfx
