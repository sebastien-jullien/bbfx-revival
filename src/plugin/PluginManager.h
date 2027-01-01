#pragma once

#include <chrono>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <sol/forward.hpp>
#include <sol/environment.hpp>

#include "plugin/PluginManifest.h"

namespace bbfx {

enum class PluginState {
    DISCOVERED,
    VALIDATED,
    LOADED,
    ENABLED,
    DISABLED,
    UNLOADED,
    FAILED
};

const char* toString(PluginState s);

struct PluginInfo {
    std::string id;
    std::filesystem::path directoryPath;
    PluginManifest manifest;
    PluginState state = PluginState::DISCOVERED;
    bool isBuiltin = false;

    std::string resourceGroupName;
    std::vector<std::string> registeredNodeTypes;
    std::vector<std::string> registeredPresets;
    std::map<std::string, sol::main_table> presets;   // contenu, par nom complet
    std::string lastError;
    bool ran = false;                                 // son init.lua a été lancé : une erreur vient de lui, pas de son dossier

    // Lifecycle state populated by PluginManager::load / enable / ...
    // The environment is the isolated sol::environment the plugin runs in;
    // the four hooks are the functions returned from its init.lua (any of
    // them may be absent, in which case they stay invalid).
    sol::environment sandbox;
    sol::protected_function onEnable;
    sol::protected_function onDisable;
    sol::protected_function onUnload;
    sol::protected_function release;     // lâche les fonctions que le plugin a confiées à BBFx (tempo, OSC, réseau…)

    std::chrono::system_clock::time_point installedAt;
};

class PluginManager {
public:
    static PluginManager& instance();

    // --- discovery (Lot A) -------------------------------------------------
    /// Relit les deux dossiers de plugins. Un plugin chargé dont le dossier est toujours là
    /// garde son état ; un plugin dont le dossier a disparu, ou change de version, est arrêté et rendu avec ses ressources.
    void scanDirectories();
    std::vector<std::string> listPlugins() const;
    const PluginInfo* getPlugin(const std::string& id) const;
    PluginInfo* getPluginMutable(const std::string& id);

    std::filesystem::path getUserPluginsDir() const;
    std::filesystem::path getBundledPluginsDir() const;

    // --- lifecycle (Lot B) -------------------------------------------------
    // These are no-ops until `setLuaState` has been called with the engine's
    // sol::state. Both the headless engine and the Studio call this during
    // their startup sequence.
    void setLuaState(sol::state& lua);
    /// Oublie les fonctions Lua des plugins, avant la fermeture de Lua. Ne les prévient pas.
    void releaseLua();

    // Transitions VALIDATED -> LOADED (runs init.lua) -> ENABLED (calls
    // onEnable if present). A plugin in any other state is read and validated again first. Returns true on success; on failure the plugin
    // ends up in FAILED with `lastError` populated.
    bool load(const std::string& id);
    /// Chaque activation repart d'un bac à sable neuf et relit init.lua. Un plugin en erreur
    /// est relu depuis son dossier, puis réessayé. `restored` : activation rétablie sans que
    /// l'utilisateur la demande (lancement, rechargement, annulation), que le plugin lit dans
    /// ctx.restored.
    bool enable(const std::string& id, bool restored = false);
    /// Arrête le plugin. Ses nœuds restent dans la scène, inertes, avec leurs valeurs et leurs
    /// liens (OBJ-353-604).
    bool disable(const std::string& id);
    bool unload(const std::string& id);
    /// Relit le plugin depuis son dossier, et l'active s'il devait l'être. Les plugins qui en ont besoin s'arrêtent
    /// avec lui et repartent avec lui, même s'il lui a fallu plusieurs essais.
    /// `activate` : l'active même s'il ne l'était plus (dernier essai en erreur).
    bool reload(const std::string& id, bool activate = false);

    /// Les plugins actifs qui ont besoin de celui-ci (`dependencies` de leur manifeste) : ils s'arrêtent avec lui.
    std::vector<std::string> runningUsersOf(const std::string& id) const;
    /// Tous les plugins actifs.
    std::vector<std::string> enabledPlugins() const;

    /// Contenu d'un preset fourni par un plugin actif, vide si ce nom n'en est pas un.
    std::optional<sol::table> preset(const std::string& fullId) const;

