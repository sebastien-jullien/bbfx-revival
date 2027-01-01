#include "ShowLink.h"
#include "../core/Language.h"
#include "Secret.h"
#include "../core/Version.h"
#include "../light/DmxSocket.h"

#include <cmath>
#include <iostream>
#include <utility>

namespace bbfx {

namespace {

// Ni I, ni O, ni 0, ni 1 : un code se lit à voix haute.
constexpr const char* kLetters = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

std::string newCode() {
    std::string code;
    for (const unsigned char c : secret::random(8)) {
        if (code.size() == 4) code += '-';
        code += kLetters[c % 32];
    }
    return code;
}

/// Le code tel que tapé : minuscules, espaces et tiret n'y changent rien.
std::string plain(const std::string& typed) {
    std::string code;
    for (const unsigned char c : typed)
        if (std::isalnum(c)) code += static_cast<char>(std::toupper(c));
    return code;
}

std::string hostName() {
    char name[256] = {};
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    gethostname(name, sizeof(name) - 1);
    return name[0] ? name : "BBFx";
}

std::string firstWord(const std::string& text) {
    std::string word;
    for (const char c : text) word += static_cast<unsigned char>(c) < 33 ? '_' : c;
    return word;
}

} // namespace

ShowLink::ShowLink() : mIdentity(secret::hex(secret::random(8))), mName(hostName()), mVersion(BBFX_VERSION_STRING) {}

void ShowLink::fail(const std::string& why) {
    mError = why;
    std::cout << "[Link] " << why << std::endl;
    news(why);
}

// ── Mener ───────────────────────────────────────────────────────────────────

bool ShowLink::lead() {
    stop();
    mCode = newCode();
    const auto open = DoorLock::forPassword(plain(mCode));
    mDoor = std::make_unique<Door>("show", mVersion, mIdentity, open, [this, open](const std::string& who) -> std::optional<DoorLock> {
        if (who == "code") return open;
        const auto known = mFriends.find(who);
        return known == mFriends.end() ? std::nullopt : std::optional(DoorLock::forRoot(known->second.root));
    });
    if (!openPorts()) {
        stop();
        fail(tr("Another program on this PC already uses the ports of a shared show."));
        return false;
    }
    mRole = Role::Leader;
    mTold = {};
    mToldAt = -10.0;
    std::cout << "[Link] This BBFx leads the show" << std::endl;
    return true;
}

bool ShowLink::openPorts() {
    mServer = std::make_unique<TcpServer>(kPort, kMostGuests + 4, TcpServer::ALL_INTERFACES);
    mServer->reportVisits(true);
    return mServer->start() && startClock();
}

bool ShowLink::startClock() {
    return mClockServer.start(kClockPort, firstWord(mVersion) + ' ' + std::to_string(kPort) + ' ' + mIdentity + ' ' + mName);
}

void ShowLink::cut(bool on) {
    if (mRole != Role::Leader) return;
    mServer->stop();
    mClockServer.stop();
    for (const auto& [client, guest] : mGuests) mDoor->leave(client);
    mGuests.clear();
    if (!on) openPorts();
}

void ShowLink::hush(bool on) {
    if (mRole != Role::Leader) return;
    mClockServer.stop();
    if (on || !startClock()) return;
    for (const auto& [client, guest] : mGuests) mClockServer.setKey(client, mDoor->sessionKey(client));
}

std::vector<ShowLink::Guest> ShowLink::getGuests() const {
    std::vector<Guest> out;
    for (const auto& [client, guest] : mGuests) out.push_back(guest);
    return out;
}

void ShowLink::dismiss(int client) {
    refuse(client, {{"why", "closed"}, {"refused", "The leader closed this connection."}});
}

void ShowLink::say(int client, const nlohmann::json& line) {
    const std::string wrapped = mDoor->wrap(client, line.dump());
    if (!wrapped.empty()) mServer->send(client, wrapped);
}

void ShowLink::refuse(int client, const nlohmann::json& why) {
    say(client, why);
    mServer->disconnect(client);
}

std::string ShowLink::refusalText(const nlohmann::json& line) const {
    // Le PC qui mène dit la raison ; celui qui la reçoit l'écrit dans sa langue.
    const auto why = line.value("why", std::string());
    if (why == "closed") return tr("The leader closed this connection.");
    if (why == "version") return trWith("This PC runs BBFx {}, the show runs {}. Install the same version on both.", mVersion, line.value("show", std::string("?")));
    if (why == "full") return trWith("This show already has {} followers.", line.value("most", kMostGuests));
    return line["refused"].is_string() ? line["refused"].get<std::string>() : tr("Refused.");
}

void ShowLink::tell(const nlohmann::json& order) {
    if (mRole != Role::Leader) return;
    for (const auto& [client, guest] : mGuests) say(client, order);
}

nlohmann::json ShowLink::clockLine() const {
    return {{"clock", {{"beat", mTold.beat}, {"at", mTold.at}, {"bpm", mTold.bpm}, {"playing", mTold.playing},
                       {"section", mTold.section.name}, {"start", mTold.section.start}}}};
}

void ShowLink::tellClock(double beat, double bpm, bool playing, const Section& section) {
    if (mRole != Role::Leader) return;
    const double at = LinkClock::now();
    const double expected = mTold.playing ? mTold.beat + (at - mTold.at) * mTold.bpm / 60.0 : mTold.beat;
    const bool surprise = playing != mTold.playing || section != mTold.section || std::abs(bpm - mTold.bpm) > 0.001 || std::abs(beat - expected) * 60.0 / std::max(bpm, 1.0) > 0.02;
    mTold = {beat, at, bpm, playing, section};
    if (!surprise && at - mToldAt < 0.2) return;
    mToldAt = at;
    tell(clockLine());
}

void ShowLink::pollLeader() {
    for (const auto& message : mServer->poll()) {
        if (message.kind == TcpServer::Kind::Left) {
            mDoor->leave(message.clientId);
            mClockServer.removeKey(message.clientId);
            if (const auto it = mGuests.find(message.clientId); it != mGuests.end()) {
                news(trWith("{} left the show", it->second.name));
                mGuests.erase(it);
            }
            continue;
        }
        const auto reading = message.kind == TcpServer::Kind::Arrived ? mDoor->arrive(message.clientId, message.address)
                                                                     : mDoor->read(message.clientId, message.text);
        if (!reading.answer.empty()) mServer->send(message.clientId, reading.answer);
        if (!reading.why.empty()) news(trWith("{} was refused: {}", message.address, spokenRefusal(reading.why)));
        if (reading.close) mServer->disconnect(message.clientId);
        if (!reading.text) continue;
        const auto line = nlohmann::json::parse(*reading.text, nullptr, false);
        if (line.is_object()) hear(message.clientId, line);
    }
    for (const int client : mDoor->late()) {
        mDoor->leave(client);
        mServer->disconnect(client);
    }
}

void ShowLink::hear(int client, const nlohmann::json& line) {
    if (const auto hello = line.find("hello"); hello != line.end() && hello->is_object()) {
        const std::string name = hello->value("name", "BBFx"), version = hello->value("version", ""), id = hello->value("id", "");
        if (version != mVersion) return refuse(client, {{"why", "version"}, {"show", mVersion},
                {"refused", "This PC runs BBFx " + version + ", the show runs " + mVersion + ". Install the same version on both."}});
        // Un retour après une coupure remplace l'ancienne connexion, que le réseau n'a pas encore fermée.
        for (auto it = mGuests.begin(); it != mGuests.end();) {
            if (it->second.id != id) { ++it; continue; }
            mClockServer.removeKey(it->first);
            mServer->disconnect(it->first);
            it = mGuests.erase(it);
        }
        if (static_cast<int>(mGuests.size()) >= kMostGuests) return refuse(client, {{"why", "full"}, {"most", kMostGuests}, {"refused", "This show already has " + std::to_string(kMostGuests) + " followers."}});
        const auto& guest = mDoor->getGuests().at(client);
        const std::string key = mDoor->sessionKey(client);
        if (guest.who == "code" && !id.empty()) {
            mFriends[id] = {name, secret::sign(key, "pair")};
            if (onFriends) onFriends();
        }
        mGuests[client] = {client, id, name, guest.address};
        mClockServer.setKey(client, key);
        say(client, {{"welcome", {{"name", mName}, {"client", client}}}});
        say(client, clockLine());
        if (onWelcome)
            for (const auto& order : onWelcome()) say(client, order);
        news(trWith("{} joined the show", name));
        return;
    }
    if (const auto state = line.find("state"); state != line.end() && state->is_object())
        if (const auto it = mGuests.find(client); it != mGuests.end()) {
            it->second.error = state->value("error", 0.0);
            it->second.roundTrip = state->value("trip", 0.0);
        }
}

// ── Suivre ──────────────────────────────────────────────────────────────────

void ShowLink::look(bool on) {
    if (on) mSearch.start(kClockPort);
    else mSearch.stop();
}

void ShowLink::join(const std::string& address, const std::string& code) {
    stop();
    const auto place = light::readEndpoint(address, static_cast<std::uint16_t>(kPort));
    if (!place) return fail(tr("This is not a network address"));
    mAddress = place->address();
    mTypedCode = plain(code);
    mRole = Role::Follower;
    mStep = Step::Greeting;
    mError.clear();
    mClient.start(mAddress, kPort);
}

void ShowLink::pollFollower() {
    const auto give = [this](const std::string& why) {
        mClient.stop();
        mClock.stop();
        mRole = Role::Alone;
        mLinked = false;
        fail(why);
    };
    const auto say = [this](const nlohmann::json& line) { mClient.send(mVisitor.lines().wrap(line.dump())); };

    for (const auto& event : mClient.poll()) {
        if (event.kind == LineClient::Kind::Connected) {
            mStep = Step::Greeting;
            continue;
        }
        if (event.kind == LineClient::Kind::Lost) {
            if (std::exchange(mLinked, false)) news(tr("Connection lost. The show goes on, BBFx keeps trying to join again."));
            mStep = Step::Greeting;
            continue;
        }
        if (mStep == Step::Greeting) {
            const auto greeting = Visitor::parse(event.text);
            if (!greeting) return give(event.text.rfind("NO ", 0) == 0 ? trWith("Refused: {}.", spokenRefusal(event.text.substr(3)))
                                       : event.text == TcpServer::TOO_MANY ? tr("Too many PCs are connected to the one that leads. Try again in a moment.")
                                       : tr("This address does not lead a BBFx show."));
            if (greeting->version != mVersion) return give(trWith("This PC runs BBFx {}, the show runs {}. Install the same version on both.", mVersion, greeting->version));
            mLeaderId = greeting->identity;
            // Après une première entrée, la clé échangée suffit : le code peut avoir changé.
            const auto known = mLeaders.find(mLeaderId);
            mByCode = known == mLeaders.end() || (!mTypedCode.empty() && !mWasLinked);
            if (mByCode && mTypedCode.empty()) return give(tr("Type the code shown on the PC that leads."));
            mClient.send(mByCode ? mVisitor.answer(*greeting, "code", mTypedCode, false) : mVisitor.answer(*greeting, mIdentity, known->second.root, true));
            mStep = Step::Key;
        } else if (mStep == Step::Key) {
            if (!mVisitor.settle(event.text)) {
                const std::string why = mVisitor.getRefusal();
                if (mByCode) return give(why == "wrong key" ? tr("Wrong code.") : trWith("Refused: {}.", spokenRefusal(why)));
                mLeaders.erase(mLeaderId);
                if (onFriends) onFriends();
                return give(tr("The leader no longer knows this PC. Type its code."));
            }
            say({{"hello", {{"name", mName}, {"version", mVersion}, {"id", mIdentity}}}});
            mStep = Step::Hello;
        } else {
            const auto text = mVisitor.lines().open(event.text);
            const auto line = text ? nlohmann::json::parse(*text, nullptr, false) : nlohmann::json();
            if (!line.is_object()) {
                mClient.drop();
                break;
            }
            if (line.contains("refused")) return give(refusalText(line));
            if (const auto welcome = line.find("welcome"); welcome != line.end() && welcome->is_object()) {
                mLeaderName = welcome->value("name", "BBFx");
                const std::string key = mVisitor.lines().getKey();
                if (mByCode) {
                    mLeaders[mLeaderId] = {mLeaderName, secret::sign(key, "pair")};
                    if (onFriends) onFriends();
                }
                mClock.start(mAddress, kClockPort, welcome->value("client", 0), key);
                mStep = Step::In;
                mLinked = mWasLinked = true;
                mSearch.stop();
                news(trWith("Following {}", mLeaderName));
            } else if (const auto clock = line.find("clock"); clock != line.end() && clock->is_object()) {
                const Told told{clock->value("beat", 0.0), clock->value("at", 0.0), clock->value("bpm", 0.0), clock->value("playing", false),
                                {clock->value("section", ""), clock->value("start", 0.0)}};
                if (mClock.isSet()) {
                    mHeard = told;
                    mNext.reset();
                } else {
                    mNext = told;
                }
            } else if (onOrder) {
                onOrder(line);
            }
        }
    }
    // Le meneur répond quatre fois par seconde, même pendant un chargement : trois secondes de silence, le câble est parti.
    if (mLinked && mClock.isSet() && mClock.getSilence() > 3.0) mClient.drop();
    if (mLinked && LinkClock::now() - mReportedAt > 1.0) {
        mReportedAt = LinkClock::now();
        say({{"state", {{"error", mReported}, {"trip", mClock.getRoundTrip()}}}});
    }
}

std::optional<OutsideClock::Now> ShowLink::now() {
    if (mRole != Role::Follower) return std::nullopt;
    // Coupé, il continue sur sa lancée : dernier tempo, dernière heure commune. Au retour, l'ancienne heure garde son ancien
    // écart jusqu'à ce que le nouveau soit connu : l'autre PC a pu redémarrer, et son horloge avec lui.
    if (mClock.isSet()) {
        mShift = mClock.getOffset();
        if (mNext) mHeard = std::exchange(mNext, std::nullopt);
    }
    if (!mShift || !mHeard || mHeard->bpm <= 0.0) return std::nullopt;
    const double since = LinkClock::now() + *mShift - mHeard->at;
    const auto here = mHeard->section.name.empty() || !onSection ? std::nullopt : onSection(mHeard->section.name);
    const double shift = here ? *here - mHeard->section.start : 0.0;
    const double beat = mHeard->beat + shift + (mHeard->playing ? since * mHeard->bpm / 60.0 : 0.0);
    return Now{std::max(0.0, beat), mHeard->bpm, mHeard->playing};
}

// ── Tous ────────────────────────────────────────────────────────────────────

void ShowLink::stop() {
    mSearch.stop();
    mClient.stop();
    mClock.stop();
    mClockServer.stop();
    if (mServer) mServer->stop();
    mServer.reset();
    mDoor.reset();
    mGuests.clear();
    mHeard.reset();
    mNext.reset();
    mShift.reset();
    mLinked = mWasLinked = false;
    mCode.clear();
    mLeaderName.clear();
    mRole = Role::Alone;
}

void ShowLink::poll() {
    if (mRole == Role::Leader) pollLeader();
    else if (mRole == Role::Follower) pollFollower();
}

nlohmann::json ShowLink::toJson() const {
    const auto list = [this](const char* key, const std::map<std::string, Friend>& all) {
        nlohmann::json out = nlohmann::json::array();
        for (const auto& [id, one] : all)
            if (const auto kept = secret::lock(one.root); !kept.empty()) out.push_back({{"id", id}, {"name", one.name}, {"key", kept}});
        if (const auto shut = mShut.find(key); shut != mShut.end())
            for (const auto& one : shut->second)
                if (!all.contains(one.value("id", ""))) out.push_back(one);
        return out;
    };
    return {{"identity", mIdentity}, {"host", hostName()}, {"followers", list("followers", mFriends)}, {"leaders", list("leaders", mLeaders)}};
}

void ShowLink::fromJson(const nlohmann::json& j) {
    if (!j.is_object()) return;
    // Des réglages copiés d'un autre PC : la même identité sur deux PC les ferait se chasser l'un l'autre.
    if (const auto host = j.value("host", std::string()); !host.empty() && host != hostName()) return;
    if (const auto id = j.value("identity", ""); id.size() == 16) mIdentity = id;
    mShut.clear();
    const auto read = [this, &j](const char* key, std::map<std::string, Friend>& all) {
        all.clear();
        const auto list = j.find(key);
        if (list == j.end() || !list->is_array()) return;
        for (const auto& one : *list) {
            if (!one.is_object()) continue;
            const std::string root = secret::unlock(one.value("key", "")), id = one.value("id", "");
            if (root.size() == 32 && !id.empty()) all[id] = {one.value("name", ""), root};
            else if (!id.empty() && secret::isLocked(one.value("key", ""))) mShut[key].push_back(one);
        }
    };
    read("followers", mFriends);
    read("leaders", mLeaders);
}

void ShowLink::forgetAll() {
    mFriends.clear();
    mLeaders.clear();
    mShut.clear();
    if (onFriends) onFriends();
}

} // namespace bbfx
