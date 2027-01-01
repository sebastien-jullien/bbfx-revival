#include "TcpServer.h"
#include "../core/OwnSocket.h"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <chrono>

#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#else
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <errno.h>
#define closesocket close
#define SD_SEND SHUT_WR
#endif

namespace bbfx {

#ifdef _WIN32
bool TcpServer::sWsaInitialized = false;
int TcpServer::sWsaRefCount = 0;

void TcpServer::wsaInit() {
    if (!sWsaInitialized) {
        WSADATA wsaData;
        WSAStartup(MAKEWORD(2, 2), &wsaData);
        sWsaInitialized = true;
    }
    sWsaRefCount++;
}

void TcpServer::wsaCleanup() {
    sWsaRefCount--;
    if (sWsaRefCount <= 0 && sWsaInitialized) {
        WSACleanup();
        sWsaInitialized = false;
        sWsaRefCount = 0;
    }
}
#endif

namespace {

bool wouldBlock() {
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
}

void setNonBlocking(SocketType sock) {
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#endif
}

/// Un navigateur commence toujours par « METHODE chemin HTTP/x », ou par un octet de
/// contrôle en connexion chiffrée. Aucune commande Lua ne commence ainsi.
bool looksLikeBrowser(const std::string& firstLine) {
    if (firstLine.find(" HTTP/") != std::string::npos) return true;
    const auto first = firstLine.empty() ? ' ' : static_cast<unsigned char>(firstLine.front());
    return first < 0x20 && first != '\t';
}

} // namespace

TcpServer::TcpServer(int port, int maxClients, const std::string& bindAddress)
    : mPort(port), mMaxClients(maxClients), mBindAddress(bindAddress)
{
#ifdef _WIN32
    wsaInit();
#endif
}

TcpServer::~TcpServer() {
    stop();
#ifdef _WIN32
    wsaCleanup();
#endif
}

void TcpServer::closeSocket(SocketType& sock) {
    if (sock != INVALID_SOCK) {
        closesocket(sock);
        sock = INVALID_SOCK;
    }
}

bool TcpServer::start() {
    if (mRunning.load()) return true;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<unsigned short>(mPort));
    if (inet_pton(AF_INET, mBindAddress.c_str(), &addr.sin_addr) != 1) {
        std::cerr << "[TcpServer] Invalid address: " << mBindAddress << std::endl;
        return false;
    }

    // Create listening socket
    mListenSocket = ownSocket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (mListenSocket == INVALID_SOCK) {
        std::cerr << "[TcpServer] Failed to create socket" << std::endl;
        return false;
    }

    int opt = 1;
#ifdef _WIN32
    // Sous Windows, SO_REUSEADDR laisserait un autre programme prendre le même port.
    setsockopt(mListenSocket, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               reinterpret_cast<const char*>(&opt), sizeof(opt));
#else
    setsockopt(mListenSocket, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));
#endif

    if (bind(mListenSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "[TcpServer] Port " << mPort << " is already in use" << std::endl;
        closeSocket(mListenSocket);
        return false;
    }

    if (listen(mListenSocket, 4) < 0) {
        std::cerr << "[TcpServer] Failed to listen" << std::endl;
        closeSocket(mListenSocket);
        return false;
    }
    setNonBlocking(mListenSocket);
    if (socklen_t length = sizeof(addr); mPort == 0 && getsockname(mListenSocket, reinterpret_cast<sockaddr*>(&addr), &length) == 0)
        mPort = ntohs(addr.sin_port);

    mRunning.store(true);
    mThread = std::thread(&TcpServer::listenLoop, this);
    std::cout << "[TcpServer] Listening on " << mBindAddress << ":" << mPort << std::endl;
    return true;
}

void TcpServer::stop() {
    if (!mRunning.exchange(false)) return;
    // Le fil réseau ne bloque jamais : il s'arrête au tour suivant et ferme ses connexions.
    if (mThread.joinable()) mThread.join();
    closeSocket(mListenSocket);

    // Les commandes encore en file ne s'exécutent pas après la fermeture du port.
    { std::lock_guard<std::mutex> lock(mInMutex);  mInQueue = {}; }
    { std::lock_guard<std::mutex> lock(mOutMutex); mOutQueue = {}; }
}

/// Tout est dit de notre côté. Fermée net, la liaison perdrait ce dernier message si le client écrit encore.
void TcpServer::leave(SocketType sock) {
    constexpr std::size_t kLeaving = 32;
    if (mLeaving.size() >= kLeaving) return closeSocket(sock);
    ::shutdown(sock, SD_SEND);
    mLeaving.push_back({sock, std::chrono::steady_clock::now() + std::chrono::seconds(1)});
}

/// Vide ce que les partants écrivent encore, et ferme quand ils ont fini ou au bout d'une seconde.
void TcpServer::drain() {
    std::erase_if(mLeaving, [](Leaving& one) {
        char buf[4096];
        int n = 1;
        for (int i = 0; i < 1024 && n > 0; ++i) n = static_cast<int>(recv(one.socket, buf, sizeof(buf), 0));
        if ((n > 0 || (n < 0 && wouldBlock())) && std::chrono::steady_clock::now() < one.until) return false;
        closeSocket(one.socket);
        return true;
    });
}

