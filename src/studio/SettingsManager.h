#pragma once

#include "../light/DmxUniverses.h"

#include <map>
#include <string>
#include <vector>

namespace bbfx {

/// Les choix faits pour un fournisseur de l'assistant. Un champ vide laisse le sien.
struct AssistantChoice {
    std::string program;                ///< chemin indiqué à la main
    std::string model, effort;
    bool checked = false;               ///< il a répondu à la question d'essai
    bool operator==(const AssistantChoice&) const = default;
};

/// L'assistant, et ce que les programmes d'IA de ce PC peuvent demander à BBFx.
struct AssistantSettings {
    bool enabled = false;
    bool otherPrograms = false;         ///< un autre programme d'IA de ce PC peut se brancher
    bool asksWhilePlaying = true;       ///< en mode Performance, un accord pour ce qui change l'image
    bool warned = false;                ///< l'utilisateur sait ce qui part chez le fournisseur
    int minutes = 10, calls = 60;       ///< bornes d'une réponse
    std::string provider;               ///< « claude », « codex » ou « api » ; vide : celui qui est installé
    std::map<std::string, AssistantChoice> choices;     ///< sous le nom du fournisseur
    std::string address = "https://api.openai.com/v1";
    std::string key;                    ///< chiffrée (secret::lock)
};

struct Settings {
    int autoSaveInterval = 120;
    float defaultBPM = 120.0f;
    float viewportScale = 1.0f;                // taille du rendu par rapport à la fenêtre
    bool adaptiveScale = false;                // baisse cette taille quand la carte graphique ne suit plus
    std::string pictureSize = "auto";          // taille de l'image calculée (PictureSize::kChoices)
    int fontSize = 14;
    std::string language = "system";           // « system », ou le code d'une langue (Language)
    std::string lastProjectPath;
    std::vector<std::string> recentProjects;

    // v3.5 Lot D: plugin persistence
    std::vector<std::string> enabledPlugins;   // ids auto-enabled at startup
    std::vector<std::string> cameraProjects;   // empreintes des projets qui peuvent allumer une caméra (CameraConsent)
    std::vector<std::string> lightProjects;    // empreintes des projets qui peuvent envoyer aux vraies lampes (LightConsent)
    std::vector<light::Route> lightRoutes;     // où part chaque univers DMX : le câblage de ce PC, pas du projet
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

    AssistantSettings assistant;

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
    /// Copie du fichier de réglages que `load` n'a pas pu lire ; vide s'il était bon.
    const std::string& getDamaged() const { return mDamaged; }
    /// Réglages que `load` n'a pas compris : ils gardent leur valeur d'office.
    const std::vector<std::string>& getProblems() const { return mProblems; }

private:
    SettingsManager() = default;
    Settings mSettings;
    std::string mPath;
    std::string mDamaged;
    std::vector<std::string> mProblems;
};

} // namespace bbfx
