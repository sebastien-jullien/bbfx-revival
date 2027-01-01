#pragma once

#include "TcpServer.h"

#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/// L'heure commune de deux BBFx et la recherche d'un spectacle sur le réseau, sur un même port UDP.
/// Chaque réponse part du fil qui a reçu la question : la cadence des images n'y change rien.
namespace bbfx {

/// Côté qui mène : donne l'heure à ceux qui ont une clé, se nomme à ceux qui cherchent.
class LinkClockServer {
public:
    ~LinkClockServer() { stop(); }
    /// `card` : version, port, identité et nom, tels que montrés à celui qui cherche.
    bool start(int port, const std::string& card);
    void stop();
    void setKey(int client, const std::string& key);
    void removeKey(int client);

private:
    void run();
    SocketType mSocket = INVALID_SOCK;
    std::thread mThread;
    std::atomic<bool> mRunning{false};
    std::string mCard;
    std::mutex mMutex;
    std::map<int, std::string> mKeys;
};

/// Côté qui suit : écart entre les deux horloges, tiré des échanges les plus rapides.
class LinkClock {
public:
    ~LinkClock() { stop(); }
    void start(const std::string& address, int port, int client, const std::string& key);
    void stop();
    /// Secondes à ajouter à l'heure d'ici pour avoir celle d'en face.
    double getOffset() const { return mOffset; }
    /// Aller-retour, en secondes.
    double getRoundTrip() const { return mRoundTrip; }
    bool isSet() const { return mReady; }
    /// Secondes depuis la dernière réponse reçue.
    double getSilence() const;

    /// Heure de ce PC en secondes, celle que les deux côtés s'échangent.
    static double now();
    /// Décale l'heure de ce BBFx, pour éprouver le calcul entre deux instances d'un même PC.
    static void setSkew(double seconds) { sSkew = seconds; }

private:
    void run(std::string address, int port, int client, std::string key);
    std::thread mThread;
    std::atomic<bool> mRunning{false}, mReady{false};
    std::atomic<double> mOffset{0.0}, mRoundTrip{0.0}, mAnswered{0.0};
    static std::atomic<double> sSkew;
};

/// Cherche les spectacles menés sur le réseau.
class LinkSearch {
public:
    ~LinkSearch() { stop(); }
    struct Found { std::string address, version, identity, name; int port = 0; double seen = 0.0; };
    void start(int port);
    void stop();
    bool isRunning() const { return mRunning; }
    std::vector<Found> getFound();

private:
    void run(int port);
    std::thread mThread;
    std::atomic<bool> mRunning{false};
    std::mutex mMutex;
    std::vector<Found> mFound;
};

} // namespace bbfx
