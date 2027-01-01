#pragma once

#include <string>
#include <vector>

#include "../../core/Language.h"
#include "CommandManager.h"

namespace bbfx {

/// Enabling and disabling a plugin as undoable commands, so that the Studio's Undo and Redo can step back through
/// what was done in the Plugin Manager.
///
/// Semantics:
///   - Enable  : execute() -> enable(id)   , undo() -> disable tout ce que cela a démarré
///   - Disable : execute() -> disable(id)  , undo() -> enable tout ce que cela a arrêté

class PluginEnableCommand : public Command {
public:
    /// `restored` : la scène ouverte reste, un plugin de scène ne pose pas la sienne.
    explicit PluginEnableCommand(std::string id, bool restored = false) : mId(std::move(id)), mRestored(restored) {}
    void execute() override;
    void undo() override;
    std::string description() const override { return trWith("Enable plugin {}", mId); }
private:
    std::string mId;
    bool mRestored;
    std::vector<std::string> mStarted;   // lui, et ceux dont il a besoin
};

class PluginDisableCommand : public Command {
public:
    explicit PluginDisableCommand(std::string id) : mId(std::move(id)) {}
    void execute() override;
    void undo() override;
    std::string description() const override { return trWith("Disable plugin {}", mId); }
private:
    std::string mId;
    std::vector<std::string> mStopped;   // lui, et ceux qui en ont besoin
};

} // namespace bbfx
