#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/Lamp.h"

#include <OgreLight.h>
#include <OgreMaterial.h>

#include <memory>
#include <vector>

namespace Ogre { class BillboardSet; class SceneManager; class SceneNode; }

namespace bbfx {

/// Une rampe de projecteurs commandée comme un seul : en ligne, en cercle ou en grille, chaque lampe
/// décalée de la précédente dans la poursuite, le balayage et le dégradé de couleur.
class LightRigNode : public AnimationNode {
public:
    LightRigNode(const std::string& name, Ogre::SceneManager* scene);
    ~LightRigNode() override;
    void update() override;
    void restartAt(double) override { mPace.restart(); }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "LightRigNode"; }

    static constexpr int kMostLamps = 16;

private:
    struct Spot { Ogre::Light* light = nullptr; Ogre::SceneNode* node = nullptr; Lamp lamp; };
    void setCount(int count);
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mRoot = nullptr;
    std::vector<std::unique_ptr<Spot>> mSpots;      // `dress` garde l'adresse de chaque Lamp
    Ogre::BillboardSet* mGlows = nullptr;           // la source, visible
    Ogre::MaterialPtr mGlowMaterial;
    ParamSpec mSpec;
    Pace mPace;
    std::unique_ptr<ColorSetting> mColor, mSecond;
};

} // namespace bbfx
