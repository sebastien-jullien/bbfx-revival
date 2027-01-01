#include "DmxSender.h"
#include "ArtnetWire.h"
#include "Desk.h"
#include "../core/Language.h"
#include "../core/Sha256.h"
#include "../core/UserPaths.h"

#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <set>

namespace bbfx::light {

namespace {

constexpr int kTimes = 3;                       // rien ne dit qu'un paquet est arrivé : un adieu part trois fois
constexpr std::uint32_t kLoopback = 0x7F000001u;
const char* const kOff = trLater("The network of the lamps is off on this PC");

double nowSeconds() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

// ── Le noir préparé d'avance ── Écrit par le fil d'envoi seul, lu à un arrêt brutal après que ce fil s'est tu.
struct Farewell {
    DmxSocket::Handle handle = DmxSocket::kNone;
    Endpoint to;
    std::uint16_t size = 0;
    bool sacn = false, sync = false;            // `sync` : le signal qui montre les autres, sans numéro d'ordre
    std::uint8_t bytes[sacn::kValuesAt + 512] = {};
};
constexpr std::size_t kFarewells = 4096;        // mille univers sur quatre cartes
Farewell gFarewells[kFarewells];
std::atomic<std::size_t> gReady{0};
std::atomic<bool> gDying{false};

void nextOrder(Farewell& one) noexcept {
    if (one.sync) return;
    auto& order = one.bytes[one.sacn ? sacn::kSequenceAt : 12];
    ++order;
    if (!one.sacn && order == 0) order = 1;
}

/// Seize octets tirés une fois, gardés à côté des réglages et mêlés au nom du PC, puis au rang de ce BBFx s'il n'est pas le
/// premier : ni deux PC qui partagent leurs réglages, ni deux BBFx d'un même PC ne se confondent.
sacn::Identity makeIdentity() {
    const auto file = UserPaths::settingsDir() / "sacn-source.txt";
    std::string seed;
    std::ifstream(file) >> seed;
    if (seed.size() < 32) {
        std::random_device chance;
        const std::uint32_t drawn[8] = {chance(), chance(), chance(), chance(), chance(), chance(), chance(), chance()};
        seed = Sha256::hashBuffer(drawn, sizeof(drawn));
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);
        std::ofstream(file) << seed << '\n';
    }
    seed += computerName();
    if (const int rank = programRank()) seed += "#" + std::to_string(rank);
    const auto text = Sha256::hashBuffer(seed.data(), seed.size());
    sacn::Identity id{};
    for (std::size_t i = 0; i < id.size(); ++i) id[i] = static_cast<std::uint8_t>(std::stoi(text.substr(i * 2, 2), nullptr, 16));
    id[6] = static_cast<std::uint8_t>((id[6] & 0x0F) | 0x40);       // UUID tiré au hasard (RFC 4122, version 4)
    id[8] = static_cast<std::uint8_t>((id[8] & 0x3F) | 0x80);
    return id;
}

} // namespace

DmxSender& DmxSender::instance() { static DmxSender one; return one; }

const sacn::Source& DmxSender::source() {
    // Jamais détruite : l'adieu de la fermeture la lit encore.
    static const auto& one = *new sacn::Source{makeIdentity(), (programRank() ? "BBFx " + std::to_string(programRank() + 1) : std::string("BBFx")) + " (" + computerName() + ")", 100};
    return one;
}

/// « 10.0.0.5 » et « 10.0.0.5:6454 » sont la même prise.
DmxSender::Key DmxSender::keyOf(const Route& route) {
    const bool sacn = route.protocol == "sacn";
    const auto to = readEndpoint(route.address, usualPort(sacn));
    return {sacn, to ? to->address() + ":" + std::to_string(to->port) : route.address, route.remote};
}

// ── Fil principal ──

void DmxSender::send(std::vector<Stream> streams) {
    const std::lock_guard lock(mGuard);
    if (streams.empty() && mStreams.empty() && !mPaused) return;
    mStreams = std::move(streams);
    mFresh = true;
    mPaused = false;
    if (!mThread.joinable()) {
        mQuit = false;
        mThread = std::thread([this] { run(); });
    }
    mWake.notify_one();
}

void DmxSender::pause() {
    const std::lock_guard lock(mGuard);
    mPaused = true;
}

void DmxSender::close() {
    const std::lock_guard lock(mGuard);
    mStreams.clear();
    mFresh = true;
    mPaused = false;
    mWake.notify_one();
}

