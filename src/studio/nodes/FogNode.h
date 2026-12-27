#pragma once

#include "../../core/NodeSettings.h"

#include <OgreSceneManager.h>

namespace bbfx {

/// L'air du décor. En rendu classique : le brouillard d'OGRE. En HDR : brume de distance, brume qui
/// traîne au sol, et poussière qui rend visibles les faisceaux.
class FogNode : public AnimationNode {
public:
    FogNode(const std::string& name, Ogre::SceneManager* scene);
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    std::string getTypeName() const override { return "FogNode"; }

private:
    void clear();

    Ogre::SceneManager* mScene;
    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor;
};

} // namespace bbfx
