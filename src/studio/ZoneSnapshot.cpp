#include "ZoneSnapshot.h"
#include "SurfaceMap.h"
#include "OutputManager.h"
#include <OgreCamera.h>
#include <OgreSceneNode.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace bbfx {

// ── ZoneSceneEntry JSON ───────────────────────────────────────────────────────

nlohmann::json ZoneSceneEntry::toJson() const {
    return {
        {"zoneId",       zoneId},
        {"warp",         warp.toJson()},
        {"warpEnabled",  warpEnabled},
        {"blend",        blend.toJson()},
        {"blendEnabled", blendEnabled}
    };
}

void ZoneSceneEntry::fromJson(const nlohmann::json& j) {
    zoneId      = j.value("zoneId", -1);
    warpEnabled = j.value("warpEnabled", false);
    blendEnabled = j.value("blendEnabled", false);
    if (j.contains("warp"))  warp.fromJson(j["warp"]);
    if (j.contains("blend")) blend.fromJson(j["blend"]);
}

// ── ZoneSnapshot ──────────────────────────────────────────────────────────────

ZoneSnapshot::ZoneSnapshot() = default;

void ZoneSnapshot::capture(const SurfaceMap& map, const Ogre::Camera* cam, const std::string& scene) {
    mEntries.clear();
    mScene = scene;
    for (const auto& zone : map.getAllZones()) {
        ZoneSceneEntry entry;
        entry.zoneId      = zone.id;
        entry.warp        = zone.warpProfile;
        entry.warpEnabled = zone.warpEnabled;
        entry.blend       = zone.blendProfile;
        entry.blendEnabled = zone.blendEnabled;
        mEntries.push_back(entry);
    }

    if (cam) {
        mCamera = ZoneCamera::of(*cam);
        mAimed = true;
    }
}

// ── Lerp helpers ──────────────────────────────────────────────────────────────

static float lerp(float a, float b, float t) { return a * (1.f - t) + b * t; }

static float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }

static WarpProfile lerpWarp(const WarpProfile& a, const WarpProfile& b, float t) {
    WarpProfile r;
    for (int i = 0; i < 8; ++i)
        r.corners[i] = lerp(a.corners[i], b.corners[i], t);
    return r;
}

static BlendProfile lerpBlend(const BlendProfile& a, const BlendProfile& b, float t) {
    BlendProfile r;
    r.left   = clampf(lerp(a.left,   b.left,   t), 0.f, 0.5f);
    r.right  = clampf(lerp(a.right,  b.right,  t), 0.f, 0.5f);
    r.top    = clampf(lerp(a.top,    b.top,    t), 0.f, 0.5f);
    r.bottom = clampf(lerp(a.bottom, b.bottom, t), 0.f, 0.5f);
    r.gamma  = clampf(lerp(a.gamma,  b.gamma,  t), 1.f, 3.f);
    return r;
}

// ── apply ─────────────────────────────────────────────────────────────────────

const ZoneSceneEntry* ZoneSnapshot::findEntry(const std::vector<ZoneSceneEntry>& entries, int zoneId) {
    for (const auto& e : entries)
        if (e.zoneId == zoneId) return &e;
    return nullptr;
}

