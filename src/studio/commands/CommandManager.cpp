#include "CommandManager.h"
#include <iostream>

namespace bbfx {

CommandManager& CommandManager::instance() {
    static CommandManager mgr;
    return mgr;
}

// ── CompoundCommand ──────────────────────────────────────────────────────────

void CompoundCommand::execute() {
    for (auto& cmd : mCommands) cmd->execute();
}

void CompoundCommand::undo() {
    for (auto it = mCommands.rbegin(); it != mCommands.rend(); ++it)
        (*it)->undo();
}

// ── CommandManager ──────────────────────────────────────────────────────────

void CommandManager::execute(std::unique_ptr<Command> cmd) {
    cmd->execute();
    cmd->mSerial = ++mNextSerial;
    mUndoStack.push_back(std::move(cmd));
    mRedoStack.clear();
    if (mUndoStack.size() > kMaxUndoDepth) {
        mBase = mUndoStack.front()->mSerial;
        mUndoStack.pop_front();
    }
}

void CommandManager::undo() {
    if (mUndoStack.empty()) return;
    auto cmd = std::move(mUndoStack.back());
    mUndoStack.pop_back();
    cmd->undo();
    mRedoStack.push_back(std::move(cmd));
}

void CommandManager::redo() {
    if (mRedoStack.empty()) return;
    auto cmd = std::move(mRedoStack.back());
    mRedoStack.pop_back();
    cmd->execute();
    mUndoStack.push_back(std::move(cmd));
}

void CommandManager::withdraw(const Revision& before) {
    if (mUndoStack.empty()) return;
    const auto previous = mUndoStack.size() > 1 ? mUndoStack[mUndoStack.size() - 2]->mSerial : mBase;
    if (previous != before.command) return;
    mUndoStack.back()->undo();
    mUndoStack.pop_back();
}

bool CommandManager::canUndo() const { return !mUndoStack.empty(); }
bool CommandManager::canRedo() const { return !mRedoStack.empty(); }

void CommandManager::clear() {
    mBase = revision().command;
    mUndoStack.clear();
    mRedoStack.clear();
}

} // namespace bbfx
