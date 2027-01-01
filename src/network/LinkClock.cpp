#include "LinkClock.h"
#include "Secret.h"
#include "../core/OwnSocket.h"
#include "../light/DmxSocket.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <deque>
#include <sstream>

#ifndef _WIN32
#include <arpa/inet.h>
#include <sys/select.h>
#include <unistd.h>
#define closesocket close
#endif

namespace bbfx {

std::atomic<double> LinkClock::sSkew{0.0};

/// L'heure du PC, sans le décalage des essais.
static double steady() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

double LinkClock::now() { return steady() + sSkew; }

double LinkClock::getSilence() const { return steady() - mAnswered; }

namespace {

struct Network {
#ifdef _WIN32
    Network() { WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa); }
    ~Network() { WSACleanup(); }
#endif
};

SocketType udp() {
    return ownSocket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
}

sockaddr_in place(const std::string& address, int port) {
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(static_cast<unsigned short>(port));
    if (inet_pton(AF_INET, address.c_str(), &to.sin_addr) != 1) to.sin_port = 0;
    return to;
}

bool readable(SocketType sock, int milliseconds) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(sock, &set);
    timeval limit{milliseconds / 1000, (milliseconds % 1000) * 1000};
    return select(static_cast<int>(sock) + 1, &set, nullptr, nullptr, &limit) > 0;
}

std::string receive(SocketType sock, sockaddr_in& from) {
    char buffer[1024];
    socklen_t length = sizeof(from);
    const int n = static_cast<int>(recvfrom(sock, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr*>(&from), &length));
    return n > 0 ? std::string(buffer, static_cast<std::size_t>(n)) : std::string();
}

void sendTo(SocketType sock, const sockaddr_in& to, const std::string& text) {
    sendto(sock, text.data(), static_cast<int>(text.size()), 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
}

std::string stamp(double seconds) {
    char text[40];
    std::snprintf(text, sizeof text, "%.6f", seconds);
    return text;
}

std::string mark(const std::string& key, const std::string& text) {
    return secret::hex(secret::sign(key, text)).substr(0, 32);
}

} // namespace

// ── Côté qui mène ───────────────────────────────────────────────────────────

bool LinkClockServer::start(int port, const std::string& card) {
    stop();
    [[maybe_unused]] static Network network;
    mSocket = udp();
    if (mSocket == INVALID_SOCK) return false;
    const int on = 1;
#ifdef _WIN32
    setsockopt(mSocket, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&on), sizeof(on));
#endif
    setsockopt(mSocket, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&on), sizeof(on));
    const sockaddr_in here = place("0.0.0.0", port);
    if (bind(mSocket, reinterpret_cast<const sockaddr*>(&here), sizeof(here)) != 0) {
        closesocket(mSocket);
        mSocket = INVALID_SOCK;
        return false;
    }
    mCard = card;
    mRunning = true;
    mThread = std::thread(&LinkClockServer::run, this);
    return true;
}

void LinkClockServer::stop() {
    mRunning = false;
    if (mThread.joinable()) mThread.join();
    if (mSocket != INVALID_SOCK) closesocket(mSocket);
    mSocket = INVALID_SOCK;
    std::lock_guard<std::mutex> lock(mMutex);
    mKeys.clear();
}

void LinkClockServer::setKey(int client, const std::string& key) {
    std::lock_guard<std::mutex> lock(mMutex);
    mKeys[client] = key;
}

void LinkClockServer::removeKey(int client) {
    std::lock_guard<std::mutex> lock(mMutex);
    mKeys.erase(client);
}

void LinkClockServer::run() {
    while (mRunning) {
        if (!readable(mSocket, 5)) continue;            // l'arrêt, demandé par le fil de l'image, n'attend pas
        sockaddr_in from{};
        const std::string text = receive(mSocket, from);
        const double at = LinkClock::now();
        if (text == "BBFX WHO") {
            sendTo(mSocket, from, "BBFX SHOW " + mCard);
            continue;
        }
        // TIME <client> <question> <signature>
        std::istringstream in(text);
        std::string word, question, signature;
        int client = 0;
        if (!(in >> word >> client >> question >> signature) || word != "TIME") continue;
        std::string key;
        {
            std::lock_guard<std::mutex> lock(mMutex);
            const auto it = mKeys.find(client);
            if (it == mKeys.end()) continue;
            key = it->second;
        }
        if (!secret::same(signature, mark(key, "ask " + question))) continue;
        const std::string answer = question + ' ' + stamp(at);
        sendTo(mSocket, from, "TIME " + answer + ' ' + mark(key, "tell " + answer));
    }
}

// ── Côté qui suit ───────────────────────────────────────────────────────────