void DmxSender::stop() {
    {
        const std::lock_guard lock(mGuard);
        if (!mThread.joinable()) return;
        mStreams.clear();
        mFresh = mQuit = true;
        mPaused = false;
        mWake.notify_one();
    }
    mThread.join();
}

DmxUniverses::Sent DmxSender::stateOf(const Route& route) const {
    const std::lock_guard lock(mGuard);
    const auto at = mSeen.find(keyOf(route));
    if (at == mSeen.end()) return {};
    return {at->second.last < 0.0 ? -1.0 : nowSeconds() - at->second.last, at->second.perSecond, at->second.error.empty() ? std::string() : tr(at->second.error.c_str())};
}

std::uint64_t DmxSender::getPackets() const {
    const std::lock_guard lock(mGuard);
    return mPackets;
}

// ── Fil d'envoi ──

void DmxSender::run() {
    constexpr auto period = static_cast<std::uint64_t>(1e9 / kPerSecond);
    auto next = SDL_GetTicksNS();
    std::vector<Stream> streams;
    bool busy = true;
    // Un calcul lourd ailleurs sur le PC ne doit pas faire hésiter les lampes ; refusé (Linux sans rtkit), le fil reste comme les autres.
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_TIME_CRITICAL);
    for (;;) {
        bool isNew = false, paused = false, quit = false;
        {
            std::unique_lock lock(mGuard);
            if (!busy) {
                mWake.wait(lock, [&] { return mFresh || mQuit; });
                next = SDL_GetTicksNS();
            }
            if (mFresh) streams = mStreams;
            isNew = std::exchange(mFresh, false);
            paused = mPaused;
            quit = mQuit;
        }
        const double now = nowSeconds();
        if (isNew) adopt(streams);
        busy = true;
        if (!paused && !gDying) busy = step(now);
        {
            const std::lock_guard lock(mGuard);
            mPackets += std::exchange(mSentNow, 0);
            for (auto& [key, flow] : mFlows) {
                while (!flow.times.empty() && now - flow.times.front() > 1.0) flow.times.pop_front();
                mSeen[key] = {flow.last, static_cast<float>(flow.times.size()), flow.error};
            }
            for (auto& [key, seen] : mSeen) if (!mFlows.contains(key)) seen = {seen.last, 0.0f, {}};       // parti, il n'a plus d'erreur à montrer
        }
        if (quit && (!busy || gDying)) break;
        next += period;
        const auto time = SDL_GetTicksNS();
        if (time < next) SDL_DelayPrecise(next - time);
        else if (time - next > period) next = time;         // un long retard ne se rattrape pas en rafale
    }
    mFlows.clear();
    gReady = 0;
    mSockets.clear();
}

void DmxSender::adopt(std::vector<Stream>& streams) {
    for (auto& [key, flow] : mFlows) flow.wanted = false;
    for (auto& stream : streams) {
        const bool sacn = stream.route.protocol == "sacn";
        if (!sacn && stream.route.address.empty()) continue;
        auto [at, isNew] = mFlows.try_emplace(keyOf(stream.route));
        auto& flow = at->second;
        if (flow.wanted) {          // deux univers du projet vers la même prise : le plus fort
            for (std::size_t i = 0; i < stream.data.size(); ++i) {
                stream.data[i] = std::max(stream.data[i], flow.data[i]);
                stream.dark[i] = std::max(stream.dark[i], flow.dark[i]);
            }
        }
        flow.route = stream.route;
        if (isNew || flow.farewell > 0 || flow.data != stream.data) flow.left = kStill;
        flow.data = stream.data;
        flow.dark = stream.dark;
        flow.wanted = true;
        flow.farewell = 0;
        if (!isNew) continue;
        const auto to = stream.route.address.empty() ? Endpoint{sacn::groupOf(stream.route.remote), usualPort(true)} : readEndpoint(stream.route.address, usualPort(sacn)).value_or(Endpoint{});
        flow.to = to;
    }
}

void DmxSender::setError(Flow& flow, const std::string& error) {
    if (error == flow.error) return;
    flow.error = error;
    if (!error.empty()) std::cerr << "[Lights] " << (flow.route.protocol == "sacn" ? "sACN" : "Art-Net") << " " << flow.route.address << ", universe " << flow.route.remote << ": " << error << std::endl;
}