    /// À appeler entre deux images : retire ce qu'un plugin arrêté en plein calcul avait inscrit.
    void processPending();

    /// Le Studio : un plugin vient d'être activé, ses types sont disponibles.
    void setEnabledHook(std::function<void(const std::string& id)> hook) { mOnEnabled = std::move(hook); }
    /// Le Studio : retirer les panneaux d'un plugin.
    void setPanelsHook(std::function<void(const std::string& id)> hook) { mReleasePanels = std::move(hook); }

    // Called by the sandbox machinery when a plugin violates a rule. The
    // plugin is immediately transitioned to FAILED and future calls into it
    // become no-ops. Lot G wires this to ToastSystem + PluginErrorsPanel.
    void onSandboxViolation(const std::string& id, const std::string& detail);

    // Lot D: Walk `Settings.enabledPlugins` and call enable() on each id that
    // is not running yet. Called once at startup, after the settings
    // file has been loaded and plugins have been scanned. Non-fatal: a
    // plugin that fails to enable is logged and the loop continues.
    void autoEnableFromSettings();

    // Lot D: Pure setter used by PluginCommands and friends: updates the
    // Settings.enabledPlugins vector AND persists the settings file. Meant
    // for programmatic tests; the internal enable()/disable() code path
    // calls this automatically.
    void persistEnabled(const std::string& id, bool enabled);

    // Lot D: uninstall removes a plugin from disk. It disables and unloads
    // first so resources are cleaned up. Builtin (bundled) plugins cannot
    // be uninstalled — returns false. Returns true iff the plugin was
    // installed and successfully removed; a file still open leaves the folder whole.
    // The bundled plugin it replaced, if any, comes back.
    bool uninstall(const std::string& id);

    // Lot D: install a plugin from a local directory or a .zip.
    //  - Directory: validated + copied into ~/Documents/BBFx/plugins/<id>/
    //  - .zip: extracted to a temp dir, validated, then moved into the
    //    user plugins dir (Lot F).
    // Returns the plugin id on success, empty string on failure.
    std::string installFromPath(const std::filesystem::path& src,
                                 std::string* errorOut = nullptr);

    // Lot F: dedicated ZIP install. Same semantics as installFromPath when
    // given a .zip. Separated so callers can signal intent clearly.
    std::string installFromZip(const std::filesystem::path& zipPath,
                                std::string* errorOut = nullptr);

    // Lot F: async install from URL. Downloads to a temp file, verifies
    // the SHA-256 if non-empty, extracts, validates, moves into place, and
    // finally invokes `onComplete(ok, id, error)` on the main thread.
    void installFromUrl(const std::string& url,
                        const std::string& expectedSha256,
                        std::function<void(bool ok, std::string id, std::string error)> onComplete);

private:
    PluginManager() = default;
    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    void scanSingleDirectory(const std::filesystem::path& dir, bool isBuiltin);
    static std::optional<PluginInfo> readPlugin(const std::filesystem::path& dir, bool isBuiltin);
    /// Relit manifeste et contenu d'un plugin arrêté. Rend false s'ils ne sont pas valides.
    bool refresh(PluginInfo& info);
    /// Démarre d'abord les plugins dont celui-ci a besoin.
    bool startNeeded(PluginInfo& info);
    /// Appelle onUnload, puis oublie le bac à sable et tout ce que le plugin avait inscrit.
    void dropSandbox(PluginInfo& info);
    void tearDownRegistrations(PluginInfo& info, const std::string& reason = {});
    bool fail(PluginInfo& info, const std::string& error, const char* where);

    std::map<std::string, PluginInfo> mPlugins;
    std::set<std::string> mStarting, mStopping;      ///< en cours : deux plugins peuvent avoir besoin l'un de l'autre
    std::vector<std::string> mPendingTearDown;
    int mReloading = 0;                              ///< arrêt passager : les réglages ne changent pas
    std::map<std::string, std::set<std::string>> mWaiting;      ///< arrêtés avec un plugin rechargé, à rallumer avec lui
    std::function<void(const std::string&)> mOnEnabled, mReleasePanels;
    sol::state* mLua = nullptr;
};

} // namespace bbfx
