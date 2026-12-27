#pragma once
#include "../StudioEngine.h"
#include "../viewport/ViewportCameraController.h"
#include "../viewport/ViewportPicker.h"
#include "../viewport/ViewportGrid.h"
#include "../viewport/ViewportGizmo.h"
#include "../viewport/ViewportToolbar.h"
#include <cstdint>
#include <memory>
#include <functional>
#include <string>

namespace bbfx {

/// Displays the OGRE RenderTexture inside a dockable ImGui panel.
/// Handles dynamic resize, camera interaction, picking, gizmos, grid.
class ViewportPanel {
public:
    explicit ViewportPanel(StudioEngine* engine);

    /// Called once per frame before ImGui rendering: syncs size + triggers OGRE render.
    void updateOgreRender();

    /// Called inside the ImGui frame to draw the panel.
    void render();

    /// Force RenderTexture resize on next render (call after Performance Mode exit).
    void invalidateSize() { mLastWidth = 0; mLastHeight = 0; }

    /// Access to the camera controller for external actions (focus, reset, etc.).
    ViewportCameraController* getCameraController() { return mCameraController.get(); }

    /// Access to the picker for external selection sync.
    ViewportPicker* getPicker() { return mPicker.get(); }

    /// Access to the gizmo for tool switching from StudioApp.
    ViewportGizmo* getGizmo() { return mGizmo.get(); }

    /// Access to the toolbar.
    ViewportToolbar& getToolbar() { return mToolbar; }

    /// Check if viewport is currently hovered by mouse.
    bool isHovered() const { return mIsHovered; }

    /// Check if FPS camera mode is active (RMB held, cursor locked).
    bool isFpsCaptured() const { return mFpsCaptured; }

    /// Set callback for scene object creation from viewport (Add Object, drag-drop, duplicate).
    using CreateSceneObjectFn = std::function<void(const std::string& meshFile, float x, float y, float z)>;
    void setCreateSceneObjectCallback(CreateSceneObjectFn fn) { mCreateSceneObjectFn = std::move(fn); }

    /// Set callback for applying FX to selected object from viewport.

    /// Set callback for duplicating the selected object.
    using DuplicateFn = std::function<void(const std::string& nodeName)>;
    void setDuplicateCallback(DuplicateFn fn) { mDuplicateFn = std::move(fn); }
    void setDeleteCallback(DuplicateFn fn) { mDeleteFn = std::move(fn); }

    /// Montre ce nœud comme choisi : contour, poignées et cible de la caméra. Vide : rien.
    void showSelected(const std::string& nodeName);
    Ogre::Vector3 getCameraPosition() const;
    /// Cadre l'objet choisi.
    void focusSelected();

    /// Set callback for creating an arbitrary node type from viewport (particle, compositor, texture, material).
    /// targetNode is optional — if set, an entity link is created from targetNode to the new node.
    using CreateNodeFn = std::function<void(const std::string& nodeType, const std::string& paramValue,
                                             const std::string& targetNode)>;
    void setCreateNodeCallback(CreateNodeFn fn) { mCreateNodeFn = std::move(fn); }

    /// Compute the 3D position from viewport coordinates by ray-plane intersection (XZ plane).
    Ogre::Vector3 viewportDropPosition(float normalizedX, float normalizedY) const;

private:
    void syncSize();

    StudioEngine* mEngine;
    uint32_t mLastWidth  = 0;
    uint32_t mLastHeight = 0;
    uint32_t mPendingW   = 0;
    uint32_t mPendingH   = 0;
    bool mIsHovered      = false;
    bool mRightMouseDown = false;
    bool mFpsCaptured    = false;  // true while RMB-held FPS mode with cursor locked
    bool mFpsFirstFrame  = false; // skip first delta after entering FPS mode
    bool mWasLockOn      = false; // track CTRL lock-on state transitions
    float mSavedMouseX   = 0;     // cursor position saved on RMB press
    float mSavedMouseY   = 0;
    float mLookTravel = 0, mLookTime = 0;   // mouvement et durée depuis l'appui
    ImVec2 mMenuPos{0, 0}, mMenuAt{0.5f, 0.5f};   // menu du clic droit : à l'écran, puis dans l'image (0 à 1)

    // Sub-systems
    std::unique_ptr<ViewportCameraController> mCameraController;
    std::unique_ptr<ViewportPicker> mPicker;
    std::unique_ptr<ViewportGrid> mGrid;
    std::unique_ptr<ViewportGizmo> mGizmo;
    ViewportToolbar mToolbar;

    // Callbacks for scene operations
    CreateSceneObjectFn mCreateSceneObjectFn;
    /// Objet visé par une dépose : celui sous la souris, sinon celui déjà choisi.
    std::string objectUnderDrop(const ImVec2& imageMin, const ImVec2& imageMax);
    /// Ouvre le menu du clic droit à cet endroit de l'image.
    void openMenu(const ImVec2& at, const ImVec2& imageMin, const ImVec2& imageMax);
    DuplicateFn mDuplicateFn, mDeleteFn;
    CreateNodeFn mCreateNodeFn;
};

} // namespace bbfx
