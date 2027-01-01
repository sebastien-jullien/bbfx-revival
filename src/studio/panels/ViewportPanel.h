#pragma once
#include "../StudioEngine.h"
#include "../viewport/ViewportCameraController.h"
#include "../viewport/ViewportPicker.h"
#include "../viewport/ViewportGrid.h"
#include "../viewport/ViewportGizmo.h"
#include "../viewport/ViewportToolbar.h"
#include "../render/AdaptiveScale.h"
#include <cstdint>
#include <memory>
#include <functional>
#include <map>
#include <string>

namespace bbfx {

/// Displays the OGRE RenderTexture inside a dockable ImGui panel.
/// Handles dynamic resize, camera interaction, picking, gizmos, grid.
class ViewportPanel {
public:
    explicit ViewportPanel(StudioEngine* engine);
    ~ViewportPanel();

    /// Called once per frame before ImGui rendering: syncs size + triggers OGRE render.
    void updateOgreRender();

    /// Called inside the ImGui frame to draw the panel.
    void render();

    /// Force RenderTexture resize on next render (call after Performance Mode exit).
    void invalidateSize() { mLastWidth = 0; mLastHeight = 0; }

    /// Access to the camera controller for external actions (focus, reset, etc.).
    ViewportCameraController* getCameraController() { return mCameraController; }
    /// Celle du décor commun, que le projet enregistre ; chaque scène garde la sienne.
    ViewportCameraController* getCommonCameraController() { return mViews[nullptr].camera.get(); }
    /// La caméra de travail, ou celle du graphe, dans toutes les scènes.
    void setCameraMode(ViewportCameraController::Mode mode);

    /// Access to the picker for external selection sync.
    ViewportPicker* getPicker() { return mPicker; }

    /// Access to the gizmo for tool switching from StudioApp.
    ViewportGizmo* getGizmo() { return mGizmo; }

    /// Choix d'un objet dans la vue, quelle que soit la scène montrée.
    void setSelectionCallback(std::function<void(const std::string&)> fn);

    /// Access to the toolbar.
    ViewportToolbar& getToolbar() { return mToolbar; }

    /// Check if FPS camera mode is active (RMB held, cursor locked).
    bool isFpsCaptured() const { return mFpsCaptured; }
    /// Rend la souris prise par le bouton droit : la vue n'est plus dessinée.
    void releaseMouse();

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
    /// Place d'un point de l'écran sur l'image entière, de 0 à 1 : la vue n'en montre qu'une part si elle est étroite.
    ImVec2 pointOnImage(const ImVec2& at, const ImVec2& imageMin, const ImVec2& imageMax) const;
    /// Coins de l'image à l'écran, à la dernière image.
    const ImVec2& getImageMin() const { return mImageMin; }
    const ImVec2& getImageMax() const { return mImageMax; }

private:
    void syncSize();
    AdaptiveScale mAdaptive;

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
    ImVec2 mImageMin{0, 0}, mImageMax{0, 0};
    ImVec2 mMenuPos{0, 0}, mMenuAt{0.5f, 0.5f};   // menu du clic droit : à l'écran, puis dans l'image (0 à 1)

    /// Outils de travail dans un décor.
    struct View {
        std::unique_ptr<ViewportCameraController> camera;
        std::unique_ptr<ViewportPicker> picker;
        std::unique_ptr<ViewportGrid> grid;
        std::unique_ptr<ViewportGizmo> gizmo;
    };
    std::map<const Stage*, View> mViews;        // nul : décor commun
    const Stage* mViewed = nullptr;
    ViewportCameraController::Mode mCameraMode = ViewportCameraController::Mode::Editor;
    std::function<void(const std::string&)> mSelectionFn;
    /// Prend les outils du décor montré, et range la place de sa caméra dans sa scène.
    void followStage();

    // Outils du décor montré.
    ViewportCameraController* mCameraController = nullptr;
    ViewportPicker* mPicker = nullptr;
    ViewportGrid* mGrid = nullptr;
    ViewportGizmo* mGizmo = nullptr;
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
