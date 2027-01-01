#pragma once

#include "../SurfaceMap.h"
#include "ProjectionGesture.h"
#include <imgui.h>
#include <functional>
#include <optional>
#include <string>
#include <utility>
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

    /// Place du plan à l'écran, à la dernière image : x, y, largeur, hauteur.
    ImVec4 getPlanRect() const { return mPlanRect; }

    /// Render the panel.  Call every frame when the panel is visible.
    void render(StudioEngine* engine);
    /// Le plan vient de changer : ni zone choisie, ni geste en cours.
    void forget();

    // Les gestes des boutons, chacun annulable d'un coup, sorties comprises.
    void addZone(float x, float y, float w, float h);
    void removeAllZones();
    void setPicture(const std::string& path);

private:
    // ── Canvas helpers ───────────────────────────────────────────────────────
    void renderCanvas(ImVec2 canvasPos, ImVec2 canvasSize);
    void renderToolbar(StudioEngine* engine);
    void renderProperties(StudioEngine* engine);
    /// Déformation et fondu propres à la zone.
    void renderZoneProjection(Zone& zone);
    void removeSelectedZone();
    /// Un geste commence sur une zone, puis se termine : ce qu'il a déplacé s'annule d'un coup.
    void endGesture(const Zone& before, const Zone& zone);
    /// À appeler après chaque champ de la zone.
    void fieldGesture(const Zone& before, const Zone& zone);
    /// Termine le champ en cours, qui peut ne plus être dessiné.
    void closeField();

    /// Le plan entier : zones, sorties qui les montrent, déformations et fondus.
    struct Plan {
        SurfaceMap map;
        OutputManager::Projection projection;
        std::vector<std::pair<int, int>> shown;     ///< sortie, zone qu'elle montre
    };
    Plan plan() const;
    void put(const Plan& wanted);
    /// Un geste qui change le plan en une fois ; Ctrl+Z rend tout ce qu'il a changé.
    void change(const std::string& title, const std::function<void()>& gesture);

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
    ImVec4 mPlanRect{};
    ImVec2 mMenuAt{};            ///< où le menu du plan a été demandé, en parts du plan
    bool mDragging       = false;
    bool mResizing       = false;
    int  mResizeHandle   = -1; ///< 0-7: TL,T,TR,R,BR,B,BL,L

    /// Drag/resize origin (normalised).
    float mDragOriginX = 0.f, mDragOriginY = 0.f;
    float mDragZoneX   = 0.f, mDragZoneY   = 0.f;
    float mDragZoneW   = 0.f, mDragZoneH   = 0.f;
    Zone  mBefore;               ///< Zone au début du glissé en cours
    std::optional<Zone> mFieldBefore;                       ///< zone au début du champ en cours
    std::optional<std::pair<float, float>> mSizeBefore;     ///< taille du plan au début du champ en cours
    ProjectionGesture mGesture;  ///< déformation et bords fondus

    // Background image (optional preview).
    std::string mLoadedBgPath;
    ImTextureID  mBgTexture = 0;

    // Zone colours (cycle).
    static const ImVec4 kZoneColors[];
    static const int    kNumZoneColors;
};

} // namespace bbfx
