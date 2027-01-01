#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/Stage.h"

namespace bbfx {

/// Une scène du spectacle : un décor à part, avec ses nœuds, sa caméra et ses effets d'image
/// (OBJ-360-130). Une seule est à l'image, deux pendant un passage ; les autres dorment.
///
/// Le nœud lui-même vit dans le décor commun : il reste calculé quand sa scène dort, pour
/// qu'un lien puisse l'appeler. Ses nœuds sont ceux créés dans son décor (AnimationNode::getStage).
class SceneNode : public AnimationNode {
public:
    explicit SceneNode(const std::string& name);
    std::string getTypeName() const override { return "SceneNode"; }
    void update() override;
    void cleanup() override;
    /// Une scène éteinte quitte l'image.
    void setEnabled(bool en) override;

    const std::shared_ptr<Stage>& getScenery() const { return mScenery; }
    bool isShown() const;
    /// Son passage d'entrée, quand rien d'autre n'est demandé.
    StageTransition getTransition() const;
    /// La met à l'image par son passage : tout de suite (0), au prochain temps (1), à la mesure (4).
    void show(int grid = 0) const;

    /// Le SceneNode de ce nom, ou nul.
    static SceneNode* find(const std::string& name);
    /// Nom de la scène à l'image, vide si c'est le décor commun.
    static std::string shownName();
    /// La remet à l'image, si elle existe et si aucune autre n'y est : une annulation qui la recrée la montre comme avant.
    static void showAgain(const std::string& name);
    /// Nœuds d'une scène, sans elle.
    static std::vector<std::string> members(const std::string& scene);

private:
    ParamSpec mSpec;
    std::shared_ptr<Stage> mScenery;
    bool mCalled = false;
    bool mShown = false;
};

} // namespace bbfx
