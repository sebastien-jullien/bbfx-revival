#pragma once

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <atomic>
#include <thread>
#include <utility>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
using SocketType = SOCKET;
constexpr SocketType INVALID_SOCK = INVALID_SOCKET;
#else
using SocketType = int;
constexpr SocketType INVALID_SOCK = -1;
#endif

namespace bbfx {

/// Thread-safe TCP server for the BBFx shell.
/// Accepts connections on a port, reads lines from clients,
/// and queues them for the main thread to process.
///
/// Il n'écoute que sur ce PC, sauf adresse donnée explicitement (OBJ-353-140), et
/// refuse ce qui ne vient pas d'un client de commandes : requête HTTP d'une page web
/// ouverte sur ce PC, ligne démesurée, client en trop.
///
/// Les connexions n'appartiennent qu'au fil réseau, du démarrage à l'arrêt. Le reste du
/// programme ne lui parle que par les deux files protégées et les compteurs atomiques.
class TcpServer {
public:
    enum class Kind { Line, Arrived, Left };
    struct Message {
        int clientId;
        std::string text;
        std::string address;            ///< d'où vient ce client
        Kind kind = Kind::Line;
    };

    static constexpr const char* LOCAL_ONLY = "127.0.0.1";
    static constexpr const char* ALL_INTERFACES = "0.0.0.0";
    static constexpr std::size_t MAX_LINE = 64 * 1024;
    static constexpr std::size_t MAX_WAITING = 100000;      ///< lignes reçues et pas encore lues par `poll()`
    static constexpr const char* TOO_MANY = "error: too many clients";

    /// Port 0 : le système en choisit un de libre, que donne `port()` une fois le serveur démarré.
    explicit TcpServer(int port, int maxClients = 2, const std::string& bindAddress = LOCAL_ONLY);
    ~TcpServer();

    /// Rend faux si le port est déjà pris ou l'adresse invalide.
    bool start();
    void stop();

    /// Poll for received messages (call from main thread).
    std::vector<Message> poll();

    /// Send a response to a specific client.
    void send(int clientId, const std::string& msg);
    /// Ferme cette connexion, une fois envoyé ce qui l'attendait.
    void disconnect(int clientId);
    /// `poll()` donne aussi les arrivées et les départs. À régler avant `start()`.
    void reportVisits(bool on) { mReportVisits = on; }
    /// Un client qui a fini d'écrire reçoit encore ses réponses, deux secondes au plus. À régler avant `start()`.
    void waitAnswers(bool on) { mWaitAnswers = on; }

    bool isRunning() const { return mRunning.load(); }
    int port() const { return mPort; }
    int clientCount() const { return mClientCount.load(); }

private:
    // Client tracking
    struct Client {
        SocketType socket = INVALID_SOCK;
        int id = 0;
        std::string address;
        std::string lineBuffer;
        std::string outBuffer;      // réponse en cours d'envoi
        bool greeted = false;       // première ligne examinée
        bool closing = false;       // fermer une fois outBuffer envoyé
        int waiting = 0;            // lignes sans réponse
        std::chrono::steady_clock::time_point until{};      // a fini d'écrire : ses réponses l'attendent jusque-là
    };

    struct Leaving {
        SocketType socket = INVALID_SOCK;
        std::chrono::steady_clock::time_point until{};
    };

    void listenLoop();
    static void closeSocket(SocketType& sock);
    void leave(SocketType sock);
    void drain();
    void acceptClients();
    /// Rend faux quand la connexion doit être fermée.
    bool receive(Client& client);
    bool flush(Client& client);
    void queueLines(Client& client);
    void report(const Client& client, Kind kind);

    int mPort;
    int mMaxClients;
    std::string mBindAddress;
    bool mReportVisits = false;
    bool mWaitAnswers = false;
    SocketType mListenSocket = INVALID_SOCK;
    std::atomic<bool> mRunning{false};
    std::thread mThread;

    std::vector<Client> mClients;   // fil réseau seulement
    std::vector<Leaving> mLeaving;  // fil réseau seulement : tout leur est dit, ils finissent d'écrire
    int mNextClientId = 1;
    std::atomic<int> mClientCount{0};

    // Thread-safe message queues
    std::mutex mInMutex;
    std::queue<Message> mInQueue;  // client → main thread

    std::mutex mOutMutex;
    std::queue<Message> mOutQueue; // main thread → client ; Left : fermer

#ifdef _WIN32
    static bool sWsaInitialized;
    static int sWsaRefCount;
    static void wsaInit();
    static void wsaCleanup();
#endif
};

} // namespace bbfx
