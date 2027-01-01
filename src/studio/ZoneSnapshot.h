#pragma once

#include "WarpProfile.h"
#include "BlendProfile.h"
#include "SurfaceMap.h"
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace Ogre { class Camera; }

namespace bbfx {

class OutputManager;

/// Per-zone warp/blend state captured at a point in time.
struct ZoneSceneEntry {
    int          zoneId       = -1;
    WarpProfile  warp;
    bool         warpEnabled  = false;
    BlendProfile blend;
    bool         blendEnabled = false;

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);
};

/// Captures zone warp/blend + main camera state for scene switching.
/// Parallel to DagSnapshot but for spatial configuration.
/// (v3.4 Lot O — EPIC-159)
class ZoneSnapshot {
public:
    ZoneSnapshot();

    /// Capture current state from SurfaceMap zones and OGRE camera.
    /// `scene` : celle à qui appartient la caméra, vide pour le décor commun.
    void capture(const SurfaceMap& map, const Ogre::Camera* cam, const std::string& scene);
    /// Inconnue dans un projet d'avant.
    const std::optional<std::string>& scene() const { return mScene; }
    void renameScene(const std::string& from, const std::string& to) { if (mScene == from) mScene = to; }

    /// Interpolate between two snapshots and apply to SurfaceMap + OutputManager + Camera.
    /// t = 0.0 → 100% a, t = 1.0 → 100% b.
    static void apply(const ZoneSnapshot& a, const ZoneSnapshot& b, float t,
                      SurfaceMap& map, OutputManager& mgr, Ogre::Camera* cam);

    /// JSON serialisation.
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

    bool empty() const { return mEntries.empty(); }
    int zoneCount() const { return static_cast<int>(mEntries.size()); }

    const std::vector<ZoneSceneEntry>& getEntries() const { return mEntries; }

    float camPosX() const { return mCamera.position[0]; }
    float camPosY() const { return mCamera.position[1]; }
    float camPosZ() const { return mCamera.position[2]; }
    float camFov()  const { return mCamera.fov; }

private:
    std::vector<ZoneSceneEntry> mEntries;
    ZoneCamera mCamera{{0.f, 5.f, 10.f}, 0.f, 0.f, 60.f};
    std::optional<std::string> mScene;
    bool mAimed = false;        ///< la direction est connue ; elle ne l'est pas dans un projet d'avant

    /// Find entry by zoneId (nullptr if not found).
    static const ZoneSceneEntry* findEntry(const std::vector<ZoneSceneEntry>& entries, int zoneId);
};

} // namespace bbfx
