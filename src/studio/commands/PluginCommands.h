#pragma once

#include <string>

#include "CommandManager.h"

namespace bbfx {

/// Enabling and disabling a plugin as undoable commands, so that the Studio's Undo and Redo can step back through
/// what was done in the Plugin Manager.
///
/// Semantics:
///   - Enable  : execute() -> enable(id)   , undo() -> disable(id)
///   - Disable : execute() -> disable(id)  , undo() -> enable(id)

class PluginEnableCommand : public Command {
public:
    explicit PluginEnableCommand(std::string id) : mId(std::move(id)) {}
    void execute() override;
    void undo() override;
    std::string description() const override { return "Enable plugin " + mId; }
private:
    std::string mId;
    bool mWasEnabled = false;  // captured at execute() for undo safety
};

class PluginDisableCommand : public Command {
public:
    explicit PluginDisableCommand(std::string id) : mId(std::move(id)) {}
    void execute() override;
    void undo() override;
    std::string description() const override { return "Disable plugin " + mId; }
private:
    std::string mId;
    bool mWasEnabled = true;
};

} // namespace bbfx
