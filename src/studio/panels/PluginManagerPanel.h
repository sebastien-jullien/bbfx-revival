#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

struct PluginInfo;

/// Plugin Manager panel. Two tabs:
///   - "Installed": every plugin with its actions (enable, check update, uninstall, open folder, fork), badges, sort,
///     search and size on disk.
///   - "Community": opens the CommunityBrowserPanel.
class PluginManagerPanel {
public:
    PluginManagerPanel() = default;

    /// Draw the panel. The window is decorated with a close button; caller
    /// owns the visibility bool via `open`.
    void render(bool* open);

    /// Callback to open the dedicated CommunityBrowserPanel.
    void setOpenCommunityBrowserCb(std::function<void()> cb) { mOpenCommunityBrowser = std::move(cb); }

private:
    void renderInstalledTab();
    void renderCommunityTab();
    /// Taille du dossier d'un plugin, mesurée à l'ouverture du panneau et quand le plugin change.
    uint64_t sizeOf(const PluginInfo& plugin);

    int    mActiveTab = 0;
    int    mSortMode  = 0;  // 0 : nom, 1 : date d'installation, 2 : taille
    char   mSearchBuf[128] = {};
    bool   mUseRegex = false;
    std::map<std::string, std::pair<std::chrono::system_clock::time_point, uint64_t>> mSizes;   ///< par plugin : date du dossier mesuré, taille

    std::function<void()> mOpenCommunityBrowser;
};

} // namespace bbfx
