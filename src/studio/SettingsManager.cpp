#include "SettingsManager.h"
#include "../core/UserPaths.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <iostream>

using json = nlohmann::json;

namespace bbfx {

SettingsManager& SettingsManager::instance() {
    static SettingsManager mgr;
    return mgr;
}

static std::string getDefaultPath() {
    return (UserPaths::settingsDir() / "settings.json").string();
}

static void readAssistant(const json& from, AssistantSettings& to) {
    to.enabled = from.value("enabled", to.enabled);
    to.otherPrograms = from.value("otherPrograms", to.otherPrograms);
    to.asksWhilePlaying = from.value("asksWhilePlaying", to.asksWhilePlaying);
    to.warned = from.value("warned", to.warned);
    to.minutes = from.value("minutes", to.minutes);
    to.calls = from.value("calls", to.calls);
    to.provider = from.value("provider", to.provider);
    to.address = from.value("address", to.address);
    to.key = from.value("key", to.key);
    to.choices.clear();
    const auto choices = from.value("choices", json::object());         // nommé : `items` ne garde qu'une adresse
    for (const auto& [name, one] : choices.items())
        to.choices[name] = {one.value("program", ""), one.value("model", ""), one.value("effort", ""), one.value("checked", false)};
}

static json written(const AssistantSettings& from) {
    json choices = json::object();
    for (const auto& [name, one] : from.choices) choices[name] = {{"program", one.program}, {"model", one.model}, {"effort", one.effort}, {"checked", one.checked}};
    return {{"enabled", from.enabled}, {"otherPrograms", from.otherPrograms}, {"asksWhilePlaying", from.asksWhilePlaying}, {"warned", from.warned},
            {"minutes", from.minutes}, {"calls", from.calls}, {"provider", from.provider}, {"address", from.address}, {"key", from.key}, {"choices", choices}};
}

static std::vector<light::Route> readRoutes(const json& from) {
    std::vector<light::Route> routes;
    if (!from.is_array()) return routes;
    for (const auto& one : from) {
        light::Route route;
        try {
            route.universe = one.value("universe", route.universe);
            route.protocol = one.value("protocol", route.protocol);
            route.address = one.value("address", route.address);
            route.remote = one.value("remote", route.remote);
            route.priority = one.value("priority", route.priority);
            route.enabled = one.value("enabled", route.enabled);
            route.sync = one.value("sync", route.sync);
            route.through = one.value("through", route.through);
        } catch (const json::exception& e) {        // seule cette ligne est perdue, pas les réglages qui suivent
            std::cerr << "[Settings] A box is unreadable: " << e.what() << std::endl;
            continue;
        }
        routes.push_back(std::move(route));
    }
    return routes;
}

static json written(const std::vector<light::Route>& routes) {
    json out = json::array();
    for (const auto& r : routes)
        out.push_back({{"universe", r.universe}, {"protocol", r.protocol}, {"address", r.address}, {"remote", r.remote}, {"priority", r.priority}, {"enabled", r.enabled}, {"sync", r.sync}, {"through", r.through}});
    return out;
}

void SettingsManager::load(const std::string& path) {
    mPath = path.empty() ? getDefaultPath() : path;
    mDamaged.clear();
    mProblems.clear();
    if (!std::filesystem::exists(mPath)) return;
    json j;
    try {
        std::ifstream f(mPath, std::ios::binary);
        j = json::parse(f);
        if (!j.is_object()) throw std::runtime_error("not a settings file");
    } catch (const std::exception& e) {
        // Le prochain enregistrement écrirait les valeurs d'office à sa place : le fichier d'avant reste à côté.
        std::error_code ec;
        std::filesystem::copy_file(mPath, mPath + ".damaged", std::filesystem::copy_options::overwrite_existing, ec);
        std::cerr << "[Settings] Failed to load: " << e.what() << std::endl;
        if (!ec) mDamaged = mPath + ".damaged";
        return;
    }
    // Chacun pour soi : un réglage illisible garde sa valeur d'office et n'emporte pas les autres.
    const auto read = [&](const char* key, const auto& how) {
        const auto it = j.find(key);
        if (it == j.end()) return;
        try {
            how(*it);
        } catch (const std::exception& e) {
            std::cerr << "[Settings] '" << key << "' not read: " << e.what() << std::endl;
            mProblems.push_back(key);
        }
    };
    const auto take = [&](const char* key, auto& into) {
        read(key, [&](const json& value) { into = value.get<std::decay_t<decltype(into)>>(); });
    };
    auto& s = mSettings;
    take("autoSaveInterval", s.autoSaveInterval);
    take("defaultBPM", s.defaultBPM);
    take("viewportScale", s.viewportScale);
    take("adaptiveScale", s.adaptiveScale);
    take("pictureSize", s.pictureSize);
    take("fontSize", s.fontSize);
    take("language", s.language);
    take("lastProjectPath", s.lastProjectPath);
    take("recentProjects", s.recentProjects);
    take("enabledPlugins", s.enabledPlugins);
    take("cameraProjects", s.cameraProjects);
    take("lightProjects", s.lightProjects);
    read("lightRoutes", [&](const json& value) { s.lightRoutes = readRoutes(value); });
    take("pluginsLastScanAt", s.pluginsLastScanAt);
    take("communityCacheTTL", s.communityCacheTTL);
    take("commandPortEnabled", s.commandPortEnabled);
    take("remoteCommands", s.remoteCommands);
    take("remoteFullAccess", s.remoteFullAccess);
    take("remoteKey", s.remoteKey);
    take("sharedShow", s.sharedShow);
    take("showName", s.showName);
    take("musicDevice", s.musicDevice);
    take("musicMuted", s.musicMuted);
    take("galleryAtStart", s.galleryAtStart);
    take("defaultLightingMode", s.defaultLightingMode);
    take("windowX", s.windowX);
    take("windowY", s.windowY);
    take("windowWidth", s.windowWidth);
    take("windowHeight", s.windowHeight);
    read("assistant", [&](const json& value) {
        auto own = s.assistant;             // à part : une lecture arrêtée au milieu ne laisse rien à moitié
        readAssistant(value, own);
        s.assistant = std::move(own);
    });
    take("githubToken", s.githubToken);
    take("githubLogin", s.githubLogin);
    // Les bornes de la fenêtre des réglages : une police de 140 rendrait l'interface illisible, fenêtre comprise.
    mSettings.autoSaveInterval = std::clamp(mSettings.autoSaveInterval, 30, 600);
    mSettings.fontSize = std::clamp(mSettings.fontSize, 10, 24);
    mSettings.viewportScale = std::clamp(mSettings.viewportScale, 0.25f, 2.0f);
    mSettings.defaultBPM = std::clamp(mSettings.defaultBPM, 60.0f, 240.0f);
    mSettings.communityCacheTTL = std::clamp(mSettings.communityCacheTTL, 0, 86400);
}

void SettingsManager::save() const {
    std::string p = mPath.empty() ? getDefaultPath() : mPath;
    try {
        json j;
        j["autoSaveInterval"] = mSettings.autoSaveInterval;
        j["defaultBPM"] = mSettings.defaultBPM;
        j["viewportScale"] = mSettings.viewportScale;
        j["adaptiveScale"] = mSettings.adaptiveScale;
        j["pictureSize"] = mSettings.pictureSize;
        j["fontSize"] = mSettings.fontSize;
        j["language"] = mSettings.language;
        j["lastProjectPath"] = mSettings.lastProjectPath;
        j["recentProjects"] = mSettings.recentProjects;
        j["enabledPlugins"] = mSettings.enabledPlugins;
        j["cameraProjects"] = mSettings.cameraProjects;
        j["lightProjects"] = mSettings.lightProjects;
        j["lightRoutes"] = written(mSettings.lightRoutes);
        j["pluginsLastScanAt"] = mSettings.pluginsLastScanAt;
        j["communityCacheTTL"] = mSettings.communityCacheTTL;
        j["commandPortEnabled"] = mSettings.commandPortEnabled;
        j["remoteCommands"] = mSettings.remoteCommands;
        j["remoteFullAccess"] = mSettings.remoteFullAccess;
        j["remoteKey"] = mSettings.remoteKey;
        j["sharedShow"] = mSettings.sharedShow;
        j["showName"] = mSettings.showName;
        j["musicDevice"] = mSettings.musicDevice;
        j["musicMuted"] = mSettings.musicMuted;
        j["galleryAtStart"] = mSettings.galleryAtStart;
        j["defaultLightingMode"] = mSettings.defaultLightingMode;
        // v3.5.2 — Window geometry
        j["windowX"]      = mSettings.windowX;
        j["windowY"]      = mSettings.windowY;
        j["windowWidth"]  = mSettings.windowWidth;
        j["windowHeight"] = mSettings.windowHeight;
        j["assistant"] = written(mSettings.assistant);
        j["githubToken"]       = mSettings.githubToken;
        j["githubLogin"]       = mSettings.githubLogin;
        const std::string text = j.dump(2, ' ', false, json::error_handler_t::replace);
        {
            std::ofstream f(p + ".tmp", std::ios::binary);
            f << text;
            f.flush();
            if (!f) throw std::runtime_error("cannot write " + p + ".tmp");
        }
        UserPaths::putInPlace(p + ".tmp", p);
    } catch (const std::exception& e) {
        std::cerr << "[Settings] Failed to save: " << e.what() << std::endl;
    }
}

} // namespace bbfx