void TcpServer::acceptClients() {
    for (;;) {
        sockaddr_in from{};
        socklen_t length = sizeof(from);
        SocketType sock = accept(mListenSocket, reinterpret_cast<sockaddr*>(&from), &length);
        if (sock == INVALID_SOCK) return;
        keepOurs(sock);
        setNonBlocking(sock);
        if (static_cast<int>(mClients.size()) >= mMaxClients) {
            static const std::string refusal = std::string(TOO_MANY) + '\n';
            ::send(sock, refusal.data(), static_cast<int>(refusal.size()), 0);
            leave(sock);
            std::cout << "[TcpServer] Client refused: " << mMaxClients << " already connected" << std::endl;
            continue;
        }
        Client client;
        client.socket = sock;
        client.id = mNextClientId++;
        char address[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &from.sin_addr, address, sizeof(address));
        client.address = address;
        const int now = 1;      // un ordre court part sans attendre le suivant
        setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&now), sizeof(now));
        report(client, Kind::Arrived);
        std::cout << "[TcpServer] Client " << client.id << " connected" << std::endl;
        mClients.push_back(std::move(client));
    }
}

void TcpServer::report(const Client& client, Kind kind) {
    if (!mReportVisits) return;
    std::lock_guard<std::mutex> lock(mInMutex);
    mInQueue.push({client.id, "", client.address, kind});
}

void TcpServer::queueLines(Client& client) {
    size_t begin = 0;
    for (size_t end; (end = client.lineBuffer.find('\n', begin)) != std::string::npos; begin = end + 1) {
        std::string line = client.lineBuffer.substr(begin, end - begin);
        // Remove \r if present
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() > MAX_LINE) {
            client.outBuffer += "error: line longer than 64 KiB\n";
            client.closing = true;
            break;
        }
        if (!client.greeted) {
            client.greeted = true;
            if (looksLikeBrowser(line)) {
                std::cout << "[TcpServer] Client " << client.id << " is a web page, closed" << std::endl;
                client.closing = true;
                break;
            }
        }
        std::lock_guard<std::mutex> lock(mInMutex);
        if (mInQueue.size() >= MAX_WAITING) {
            client.outBuffer += "error: too many lines at once\n";
            client.closing = true;
            break;
        }
        if (!line.empty()) ++client.waiting;
        mInQueue.push({client.id, std::move(line), client.address});
    }
    client.lineBuffer.erase(0, begin);
}

bool TcpServer::receive(Client& client) {
    char buf[4096];
    // Une part par tour : les autres clients et l'arrêt n'attendent pas. Celle d'un client refusé est plus grande : vidé, il lit pourquoi.
    for (std::size_t got = 0; mRunning && got < (client.closing ? std::size_t{4096} : std::size_t{64}) * 1024;) {
        const int n = static_cast<int>(recv(client.socket, buf, sizeof(buf), 0));
        if (n == 0) {                           // il a fini d'écrire, pas forcément de lire
            if (!mWaitAnswers || (client.waiting == 0 && client.outBuffer.empty())) return false;
            const auto now = std::chrono::steady_clock::now();
            if (client.until == std::chrono::steady_clock::time_point{}) client.until = now + std::chrono::seconds(2);
            return now < client.until;
        }
        if (n < 0) return wouldBlock();         // rien à lire pour l'instant
        got += static_cast<std::size_t>(n);
        if (client.closing) continue;           // la suite ne compte plus
        client.lineBuffer.append(buf, static_cast<size_t>(n));
        queueLines(client);
        if (!client.closing && client.lineBuffer.size() > MAX_LINE) {
            client.outBuffer += "error: line longer than 64 KiB\n";
            client.closing = true;
        }
        if (client.closing) client.lineBuffer.clear();
    }
    return true;
}

bool TcpServer::flush(Client& client) {
    while (!client.outBuffer.empty()) {
        const int n = static_cast<int>(::send(client.socket, client.outBuffer.data(),
                                              static_cast<int>(client.outBuffer.size()), 0));
        if (n < 0) return wouldBlock();         // la suite au prochain tour
        client.outBuffer.erase(0, static_cast<size_t>(n));
    }
    return !client.closing;
}

void TcpServer::listenLoop() {
    while (mRunning.load()) {
        acceptClients();

        // Réponses du fil principal, rangées par client.
        {
            std::lock_guard<std::mutex> lock(mOutMutex);
            for (; !mOutQueue.empty(); mOutQueue.pop()) {
                const auto& msg = mOutQueue.front();
                for (auto& client : mClients)
                    if (client.id == msg.clientId) {
                        if (msg.kind == Kind::Left) client.closing = true;
                        else {
                            client.outBuffer += msg.text + "\n";
                            client.waiting = std::max(0, client.waiting - 1);
                        }
                    }
            }
        }

        for (auto it = mClients.begin(); it != mClients.end(); ) {
            const bool here = receive(*it);
            if (here && flush(*it)) { ++it; continue; }
            std::cout << "[TcpServer] Client " << it->id << " disconnected" << std::endl;
            report(*it, Kind::Left);
            if (here && it->outBuffer.empty()) leave(it->socket);
            else closeSocket(it->socket);
            it = mClients.erase(it);
        }
        drain();
        mClientCount.store(static_cast<int>(mClients.size()));

        // Sleep briefly to avoid busy-waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    for (auto& client : mClients) closeSocket(client.socket);
    for (auto& one : mLeaving) closeSocket(one.socket);
    mClients.clear();
    mLeaving.clear();
    mClientCount.store(0);
}

std::vector<TcpServer::Message> TcpServer::poll() {
    std::vector<Message> messages;
    std::lock_guard<std::mutex> lock(mInMutex);
    while (!mInQueue.empty()) {
        messages.push_back(std::move(mInQueue.front()));
        mInQueue.pop();
    }
    return messages;
}

void TcpServer::send(int clientId, const std::string& msg) {
    std::lock_guard<std::mutex> lock(mOutMutex);
    mOutQueue.push({clientId, msg, ""});
}

void TcpServer::disconnect(int clientId) {
    std::lock_guard<std::mutex> lock(mOutMutex);
    mOutQueue.push({clientId, "", "", Kind::Left});
}

} // namespace bbfx
