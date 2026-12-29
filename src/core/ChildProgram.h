#pragma once

#include <atomic>
#include <chrono>
#include <deque>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace bbfx {

/// Un programme lancé sans fenêtre, à qui on parle : ce qu'on lui envoie, ce qu'il écrit ligne par ligne, et son
/// arrêt avec tout ce qu'il a lancé, même si BBFx s'arrête brutalement. Il passe après le spectacle.
/// Rien n'attend dans le fil de l'image : le lancement lui-même se fait à côté.
class ChildProgram {
public:
    struct Launch {
        std::filesystem::path program;
        std::vector<std::string> args;
        std::filesystem::path folder;                               ///< où il travaille ; vide : là où est BBFx
        std::string input;                                          ///< envoyé sur son entrée, refermée ensuite
        std::vector<std::pair<std::string, std::string>> set;       ///< variables ajoutées à son environnement
        std::vector<std::string> without;                           ///< variables retirées
    };

    explicit ChildProgram(Launch launch);
    ~ChildProgram();
    ChildProgram(const ChildProgram&) = delete;
    ChildProgram& operator=(const ChildProgram&) = delete;

    /// La prochaine ligne écrite, si elle est arrivée.
    std::optional<std::string> line();
    /// Fini, et toutes ses lignes lues.
    bool over() const;
    /// Code de fin ; −1 s'il n'a pas démarré ou a été arrêté.
    int code() const { return mCode; }
    /// Pourquoi il n'a pas démarré ; vide sinon.
    std::string failure() const;
    /// La fin de ce qu'il a écrit comme messages.
    std::string messages() const;
    /// L'arrête, avec tout ce qu'il a lancé.
    void stop() { mStop = true; }

    struct Result { int code = -1; std::string out, messages; bool late = false; };      ///< late : arrêté, il n'avait pas fini à temps
    /// Lance et attend, au plus `patience`. À ne pas appeler dans le fil de l'image.
    static Result run(Launch launch, std::chrono::milliseconds patience);

    /// Le premier programme de ce nom (« codex.exe ») dans les dossiers du système (PATH) ; vide s'il n'y en a pas.
    static std::filesystem::path find(const std::string& name);

private:
    void work(Launch launch);
    void take(const char* data, std::size_t size);
    void takeMessage(const char* data, std::size_t size);

    mutable std::mutex mLock;
    std::deque<std::string> mLines;
    std::string mPartial, mMessages, mFailure;
    std::atomic<int> mCode{-1};
    std::atomic<bool> mStop{false}, mOver{false};
    std::thread mThread;
};

} // namespace bbfx
