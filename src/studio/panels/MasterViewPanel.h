#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <deque>

namespace bbfx {

class StudioEngine;
class OutputManager;
class ShowLink;

/// Unified dashboard panel showing all output thumbnails, network peer
/// status & latency, and active scene indicator.  Read-only — never
/// modifies engine or network state.  (v3.4 Lot N — EPIC-158)
class MasterViewPanel {
public:
    MasterViewPanel() = default;

    void render(StudioEngine* engine, const ShowLink& link);

    /// Set the active scene name (called from StudioApp render loop / Lot P).
    void setActiveScene(const std::string& chordName, int zoneCount,
                        float camX = 0.f, float camY = 0.f, float camZ = 0.f, float camFov = 60.f);
    void clearActiveScene();

private:
    void renderOutputTiles(OutputManager* mgr);
    void renderNetworkSection(const ShowLink& link);
    void renderSceneSection();

    // ── State ────────────────────────────────────────────────────────────────
    // Active scene info (set by Lot P integration)
    std::string mActiveSceneChord;
    int         mActiveSceneZoneCount = 0;
    float       mActiveSceneCamX = 0.f, mActiveSceneCamY = 0.f, mActiveSceneCamZ = 0.f;
    float       mActiveSceneCamFov = 60.f;
};

} // namespace bbfx