void LinkClock::start(const std::string& address, int port, int client, const std::string& key) {
    stop();
    mRunning = true;
    mThread = std::thread(&LinkClock::run, this, address, port, client, key);
}

void LinkClock::stop() {
    mRunning = false;
    if (mThread.joinable()) mThread.join();
    mReady = false;
}

void LinkClock::run(std::string address, int port, int client, std::string key) {
    [[maybe_unused]] static Network network;
    const SocketType sock = udp();
    if (sock == INVALID_SOCK) return;
    const sockaddr_in to = place(address, port);
    struct Sample { double offset, roundTrip; };
    std::deque<Sample> samples;
    for (unsigned turn = 0; mRunning; ++turn) {
        const std::string question = std::to_string(turn);
        const std::string ask = "TIME " + std::to_string(client) + ' ' + question + ' ' + mark(key, "ask " + question);
        const double sent = now();
        sendTo(sock, to, ask);
        const double limit = sent + 0.1;
        while (mRunning && now() < limit) {
            if (!readable(sock, std::clamp(static_cast<int>((limit - now()) * 1000.0), 1, 5))) continue;     // l'arrêt n'attend pas
            sockaddr_in from{};
            const std::string text = receive(sock, from);
            const double received = now();
            std::istringstream in(text);
            std::string word, asked, there, signature;
            if (!(in >> word >> asked >> there >> signature) || word != "TIME" || asked != question) continue;
            if (!secret::same(signature, mark(key, "tell " + asked + ' ' + there))) continue;
            // L'autre a répondu au milieu de l'aller-retour ; plus il est court, plus c'est vrai.
            samples.push_back({std::strtod(there.c_str(), nullptr) - (sent + received) * 0.5, received - sent});
            if (samples.size() > 24) samples.pop_front();
            const auto best = std::min_element(samples.begin(), samples.end(), [](const auto& a, const auto& b) { return a.roundTrip < b.roundTrip; });
            mOffset = best->offset;
            mRoundTrip = best->roundTrip;
            mAnswered = steady();
            if (samples.size() >= 4) mReady = true;
            break;
        }
        const double next = sent + (turn < 20 ? 0.05 : 0.25);
        while (mRunning && now() < next) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    closesocket(sock);
}

// ── Recherche ───────────────────────────────────────────────────────────────

void LinkSearch::start(int port) {
    if (mRunning) return;
    stop();
    mRunning = true;
    mThread = std::thread(&LinkSearch::run, this, port);
}

void LinkSearch::stop() {
    mRunning = false;
    if (mThread.joinable()) mThread.join();
    std::lock_guard<std::mutex> lock(mMutex);
    mFound.clear();
}

std::vector<LinkSearch::Found> LinkSearch::getFound() {
    std::lock_guard<std::mutex> lock(mMutex);
    std::erase_if(mFound, [](const Found& one) { return LinkClock::now() - one.seen > 6.0; });
    return mFound;
}

void LinkSearch::run(int port) {
    [[maybe_unused]] static Network network;
    const SocketType sock = udp();
    if (sock == INVALID_SOCK) return;
    const int on = 1;
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&on), sizeof(on));
    double asked = -10.0;
    while (mRunning) {
        if (LinkClock::now() - asked > 1.5) {
            asked = LinkClock::now();
            // Ce PC aussi : une diffusion n'y revient pas toujours.
            sendTo(sock, place("255.255.255.255", port), "BBFX WHO");
            sendTo(sock, place("127.0.0.1", port), "BBFX WHO");
            // Et chaque carte : la diffusion générale ne part que par une, choisie par le système.
            for (const auto& card : light::networkCards()) sendTo(sock, place(light::Endpoint{card.broadcast(), 0}.address(), port), "BBFX WHO");
        }
        if (!readable(sock, 5)) continue;
        sockaddr_in from{};
        std::istringstream in(receive(sock, from));
        std::string bbfx, show;
        Found one;
        if (!(in >> bbfx >> show >> one.version >> one.port >> one.identity) || bbfx != "BBFX" || show != "SHOW") continue;
        std::getline(in >> std::ws, one.name);
        char address[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &from.sin_addr, address, sizeof(address));
        one.address = address;
        one.seen = LinkClock::now();
        std::lock_guard<std::mutex> lock(mMutex);
        const auto known = std::find_if(mFound.begin(), mFound.end(), [&](const Found& f) { return f.identity == one.identity; });
        if (known == mFound.end()) mFound.push_back(one);
        // Le même PC répond par deux adresses : la première suffit tant qu'elle vit.
        else if (known->address == one.address || one.seen - known->seen > 3.0) *known = one;
    }
    closesocket(sock);
}

} // namespace bbfx