void ZoneSnapshot::apply(const ZoneSnapshot& a, const ZoneSnapshot& b, float t,
                         SurfaceMap& map, OutputManager& mgr, Ogre::Camera* cam)
{
    // Optimisation: t == 0 → apply A directly, t == 1 → apply B directly
    float tClamped = clampf(t, 0.f, 1.f);

    // Collect all unique zone IDs from both snapshots
    std::vector<int> zoneIds;
    for (const auto& e : a.mEntries) zoneIds.push_back(e.zoneId);
    for (const auto& e : b.mEntries) {
        bool found = false;
        for (int id : zoneIds) if (id == e.zoneId) { found = true; break; }
        if (!found) zoneIds.push_back(e.zoneId);
    }

    for (int zoneId : zoneIds) {
        const ZoneSceneEntry* ea = findEntry(a.mEntries, zoneId);
        const ZoneSceneEntry* eb = findEntry(b.mEntries, zoneId);

        WarpProfile  wp;
        bool         warpEn  = false;
        BlendProfile bp;
        bool         blendEn = false;

        if (ea && eb) {
            // Both present: lerp
            if (tClamped <= 0.f) {
                wp = ea->warp; warpEn = ea->warpEnabled;
                bp = ea->blend; blendEn = ea->blendEnabled;
            } else if (tClamped >= 1.f) {
                wp = eb->warp; warpEn = eb->warpEnabled;
                bp = eb->blend; blendEn = eb->blendEnabled;
            } else {
                wp = lerpWarp(ea->warp, eb->warp, tClamped);
                warpEn = (tClamped < 0.5f) ? ea->warpEnabled : eb->warpEnabled;
                bp = lerpBlend(ea->blend, eb->blend, tClamped);
                blendEn = (tClamped < 0.5f) ? ea->blendEnabled : eb->blendEnabled;
            }
        } else if (ea) {
            // Only in A: keep A
            wp = ea->warp; warpEn = ea->warpEnabled;
            bp = ea->blend; blendEn = ea->blendEnabled;
        } else if (eb) {
            // Only in B: keep B
            wp = eb->warp; warpEn = eb->warpEnabled;
            bp = eb->blend; blendEn = eb->blendEnabled;
        }

        // Push to SurfaceMap zone
        auto* zone = map.getZone(zoneId);
        if (zone) {
            mgr.setZoneWarp(*zone, warpEn, wp);
            mgr.setZoneBlend(*zone, blendEn, bp);
        }
    }

    if (cam) {
        const auto& from = a.mCamera;
        const auto& to = b.mCamera;
        if (auto* node = cam->getParentSceneNode()) {
            node->setPosition(lerp(from.position[0], to.position[0], tClamped), lerp(from.position[1], to.position[1], tClamped),
                              lerp(from.position[2], to.position[2], tClamped));
            // Un projet d'avant ne connaît pas la direction : elle reste celle du moment.
            if (a.mAimed && b.mAimed) node->setOrientation(Ogre::Quaternion::Slerp(tClamped, from.orientation(), to.orientation(), true));
            else if (const auto& closest = tClamped < 0.5f ? a : b; closest.mAimed) node->setOrientation(closest.mCamera.orientation());
        }
        cam->setFOVy(Ogre::Degree(clampf(lerp(from.fov, to.fov, tClamped), 5.f, 170.f)));
    }
}

// ── JSON ──────────────────────────────────────────────────────────────────────

nlohmann::json ZoneSnapshot::toJson() const {
    nlohmann::json entriesArr = nlohmann::json::array();
    for (const auto& e : mEntries) entriesArr.push_back(e.toJson());
    nlohmann::json j{
        {"entries", entriesArr},
        {"camPosX", mCamera.position[0]},
        {"camPosY", mCamera.position[1]},
        {"camPosZ", mCamera.position[2]},
        {"camFov",  mCamera.fov}
    };
    if (mAimed) {
        j["camYaw"] = mCamera.yaw;
        j["camPitch"] = mCamera.pitch;
    }
    if (mScene) j["scene"] = *mScene;
    return j;
}

void ZoneSnapshot::fromJson(const nlohmann::json& j) {
    mEntries.clear();
    if (j.contains("entries") && j["entries"].is_array()) {
        for (const auto& ej : j["entries"]) {
            ZoneSceneEntry e;
            e.fromJson(ej);
            mEntries.push_back(e);
        }
    }
    mCamera = {{j.value("camPosX", 0.f), j.value("camPosY", 5.f), j.value("camPosZ", 10.f)}, j.value("camYaw", 0.f), j.value("camPitch", 0.f), j.value("camFov", 60.f)};
    mAimed = j.contains("camYaw");
    mScene.reset();
    if (const auto scene = j.find("scene"); scene != j.end() && scene->is_string()) mScene = scene->get<std::string>();
}

} // namespace bbfx
