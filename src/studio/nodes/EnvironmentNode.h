#pragma once

#include "../../core/NodeSettings.h"

#include <OgreMaterial.h>
#include <OgreRectangle2D.h>

#include <memory>

namespace Ogre { class Entity; class SceneManager; class SceneNode; }

namespace bbfx {

/// Ce qui entoure un décor : une image 360° qui éclaire et se reflète dans les matières physiques, le
/// fond visible, et un sol qui peut refléter la scène.
class EnvironmentNode : public AnimationNode {
public:
    EnvironmentNode(const std::string& name, Ogre::SceneManager* scene);
    ~EnvironmentNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "EnvironmentNode"; }

private:
    void giveBack();
    void updateFloor();
    void showParts(bool shown);

    Ogre::SceneManager* mScene;
    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mAmbient;

    std::unique_ptr<Ogre::Rectangle2D> mSky;        // fond
    Ogre::MaterialPtr mSkyMaterial;
    Ogre::Entity* mFloor = nullptr;
    Ogre::SceneNode* mFloorNode = nullptr;
    Ogre::MaterialPtr mFloorMaterial;
    std::string mFloorMatter;                       // matière dont mFloorMaterial est la copie
    Ogre::ResourceHandle mFloorSource = 0;
    float mRough = 0.5f, mRelief = 1.0f;            // ses mesures d'origine
    bool mBackground = false;
};

} // namespace bbfx
