#pragma once

#include "../SurfaceMap.h"
#include "ProjectionGesture.h"
#include <imgui.h>
#include <functional>
#include <string>
#include <vector>

namespace bbfx {

class OutputManager;
class StudioEngine;
class PerformanceModePanel;
struct OutputSlot;

/// 2D surface zone editor (v3.4 Lot E).
///
/// Shows a top-view canvas with the physical projection surface.
/// Zones are displayed as coloured rectangles and can be dragged, resized,
/// and assigned to output slots.
class SurfaceEditorPanel {
public:
    SurfaceEditorPanel() = default;
    ~SurfaceEditorPanel();

    void setSurfaceMap(SurfaceMap* sm)          { mSurfaceMap = sm; }
    void setOutputManager(OutputManager* mgr)   { mOutputManager = mgr; }
    void setPerformanceModePanel(PerformanceModePanel* p) { mPerfPanel = p; }
    /// Donne les accords de la timeline, pour « Capture Scene ».
    std::function<std::vector<std::string>()> chordNames;

    /// Render the panel.  Call every frame when the panel is visible.
    void render(StudioEngine* engine);

private:
    // ── Canvas helpers ───────────────────────────────────────────────────────
    void renderCanvas(ImVec2 canvasPos, ImVec2 canvasSize);
    void renderToolbar(StudioEngine* engine);
    void renderProperties(StudioEngine* engine);
    /// Déformation et fondu propres à la zone.
    void renderZoneProjection(Zone& zone);
    void removeSelectedZone();
    /// Un geste commence sur une zone, puis se termine : ce qu'il a déplacé s'annule d'un coup.
    void beginGesture(const Zone& zone) { mBefore = zone; }
    void endGesture(const Zone& zone);
    /// À appeler après chaque champ de la zone.
    void fieldGesture(const Zone& before, const Zone& zone);

    // ── Zone interaction ─────────────────────────────────────────────────────
    /// Returns zone id at canvas-local position, -1 if none.
    int zoneAtPos(float cx, float cy) const;
    /// Converts canvas pixel offset to normalised zone coords.
    ImVec2 canvasToNorm(ImVec2 canvasPos, ImVec2 canvasSize, ImVec2 screenPos) const;

    // ── State ────────────────────────────────────────────────────────────────
    SurfaceMap*             mSurfaceMap    = nullptr;
    OutputManager*          mOutputManager = nullptr;
    PerformanceModePanel*   mPerfPanel     = nullptr;

    int  mSelectedZoneId = -1;
    bool mDragging       = false;
    bool mResizing       = false;
    int  mResizeHandle   = -1; ///< 0-7: TL,T,TR,R,BR,B,BL,L

    /// Drag/resize origin (normalised).
    float mDragOriginX = 0.f, mDragOriginY = 0.f;
    float mDragZoneX   = 0.f, mDragZoneY   = 0.f;
    float mDragZoneW   = 0.f, mDragZoneH   = 0.f;
    Zone  mBefore;               ///< Zone au début du geste en cours
    ProjectionGesture mGesture;  ///< déformation et bords fondus

    // Background image (optional preview).
    std::string mLoadedBgPath;
    ImTextureID  mBgTexture = 0;

    // Zone colours (cycle).
    static const ImVec4 kZoneColors[];
    static const int    kNumZoneColors;
};

} // namespace bbfx
