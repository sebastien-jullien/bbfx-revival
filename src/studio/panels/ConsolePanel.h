#pragma once

#include <string>
#include <vector>
#include <deque>
#include <sol/sol.hpp>

namespace bbfx {

class ConsolePanel {
public:
    explicit ConsolePanel(sol::state& lua);
    ~ConsolePanel();
    void render();
    void addLog(const std::string& text);

    /// Complète la ligne devant le curseur : commandes, champs d'une table, noms entre guillemets.
    struct Completion {
        size_t start = 0;                   ///< début du mot à remplacer
        std::string text;                   ///< ce qui le remplace : le début commun à tous les choix
        std::vector<std::string> choices;
    };
    Completion complete(const std::string& beforeCursor) const;

    /// Exécute cette ligne ou ce bloc, et écrit sa valeur ou son erreur.
    void executeCommand(const std::string& cmd);
    /// La dernière ligne écrite.
    std::string lastLine() const { return mOutput.empty() ? std::string() : mOutput.back(); }

private:
    void loadPersistentHistory();
    void appendPersistentHistory(const std::string& cmd);
    static bool containsSecret(const std::string& cmd);
    static std::string getHistoryPath();

    sol::state& mLua;
    char mInputBuf[1024] = {};
    char mMultiBuf[8192] = {};                   ///< multi-line buffer (do...end blocks)
    bool mMultiMode = false;                     ///< toggle single-line / multi-line REPL
    std::deque<std::string> mInputHistory;
    std::vector<std::string> mOutput;
    int mHistoryPos = -1;
    bool mScrollToBottom = false;
    bool mFocusInputNextFrame = false;
    static constexpr size_t kMaxHistory = 1000;  ///< raised from 100 (v3.5.2 spec)
    static constexpr size_t kMaxOutput = 500;
};

} // namespace bbfx
