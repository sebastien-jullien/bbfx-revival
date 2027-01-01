#include "UdpServer.h"
#include "../core/OwnSocket.h"
#include "../light/DmxSocket.h"
#include <iostream>
#include <algorithm>
#include <cstring>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#endif

namespace bbfx {

UdpServer::UdpServer() {}

UdpServer::~UdpServer() {
    stop();
}

bool UdpServer::start(int port) {
    if (mRunning) return true;
    mPort = port;

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    mSocket = ownSocket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (mSocket == INVALID_SOCKET) {
        std::cerr << "[OSC] Failed to create UDP socket" << std::endl;
        return false;
    }
#else
    mSocket = ownSocket(AF_INET, SOCK_DGRAM, 0);
    if (mSocket < 0) {
        std::cerr << "[OSC] Failed to create UDP socket" << std::endl;
        return false;
    }
#endif

    // Set non-blocking
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(static_cast<SOCKET>(mSocket), FIONBIO, &mode);
#else
    int flags = fcntl(mSocket, F_GETFL, 0);
    fcntl(mSocket, F_SETFL, flags | O_NONBLOCK);
#endif

    // Bind
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(static_cast<int>(mSocket), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "[OSC] Failed to bind UDP port " << port << std::endl;
#ifdef _WIN32
        closesocket(static_cast<SOCKET>(mSocket));
#else
        close(mSocket);
#endif
        return false;
    }

    mRunning = true;
    mListenThread = std::thread(&UdpServer::listenLoop, this);
    std::cout << "[OSC] Listening on UDP port " << port << std::endl;
    return true;
}

void UdpServer::stop() {
    if (!mRunning) return;
    mRunning = false;
    if (mListenThread.joinable()) mListenThread.join();     // il n'attend jamais ; fermer avant lui ferait lire un autre fichier

#ifdef _WIN32
    closesocket(static_cast<SOCKET>(mSocket));
#else
    close(mSocket);
#endif
    std::cout << "[OSC] Stopped UDP listener" << std::endl;
}

std::vector<OscMessage> UdpServer::poll() {
    std::lock_guard<std::mutex> lock(mQueueMutex);
    std::vector<OscMessage> result;
    while (!mMessageQueue.empty()) {
        result.push_back(std::move(mMessageQueue.front()));
        mMessageQueue.pop();
    }
    return result;
}

bool UdpServer::send(const std::string& ip, int port, const OscMessage& msg) {
    const auto to = port > 0 && port < 65536 ? light::readEndpoint(ip, static_cast<std::uint16_t>(port)) : std::nullopt;
    if (!to) return false;
    static thread_local light::DmxSocket socket;    // une seule prise, gardée d'un message au suivant
    const auto data = OscMessage::serialize(msg);
    return socket.open() && socket.send(*to, data.data(), data.size());
}

std::vector<std::string> UdpServer::getDiscoveredAddresses() const {
    std::lock_guard<std::mutex> lock(mAddressMutex);
    return mDiscoveredAddresses;
}

std::size_t UdpServer::waiting() const {
    std::lock_guard<std::mutex> lock(mQueueMutex);
    return mMessageQueue.size();
}

void UdpServer::listenLoop() {
    constexpr std::size_t kMostWaiting = 10000;
    std::vector<uint8_t> buf(65536);        // le plus long paquet possible
    while (mRunning) {
        sockaddr_in from{};
#ifdef _WIN32
        int fromLen = sizeof(from);
        int n = recvfrom(static_cast<SOCKET>(mSocket), reinterpret_cast<char*>(buf.data()), static_cast<int>(buf.size()), 0,
                         reinterpret_cast<sockaddr*>(&from), &fromLen);
#else
        socklen_t fromLen = sizeof(from);
        int n = recvfrom(mSocket, buf.data(), buf.size(), 0,
                         reinterpret_cast<sockaddr*>(&from), &fromLen);
#endif

        if (n > 0) {
            for (auto& msg : OscMessage::parseAll(buf.data(), static_cast<size_t>(n))) {
                // Capture sender IP
                char ipStr[INET_ADDRSTRLEN] = {};
                inet_ntop(AF_INET, &from.sin_addr, ipStr, sizeof(ipStr));
                msg.senderIp = ipStr;

                // Track discovered addresses
                {
                    std::lock_guard<std::mutex> lock(mAddressMutex);
                    if (mDiscoveredAddresses.size() < kMostAddresses && mKnownAddresses.insert(msg.address).second)
                        mDiscoveredAddresses.push_back(msg.address);
                }
                // Queue for main thread
                {
                    std::lock_guard<std::mutex> lock(mQueueMutex);
                    // Personne ne lit (nœud éteint) : les plus anciens partent.
                    if (mMessageQueue.size() >= kMostWaiting) mMessageQueue.pop();
                    mMessageQueue.push(std::move(msg));
                }
            }
        } else {
            // No data available, sleep briefly to avoid busy wait
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
}

} // namespace bbfx
