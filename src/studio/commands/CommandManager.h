#pragma once

#include <cstdint>
#include <memory>
#include <deque>
#include <string>
#include <vector>
#include <functional>

namespace bbfx {

class Command {
public:
    virtual ~Command() = default;
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string description() const = 0;
private:
    friend class CommandManager;
    std::uint64_t mSerial = 0;
};

/// Groups multiple commands into a single undoable operation
class CompoundCommand : public Command {
public:
    explicit CompoundCommand(const std::string& desc) : mDesc(desc) {}
    void add(std::unique_ptr<Command> cmd) { mCommands.push_back(std::move(cmd)); }
    bool empty() const { return mCommands.empty(); }
    void execute() override;
    void undo() override;
    std::string description() const override { return mDesc; }
private:
    std::string mDesc;
    std::vector<std::unique_ptr<Command>> mCommands;
};

/// Wraps a std::function pair as a Command (for one-off operations in CompoundCommand)
class LambdaCommand : public Command {
public:
    LambdaCommand(std::string desc, std::function<void()> doFn, std::function<void()> undoFn)
        : mDesc(std::move(desc)), mDoFn(std::move(doFn)), mUndoFn(std::move(undoFn)) {}
    void execute() override { if (mDoFn) mDoFn(); }
    void undo() override { if (mUndoFn) mUndoFn(); }
    std::string description() const override { return mDesc; }
private:
    std::string mDesc;
    std::function<void()> mDoFn, mUndoFn;
};

class CommandManager {
public:
    static CommandManager& instance();

    /// Repère de l'état du document : change à chaque commande et revient à sa valeur quand on
    /// annule jusque-là.
    struct Revision {
        std::uint64_t command = 0, edits = 0;
        bool operator==(const Revision&) const = default;
    };

    void execute(std::unique_ptr<Command> cmd);
    void undo();
    void redo();
    /// Retire la dernière commande, comme si elle n'avait pas eu lieu. Sans effet si `before` n'est pas l'état juste avant elle.
    void withdraw(const Revision& before);
    bool canUndo() const;
    bool canRedo() const;
    void clear();

    Revision revision() const { return {mUndoStack.empty() ? mBase : mUndoStack.back()->mSerial, mEdits}; }
    /// Signale une modification du projet qui n'est pas une commande annulable.
    void touch() { ++mEdits; }

    /// Access undo history for UndoHistoryPanel (v3.2.5)
    const std::deque<std::unique_ptr<Command>>& getUndoStack() const { return mUndoStack; }
    const std::deque<std::unique_ptr<Command>>& getRedoStack() const { return mRedoStack; }

private:
    CommandManager() = default;
    std::deque<std::unique_ptr<Command>> mUndoStack;
    std::deque<std::unique_ptr<Command>> mRedoStack;
    std::uint64_t mNextSerial = 0;
    std::uint64_t mBase = 0;     // dernière commande sortie du bas de la pile
    std::uint64_t mEdits = 0;
    static constexpr size_t kMaxUndoDepth = 100;
};

} // namespace bbfx
