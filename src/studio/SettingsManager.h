#pragma once

#include <string>
#include <vector>

namespace bbfx {

struct Settings {
    int autoSaveInterval = 120;
    float defaultBPM = 120.0f;
    float viewportScale = 1.0f;                // taille du rendu par rapport à la fenêtre
    bool adaptiveScale = false;                // baisse cette taille quand la carte graphique ne suit plus
    std::string pictureSize = "auto";          // taille de l'image calculée (PictureSize::kChoices)
    int fontSize = 14;
    std::string lastProjectPath;
    std::vector<std::string> recentProjects;

    // v3.5 Lot D: plugin persistence
    std::vector<std::string> enabledPlugins;   // ids auto-enabled at startup
    int64_t pluginsLastScanAt = 0;             // unix epoch seconds
    int communityCacheTTL = 3600;              // secondes : âge maximal de la liste en ligne

    // Port 33195 : laisse les outils de ce PC commander BBFx.
    bool commandPortEnabled = true;
    // Les autres PC, seulement avec un mot de passe. Il n'est pas gardé : `remoteKey` le reconnaît (Lock).
    bool remoteCommands = false, remoteFullAccess = false;
    std::string remoteKey;
    // BBFx déjà associés à celui-ci, clés chiffrées pour ce compte Windows (ShowLink::toJson).
    std::string sharedShow;
    std::string showName;                       // nom de ce PC dans un spectacle partagé ; vide : le sien

    // Morceau du projet : sortie choisie (vide : celle de Windows) et muet.
    std::string musicDevice;
    bool musicMuted = false;
    bool galleryAtStart = true;         ///< la galerie accueille l'utilisateur au lancement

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