/// Une trame pour tous. Rend faux quand il n'y a plus rien à dire à personne.
bool DmxSender::step(double now) {
    bool told = false;
    if (std::any_of(mFlows.begin(), mFlows.end(), [](const auto& one) { return one.second.to.isGroup() || one.second.route.sync; })) mCards = networkCards();
    for (auto at = mFlows.begin(); at != mFlows.end();) {
        auto& flow = at->second;
        const bool sacn = flow.route.protocol == "sacn";
        const auto reach = Desk::reach();
        const bool here = flow.to.isHere() || (flow.to.isGroup() && sacn);      // l'envoi groupé d'un essai reste dans ce PC
        std::string error;
        if (!flow.to.ip) error = trLater("This is not a network address");
        else if (flow.route.remote < (sacn ? 1 : 0) || flow.route.remote > (sacn ? sacn::kLastUniverse : artnet::kLastUniverse)) error = trLater("This universe does not exist");
        else if (!sacn && isBroadcast(flow.to.ip)) error = kToAll;
        else if (reach == Desk::Reach::none || (reach == Desk::Reach::local && !here)) error = kOff;
        if (!error.empty()) {
            setError(flow, error);
            if (flow.wanted) ++at;
            else at = mFlows.erase(at);
            continue;
        }
        if (flow.error == kOff) setError(flow, {});
        if (flow.wanted) {
            if (flow.left > 0 || now - flow.tried >= kReminder) {
                emit(flow, flow.data, false, now);
                flow.left = std::max(0, flow.left - 1);
                told = true;
            }
            ++at;
            continue;
        }
        if (flow.last < 0.0 || flow.farewell >= (sacn ? 2 * kTimes : kTimes)) {
            at = mFlows.erase(at);
            continue;
        }
        emit(flow, flow.dark, flow.farewell >= kTimes, now);
        ++flow.farewell;
        told = true;
        ++at;
    }
    if (told) synchronize(now);
    announce(now);
    prepareFarewell();
    return !mFlows.empty();
}

DmxSocket& DmxSender::socketFor(std::uint32_t card) {
    auto& socket = mSockets[card];
    if (!socket) socket = std::make_unique<DmxSocket>();
    socket->open();
    return *socket;
}

/// Les cartes par où part un envoi groupé ; 0 : c'est le système qui choisit, comme pour un boîtier nommé.
std::vector<std::uint32_t> DmxSender::cardsOf(const Flow& flow) const {
    if (!flow.to.isGroup()) return {0};
    if (Desk::reach() == Desk::Reach::local) return {kLoopback};
    if (const auto chosen = readEndpoint(flow.route.through, 1)) return {chosen->ip};
    std::vector<std::uint32_t> all;
    for (const auto& card : mCards) all.push_back(card.ip);
    if (all.empty()) all.push_back(0);
    return all;
}

bool DmxSender::toCards(Flow& flow, const std::vector<std::uint8_t>& bytes, const Endpoint& to) {
    std::string error;
    bool any = false;
    for (const auto card : cardsOf(flow)) {
        if (gDying) return false;
        auto& socket = socketFor(card);
        if (socket.send(to, bytes.data(), bytes.size(), card)) {
            any = true;
            ++mSentNow;
        } else error = socket.getError();
    }
    setError(flow, any ? std::string() : error);
    return any;
}

void DmxSender::emit(Flow& flow, const Universe& values, bool ended, double now) {
    ++flow.sequence;
    flow.tried = now;
    bool gone = false;
    if (flow.route.protocol == "sacn") {
        auto from = source();
        from.priority = flow.route.priority;
        gone = toCards(flow, sacn::data(from, flow.route.remote, values.data(), values.size(), flow.sequence, ended ? 0 : signalOf(flow), ended), flow.to);
    } else {
        if (flow.sequence == 0) flow.sequence = 1;          // 0 veut dire « ordre non suivi »
        gone = toCards(flow, artnet::dmx(flow.route.remote, values.data(), values.size(), flow.sequence), flow.to);
    }
    if (!gone) return;
    flow.last = now;
    flow.times.push_back(now);
}

/// L'univers dont cette trame sACN attend le signal : le premier de ceux qui partent au même endroit ; 0 : elle n'attend rien.
int DmxSender::signalOf(const Flow& flow) const {
    if (!flow.route.sync) return 0;
    int signal = flow.route.remote;
    for (const auto& [key, other] : mFlows)
        if (std::get<0>(key) && other.route.sync && other.route.address == flow.route.address) signal = std::min(signal, other.route.remote);
    return signal;
}

/// Le signal « montrez maintenant », une fois par boîtier ou par groupe.
void DmxSender::synchronize(double now) {
    ++mSyncSequence;
    std::set<Endpoint> told;
    for (auto& [key, flow] : mFlows) {
        if (!flow.route.sync || flow.last != now) continue;
        if (flow.route.protocol == "sacn") {
            const int signal = signalOf(flow);
            const auto to = flow.to.isGroup() ? Endpoint{sacn::groupOf(signal), flow.to.port} : flow.to;
            if (told.insert(to).second) toCards(flow, sacn::sync(source(), signal, mSyncSequence), to);
            continue;
        }
        if (const auto to = signalTo(flow); told.insert(to).second) toCards(flow, artnet::sync(), to);
    }
}

