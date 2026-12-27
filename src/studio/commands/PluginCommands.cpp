#include "PluginCommands.h"

#include "../../plugin/PluginManager.h"

namespace bbfx {

static bool isEnabled(const std::string& id) {
    const auto* p = PluginManager::instance().getPlugin(id);
    return p && p->state == PluginState::ENABLED;
}

// ── PluginEnableCommand ─────────────────────────────────────────────────────

void PluginEnableCommand::execute() {
    mWasEnabled = isEnabled(mId);
    if (!mWasEnabled) {
        PluginManager::instance().enable(mId);
    }
}

void PluginEnableCommand::undo() {
    // Only reverse the transition we actually performed; if the plugin was
    // already enabled before execute(), undo is a no-op (idempotency).
    if (!mWasEnabled) {
        PluginManager::instance().disable(mId);
    }
}

// ── PluginDisableCommand ────────────────────────────────────────────────────

void PluginDisableCommand::execute() {
    mWasEnabled = isEnabled(mId);
    if (mWasEnabled) {
        PluginManager::instance().disable(mId);
    }
}

void PluginDisableCommand::undo() {
    if (mWasEnabled) {
        // Rétabli, pas demandé : un plugin de scène ne remplace pas la scène ouverte.
        PluginManager::instance().enable(mId, /*restored=*/true);
    }
}

} // namespace bbfx
