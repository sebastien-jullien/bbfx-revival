#pragma once
#include "../osc/OscMessage.h"
#include <cstddef>
#include <string>
#include <unordered_set>
#include <vector>
#include <queue>
#include <mutex>
#include <thread>
#include <atomic>

namespace bbfx {

/// Thread-safe UDP server for receiving OSC messages.
/// Follows the same pattern as TcpServer: separate listener thread + mutex queue.
class UdpServer {
public:
    UdpServer();
    ~UdpServer();

    bool start(int port);
    void stop();
    bool isRunning() const { return mRunning; }

    /// Drain all pending messages (call from main thread each frame).
    std::vector<OscMessage> poll();
    /// Messages reçus et pas encore lus.
    std::size_t waiting() const;

    /// Send an OSC message to a target IP:port.
    static bool send(const std::string& ip, int port, const OscMessage& msg);

    /// Get all unique addresses seen (for browser).
    std::vector<std::string> getDiscoveredAddresses() const;
    /// Au-delà, une adresse nouvelle n'est plus retenue ; ses messages arrivent toujours.
    static constexpr std::size_t kMostAddresses = 5000;

private:
    void listenLoop();

    int mPort = 0;
    std::atomic<bool> mRunning{false};
    std::thread mListenThread;

    std::queue<OscMessage> mMessageQueue;
    mutable std::mutex mQueueMutex;

    // Discovered addresses
    std::vector<std::string> mDiscoveredAddresses;          // dans l'ordre d'arrivée
    std::unordered_set<std::string> mKnownAddresses;
    mutable std::mutex mAddressMutex;

#ifdef _WIN32
    uintptr_t mSocket = ~0ULL; // SOCKET = UINT_PTR on Windows
#else
    int mSocket = -1;
#endif
};

} // namespace bbfx
