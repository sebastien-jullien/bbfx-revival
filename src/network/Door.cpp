#include "Door.h"
#include "Secret.h"
#include "../core/Language.h"

#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace bbfx {

namespace {

using Clock = std::chrono::steady_clock;

std::vector<std::string> words(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> out;
    for (std::string word; in >> word;) out.push_back(word);
    return out;
}

Key keyFrom(const std::string& stretched) {
    Key key;
    key.clientKey = secret::sign(stretched, "visitor");
    key.storedKey = secret::digest(key.clientKey);
    key.serverKey = secret::sign(stretched, "server");
    return key;
}

/// Tout ce qui a été dit avant la preuve : une réponse prise ailleurs ne vaut rien ici.
std::string talk(const std::string& purpose, const std::string& version, const std::string& who,
                 const std::string& server, const std::string& visitor) {
    return purpose + '|' + version + '|' + who + '|' + server + '|' + visitor;
}

std::string mix(std::string a, const std::string& b) {
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) a[i] = static_cast<char>(a[i] ^ b[i]);
    return a;
}

/// Un ordre tient sur une ligne.
std::string flat(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c != '\r') out += c;
    }
    return out;
}

std::string unflat(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\\' || i + 1 == text.size()) out += text[i];
        else out += text[++i] == 'n' ? '\n' : text[i];
    }
    return out;
}

} // namespace

// ── Clés ────────────────────────────────────────────────────────────────────

Key Key::fromRoot(const std::string& root) {
    return keyFrom(root);
}

DoorLock DoorLock::forPassword(const std::string& password) {
    DoorLock lock;
    lock.salt = secret::random(16);
    lock.rounds = kRounds;
    const Key key = keyFrom(secret::stretch(password, lock.salt, lock.rounds));
    lock.storedKey = key.storedKey;
    lock.serverKey = key.serverKey;
    return lock;
}

DoorLock DoorLock::forRoot(const std::string& root) {
    const Key key = keyFrom(root);
    return {secret::random(16), key.storedKey, key.serverKey, kRounds};
}

std::string DoorLock::toText() const {
    return std::to_string(rounds) + ' ' + secret::hex(salt) + ' ' + secret::hex(storedKey) + ' ' + secret::hex(serverKey);
}

std::optional<DoorLock> DoorLock::fromText(const std::string& text) {
    const auto parts = words(text);
    if (parts.size() != 4) return std::nullopt;
    const auto salt = secret::unhex(parts[1]), stored = secret::unhex(parts[2]), server = secret::unhex(parts[3]);
    const unsigned long rounds = std::strtoul(parts[0].c_str(), nullptr, 10);
    if (!salt || !stored || !server || stored->size() != 32 || server->size() != 32 || rounds == 0) return std::nullopt;
    return DoorLock{*salt, *stored, *server, static_cast<unsigned>(rounds)};
}

// ── Lignes signées ──────────────────────────────────────────────────────────

std::string SignedLines::signature(char side, std::uint64_t number, const std::string& text) const {
    return secret::hex(secret::sign(mKey, side + std::to_string(number) + ' ' + text)).substr(0, 32);
}

std::string SignedLines::wrap(const std::string& text) {
    const std::string line = flat(text);
    ++mSent;
    return std::to_string(mSent) + ' ' + signature(mMine, mSent, line) + ' ' + line;
}

std::optional<std::string> SignedLines::open(const std::string& line) {
    const auto first = line.find(' ');
    const auto second = first == std::string::npos ? first : line.find(' ', first + 1);
    if (second == std::string::npos) return std::nullopt;
    const std::uint64_t number = std::strtoull(line.c_str(), nullptr, 10);
    const std::string text = line.substr(second + 1);
    // Le numéro suit toujours : ni répétition, ni ligne retirée au milieu.
    if (number != mSeen + 1 || !secret::same(line.substr(first + 1, second - first - 1), signature(mTheirs, number, text))) return std::nullopt;
    mSeen = number;
    return unflat(text);
}

// ── Serveur ─────────────────────────────────────────────────────────────────

Door::Door(std::string purpose, std::string version, std::string identity, DoorLock open, Find find)
    : mPurpose(std::move(purpose)), mVersion(std::move(version)), mIdentity(std::move(identity)), mOpen(std::move(open)), mFind(std::move(find)) {}

int Door::blockedFor(const std::string& address) const {
    const auto it = mWatch.find(address);
    if (it == mWatch.end()) return 0;
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(it->second.until - Clock::now()).count();
    return left > 0 ? static_cast<int>((left + 999) / 1000) : 0;
}

Door::Reading Door::refuse(int client, const std::string& why) {
    Reading reading;
    reading.answer = "NO " + why;
    reading.close = true;
    reading.why = why;
    leave(client);
    return reading;
}

Door::Reading Door::arrive(int client, const std::string& address) {
    if (const int seconds = blockedFor(address)) return refuse(client, "blocked for " + std::to_string(seconds) + " s after " + std::to_string(kTries) + " wrong keys");
    mGuests[client] = {address, "", false, Clock::now()};
    const std::string nonce = secret::hex(secret::random(16));
    mChallenges[client] = nonce;
    Reading reading;
    reading.answer = "BBFX " + mPurpose + ' ' + mVersion + ' ' + secret::hex(mOpen.salt) + ' ' + std::to_string(mOpen.rounds) + ' ' + nonce + ' ' + mIdentity;
    return reading;
}

