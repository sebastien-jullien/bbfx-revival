#pragma once

#include "../../core/NodeSettings.h"
#include "../render/Lamp.h"

#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreLight.h>

namespace bbfx {

/// Une lumière : ampoule, soleil ou projecteur. Un projecteur vise une direction, ou le nœud relié à
/// `target`. Portée, ombre, motif et faisceau n'agissent que dans le rendu HDR.
class LightNode : public AnimationNode {
public:
    LightNode(const std::string& name, Ogre::SceneManager* scene);
    ~LightNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "LightNode"; }
    Ogre::SceneNode* getSceneNode() const { return mSceneNode; }

private:
    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mSceneNode = nullptr;
    Ogre::Light* mLight = nullptr;
    Lamp mLamp;
    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mDiffuse;
};

} // namespace bbfx
