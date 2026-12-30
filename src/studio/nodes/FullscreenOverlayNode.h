#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreRectangle2D.h>
#include <OgreMaterial.h>

namespace bbfx {

/// Image plein écran posée devant la scène, quelle que soit la caméra : un rectangle à la taille
/// de l'écran. Sa matière est copiée pour que l'opacité ne vaille que pour ce nœud.
/// Attachée à la caméra (`camera_locked`), l'image garde sa place dans la vue mais tient une vraie
/// profondeur : ce qui est plus près que `distance` passe devant elle.
class FullscreenOverlayNode : public AnimationNode {
public:
    FullscreenOverlayNode(const std::string& name, Ogre::SceneManager* scene);
    ~FullscreenOverlayNode() override;

    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "FullscreenOverlayNode"; }

    Ogre::Rectangle2D*  getScreenQuad()   const { return mScreenQuad; }
    const std::string& getCurrentMaterialName() const { return mCurrentMaterialName; }

private:
    Ogre::SceneManager* mScene = nullptr;
    Ogre::Rectangle2D*  mScreenQuad = nullptr;
    Ogre::SceneNode*    mScreenQuadNode = nullptr;
    Ogre::MaterialPtr   mClonedMaterial;        // Holds the clone (mOwnsClone=true) OR an alias to a live producer material (mOwnsClone=false).
    std::string         mClonedMaterialName;
    bool                mOwnsClone = false;     // v3.5.2 Lot AU.25 — false when mClonedMaterial aliases a live upstream producer material (must NOT MaterialManager::remove() it).

    bool        mLocked = false;
    ParamSpec   mSpec;
    std::string mCurrentMaterialName;
    float       mPrevAlpha = -1.0f;        // -1 forces first apply
    bool mOpenGround = false;               ///< l'image reliée n'a pas de fond : ce qui est derrière se voit

    static int  sCounter;

    void rebuildScreenQuad();
    void destroyScreenQuad();
    void applyMaterial(const std::string& name, bool live);
    /// v3.5.2 Sprint S8 Lot AC — Pattern 3 consumer. `outLive` is set true when
    /// the resolved material comes from a runtime producer's `material_out`
    /// mirror (TextureBlend, VideoCrossfade, TheoraClip, …) — the caller must
    /// then bind it WITHOUT cloning so the producer's live TUS mutations
    /// (scrolls, texture name swaps) are visible on the overlay quad.
    std::string resolveMaterialFromSource(bool& outLive);
};

} // namespace bbfx
