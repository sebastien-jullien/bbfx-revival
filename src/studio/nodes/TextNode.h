#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/OwnMatter.h"

#include <OgreMesh.h>

#include <memory>
#include <string>

namespace Ogre { class Entity; class SceneManager; class SceneNode; }

namespace bbfx {

/// Un texte en volume ou à plat, dont chaque lettre bouge pour elle-même (text.glsl).
class TextNode : public AnimationNode {
public:
    TextNode(const std::string& name, Ogre::SceneManager* scene);
    ~TextNode() override;
    void update() override;
    void restartAt(double) override { mPace.restart(); }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "TextNode"; }

private:
    void build();
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    Ogre::Entity* mEntity = nullptr;
    Ogre::MeshPtr mMesh;
    std::unique_ptr<OwnMatter> mMatter;
    std::string mBuilt;
    float mWide = 1.0f, mHigh = 1.0f;
    ParamSpec mSpec;
    Pace mPace;
};

} // namespace bbfx
