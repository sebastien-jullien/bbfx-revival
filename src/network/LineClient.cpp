#include "LineClient.h"
#include "../core/OwnSocket.h"

#include <chrono>
#include <utility>

#ifndef _WIN32
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <unistd.h>
#define closesocket close
static constexpr int kSending = MSG_NOSIGNAL;       // une prise fermée en face rend une erreur, au lieu d'arrêter le programme
#else
static constexpr int kSending = 0;
#endif

namespace bbfx {

static constexpr std::chrono::milliseconds kRetry{800};

void LineClient::start(const std::string& address, int port, const std::string& from) {
    stop();
    mRunning = true;
    mThread = std::thread(&LineClient::run, this, address, port, from);
}

void LineClient::stop() {
    mRunning = false;
    if (mThread.joinable()) mThread.join();
    std::lock_guard<std::mutex> lock(mMutex);
    mEvents.clear();
    mOut.clear();
}

std::vector<LineClient::Event> LineClient::poll() {
    std::lock_guard<std::mutex> lock(mMutex);
    return std::exchange(mEvents, {});
}

void LineClient::send(const std::string& line) {
    if (!mConnected) return;            // un ordre d'avant la coupure ne vaut plus rien après
    std::lock_guard<std::mutex> lock(mMutex);
    mOut += line + "\n";
}

void LineClient::report(Kind kind, std::string text) {
    std::lock_guard<std::mutex> lock(mMutex);
    mEvents.push_back({kind, std::move(text)});
}

static bool waitFor(SocketType sock, bool writing, int milliseconds) {
    fd_set set, failed;
    FD_ZERO(&set);
    FD_ZERO(&failed);
    FD_SET(sock, &set);
    FD_SET(sock, &failed);
    timeval limit{milliseconds / 1000, (milliseconds % 1000) * 1000};
    return select(static_cast<int>(sock) + 1, writing ? nullptr : &set, writing ? &set : nullptr, &failed, &limit) > 0 && !FD_ISSET(sock, &failed);
}

SocketType LineClient::open(const std::string& address, int port, const std::string& from) const {
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(static_cast<unsigned short>(port));
    if (inet_pton(AF_INET, address.c_str(), &to.sin_addr) != 1) return INVALID_SOCK;
    SocketType sock = ownSocket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCK) return sock;
    if (sockaddr_in here{}; !from.empty() && inet_pton(AF_INET, from.c_str(), &here.sin_addr) == 1) {
        here.sin_family = AF_INET;
        bind(sock, reinterpret_cast<const sockaddr*>(&here), sizeof(here));
    }
    const int now = 1;
    setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&now), sizeof(now));
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#endif
    if (connect(sock, reinterpret_cast<sockaddr*>(&to), sizeof(to)) == 0) return sock;
    for (int waited = 0; mRunning && waited < 2000; waited += 100) {
        if (!waitFor(sock, true, 100)) continue;
        int error = 0;
        socklen_t length = sizeof(error);
        if (getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &length) == 0 && error == 0) return sock;
        break;
    }
    closesocket(sock);
    return INVALID_SOCK;
}

void LineClient::run(std::string address, int port, std::string from) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    while (mRunning) {
        SocketType sock = open(address, port, from);
        if (sock != INVALID_SOCK) {
            { std::lock_guard<std::mutex> lock(mMutex); mOut.clear(); }
            mDrop = false;
            mConnected = true;
            report(Kind::Connected);
            std::string in;
            char buffer[4096];
            for (bool alive = true; alive && mRunning && !mDrop;) {
                if (waitFor(sock, false, 5)) {
                    const int n = static_cast<int>(recv(sock, buffer, sizeof(buffer), 0));
                    if (n <= 0) break;
                    in.append(buffer, static_cast<std::size_t>(n));
                    std::size_t begin = 0;
                    for (std::size_t end; (end = in.find('\n', begin)) != std::string::npos; begin = end + 1) {
                        const bool cr = end > begin && in[end - 1] == '\r';
                        report(Kind::Line, in.substr(begin, end - begin - (cr ? 1 : 0)));
                    }
                    in.erase(0, begin);
                    if (in.size() > TcpServer::MAX_LINE) break;
                }
                std::string out;
                { std::lock_guard<std::mutex> lock(mMutex); out.swap(mOut); }
                for (std::size_t sent = 0; alive && sent < out.size();) {
                    const int n = static_cast<int>(::send(sock, out.data() + sent, static_cast<int>(out.size() - sent), kSending));
                    if (n > 0) sent += static_cast<std::size_t>(n);
                    else alive = waitFor(sock, true, 1000);
                }
            }
            mConnected = false;
            closesocket(sock);
            report(Kind::Lost);
        }
        for (auto waited = std::chrono::milliseconds{0}; mRunning && waited < kRetry; waited += std::chrono::milliseconds{50})
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
#ifdef _WIN32
    WSACleanup();
#endif
}

} // namespace bbfx
