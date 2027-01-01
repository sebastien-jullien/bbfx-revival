#pragma once

#include <chrono>
#include <filesystem>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace bbfx {

/// v3.5 Lot U — polls the user plugins directory for changes to
/// manifest.json / init.lua / nodes/*.lua / presets/*.lua (changed, added or
/// removed) and triggers a clean disable + enable cycle on the affected
/// plugins. Debounces at 500ms
/// so a save followed quickly by editor-swap does not reload twice.
///
/// Polling is intentional: a single mtime scan of ~100 plugins is
/// <1ms and avoids platform-specific filesystem watcher APIs.
class PluginHotReloader {
public:
    static PluginHotReloader& instance();

    /// Call once per frame (StudioApp::capture). Internally rate-limited
    /// to one scan every 500ms.
    void tick();

    void setEnabled(bool on) { mEnabled = on; }
    bool isEnabled() const   { return mEnabled; }

    /// Fait regarder les fichiers au prochain passage, sans attendre la demi-seconde.
    void invalidateAll();
    /// Regarde les fichiers et recharge ce qui a changé, tout de suite (console, scripts).
    void checkNow();
    /// Note l'état présent des fichiers d'un plugin que BBFx s'apprête à relire lui-même.
    void noteCurrent(const std::string& id);

    /// Stats for tests / dbg introspection.
    size_t watchedFileCount() const;
    int    reloadsPerformedSinceStart() const { return mReloads; }

private:
    PluginHotReloader() = default;
    PluginHotReloader(const PluginHotReloader&) = delete;
    PluginHotReloader& operator=(const PluginHotReloader&) = delete;

    using Dates = std::unordered_map<std::string, std::filesystem::file_time_type>;

    void scan(bool atOnce);
    Dates datesOf(const std::string& id) const;

    bool mEnabled = true;
    int  mReloads = 0;
    std::chrono::steady_clock::time_point mLastScan{};
    std::chrono::steady_clock::time_point mLastChange{};
    std::set<std::string> mPending;  // changés, à recharger une fois le calme revenu
    std::set<std::string> mBroken;   // dernier rechargement en erreur : à réactiver une fois corrigé

    // watched: pluginId -> { file -> mtime }
    std::unordered_map<std::string, Dates> mWatched;
};

} // namespace bbfx
