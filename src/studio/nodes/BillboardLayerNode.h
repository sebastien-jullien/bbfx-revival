#pragma once

#include "MaterialOpacity.h"
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreBillboardSet.h>
#include <OgreMaterial.h>

namespace bbfx {

/// BillboardLayerNode — 3D companion to FullscreenOverlayNode. Reproduces the
/// BBFx 2006 `Object:fromBillboard(material, 720, 576)` pattern (cf. object.lua:90-108):
/// a single Billboard placed in the scene at a configurable position, with
/// either camera-facing (BBT_POINT) or perpendicular-common (BBT_PERPENDICULAR_COMMON)
/// orientation for oblique 3D layering.
class BillboardLayerNode : public AnimationNode {
public:
    BillboardLayerNode(const std::string& name, Ogre::SceneManager* scene);
    ~BillboardLayerNode() override;

    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    std::optional<std::pair<float, float>> knownRange(const std::string& port) const override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "BillboardLayerNode"; }

    Ogre::SceneNode*    getSceneNode()    const { return mSceneNode; }
    Ogre::BillboardSet* getBillboardSet() const { return mBillboardSet; }

private:
    Ogre::SceneManager* mScene = nullptr;
    Ogre::SceneNode*    mSceneNode = nullptr;
    Ogre::BillboardSet* mBillboardSet = nullptr;
    Ogre::MaterialPtr   mClonedMaterial;
    std::string         mClonedMaterialName;
    bool                mOwnsClone = false;   // faux : la matière d'un mélange, montrée telle quelle
    Ogre::ResourceHandle mSourceHandle = 0;     ///< la matière d'origine : refaite sous le même nom, elle se recopie
    std::vector<std::string> mWraps;            ///< matières faites ici pour montrer une texture

    ParamSpec mSpec;
    std::string mCurrentMaterialName;
    float mCurrentWidth  = 720.0f;
    float mCurrentHeight = 576.0f;
    bool  mFaceCamera = true;
    bool  mPrevFaceCamera = true;
    float mShownWide = -1.0f, mShownHigh = -1.0f;      ///< taille posée
    Fade mFade;
    bool mOpenGround = false;               ///< l'image reliée n'a pas de fond : ce qui est derrière se voit

    static int sCounter;

    void rebuildBillboard();
    void destroyBillboard();
    void applyMaterial(const Ogre::MaterialPtr& base, bool live);
    /// Comme celui de FullscreenOverlayNode.
    std::string resolveMaterialFromSource(bool& outLive, bool& linked);
};

} // namespace bbfx
