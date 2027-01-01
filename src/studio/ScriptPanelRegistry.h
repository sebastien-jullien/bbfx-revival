#pragma once

#include <mutex>
#include <string>
#include <vector>

#include <sol/sol.hpp>

namespace bbfx {

/// v3.5 Lot P — registry of plugin-declared ImGui panels.
///
/// Populated by `bbfx.ui.registerPanel(title, drawFn)` inside a plugin
/// sandbox (requires the `ui` permission). StudioApp walks the list once
/// per frame, wraps each callback in ImGui::Begin/End, and toggles
/// visibility via a boolean shared with the panel entry (so plugins can
/// show/hide themselves as well as the user via the Windows menu).
class ScriptPanelRegistry {
public:
    static ScriptPanelRegistry& instance();

    /// Register a panel. `pluginId` is used to tear down all of a
    /// plugin's panels when it's disabled/uninstalled.
    void registerPanel(const std::string& pluginId,
                          const std::string& title,
                          sol::main_function drawFn);

    /// Remove a specific panel; safe if it does not exist. `pluginId` non vide : seulement s'il
    /// est à ce plugin.
    void unregisterPanel(const std::string& title, const std::string& pluginId = {});

    /// Remove every panel contributed by `pluginId` (called on disable).
    void unregisterByPlugin(const std::string& pluginId);
    void clear() { std::lock_guard<std::mutex> lock(mMutex); mPanels.clear(); }

    /// Draw all registered panels (called from StudioApp::renderPanels
    /// each frame). Each panel wraps its callback in ImGui::Begin/End
    /// and respects the internal `visible` flag.
    void drawAll();

    struct Panel { std::string pluginId, title; bool visible; };
    /// Pour le menu Affichage, d'où un panneau fermé par sa croix se rouvre.
    std::vector<Panel> panels() const;
    void setVisible(const std::string& pluginId, const std::string& title, bool on);

private:
    ScriptPanelRegistry() = default;
    ScriptPanelRegistry(const ScriptPanelRegistry&) = delete;
    ScriptPanelRegistry& operator=(const ScriptPanelRegistry&) = delete;

    struct Entry {
        std::string        pluginId;
        std::string        title;
        sol::main_function drawFn;
        bool               visible = true;
        std::string        lastError;   // dite une fois, tant que la même revient
    };
    mutable std::mutex mMutex;
    std::vector<Entry> mPanels;
};

} // namespace bbfx
