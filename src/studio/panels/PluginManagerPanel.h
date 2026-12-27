#pragma once

#include <string>
#include <vector>
#include <functional>

namespace bbfx {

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
    void renderUninstallConfirm();

    int    mActiveTab = 0;
    int    mSortMode  = 0;  // 0=name, 1=installed_at, 2=last_used, 3=size
    char   mSearchBuf[128] = {};
    bool   mUseRegex = false;

    // Uninstall confirm modal
    std::string mPendingUninstall;  // non-empty while the modal is open
    bool        mOpenUninstallPopup = false;

    std::function<void()> mOpenCommunityBrowser;
};

} // namespace bbfx
