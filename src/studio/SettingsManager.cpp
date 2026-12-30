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

void SettingsManager::load(const std::string& path) {
    mPath = path.empty() ? getDefaultPath() : path;
    if (!std::filesystem::exists(mPath)) return;
    try {
        std::ifstream f(mPath);
        json j = json::parse(f);
        if (j.contains("autoSaveInterval")) mSettings.autoSaveInterval = j["autoSaveInterval"];
        if (j.contains("defaultBPM"))       mSettings.defaultBPM = j["defaultBPM"];
        if (j.contains("viewportScale"))    mSettings.viewportScale = j["viewportScale"];
        mSettings.adaptiveScale = j.value("adaptiveScale", mSettings.adaptiveScale);
        mSettings.pictureSize = j.value("pictureSize", mSettings.pictureSize);
        if (j.contains("fontSize"))         mSettings.fontSize = j["fontSize"];
        mSettings.language = j.value("language", mSettings.language);
        if (j.contains("lastProjectPath"))  mSettings.lastProjectPath = j["lastProjectPath"];
        if (j.contains("recentProjects")) {
            mSettings.recentProjects.clear();
            for (auto& p : j["recentProjects"]) mSettings.recentProjects.push_back(p);
        }
        if (j.contains("enabledPlugins")) {
            mSettings.enabledPlugins.clear();
            for (auto& p : j["enabledPlugins"]) mSettings.enabledPlugins.push_back(p);
        }
        mSettings.cameraProjects = j.value("cameraProjects", mSettings.cameraProjects);
        if (j.contains("pluginsLastScanAt")) mSettings.pluginsLastScanAt = j["pluginsLastScanAt"];
        if (j.contains("communityCacheTTL")) mSettings.communityCacheTTL = j["communityCacheTTL"];
        if (j.contains("commandPortEnabled")) mSettings.commandPortEnabled = j["commandPortEnabled"];
        mSettings.remoteCommands = j.value("remoteCommands", mSettings.remoteCommands);
        mSettings.remoteFullAccess = j.value("remoteFullAccess", mSettings.remoteFullAccess);
        mSettings.remoteKey = j.value("remoteKey", mSettings.remoteKey);
        mSettings.sharedShow = j.value("sharedShow", mSettings.sharedShow);
        mSettings.showName = j.value("showName", mSettings.showName);
        mSettings.musicDevice = j.value("musicDevice", mSettings.musicDevice);
        mSettings.musicMuted = j.value("musicMuted", mSettings.musicMuted);
        mSettings.galleryAtStart = j.value("galleryAtStart", mSettings.galleryAtStart);
        if (j.contains("defaultLightingMode")) mSettings.defaultLightingMode = j["defaultLightingMode"];
        // v3.5.2 — Window geometry
        if (j.contains("windowX"))      mSettings.windowX = j["windowX"];
        if (j.contains("windowY"))      mSettings.windowY = j["windowY"];
        if (j.contains("windowWidth"))  mSettings.windowWidth = j["windowWidth"];
        if (j.contains("windowHeight")) mSettings.windowHeight = j["windowHeight"];
        if (j.contains("assistant")) readAssistant(j["assistant"], mSettings.assistant);
        if (j.contains("githubToken")) mSettings.githubToken = j["githubToken"];
        if (j.contains("githubLogin")) mSettings.githubLogin = j["githubLogin"];
    } catch (const std::exception& e) {
        std::cerr << "[Settings] Failed to load: " << e.what() << std::endl;
    }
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