Door::Reading Door::read(int client, const std::string& line) {
    const auto it = mGuests.find(client);
    if (it == mGuests.end()) return refuse(client, "unknown connection");
    auto& guest = it->second;
    if (guest.inside) {
        Reading reading;
        reading.text = mLines.at(client).open(line);
        return reading.text ? reading : refuse(client, "a line was not signed");
    }
    const auto parts = words(line);
    if (parts.size() != 4 || parts[0] != "KEY") return refuse(client, "a key is needed first");
    const auto lock = mFind(parts[1]);
    const auto proof = secret::unhex(parts[3]);
    const std::string said = talk(mPurpose, mVersion, parts[1], mChallenges.at(client), parts[2]);
    // Un inconnu passe par le même calcul : le temps de réponse n'apprend rien.
    const DoorLock tested = lock.value_or(mOpen);
    const bool right = proof && proof->size() == 32 && secret::same(secret::digest(mix(*proof, secret::sign(tested.storedKey, said))), tested.storedKey);
    auto& watch = mWatch[guest.address];
    if (!lock || !right) {
        if (++watch.failures >= kTries) watch = {0, Clock::now() + kBlock};
        return refuse(client, lock ? "wrong key" : "unknown key");
    }
    mWatch.erase(guest.address);
    guest.who = parts[1];
    guest.inside = true;
    mLines[client] = SignedLines(secret::sign(tested.storedKey, "lines|" + said), true);
    Reading reading;
    reading.entered = true;
    reading.answer = "OPEN " + secret::hex(secret::sign(tested.serverKey, said));
    return reading;
}

void Door::leave(int client) {
    mGuests.erase(client);
    mChallenges.erase(client);
    mLines.erase(client);
}

std::vector<int> Door::late() const {
    std::vector<int> found;
    for (const auto& [client, guest] : mGuests)
        if (!guest.inside && Clock::now() - guest.since > kPatience) found.push_back(client);
    return found;
}

std::string Door::wrap(int client, const std::string& text) {
    const auto it = mLines.find(client);
    return it == mLines.end() ? "" : it->second.wrap(text);
}

std::string Door::sessionKey(int client) const {
    const auto it = mLines.find(client);
    return it == mLines.end() ? "" : it->second.getKey();
}

std::string spokenRefusal(const std::string& why) {
    int seconds = 0, tries = 0;
    if (std::sscanf(why.c_str(), "blocked for %d s after %d wrong keys", &seconds, &tries) == 2) return trWith("blocked for {} s after {} wrong keys", seconds, tries);
    for (const char* one : {trLater("wrong key"), trLater("unknown key"), trLater("unknown connection"), trLater("a line was not signed"),
                            trLater("a key is needed first"), trLater("the other side does not know the key"), trLater("unexpected answer")})
        if (why == one) return tr(one);
    return why;
}

// ── Visiteur ────────────────────────────────────────────────────────────────

std::optional<Visitor::Greeting> Visitor::parse(const std::string& line) {
    const auto parts = words(line);
    if (parts.size() < 6 || parts[0] != "BBFX") return std::nullopt;
    const auto salt = secret::unhex(parts[3]);
    if (!salt) return std::nullopt;
    Greeting greeting{parts[1], parts[2], *salt, parts[5], parts.size() > 6 ? parts[6] : "", static_cast<unsigned>(std::strtoul(parts[4].c_str(), nullptr, 10))};
    // Le calcul se fait dans le fil de l'image : un serveur qui demanderait bien plus de tours que BBFx la bloquerait.
    if (greeting.rounds == 0 || greeting.rounds > 4 * DoorLock::kRounds) return std::nullopt;
    return greeting;
}

std::string Visitor::answer(const Greeting& greeting, const std::string& who, const std::string& passwordOrRoot, bool root) {
    mKey = keyFrom(root ? passwordOrRoot : secret::stretch(passwordOrRoot, greeting.salt, greeting.rounds));
    const std::string nonce = secret::hex(secret::random(16));
    mTalk = talk(greeting.purpose, greeting.version, who, greeting.nonce, nonce);
    return "KEY " + who + ' ' + nonce + ' ' + secret::hex(mix(mKey.clientKey, secret::sign(mKey.storedKey, mTalk)));
}

bool Visitor::settle(const std::string& line) {
    mOpen = false;
    const auto parts = words(line);
    if (parts.size() == 2 && parts[0] == "OPEN") {
        const auto proof = secret::unhex(parts[1]);
        mOpen = proof && secret::same(*proof, secret::sign(mKey.serverKey, mTalk));
        if (mOpen) mLines = SignedLines(secret::sign(mKey.storedKey, "lines|" + mTalk), false);
        else mRefusal = "the other side does not know the key";
        return mOpen;
    }
    mRefusal = line.rfind("NO ", 0) == 0 ? line.substr(3) : "unexpected answer";
    return false;
}

} // namespace bbfx
