#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/Pace.h"
#include "../../core/ParamSpec.h"
#include <OgreSceneManager.h>
#include <OgreCamera.h>
#include <optional>
namespace bbfx {
class CameraNode : public AnimationNode {
public:
    CameraNode(const std::string& name, Ogre::SceneManager* scene);
    void update() override;
    void restartAt(double seconds) override { mTime = seconds; mFlyPos = 0.0f; mFlyDir = 1.0f; mAimed = mTracked = mTransitioning = false; mPace.restart(); }
    void setEnabled(bool en) override;
    void cleanup() override;
    std::string getTypeName() const override { return "CameraNode"; }

    /// When true, the editor camera is active and CameraNode should not
    /// modify the camera position/orientation (but still computes values).
    static bool sEditorCameraActive;

    /// Access the underlying OGRE camera (used by FullscreenOverlayNode for
    /// camera-locked attach in v3.5.2).
    Ogre::Camera* getCamera() const { return mCamera; }

    /// Position calculée par le mode en cours, même quand la caméra de l'éditeur a la main.
    Ogre::Vector3 getPosition() const { return mOwnNode ? mOwnNode->getPosition() : Ogre::Vector3::ZERO; }

    Ogre::Quaternion getOrientation() const { return mOwnNode ? mOwnNode->getOrientation() : Ogre::Quaternion::IDENTITY; }

private:
    Ogre::SceneManager* mScene;
    Ogre::Camera* mCamera = nullptr;
    Ogre::SceneNode* mScriptPlace = nullptr;    // sans le Studio : support que le script avait donné à la caméra
    Ogre::SceneNode* mOwnNode = nullptr;
    ParamSpec mSpec;
    Pace mPace;
    double mTime = 0.0;
    float mOriginalFov = 45.0f;

    // Ce que la caméra vise ; fixé d'un coup au premier objet, puis suivi lentement
    Ogre::Vector3 mAim = Ogre::Vector3::ZERO;
    bool mAimed = false;
    bool mTracked = false;      // le suivi a trouvé son objet

    // Fly-through state
    float mFlyPos = 0.0f;
    float mFlyDir = 1.0f;

    // Shake state
    float mShakeDecay = 0.0f;

    // Transition state
    std::string mPrevMode;        // D12 — détection de changement de mode pour armer une transition
    bool mTransitioning = false;
    float mTransitionElapsed = 0.0f;
    float mTransitionDuration = 1.0f;
    Ogre::Vector3 mTransitionStartPos;
    Ogre::Vector3 mTransitionEndPos;
    Ogre::Quaternion mTransitionStartOri;
    Ogre::Quaternion mTransitionEndOri;
    float mTransitionStartFov = 45.0f;
    float mTransitionEndFov = 45.0f;
    float mShownFov = 45.0f;      // angle posé à la dernière image

    /// Rend la caméra au décor, avec son angle d'origine.
    void giveBack();
    /// Milieu du premier objet visible du décor.
    std::optional<Ogre::Vector3> middleOfObject() const;
    void followAim(float dt);
    void updateOrbit(float radius, float speed, float height);
    void updateFlyThrough(float dt, float speed, int axis);
    void updateShake(float intensity);
    /// Rend l'angle de vue qui compense la distance.
    float updateDollyZoom(float speed, float targetDist, float fov);
    void updateTrack(float dt, float damping, float distance);
    void updateCrane(float radius, float amplitude, float speed);
    /// Rend l'angle de vue du passage d'un mode à l'autre.
    float updateTransition(float dt);
};
} // namespace bbfx
