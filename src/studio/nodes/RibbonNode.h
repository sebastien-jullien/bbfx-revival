#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/Drawable.h"

#include <OgreHardwareVertexBuffer.h>
#include <OgreMaterial.h>

#include <deque>
#include <memory>
#include <string>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Des rubans de lumière : ils suivent un objet, les premiers grains de particules, ou une courbe
/// toute faite. Une courbe ne dépend que du temps : un retour en arrière la retrouve.
class RibbonNode : public AnimationNode {
public:
    RibbonNode(const std::string& name, Ogre::SceneManager* scene);
    ~RibbonNode() override;
    void update() override;
    void restartAt(double) override { mTrails.clear(); mClock = 0.0; mPace.restart(); }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "RibbonNode"; }

    static constexpr int kMostRibbons = 128, kPoints = 96;

private:
    struct Point { Ogre::Vector3 at; double when; };
    void resize(int ribbons);
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    Ogre::MaterialPtr mMaterial;
    Ogre::HardwareVertexBufferSharedPtr mBuffer;
    std::vector<std::deque<Point>> mTrails;     // chemins relevés, du plus récent au plus ancien
    std::vector<float> mData;
    int mRibbons = 0;
    double mClock = 0.0;                        // temps des chemins relevés
    ParamSpec mSpec;
    Pace mPace;
    std::unique_ptr<ColorSetting> mColor, mSecond;
};

} // namespace bbfx
