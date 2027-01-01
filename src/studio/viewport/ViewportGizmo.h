#pragma once
#include <OgreSceneManager.h>
#include <OgreCamera.h>
#include <OgreManualObject.h>
#include <OgreSceneNode.h>
#include <OgreVector.h>
#include <OgreQuaternion.h>
#include <string>

#include "../commands/TransformCommands.h"

namespace bbfx {

class AnimationNode;

/// 3D transformation gizmo rendered in the viewport.
/// Supports translate, rotate, and scale modes with undo/redo integration.
class ViewportGizmo {
public:
    enum class Tool { None, Translate, Rotate, Scale };
    enum class Space { World, Local };

    ViewportGizmo(Ogre::SceneManager* sm, Ogre::Camera* cam);
    ~ViewportGizmo();

    /// Set the target object + corresponding DAG node for transformation.
    void setTarget(Ogre::SceneNode* node, AnimationNode* dagNode);
    void clearTarget();
    bool hasTarget() const { return mTarget != nullptr; }
    const AnimationNode* getNode() const { return mDAGNode; }

    void setTool(Tool t);
    Tool getTool() const { return mTool; }
    void setSpace(Space s) { mSpace = s; }
    Space getSpace() const { return mSpace; }
    void setSnap(bool enabled, float gridSize = 1.0f) { mSnap = enabled; mSnapSize = gridSize; }

    /// Input handlers. Return true if the gizmo consumed the event.
    bool handleMouseDown(float vpX, float vpY, int button);
    bool handleMouseMove(float vpX, float vpY, float dx, float dy, bool ctrlDown);
    bool handleMouseUp(int button);

    /// Update gizmo position/scale each frame.
    void update();

    /// Is a drag currently in progress?
    bool isDragging() const { return mDragging; }

    /// Termine le geste en cours, à la souris ou aux touches : il s'annule alors comme les autres.
    void settle();
    /// Le défait : l'objet retrouve sa place d'avant.
    void cancel();

    // ── Keyboard mode (G/R/S) ─────────────────────────────────────────────────
    void startKeyboardTransform(Tool tool);
    void constrainAxis(int axis); // 0=X, 1=Y, 2=Z
    bool isInKeyboardMode() const { return mKeyboardMode; }

private:
    Ogre::SceneManager* mScene;
    Ogre::Camera* mCamera;

    Ogre::SceneNode* mTarget = nullptr;
    AnimationNode* mDAGNode = nullptr;

    Tool  mTool  = Tool::Translate;
    Space mSpace = Space::World;
    bool  mSnap  = false;
    float mSnapSize = 1.0f;

    // Gizmo visual
    Ogre::ManualObject* mGizmoObj = nullptr;
    Ogre::SceneNode* mGizmoNode = nullptr;

    // Drag state
    bool mDragging = false;
    int  mDragAxis = -1;       // 0=X, 1=Y, 2=Z, kAllAxes=les trois, -1=none
    static constexpr int kAllAxes = 3;
    Ogre::Vector3 mGrabbed{0, 0, 0};   // du centre au point saisi sur un cercle
    int mHighlightAxis = -1;
    Placement mStart;                  // place au début du geste, pour l'annulation
    Ogre::Vector3 mTravel{0, 0, 0};    // mouvement cumulé depuis : l'aimantation s'applique à lui, pas à chaque pixel
    void beginGesture() { mStart = placementOf(*mDAGNode); mTravel = Ogre::Vector3::ZERO; }

    // Keyboard mode
    bool mKeyboardMode = false;
    int  mConstrainedAxis = -1; // -1=free, 0=X, 1=Y, 2=Z

    void buildGizmo();
    void buildTranslateGizmo();
    void buildRotateGizmo();
    void buildScaleGizmo();

    int hitTestAxis(float vpX, float vpY);
    /// Cercle de rotation sous la souris, ou -1.
    int hitTestCircle(const Ogre::Ray& ray, const Ogre::Vector3& center, float radius);
    /// Sens d'une direction du décor à l'écran : (0, 0) si elle s'éloigne tout droit de la caméra.
    Ogre::Vector2 onScreen(const Ogre::Vector3& from, const Ogre::Vector3& along) const;
    Ogre::Vector3 getAxisVector(int axis) const;
    float projectMouseOnAxis(float dx, float dy, int axis);

    /// Outil réellement utilisable sur la cible : une lampe ne fait que se déplacer.
    Tool usableTool() const;
    /// Applique le mouvement de la souris à la cible.
    void drag(float dx, float dy, bool snap);
    void applyTranslate(float dx, float dy, bool snap);
    void applyRotate(float dx, float dy, bool snap);
    void applyScale(float dx, float dy, bool snap);

    /// Ferme le geste ; faux s'il n'y en avait pas.
    bool endGesture();
};

} // namespace bbfx
