#pragma once

#include <string>
#include <vector>

namespace bbfx {

struct Settings {
    int autoSaveInterval = 120;
    float defaultBPM = 120.0f;
    float viewportScale = 1.0f;                // taille du rendu par rapport à la fenêtre
    int fontSize = 14;
    std::string lastProjectPath;
    std::vector<std::string> recentProjects;

    // v3.5 Lot D: plugin persistence
    std::vector<std::string> enabledPlugins;   // ids auto-enabled at startup
    int64_t pluginsLastScanAt = 0;             // unix epoch seconds
    int communityCacheTTL = 3600;              // secondes : âge maximal de la liste en ligne

    // Port 33195 : laisse les outils de ce PC commander BBFx (jamais le réseau).
    bool commandPortEnabled = true;

    // v3.5.1 — TextureNode default lighting mode ("unlit", "lit", "emissive")
    std::string defaultLightingMode = "lit";

    // v3.5.2 — Window geometry persistence (-1 = use default / center)
    int windowX = -1;
    int windowY = -1;
    int windowWidth = 1400;
    int windowHeight = 900;

    // Publication sur GitHub : `githubToken` est chiffré (GitHubPublisher::encodeToken),
    // `githubLogin` garde le nom du compte.
    std::string githubToken;
    std::string githubLogin;
};

class SettingsManager {
public:
    static SettingsManager& instance();

    const Settings& get() const { return mSettings; }
    void set(const Settings& s) { mSettings = s; }

    void load(const std::string& path = "");
    void save() const;

private:
    SettingsManager() = default;
    Settings mSettings;
    std::string mPath;
};

} // namespace bbfx
