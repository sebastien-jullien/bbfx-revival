#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"

#include <memory>
#include <string>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Une forme calculée point par point (sculpt.glsl) : gouttes qui fusionnent, fractales, tunnel…
/// Éclairée comme les autres objets, elle les cache et se laisse cacher par eux.
class SculptNode : public AnimationNode {
public:
    SculptNode(const std::string& name, Ogre::SceneManager* scene);
    ~SculptNode() override;
    void update() override;
    void restartAt(double) override { mPace.restart(); }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "SculptNode"; }

private:
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    std::unique_ptr<OwnMatter> mMatter;
    float mHitSize = 0.0f;
    ParamSpec mSpec;
    Pace mPace;
    std::unique_ptr<ColorSetting> mSecond;
};

} // namespace bbfx
