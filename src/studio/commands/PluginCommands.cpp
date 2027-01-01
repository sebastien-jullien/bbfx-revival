#include "PluginCommands.h"

#include "../../plugin/PluginManager.h"

#include <algorithm>

namespace bbfx {

namespace {

/// Ce qui est dans `now` sans être dans `before`.
std::vector<std::string> added(const std::vector<std::string>& before, const std::vector<std::string>& now) {
    std::vector<std::string> fresh;
    for (const auto& id : now)
        if (std::find(before.begin(), before.end(), id) == before.end()) fresh.push_back(id);
    return fresh;
}

} // namespace

// Un plugin en entraîne d'autres (`dependencies`) : annuler les remet tous dans leur état d'avant.

void PluginEnableCommand::execute() {
    auto& plugins = PluginManager::instance();
    const auto before = plugins.enabledPlugins();
    plugins.enable(mId, mRestored);
    mStarted = added(before, plugins.enabledPlugins());
}

void PluginEnableCommand::undo() {
    for (const auto& id : mStarted) PluginManager::instance().disable(id);
}

void PluginDisableCommand::execute() {
    auto& plugins = PluginManager::instance();
    const auto before = plugins.enabledPlugins();
    if (std::find(before.begin(), before.end(), mId) != before.end()) plugins.disable(mId);
    mStopped = added(plugins.enabledPlugins(), before);
}

void PluginDisableCommand::undo() {
    // Rétabli, pas demandé : un plugin de scène ne remplace pas la scène ouverte.
    for (const auto& id : mStopped) PluginManager::instance().enable(id, /*restored=*/true);
}

} // namespace bbfx
