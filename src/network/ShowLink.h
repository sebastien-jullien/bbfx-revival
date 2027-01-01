#pragma once

#include "Door.h"
#include "LineClient.h"
#include "LinkClock.h"
#include "TcpServer.h"
#include "../core/OutsideClock.h"

#include <nlohmann/json.hpp>

#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

/// Plusieurs BBFx, un seul spectacle : l'un mène, les autres suivent.
///
/// Celui qui suit prouve qu'il connaît le code affiché par celui qui mène, une seule fois : les deux se
/// reconnaissent ensuite. Toutes les lignes sont signées (Door). Le battement n'est pas envoyé à chaque
/// temps : une position, son instant et le tempo suffisent, avec une heure commune (LinkClock).
class ShowLink : public OutsideClock {
public:
    ShowLink();
    ~ShowLink() override { stop(); }

    static constexpr int kPort = 33198, kClockPort = 33196;     // TCP : ordres ; UDP : heure et recherche
    static constexpr int kMostGuests = 4;

    enum class Role { Alone, Leader, Follower };
    Role getRole() const { return mRole; }

    // ── Mener ──
    /// Ouvre le spectacle aux autres. Faux, avec `getError()`, si les ports sont déjà pris.
    bool lead();
    /// Code à taper sur les autres PC, nouveau à chaque ouverture.
    const std::string& getCode() const { return mCode; }
    struct Guest { int client = 0; std::string id, name, address; double roundTrip = 0.0, error = 0.0; };
    std::vector<Guest> getGuests() const;
    void dismiss(int client);

    /// La section jouée et le battement où elle commence ; un nom vide hors de toute section.
    struct Section { std::string name; double start = 0.0; bool operator==(const Section&) const = default; };
    /// Où en est la lecture ; envoyé tout de suite si elle ne suit plus ce qui a été dit.
    void tellClock(double beat, double bpm, bool playing, const Section& section);
    /// Ordre pour tous : {"scene": …}, {"chords": […]}, {"fader": […]}, {"panic": …}.
    void tell(const nlohmann::json& order);
    /// Ce qu'un nouveau venu reçoit en entrant.
    std::function<std::vector<nlohmann::json>()> onWelcome;

    // ── Suivre ──
    /// Cherche les spectacles menés sur le réseau, tant que rien n'est rejoint.
    void look(bool on);
    std::vector<LinkSearch::Found> getFound() { return mSearch.getFound(); }
    /// Rejoint un spectacle. Le code est inutile pour qui a déjà été accepté.
    void join(const std::string& address, const std::string& code);
    /// Ce PC a déjà été accepté par celui-là.
    bool knows(const std::string& identity) const { return mLeaders.count(identity) > 0; }
    bool isLinked() const { return mLinked; }
    const std::string& getLeaderName() const { return mLeaderName; }
    double getRoundTrip() const { return mClock.getRoundTrip(); }
    std::optional<Now> now() override;
    /// Où commence ici la section de ce nom, si ce projet l'a : elle peut être ailleurs que chez celui qui mène.
    std::function<std::optional<double>(const std::string& name)> onSection;
    /// Écart mesuré par la lecture, montré à celui qui mène.
    void reportError(double seconds) { mReported = seconds; }
    std::function<void(const nlohmann::json&)> onOrder;

    // ── Tous ──
    void stop();
    /// À chaque image.
    void poll();
    /// Dernière raison d'un refus ou d'un échec, en une phrase.
    const std::string& getError() const { return mError; }
    std::function<void(const std::string&)> onNews;      ///< arrivées, départs, refus
    void setName(const std::string& name) { mName = name; }
    const std::string& getName() const { return mName; }
    /// Coupe ou rétablit le réseau de celui qui mène, comme un câble débranché (essais).
    void cut(bool on);
    /// Celui qui mène ne donne plus l'heure, la liaison restant ouverte (essais).
    void hush(bool on);
    /// Se présente sous une autre version (essais).
    void setVersion(const std::string& version) { mVersion = version; }

    /// Ceux qui ont déjà été acceptés, pour les réglages de ce PC. Les clés n'y sont pas lisibles.
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);
    void forgetAll();
    std::function<void()> onFriends;                     ///< la liste a changé : à enregistrer
    std::size_t getFriendCount() const { return mFriends.size() + mLeaders.size(); }

private:
    struct Friend { std::string name, root; };
    void pollLeader();
    void pollFollower();
    void hear(int client, const nlohmann::json& line);
    void say(int client, const nlohmann::json& line);
    void refuse(int client, const nlohmann::json& why);
    std::string refusalText(const nlohmann::json& line) const;
    void news(const std::string& text) const { if (onNews) onNews(text); }
    void fail(const std::string& why);
    nlohmann::json clockLine() const;
    bool openPorts();
    bool startClock();

    Role mRole = Role::Alone;
    std::string mIdentity, mName, mVersion, mCode, mError;
    std::map<std::string, Friend> mFriends, mLeaders;   // par identité : ceux qui suivent, ceux qui mènent
    std::map<std::string, std::vector<nlohmann::json>> mShut;   // ceux dont la clé ne s'ouvre pas aujourd'hui : rendus tels quels

    // Mener
    std::unique_ptr<TcpServer> mServer;
    std::unique_ptr<Door> mDoor;
    LinkClockServer mClockServer;
    std::map<int, Guest> mGuests;
    struct Told { double beat = 0.0, at = 0.0, bpm = 0.0; bool playing = false; Section section; } mTold;
    double mToldAt = -10.0;

    // Suivre
    LinkSearch mSearch;
    LineClient mClient;
    LinkClock mClock;
    Visitor mVisitor;
    enum class Step { Greeting, Key, Hello, In } mStep = Step::Greeting;
    std::string mAddress, mTypedCode, mLeaderId, mLeaderName;
    bool mByCode = false, mLinked = false, mWasLinked = false;
    std::optional<Told> mHeard;
    std::optional<Told> mNext;                          // reçue avant que l'écart des horloges soit connu
    std::optional<double> mShift;                       // écart qui va avec `mHeard`
    double mReported = 0.0, mReportedAt = 0.0;
};

} // namespace bbfx
