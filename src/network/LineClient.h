#pragma once

#include "TcpServer.h"

#include <atomic>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace bbfx {

/// Connexion vers un `TcpServer` : des lignes dans les deux sens. Une connexion perdue est rouverte toute
/// seule, jusqu'à `stop()`. Rien ne bloque l'appelant : le réseau vit dans son fil.
class LineClient {
public:
    ~LineClient() { stop(); }
    /// `from` : adresse de ce PC à employer, pour les essais ; vide : au choix du système.
    void start(const std::string& address, int port, const std::string& from = {});
    void stop();

    enum class Kind { Connected, Line, Lost };
    struct Event { Kind kind; std::string text; };
    std::vector<Event> poll();
    void send(const std::string& line);
    /// Coupe la connexion en cours ; elle se rouvre après le délai habituel.
    void drop() { mDrop = true; }
    bool isConnected() const { return mConnected; }

private:
    void run(std::string address, int port, std::string from);
    SocketType open(const std::string& address, int port, const std::string& from) const;
    void report(Kind kind, std::string text = {});

    std::thread mThread;
    std::atomic<bool> mRunning{false}, mConnected{false}, mDrop{false};
    std::mutex mMutex;                  // garde les deux files
    std::vector<Event> mEvents;
    std::string mOut;
};

} // namespace bbfx
