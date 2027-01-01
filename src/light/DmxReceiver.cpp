#include "DmxReceiver.h"
#include "Desk.h"
#include "SacnWire.h"
#include "../core/Language.h"
#include "../core/Stage.h"
#include "../core/Version.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <random>
#include <set>

namespace bbfx::light {

namespace {

constexpr double kLoss[2] = {10.0, 2.5};                // Art-Net, sACN
constexpr double kAskAgain = 3.0;                       // Art-Net demande une question toutes les 2,5 à 3 secondes
constexpr double kRetry = 2.0;                          // un port ou un envoi groupé refusé se redemande
constexpr std::size_t kSources = 16, kQuestions = 64;   // d'un même univers, et en attente : au-delà, ce n'est plus une console
constexpr std::uint32_t kLoopback = 0x7F000001u, kBeside = 0x7F000002u;

double nowSeconds() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

/// De quoi reconnaître ses propres réponses : deux BBFx d'un même PC ont la même adresse.
const std::string& mark() {
    static const std::string one = [] {
        char text[16];
        std::snprintf(text, sizeof(text), "%08x", static_cast<unsigned>(std::random_device{}()));
        return std::string(text);
    }();
    return one;
}

} // namespace

DmxReceiver& DmxReceiver::instance() { static DmxReceiver one; return one; }

// ── Ce que lit le reste du programme ──

void DmxReceiver::start() {
    if (mThread.joinable()) return mWake.notify_one();
    mQuit = false;
    mThread = std::thread([this] { run(); });
}

void DmxReceiver::listen(const std::string& protocol, int universe) {
    const bool sacn = protocol == "sacn";
    if (universe != kEvery && played(sacn, universe)) return;   // un enregistrement le donne : le réseau n'a rien à dire
    if (universe == kEvery && Desk::reach() != Desk::Reach::none) {
        const std::lock_guard lock(mGuard);
        mEvery[sacn] = nowSeconds();
        if (!mThread.joinable() || mInputs.empty()) start();
        return;
    }
    if (Desk::reach() == Desk::Reach::none || universe < (sacn ? 1 : 0) || universe > (sacn ? sacn::kLastUniverse : artnet::kLastUniverse)) return;
    const std::lock_guard lock(mGuard);
    const auto [at, isNew] = mInputs.try_emplace({sacn, universe});
    at->second.asked = nowSeconds();
    if (isNew || !mThread.joinable()) start();
}

/// Celui de la scène qui demande, sinon le dernier de ceux qui sont à l'image.
const DmxTape::Page* DmxReceiver::played(bool sacn, int universe) const {
    const DmxTape::Page* found = nullptr;
    bool own = false;
    for (const auto& tape : mTapes) {
        const bool here = tape.stage == Stage::current().get();
        if (!here && (own || !tape.shown)) continue;
        if (const auto* page = tape.head->page(sacn, universe)) {
            found = page;
            own = here;
        }
    }
    return found;
}

std::optional<Universe> DmxReceiver::get(const std::string& protocol, int universe) const {
    if (const auto* page = played(protocol == "sacn", universe)) return page->heard ? std::optional(page->values) : std::nullopt;
    const std::lock_guard lock(mGuard);
    const auto at = mInputs.find({protocol == "sacn", universe});
    if (at == mInputs.end() || at->second.voices.empty()) return std::nullopt;
    return at->second.mixed;
}

std::optional<double> DmxReceiver::age(const std::string& protocol, int universe) const {
    if (const auto* page = played(protocol == "sacn", universe)) return page->heard ? std::optional(0.0) : std::nullopt;
    const std::lock_guard lock(mGuard);
    const auto at = mInputs.find({protocol == "sacn", universe});
    if (at == mInputs.end() || at->second.voices.empty()) return std::nullopt;
    return nowSeconds() - at->second.last;
}

std::uint64_t DmxReceiver::arrivals(const std::string& protocol, int universe) const {
    if (const auto* page = played(protocol == "sacn", universe)) return page->arrivals;
    const std::lock_guard lock(mGuard);
    const auto at = mInputs.find({protocol == "sacn", universe});
    return at == mInputs.end() ? 0 : at->second.arrivals;
}

std::string DmxReceiver::problem(const std::string& protocol) const {
    if (Desk::reach() == Desk::Reach::none) return tr("The network of the lamps is off on this PC");
    const bool sacn = protocol == "sacn";
    const std::lock_guard lock(mGuard);
    // Un envoi groupé (sACN) arrive à tous les programmes qui partagent le port.
    if (mStates[sacn] == State::fine || (sacn && mStates[1] == State::shared)) return {};
    if (sacn || !mBesideOpen) return trWith("Port {} is taken by another program", usualPort(sacn));
    return trWith("Another program of this PC listens to Art-Net: to reach BBFx from this PC, send to {}", "127.0.0.2");
}

std::vector<DmxReceiver::Source> DmxReceiver::sources() const {
    const std::lock_guard lock(mGuard);
    const double now = nowSeconds();
    std::vector<Source> all;
    for (const auto& [key, input] : mInputs)
        for (const auto& [id, voice] : input.voices) {
            all.push_back(voice.source);
            all.back().age = now - voice.at;
        }
    for (const auto& tape : mTapes)
        for (const auto& [sacn, universe] : tape.head->getTape().universes())
            if (tape.head->page(sacn, universe)->heard) all.push_back({sacn ? "sacn" : "artnet", tape.name, std::filesystem::path(tape.file).filename().string(), universe, 0, 0.0});
    return all;
}

void DmxReceiver::search() {
    if (Desk::reach() == Desk::Reach::none) return;
    const std::lock_guard lock(mGuard);
    mSearchUntil = nowSeconds() + kAskAgain + 1.0;
    start();
}

std::vector<DmxReceiver::Node> DmxReceiver::nodes() const {
    const std::lock_guard lock(mGuard);
    // Un appareil répond par paquets de quatre univers : une seule ligne pour lui.
    std::map<std::string, Node> all;
    const double now = nowSeconds();
    for (const auto& [id, node] : mNodes) {
        auto [at, isNew] = all.try_emplace(node.address, node);
        auto& whole = at->second;
        if (!isNew) whole.outputs.insert(whole.outputs.end(), node.outputs.begin(), node.outputs.end());
        const double age = now - mAnswers.at(id);
        whole.age = isNew ? age : std::min(whole.age, age);
    }
    std::vector<Node> list;
    for (auto& [address, node] : all) {
        if (node.outputs.empty() && node.style != 0) continue;  // un pupitre n'a rien à recevoir
        std::sort(node.outputs.begin(), node.outputs.end());
        node.outputs.erase(std::unique(node.outputs.begin(), node.outputs.end()), node.outputs.end());
        list.push_back(std::move(node));
    }
    return list;
}

bool DmxReceiver::record(const std::filesystem::path& file, double startedAt) {
    if (Desk::reach() == Desk::Reach::none) return false;
    const std::lock_guard lock(mGuard);
    if (!mRecorder.start(file, startedAt)) return false;
    const double now = nowSeconds();
    for (const auto& [key, input] : mInputs) if (!input.voices.empty()) mRecorder.hear(key, &input.mixed, now);
    start();
    return true;
}

void DmxReceiver::stop() {
    mRecorder.close();
    {
        const std::lock_guard lock(mGuard);
        if (!mThread.joinable()) return;
        mQuit = true;
        mWake.notify_one();
    }
    mThread.join();
    const std::lock_guard lock(mGuard);
    mInputs.clear();
    mNodes.clear();
    mAnswers.clear();
    mSearchUntil = -1.0;
    for (auto& every : mEvery) every = -100.0;
    for (auto& state : mStates) state = State::fine;
    mBesideOpen = false;
}

// ── Fil de réception ──

void DmxReceiver::run() {
    std::uint8_t data[1500];
    for (;;) {
        double now = nowSeconds();
        {
            std::unique_lock lock(mGuard);
            if (mRecorder.isRecording()) {                      // rien ne s'oublie pendant ce temps, panneau fermé ou non
                for (auto& every : mEvery) every = now;
                for (auto& [key, input] : mInputs) input.asked = now;
            }
            forgetOld(now);
            const auto idle = [&] { return !mRecorder.isRecording() && mInputs.empty() && nowSeconds() > std::max({mSearchUntil, mEvery[0] + kKeeps, mEvery[1] + kKeeps}) && mNodes.empty() && !mSockets[0].isOpen() && !mSockets[1].isOpen() && !mBeside.isOpen(); };
            if (!mQuit && idle()) mWake.wait(lock, [&] { return mQuit || !idle(); });
            if (mQuit) break;
            now = nowSeconds();
            openPorts(now);
        }
        follow();
        askAround(now);
        reply(now);
        DmxSocket::wait({&mSockets[0], &mSockets[1], &mBeside}, 20);
        now = nowSeconds();
        for (auto* socket : {&mSockets[0], &mBeside, &mSockets[1]}) {
            Endpoint from;
            for (int i = 0; i < 4000; ++i) {
                const int got = socket->receive(data, sizeof(data), from);
                if (got < 0) break;
                if (Desk::reach() == Desk::Reach::local && !from.isHere()) continue;    // un essai n'écoute que ce PC
                if (socket == &mSockets[1]) readSacn(data, static_cast<std::size_t>(got), from, now);
                else readArtnet(data, static_cast<std::size_t>(got), from, now);
            }
        }
    }
    for (auto& socket : mSockets) socket.close();
    mBeside.close();
    leaveGroups();
    mOwed.clear();
}

/// Un port n'est ouvert que si quelqu'un attend quelque chose. Pris par un autre programme, il est redemandé toutes les deux secondes.
void DmxReceiver::openPorts(double now) {
    for (int kind = 0; kind < 2; ++kind) {
        const bool needed = Desk::reach() != Desk::Reach::none
            && (std::any_of(mInputs.begin(), mInputs.end(), [&](const auto& one) { return one.first.first == (kind == 1); }) || isFollowing(kind == 1, now) || (kind == 0 && now < mSearchUntil));
        if (needed) mUnused[kind] = now;
        auto& socket = mSockets[kind];
        const auto port = usualPort(kind == 1);
        if ((socket.isOpen() || mStates[kind] == State::refused) && (now - mUnused[kind] > 2.0 || port != mPorts[kind])) {
            socket.close();
            if (kind == 0) mBeside.close();
            else leaveGroups();
            mStates[kind] = State::fine;
            mRetry[kind] = -100.0;
        }
        if (socket.isOpen() || !needed || now - mRetry[kind] < kRetry) continue;
        mRetry[kind] = now;
        mPorts[kind] = port;
        if (kind == 0) mBeside.close();
        const bool taken = DmxSocket::isTaken(port);
        const bool open = socket.open(port);
        // Un envoi direct n'arrive qu'au premier programme qui a ouvert le port ; une autre adresse de ce PC reste libre.
        if (kind == 0) mBesideOpen = mBeside.open(port, kBeside);
        const auto state = !open ? State::refused : taken ? State::shared : State::fine;
        if (state != std::exchange(mStates[kind], state) && state != State::fine)
            std::cerr << "[Lights] UDP port " << port << " is held by another program" << (open ? "" : " that does not share it (" + socket.getError() + ")") << std::endl;
    }
}

void DmxReceiver::leaveGroups() {
    mGroups.clear();
    mJoiners.clear();
}

/// La prise qui a adhéré à cet envoi groupé, ou aucune. Sous Linux, celle du port entend tout groupe demandé par ce PC.
DmxSocket* DmxReceiver::join(std::uint32_t group, std::uint32_t card) {
    if (mSockets[1].join(group, card)) return &mSockets[1];
    for (const auto& one : mJoiners) if (one->join(group, card)) return one.get();
    auto one = std::make_unique<DmxSocket>();
    if (!one->open() || !one->join(group, card)) return nullptr;
    mJoiners.push_back(std::move(one));
    return mJoiners.back().get();
}

/// Un univers sACN arrive par envoi groupé : il se demande au réseau, carte par carte.
void DmxReceiver::follow() {
    if (!mSockets[1].isOpen()) return;
    const double now = nowSeconds();
    std::set<int> wanted;
    {
        const std::lock_guard lock(mGuard);
        for (const auto& [key, input] : mInputs) if (key.first) wanted.insert(key.second);
        if (isFollowing(true, now)) wanted.insert(sacn::kDiscoveryUniverse);
    }
    std::vector<std::uint32_t> cards{kLoopback};
    if (!wanted.empty() && Desk::reach() == Desk::Reach::all) for (const auto& card : networkCards()) cards.push_back(card.ip);
    for (auto at = mGroups.begin(); at != mGroups.end();) {
        const bool kept = wanted.contains(at->first);
        // Une carte débranchée est oubliée : revenue, elle sera redemandée.
        std::erase_if(at->second, [&](const Member& one) {
            if (kept && std::find(cards.begin(), cards.end(), one.card) != cards.end()) return false;
            if (one.by) one.by->join(sacn::groupOf(at->first), one.card, false);
            return true;
        });
        at = kept ? std::next(at) : mGroups.erase(at);
    }
    for (const int universe : wanted) {
        auto& members = mGroups[universe];
        for (const auto card : cards) {
            auto at = std::find_if(members.begin(), members.end(), [&](const Member& one) { return one.card == card; });
            if (at != members.end() && (at->by || now - at->at < kRetry)) continue;
            if (at == members.end()) at = members.insert(at, {card, nullptr, now});
            at->by = join(sacn::groupOf(universe), card);       // refusé par une carte sans envoi groupé : les autres suffisent
            at->at = now;
        }
    }
}

void DmxReceiver::Input::mix() {
    int best = 0;
    for (const auto& [id, voice] : voices) best = std::max(best, voice.source.priority);
    mixed.fill(0);
    for (const auto& [id, voice] : voices)
        if (voice.source.priority == best) for (std::size_t i = 0; i < mixed.size(); ++i) mixed[i] = std::max(mixed[i], voice.values[i]);
}

void DmxReceiver::mix(const Key& key, Input& input, double now) {
    input.mix();
    mRecorder.hear(key, input.voices.empty() ? nullptr : &input.mixed, now);
}

void DmxReceiver::hear(const Key& key, Input& input, const std::string& id, const Source& source, const std::uint8_t* values, std::size_t count, std::uint8_t sequence, bool counted, double now) {
    if (input.voices.size() >= kSources && !input.voices.contains(id)) return;
    const auto [at, isNew] = input.voices.try_emplace(id);
    auto& voice = at->second;
    if (!isNew && counted && voice.sequence && sacn::isLate(sequence, voice.sequence)) return;     // arrivé après un plus récent
    voice.settled = !isNew;
    voice.source = source;
    voice.at = now;
    voice.sequence = sequence;
    voice.values.fill(0);
    std::copy_n(values, std::min(count, voice.values.size()), voice.values.begin());
    input.last = now;
    ++input.arrivals;
    mix(key, input, now);
}

void DmxReceiver::readArtnet(const std::uint8_t* data, std::size_t size, const Endpoint& from, double now) {
    const auto packet = artnet::read(data, size);
    if (!packet) return;
    using Kind = artnet::Packet::Kind;
    const std::lock_guard lock(mGuard);
    if (packet->kind == Kind::Dmx) {
        auto at = mInputs.find({false, packet->universe});
        if (at == mInputs.end()) {
            if (!isFollowing(false, now) || mInputs.size() > 1000) return;
            at = mInputs.try_emplace({false, packet->universe}).first;
            at->second.asked = now;
        }
        std::string name = "Art-Net";
        for (const auto& [id, node] : mNodes) if (node.address == from.address()) name = node.name;
        const auto id = from.address() + ":" + std::to_string(from.port);
        auto& voices = at->second.voices;
        // Deux logiciels d'un même PC sont deux sources. Un port neuf remplace pourtant celui d'un logiciel relancé, ou d'un
        // expéditeur qui en change à chaque paquet.
        if (!voices.contains(id)) std::erase_if(voices, [&](const auto& one) { return one.second.source.address == from.address() && (!one.second.settled || now - one.second.at > 1.0); });
        hear(at->first, at->second, id, {"artnet", name, from.address(), packet->universe, 100, 0.0}, packet->values, packet->count, packet->sequence, packet->sequence != 0, now);
    } else if (packet->kind == Kind::Poll) {
        // On ne répond que si un nœud écoute, et une seule fois par question même si deux arrivent ensemble.
        const bool listens = std::any_of(mInputs.begin(), mInputs.end(), [](const auto& one) { return !one.first.first; });
        if (!listens || mOwed.size() >= kQuestions || std::any_of(mOwed.begin(), mOwed.end(), [&](const Owed& one) { return one.to == from; })) return;
        static std::minstd_rand chance{std::random_device{}()};
        mOwed.push_back({now + std::uniform_real_distribution<double>(0.0, 0.5)(chance), from});
    } else if (packet->kind == Kind::Reply) {
        const auto& device = packet->device;
        if (device.report.find(mark()) != std::string::npos) return;
        Node node;
        node.name = !device.name.empty() ? device.name : !device.longName.empty() ? device.longName : from.address();
        node.longName = device.longName;
        node.report = device.report;
        node.address = from.port == usualPort(false) ? from.address() : from.address() + ":" + std::to_string(from.port);
        node.outputs = device.outputs;
        node.style = device.style;
        const auto id = node.address + "/" + std::to_string(device.bindIndex);
        mAnswers[id] = now;
        mNodes[id] = std::move(node);
    }
}

void DmxReceiver::readSacn(const std::uint8_t* data, std::size_t size, const Endpoint& from, double now) {
    const auto packet = sacn::read(data, size);
    if (packet && packet->kind == sacn::Packet::Kind::Discovery) {
        const std::lock_guard lock(mGuard);
        if (isFollowing(true, now))
            for (const int universe : packet->universes)
                if (universe > 0 && universe <= sacn::kLastUniverse && mInputs.size() <= 1000) mInputs.try_emplace({true, universe}).first->second.asked = now;
        return;
    }
    // La synchro n'est pas suivie : une image de retard ne se voit pas à l'écran. Un aperçu n'est pas fait pour être joué.
    if (!packet || packet->kind != sacn::Packet::Kind::Data || packet->startCode != 0 || packet->options & sacn::kPreview) return;
    const std::lock_guard lock(mGuard);
    const auto at = mInputs.find({true, packet->universe});
    if (at == mInputs.end()) return;
    const std::string id(packet->source.id.begin(), packet->source.id.end());
    if (packet->options & sacn::kEnded) {
        if (at->second.voices.erase(id)) mix(at->first, at->second, now);
        return;
    }
    hear(at->first, at->second, id, {"sacn", packet->source.name, from.address(), packet->universe, packet->source.priority, 0.0}, packet->values, packet->count, packet->sequence, true, now);
}

void DmxReceiver::askAround(double now) {
    std::vector<Endpoint> targets;
    const auto port = usualPort(false);
    {
        const std::lock_guard lock(mGuard);
        if (now >= mSearchUntil || now - mAsked < kAskAgain || !mSockets[0].isOpen()) return;
        mAsked = now;
    }
    const bool all = Desk::reach() == Desk::Reach::all;
    if (all) for (const auto& card : networkCards()) if (card.mask) targets.push_back({card.broadcast(), port});
    // Un boîtier déjà réglé peut être derrière un routeur, où la question commune n'arrive pas.
    for (const auto& route : DmxUniverses::instance().routes())
        if (const auto to = readEndpoint(route.address, port); to && route.protocol != "sacn" && (all || to->isHere())) targets.push_back(*to);
    std::sort(targets.begin(), targets.end());
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
    const auto question = artnet::poll();
    for (const auto& to : targets) mSockets[0].send(to, question.data(), question.size());
}

/// Nous nous présentons comme un visualiseur, avec les univers qu'un nœud écoute : une console sait alors qu'elle peut nous les envoyer.
void DmxReceiver::reply(double now) {
    if (mOwed.empty() || !mSockets[0].isOpen()) return;
    artnet::Device device;
    {
        const std::lock_guard lock(mGuard);
        for (const auto& [key, input] : mInputs) if (!key.first) device.outputs.push_back(key.second);
    }
    device.name = "BBFx";
    device.longName = std::string("BBFx ") + BBFX_VERSION_STRING + " (" + computerName() + ")";
    device.report = "Listening " + mark();
    device.style = 0x06;
    for (auto at = mOwed.begin(); at != mOwed.end();) {
        if (at->when > now) { ++at; continue; }
        // Le demandeur peut être derrière un routeur, sur le réseau d'aucune carte : la première vaut mieux que rien.
        const auto cards = networkCards();
        const auto near = std::find_if(cards.begin(), cards.end(), [&](const NetworkCard& card) { return card.reaches(at->to.ip); });
        const auto* card = near != cards.end() ? &*near : !at->to.isHere() && !cards.empty() ? &cards.front() : nullptr;
        device.ip = card ? card->ip : kLoopback;
        if (card) device.mac = card->mac;
        ++mReplies;
        // La norme veut son port des deux côtés ; un outil qui a demandé d'un autre port attend sa réponse là.
        std::set<Endpoint> targets{at->to, {at->to.ip, usualPort(false)}};
        for (const auto& bytes : artnet::replies(device, mReplies))
            for (const auto& to : targets) mSockets[0].send(to, bytes.data(), bytes.size());
        at = mOwed.erase(at);
    }
}

void DmxReceiver::forgetOld(double now) {
    for (auto at = mInputs.begin(); at != mInputs.end();) {
        auto& input = at->second;
        if (std::erase_if(input.voices, [&](const auto& one) { return now - one.second.at > kLoss[at->first.first]; })) mix(at->first, input, now);
        // Ce qui arrive pendant qu'on suit tout reste suivi, même si personne ne le demande par son numéro.
        if (now - input.asked > kKeeps && !(isFollowing(at->first.first, now) && !input.voices.empty())) at = mInputs.erase(at);
        else ++at;
    }
    std::erase_if(mAnswers, [&](const auto& one) { return now - one.second > kAskAgain * 3.0 + 1.0; });
    std::erase_if(mNodes, [&](const auto& one) { return !mAnswers.contains(one.first); });
}

} // namespace bbfx::light
