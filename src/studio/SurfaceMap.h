#pragma once

#include "WarpProfile.h"
#include "BlendProfile.h"
#include <OgreQuaternion.h>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace Ogre { class Camera; }

namespace bbfx {

/// Point de vue d'une zone : sa sortie montre la scène depuis là, quelle que soit la scène en cours.
struct ZoneCamera {
    float position[3] = {0.f, 0.f, 200.f};
    float yaw = 0.f, pitch = 0.f, fov = 45.f;      ///< en degrés

    static ZoneCamera of(const Ogre::Camera& camera);
    Ogre::Quaternion orientation() const;
    bool operator==(const ZoneCamera&) const = default;
};

/// A rectangular projection zone on the physical surface.
/// All coordinates are normalised [0, 1] relative to the canvas.
struct Zone {
    int         id           = -1;
    std::string name;
    float       x            = 0.f;  ///< Left edge (normalised)
    float       y            = 0.f;  ///< Top edge (normalised)
    float       width        = 0.5f; ///< Width (normalised)
    float       height       = 0.5f; ///< Height (normalised)
    int         outputSlotId = -1;   ///< Assigned output slot (-1 = unassigned)

    // ── Camera (v3.4) ──────────────────────────────────────────────────────
    bool        customCamera = false;       ///< la sortie montre `camera`, et non sa part de l'image commune
    std::optional<ZoneCamera> camera;       ///< posée la première fois sur la vue de la scène

    // ── Warp/Blend override per-zone (v3.4) ────────────────────────────────
    WarpProfile  warpProfile;
    BlendProfile blendProfile;
    bool         warpEnabled  = false;
    bool         blendEnabled = false;

    /// Réglages propres de la sortie, gardés tant que ceux de la zone les remplacent.
    WarpProfile  outputWarp;
    BlendProfile outputBlend;
    bool         outputWarpEnabled  = false;
    bool         outputBlendEnabled = false;

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);
};

/// Manages the collection of projection zones and the shared canvas.
///
/// The canvas represents the physical projection surface(s) in 2D (top view).
/// canvasWidth × canvasHeight are in metres (default: 10 × 3).
class SurfaceMap {
public:
    SurfaceMap() = default;
    ~SurfaceMap() = default;

    // ── CRUD ────────────────────────────────────────────────────────────────

    /// Add a zone with default position (centred).
    int addZone(const std::string& name, float x, float y, float w, float h);
    /// Remove a zone by id.
    void removeZone(int id);
    /// Remet une zone retirée, sous son numéro et à sa place ; elle n'est reliée à aucune sortie.
    void putBack(Zone zone);
    /// Clear all zones.
    void clear();

    Zone*       getZone(int id);
    const Zone* getZone(int id) const;
    const std::vector<Zone>& getAllZones() const { return mZones; }
    int size() const { return static_cast<int>(mZones.size()); }

    // ── Canvas ──────────────────────────────────────────────────────────────

    float canvasWidth  = 10.f; ///< Physical width in metres
    float canvasHeight =  3.f; ///< Physical height in metres
    std::string backgroundImagePath; ///< Optional background image for the canvas

    // ── Zone/slot linkage ────────────────────────────────────────────────────

    /// Assign a zone to an output slot id.  Clears any previous assignment.
    void assignZoneToSlot(int zoneId, int outputSlotId);

    // ── JSON serialisation ───────────────────────────────────────────────────

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

private:
    std::vector<Zone> mZones;
    int mNextZoneId = 0;
};

} // namespace bbfx