/// La norme n'admet ArtSync qu'en diffusion sur le réseau du boîtier.
Endpoint DmxSender::signalTo(const Flow& flow) const {
    auto to = flow.to;
    for (const auto& card : mCards) if (card.reaches(to.ip) && !to.isHere()) to.ip = card.broadcast();
    return to;
}

/// Toutes les dix secondes, la liste des univers sACN envoyés : les consoles et les outils de contrôle la montrent.
void DmxSender::announce(double now) {
    if (now - mAnnounced < 10.0) return;
    std::vector<int> universes;
    Flow* any = nullptr;
    for (auto& [key, flow] : mFlows)
        if (std::get<0>(key) && flow.wanted && flow.last >= 0.0) {
            universes.push_back(flow.route.remote);
            if (!any || flow.to.isGroup()) any = &flow;
        }
    if (!any || !any->to.isGroup()) return;
    mAnnounced = now;
    for (const auto& page : sacn::discovery(source(), universes)) toCards(*any, page, {sacn::groupOf(sacn::kDiscoveryUniverse), usualPort(true)});
}

void DmxSender::prepareFarewell() {
    if (gDying) return;
    std::size_t count = 0, missing = 0;
    for (const auto& [key, flow] : mFlows) {
        if (flow.last < 0.0) continue;
        for (const auto card : cardsOf(flow)) {
            const auto socket = mSockets.find(card);
            if (socket == mSockets.end() || !socket->second->isOpen()) continue;
            if (count >= kFarewells) { ++missing; continue; }
            auto from = source();
            from.priority = flow.route.priority;
            const bool sacn = std::get<0>(key);
            const auto bytes = sacn ? sacn::data(from, flow.route.remote, flow.dark.data(), flow.dark.size(), flow.sequence)
                                    : artnet::dmx(flow.route.remote, flow.dark.data(), flow.dark.size(), flow.sequence);
            auto& one = gFarewells[count++];
            one.handle = socket->second->handle();
            one.to = flow.to;
            one.sacn = sacn;
            one.sync = false;
            one.size = static_cast<std::uint16_t>(bytes.size());
            std::memcpy(one.bytes, bytes.data(), bytes.size());
        }
    }
    // Un boîtier qui a reçu un ArtSync ne montre plus rien sans lui : le signal suit les trames, à chaque tour.
    std::set<Endpoint> told;
    for (const auto& [key, flow] : mFlows) {
        if (std::get<0>(key) || !flow.route.sync || flow.last < 0.0) continue;
        const auto to = signalTo(flow);
        const auto socket = mSockets.find(0);
        if (socket == mSockets.end() || !socket->second->isOpen() || !told.insert(to).second) continue;
        if (count >= kFarewells) { ++missing; continue; }
        const auto bytes = artnet::sync();
        auto& one = gFarewells[count++];
        one.handle = socket->second->handle();
        one.to = to;
        one.sacn = false;
        one.sync = true;
        one.size = static_cast<std::uint16_t>(bytes.size());
        std::memcpy(one.bytes, bytes.data(), bytes.size());
    }
    if (missing && !mCrowded) std::cerr << "[Lights] Too many universes: if BBFx stopped abruptly, " << missing << " of them would keep their light" << std::endl;
    mCrowded = missing > 0;
    gReady = count;
}

void DmxSender::lastBreath() noexcept {
    const std::size_t count = gReady;
    if (!count || gDying.exchange(true)) return;
    DmxSocket::pauseBare(30);               // le fil d'envoi finit sa trame et se tait
    for (int time = 0; time < 2 * kTimes; ++time) {
        for (std::size_t i = 0; i < count; ++i) {
            auto& one = gFarewells[i];
            if (time >= kTimes && !one.sacn) continue;
            if (time >= kTimes) one.bytes[sacn::kOptionsAt] |= sacn::kEnded;      // le noir, puis la fin du flux
            nextOrder(one);
            DmxSocket::sendBare(one.handle, one.to, one.bytes, one.size);
        }
        DmxSocket::pauseBare(5);
    }
}

void DmxSender::breatheAgain() { gDying = false; }
std::size_t DmxSender::getPrepared() { return gReady; }

} // namespace bbfx::light
