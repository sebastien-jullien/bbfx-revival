#include "SurfaceMap.h"
#include <OgreCamera.h>
#include <cmath>
#include <iostream>
#include <algorithm>

namespace bbfx {

// ── Zone JSON ─────────────────────────────────────────────────────────────────

ZoneCamera ZoneCamera::of(const Ogre::Camera& camera) {
    const auto at = camera.getDerivedPosition(), ahead = camera.getDerivedDirection();
    return {{at.x, at.y, at.z}, Ogre::Math::ATan2(-ahead.x, -ahead.z).valueDegrees(),
            Ogre::Math::ASin(ahead.y).valueDegrees(), camera.getFOVy().valueDegrees()};
}

Ogre::Quaternion ZoneCamera::orientation() const {
    return Ogre::Quaternion(Ogre::Degree(yaw), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(pitch), Ogre::Vector3::UNIT_X);
}

nlohmann::json Zone::toJson() const {
    nlohmann::json j = {
        {"id",           id},
        {"name",         name},
        {"x",            x},
        {"y",            y},
        {"width",        width},
        {"height",       height},
        {"outputSlotId", outputSlotId},
        {"customCamera", customCamera},
        {"warpEnabled",  warpEnabled},
        {"warp",         warpProfile.toJson()},
        {"blendEnabled", blendEnabled},
        {"blend",        blendProfile.toJson()},
        {"outputWarp",         outputWarp.toJson()},
        {"outputWarpEnabled",  outputWarpEnabled},
        {"outputBlend",        outputBlend.toJson()},
        {"outputBlendEnabled", outputBlendEnabled}
    };
    if (camera) j["camera"] = {{"position", camera->position}, {"yaw", camera->yaw}, {"pitch", camera->pitch}, {"fov", camera->fov}};
    return j;
}

void Zone::fromJson(const nlohmann::json& j) {
    if (j.contains("id"))           id           = j["id"].get<int>();
    if (j.contains("name"))         name         = j["name"].get<std::string>();
    if (j.contains("x"))            x            = j["x"].get<float>();
    if (j.contains("y"))            y            = j["y"].get<float>();
    if (j.contains("width"))        width        = j["width"].get<float>();
    if (j.contains("height"))       height       = j["height"].get<float>();
    // Une zone reste dans le plan.
    width  = std::clamp(width, 0.01f, 1.f);
    height = std::clamp(height, 0.01f, 1.f);
    x = std::clamp(x, 0.f, 1.f - width);
    y = std::clamp(y, 0.f, 1.f - height);
    if (j.contains("outputSlotId")) outputSlotId = j["outputSlotId"].get<int>();
    if (const auto saved = j.find("camera"); saved != j.end() && saved->is_object()) {
        camera.emplace();
        if (const auto at = saved->find("position"); at != saved->end() && at->is_array() && at->size() == 3)
            for (int i = 0; i < 3; ++i) camera->position[i] = (*at)[i].get<float>();
        camera->yaw = saved->value("yaw", camera->yaw);
        camera->pitch = saved->value("pitch", camera->pitch);
        camera->fov = saved->value("fov", camera->fov);
    }
    // Avant la 3.6.1, la case cochée ne changeait rien à l'image et la place n'était pas gardée.
    customCamera = camera && j.value("customCamera", false);
    if (j.contains("warpEnabled"))  warpEnabled  = j["warpEnabled"].get<bool>();
    if (j.contains("blendEnabled")) blendEnabled = j["blendEnabled"].get<bool>();
    if (j.contains("warp"))         warpProfile.fromJson(j["warp"]);
    if (j.contains("blend"))        blendProfile.fromJson(j["blend"]);
    if (j.contains("outputWarp"))   outputWarp.fromJson(j["outputWarp"]);
    if (j.contains("outputBlend"))  outputBlend.fromJson(j["outputBlend"]);
    outputWarpEnabled  = j.value("outputWarpEnabled", false);
    outputBlendEnabled = j.value("outputBlendEnabled", false);
}

// ── SurfaceMap CRUD ───────────────────────────────────────────────────────────

int SurfaceMap::addZone(const std::string& name, float x, float y, float w, float h) {
    Zone zone;
    zone.id     = mNextZoneId++;
    zone.name   = name.empty() ? ("Zone " + std::to_string(zone.id)) : name;
    zone.x      = x;
    zone.y      = y;
    zone.width  = w;
    zone.height = h;
    int id = zone.id;
    mZones.push_back(std::move(zone));
    std::cout << "[SurfaceMap] Zone " << id << " \"" << mZones.back().name << "\" added." << std::endl;
    return id;
}

void SurfaceMap::removeZone(int id) {
    auto it = std::find_if(mZones.begin(), mZones.end(),
                           [id](const Zone& z) { return z.id == id; });
    if (it != mZones.end()) {
        mZones.erase(it);
        std::cout << "[SurfaceMap] Zone " << id << " removed." << std::endl;
    }
}

/// Remet une zone retirée, sous son numéro ; elle n'est reliée à aucune sortie.
void SurfaceMap::putBack(Zone zone) {
    zone.outputSlotId = -1;
    const auto after = std::find_if(mZones.begin(), mZones.end(), [&](const Zone& z) { return z.id > zone.id; });
    mZones.insert(after, std::move(zone));
}

void SurfaceMap::clear() {
    mZones.clear();
    std::cout << "[SurfaceMap] All zones cleared." << std::endl;
}

Zone* SurfaceMap::getZone(int id) {
    for (auto& z : mZones) if (z.id == id) return &z;
    return nullptr;
}

const Zone* SurfaceMap::getZone(int id) const {
    for (const auto& z : mZones) if (z.id == id) return &z;
    return nullptr;
}

// ── Zone/slot linkage ─────────────────────────────────────────────────────────

void SurfaceMap::assignZoneToSlot(int zoneId, int outputSlotId) {
    auto* zone = getZone(zoneId);
    if (zone) {
        zone->outputSlotId = outputSlotId;
        std::cout << "[SurfaceMap] Zone " << zoneId
                  << " assigned to output " << outputSlotId << std::endl;
    }
}

// ── JSON serialisation ────────────────────────────────────────────────────────

nlohmann::json SurfaceMap::toJson() const {
    nlohmann::json j;
    j["canvasWidth"]       = canvasWidth;
    j["canvasHeight"]      = canvasHeight;
    j["backgroundImage"]   = backgroundImagePath;
    nlohmann::json zonesArr = nlohmann::json::array();
    for (const auto& z : mZones) zonesArr.push_back(z.toJson());
    j["zones"] = zonesArr;
    j["origin"] = "top";
    return j;
}

void SurfaceMap::fromJson(const nlohmann::json& j) {
    clear();
    if (j.contains("canvasWidth"))    canvasWidth       = std::clamp(j["canvasWidth"].get<float>(), 0.5f, 100.f);
    if (j.contains("canvasHeight"))   canvasHeight      = std::clamp(j["canvasHeight"].get<float>(), 0.5f, 50.f);
    if (j.contains("backgroundImage")) backgroundImagePath = j["backgroundImage"].get<std::string>();

    if (!j.contains("zones") || !j["zones"].is_array()) return;

    for (const auto& jz : j["zones"]) {
        Zone zone;
        zone.fromJson(jz);
        // Avant la 3.6.1, une zone placée en haut du plan projetait le bas de l'image : le plan est corrigé,
        // et un ancien projet garde l'image qu'il projetait.
        if (!j.contains("origin")) zone.y = 1.0f - zone.y - zone.height;
        // Ensure id is consistent.
        if (zone.id >= mNextZoneId) mNextZoneId = zone.id + 1;
        mZones.push_back(std::move(zone));
    }
    std::cout << "[SurfaceMap] Loaded " << mZones.size() << " zones." << std::endl;
}

} // namespace bbfx
