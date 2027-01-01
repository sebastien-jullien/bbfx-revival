#include "CommandManager.h"
#include "NodeCommands.h"

#include <algorithm>
#include <utility>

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

// ── GroupCommand ─────────────────────────────────────────────────────────────

// Ses gestes ont eu lieu à des images différentes : un nœud retiré par l'un est vraiment parti avant le suivant.
void GroupCommand::execute() {
    for (auto& command : mCommands) {
        flushPendingDeletes();
        command->execute();
    }
}

void GroupCommand::undo() {
    for (auto it = mCommands.rbegin(); it != mCommands.rend(); ++it) {
        flushPendingDeletes();
        (*it)->undo();
    }
}

CommandManager::Grouping::Grouping(std::string key, std::string title)
    : mKeyBefore(std::exchange(instance().mGroupKey, std::move(key))), mTitleBefore(std::exchange(instance().mGroupTitle, std::move(title))) {}

CommandManager::Grouping::~Grouping() {
    instance().mGroupKey = std::move(mKeyBefore);
    instance().mGroupTitle = std::move(mTitleBefore);
}

static const GroupCommand* groupOf(const Command& command, const std::string& key) {
    const auto* group = dynamic_cast<const GroupCommand*>(&command);
    return group && group->key() == key ? group : nullptr;
}

CommandManager::Place CommandManager::placeOf(const std::string& key) const {
    if (!mUndoStack.empty() && groupOf(*mUndoStack.back(), key)) return Place::Top;
    return std::any_of(mUndoStack.begin(), mUndoStack.end(), [&](const auto& one) { return groupOf(*one, key) != nullptr; }) ? Place::Below : Place::Nowhere;
}

bool CommandManager::undoGroup(const std::string& key) {
    if (placeOf(key) != Place::Top || !ready(mUndoStack) || placeOf(key) != Place::Top) return false;
    undo();
    return true;
}

// ── CommandManager ──────────────────────────────────────────────────────────

void CommandManager::execute(std::unique_ptr<Command> cmd) {
    cmd->execute();
    keep(std::move(cmd));
}

void CommandManager::keep(std::unique_ptr<Command> cmd) {
    if (!mGroupKey.empty()) {
        if (placeOf(mGroupKey) == Place::Top) {
            auto& group = static_cast<GroupCommand&>(*mUndoStack.back());
            group.add(std::move(cmd));
            group.mSerial = ++mNextSerial;
            mRedoStack.clear();
            return;
        }
        auto group = std::make_unique<GroupCommand>(mGroupKey, mGroupTitle);
        group->add(std::move(cmd));
        cmd = std::move(group);
    }
    cmd->mSerial = ++mNextSerial;
    mUndoStack.push_back(std::move(cmd));
    mRedoStack.clear();
    if (mUndoStack.size() > kMaxUndoDepth) {
        mBase = mUndoStack.front()->mSerial;
        mUndoStack.pop_front();
    }
}

// La pile se regarde de nouveau après l'appel : ce que la prise vient de ranger a vidé « Rétablir ».
bool CommandManager::ready(const std::deque<std::unique_ptr<Command>>& stack) const {
    if (!stack.empty() && beforeStep) beforeStep(stack.back()->mSerial);
    return !stack.empty();
}

void CommandManager::undo() {
    if (!ready(mUndoStack)) return;
    auto cmd = std::move(mUndoStack.back());
    mUndoStack.pop_back();
    cmd->undo();
    mRedoStack.push_back(std::move(cmd));
}

void CommandManager::redo() {
    if (!ready(mRedoStack)) return;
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
