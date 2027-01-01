#include "DmxUniverses.h"
#include "ArtnetWire.h"
#include "Desk.h"
#include "DmxSender.h"
#include "DmxSocket.h"
#include "../core/Language.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Stage.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx::light {

static constexpr double kStaysUsed = 3.0;           // secondes où une page qui n'est plus écrite compte encore
static constexpr float kFlash = 0.1f;               // une montée d'un dixième de toute la lumière est un éclat
static constexpr float kNothing = 0.002f;           // sous cette force, une lampe qui a une place « éteinte » y va

DmxUniverses& DmxUniverses::instance() { static DmxUniverses one; return one; }

// ── Écrire ──

float DmxUniverses::sceneShare() {
    const auto& stage = Stage::current();
    if (!stage) return 1.0f;
    const auto& mix = Stages::instance().getMix();
    if (stage == mix.to) return mix.part();
    return stage == mix.from ? 1.0f - mix.part() : 0.0f;
}

/// La voix du nœud qui calcule ; -1 : sa scène se prépare, elle ne dit rien.
int DmxUniverses::voiceOf() {
    const auto& stage = Stage::current();
    if (!stage) return 0;
    const auto& mix = Stages::instance().getMix();
    if (stage == mix.to) return 2;
    return stage == mix.from && mix.part() < 1.0f ? 1 : -1;
}

std::uint16_t DmxUniverses::nameOf(const std::string& who) {
    if (mNames[mSpeaker] == who) return mSpeaker;           // un nœud écrit ses canaux à la suite
    const auto [at, isNew] = mNumbers.try_emplace(who, static_cast<std::uint16_t>(mNames.size()));
    if (isNew) mNames.push_back(who);
    return mSpeaker = at->second;
}

void DmxUniverses::begin() {
    ++mImage;
    if (mNames.size() > 20000) {        // les numéros déjà donnés ne se lisent plus : aucun canal n'est encore écrit
        mNames = {""};
        mNumbers.clear();
        mSpeaker = 0;
    }
    mLights.assign(mNames.size(), {});
    std::erase_if(mKept, [](const Kept& one) { return !one.common && one.stage.expired(); });
    for (const auto& kept : mKept) {
        const int page = pageFor(kept.address, kept.remote);
        if (!page) continue;
        const auto stage = kept.stage.lock();
        const StageScope scope(stage);
        const float share = sceneShare();
        for (const auto& [channel, value] : kept.values) writeRaw(kept.who, page, channel, &value, 1, true, share);
    }
}

/// Ce que cette voix demande, de -1 à 1 à partir de son zéro ; 0 : lampe éteinte.
float DmxUniverses::forceOf(const Voice& voice) {
    if (std::abs(voice.value * 255.0f - static_cast<float>(voice.zero.dark)) < 1e-3f) return 0.0f;
    return (voice.zero.step ? 1.0f : voice.value - static_cast<float>(voice.zero.base) / 255.0f) * voice.weight;
}

void DmxUniverses::place(Page& page, int channel, float value, Part part, bool intensity, bool glide, float weight, int voice, Zero zero) {
    auto& slot = page.slots[static_cast<std::size_t>(channel) - 1];
    if (slot.image != mImage) {
        slot.image = mImage;
        slot.spoken = 0;
    }
    auto& said = slot.voices[voice];
    const auto bit = static_cast<std::uint8_t>(1u << voice);
    const bool again = (slot.spoken & bit) != 0;
    const Voice now{value, weight, mSpeaker, 0, zero};
    if (!again) said = now;
    else {
        if (said.who != mSpeaker) said.rival = said.who;
        // Deux nœuds sur un canal d'intensité : le plus fort. Un motif ou une position : le dernier.
        if (!intensity || std::abs(forceOf(now)) >= std::abs(forceOf(said))) said = {value, weight, mSpeaker, said.rival, zero};
        else if (said.who != mSpeaker) said.rival = mSpeaker;
    }
    slot.spoken |= bit;
    slot.last = static_cast<std::uint8_t>(voice);
    slot.part = part;
    slot.intensity = intensity;
    slot.glide = glide;
}

static std::uint8_t octet(float value) { return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f); }

void DmxUniverses::write(const std::string& who, int universe, int channel, float value, int bytes, bool intensity, float weight, bool glide, float base, float dark, bool step) {
    const int voice = voiceOf();
    if (universe < 1 || channel < 1 || channel > 512 || voice < 0) return;
    nameOf(who);
    auto& page = mPages[universe];
    page.image = mImage;
    value = std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f;
    weight = std::isfinite(weight) ? std::clamp(weight, 0.0f, 1.0f) : 0.0f;
    const Zero zero{octet(base), octet(dark), step};
    const int fine = bytes > 1 ? channel + 1 : 0;
    if (fine < 1 || fine > 512) return place(page, channel, value, Part::whole, intensity, glide, weight, voice, zero);
    place(page, channel, value, Part::high, intensity, true, weight, voice, zero);
    place(page, fine, value, Part::low, intensity, true, weight, voice, zero);
}

void DmxUniverses::writeFine(const std::string& who, int universe, int channel, int fine, float value, bool intensity, float weight, float base, float dark, bool step) {
    const int voice = voiceOf();
    if (universe < 1 || channel < 1 || channel > 512 || voice < 0) return;
    if (fine < 1 || fine > 512 || fine == channel) return write(who, universe, channel, value, 1, intensity, weight, true, base, dark, step);
    nameOf(who);
    auto& page = mPages[universe];
    page.image = mImage;
    value = std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f;
    weight = std::isfinite(weight) ? std::clamp(weight, 0.0f, 1.0f) : 0.0f;
    const Zero zero{octet(base), octet(dark), step};
    place(page, channel, value, Part::high, intensity, true, weight, voice, zero);
    place(page, fine, value, Part::low, intensity, true, weight, voice, zero);
}

void DmxUniverses::shine(const std::string& who, float light, float weight) {
    if (voiceOf() < 0) return;
    const auto at = nameOf(who);
    if (mLights.size() <= at) mLights.resize(static_cast<std::size_t>(at) + 1);
    const float given = std::isfinite(light * weight) ? std::clamp(light, 0.0f, 1.0f) * std::clamp(weight, 0.0f, 1.0f) : 0.0f;
    mLights[at].told = std::max(mLights[at].told, given);
}

void DmxUniverses::heed(int universe) {
    if (const auto at = mPages.find(universe); at != mPages.end()) at->second.heard = mImage;
}

void DmxUniverses::writeRaw(const std::string& who, int universe, int channel, const std::uint8_t* values, int count, bool intensity, float weight) {
    const int voice = voiceOf();
    if (universe < 1 || channel < 1 || voice < 0) return;
    count = std::min(count, 513 - channel);
    if (count < 1) return;
    nameOf(who);
    auto& page = mPages[universe];
    page.image = mImage;
    for (int i = 0; i < count; ++i) place(page, channel + i, static_cast<float>(values[i]) / 255.0f, Part::whole, intensity, false, weight, voice, {});
}

/// Le nom d'un boîtier, le même pour « 10.0.0.5 » et « 10.0.0.5:6454 ». Vide : ce n'est pas une adresse.
static std::string boxName(const std::string& address) {
    const auto to = readEndpoint(address, usualPort(false));
    return !to ? std::string() : to->address() + (to->port == usualPort(false) ? "" : ":" + std::to_string(to->port));
}

void DmxUniverses::keep(const std::string& who, const std::string& address, int remote, int channel, const std::uint8_t* values, int count) {
    const int page = pageFor(address, remote);
    if (!page || channel < 1) return;
    const auto box = boxName(address);
    const auto& stage = Stage::current();
    auto at = std::find_if(mKept.begin(), mKept.end(), [&](const Kept& one) { return one.address == box && one.remote == remote && one.common == !stage && one.stage.lock() == stage; });
    if (at == mKept.end()) at = mKept.insert(mKept.end(), Kept{who, box, remote, {}, stage, !stage});
    at->who = who;
    for (int i = 0; i < count && channel + i <= 512; ++i) at->values[channel + i] = values[i];
    writeRaw(who, page, channel, values, count, true, sceneShare());
}

void DmxUniverses::release(const std::string& address, int remote) {
    std::erase_if(mKept, [&, box = boxName(address)](const Kept& one) { return one.address == box && one.remote == remote; });
    const std::lock_guard lock(mGuard);
    if (const auto at = mDirect.find({boxName(address), remote}); at != mDirect.end()) mAsked.erase(at->second);
}

void DmxUniverses::ask(const std::string& address, int remote) {
    const int page = pageFor(address, remote);
    if (page < kDirect) return;             // illisible, ou déjà dans le tableau des boîtiers
    const std::lock_guard lock(mGuard);
    mAsked.insert(page);
}

void DmxUniverses::forget() {
    mKept.clear();
    const std::lock_guard lock(mGuard);
    mPages.clear();
    mAsked.clear();
}

// ── Composer ──

/// Réunit les trois voix d'un canal.
void DmxUniverses::mix(Slot& slot) const {
    const auto has = [&](int voice) { return (slot.spoken >> voice & 1) != 0; };
    if (slot.image != mImage) {         // plus personne ne l'écrit : la lampe s'éteint, le reste ne bouge plus
        if (slot.intensity) slot.held = static_cast<float>(slot.zero.dark) / 255.0f;
        slot.force = 0.0f;
        return;
    }
    if (slot.intensity) {
        const auto force = [&](int voice) { return has(voice) ? forceOf(slot.voices[voice]) : 0.0f; };
        // Pendant un passage, la lumière des deux scènes s'ajoute si elle part du même zéro ; sinon la plus forte parle seule.
        int lead = !has(2) || std::abs(force(1)) > std::abs(force(2)) ? 1 : 2;
        float sum = force(lead);
        if (has(1) && has(2) && slot.voices[1].zero == slot.voices[2].zero) sum += force(3 - lead);
        if (has(0) && std::abs(force(0)) >= std::abs(sum)) {
            lead = 0;
            sum = force(0);
        }
        const auto& voice = slot.voices[lead];
        const float base = static_cast<float>(voice.zero.base) / 255.0f;
        slot.zero = voice.zero;
        slot.force = voice.zero.step ? sum : std::clamp(base + sum, 0.0f, 1.0f) - base;
        slot.held = voice.zero.step ? voice.value : base + slot.force;
        return;
    }
    slot.force = 0.0f;
    if (slot.last == 0 || !(has(1) && has(2))) slot.held = slot.voices[slot.last].value;
    else {
        const auto& leaving = slot.voices[1];
        const auto& coming = slot.voices[2];
        const float both = leaving.weight + coming.weight;
        slot.held = slot.glide && both > 0.0f ? (leaving.value * leaving.weight + coming.value * coming.weight) / both
                                              : (coming.weight >= leaving.weight ? coming : leaving).value;
    }
}

/// Ce que le câble doit porter, au niveau du pupitre, et la part de ce canal dans la lumière totale.
void DmxUniverses::ask(Slot& slot, float level) const {
    auto& asked = slot.asked;
    asked = {slot.held, 0.0f, 0.0f, slot.part, slot.intensity, slot.zero};
    if (!slot.intensity || slot.force == 0.0f) return;
    if (slot.zero.step) {               // au milieu d'un passage, ou d'un maître presque fermé, elle bascule
        if (slot.force < 0.5f || level < kLeastLit) return;
        level = 1.0f;
    }
    const float force = slot.zero.step ? 1.0f : slot.force;
    asked.force = force * level;
    if (slot.part == Part::low) return;
    const auto& light = mLights[slot.voices[slot.last].who];
    asked.glow = level * (light.told >= 0.0f ? light.told * std::abs(slot.force) / light.force : std::abs(force) / static_cast<float>(light.count));
}

/// Combien de la lumière demandée le câble reçoit : toute, ou moins pour un éclat de trop. Un éclat est une montée de `flash`
/// après une descente d'autant ; refusé, il reste au niveau sombre jusqu'à ce qu'il ait de nouveau le droit d'exister.
float DmxUniverses::limit(float total, float flash, double now) {
    const float most = Desk::instance().flashLimit;
    std::erase_if(mRises, [&](double rise) { return now - rise >= std::max(1.0, most > 0.0f ? 1.0 / most : 1.0); });
    if (mFallen) {
        mLow = std::min(mLow, total);
        if (total >= mLow + flash) {
            const double window = std::max(1.0f, 1.0f / std::max(most, 0.01f));
            const auto allowed = static_cast<std::size_t>(std::max(1.0, std::floor(most * window + 0.001)));
            const bool crowded = mRises.size() >= allowed || (mRises.size() * 2 >= allowed && !mRises.empty() && now - mRises.back() < 1.0 / most);
            if (most > 0.0f && crowded) return mLow + flash * 0.9f;
            mRises.push_back(now);
            mFallen = false;
            mHigh = total;
        }
    } else {
        mHigh = std::max(mHigh, total);
        if (total <= mHigh - flash) {
            mFallen = true;
            mLow = total;
        }
    }
    return total;
}

void DmxUniverses::end() {
    const auto& desk = Desk::instance();
    // Le temps d'une image : exact quand la partie est rejouée.
    const auto ticks = SDL_GetTicksNS();
    const auto* time = RootTimeNode::instance();
    const double step = time ? time->getFixedStep() : 0.0;
    mClock += step > 0.0 ? step : mSeen ? static_cast<double>(ticks - mSeen) * 1e-9 : 0.0;
    mSeen = ticks;

    mLights.resize(mNames.size());
    for (auto& [number, page] : mPages) {
        if (page.image == mImage) page.written = mClock;
        for (auto& slot : page.slots) {
            mix(slot);
            if (!slot.intensity || slot.image != mImage || slot.part == Part::low) continue;
            auto& light = mLights[slot.voices[slot.last].who];
            light.force += std::abs(slot.force);
            ++light.count;
        }
    }
    // La lumière totale : ce que donne chaque nœud, une lampe seule comptant autant qu'un mur. C'est leur somme qui est
    // surveillée : un nœud qui se tait est de la lumière en moins, jamais une moyenne qui remonte. Gelé, c'est celle du câble.
    if (!desk.frozen) mSpeakers = static_cast<int>(std::count_if(mLights.begin(), mLights.end(), [](const Light& one) { return one.count > 0; }));
    const float level = std::clamp(desk.level(), 0.0f, 1.0f), all = static_cast<float>(std::max(mSpeakers, 1));
    float dosed = 0.0f, plain = 0.0f, already = 0.0f;       // ce qui se dose ; ce qui n'a pas de milieu ; ce qui en brillait déjà
    for (auto& [number, page] : mPages) {
        if (!desk.frozen) page.composed = true;
        for (auto& slot : page.slots) {
            if (!desk.frozen) ask(slot, level);
            if (slot.asked.glow <= 0.0f) continue;
            (slot.asked.zero.step ? plain : dosed) += slot.asked.glow;
            if (slot.asked.zero.step && slot.lit) already += slot.asked.glow;
        }
    }
    const float total = desk.blackout ? 0.0f : dosed + plain, given = limit(total, kFlash * all, mClock);
    // Un éclat refusé : ce qui se dose baisse, ce qui n'a pas de milieu ne s'allume pas.
    const bool refused = given < total;
    const float share = !refused || dosed <= 0.0f ? 1.0f : std::clamp((given - already) / dosed, 0.0f, 1.0f);
    mWanted = total / all;
    mGiven = (refused ? dosed * share + already : total) / all;

    const auto byteOf = [](float value, Part part) {
        if (part == Part::whole) return static_cast<std::uint8_t>(value * 255.0f + 0.5f);
        const auto both = static_cast<unsigned>(value * 65535.0f + 0.5f);
        return static_cast<std::uint8_t>(part == Part::high ? both >> 8 : both & 0xFF);
    };
    const bool sending = desk.isSending();
    std::vector<DmxSender::Stream> streams;
    {
        const std::lock_guard lock(mGuard);
        for (auto at = mPages.begin(); at != mPages.end();) {
            auto& page = at->second;
            const bool used = mClock - page.written < kStaysUsed;
            if (!used && !sending) {            // rien n'est branché : sa place n'a pas à être retenue
                at = mPages.erase(at);
                continue;
            }
            for (std::size_t i = 0; i < page.slots.size(); ++i) {
                auto& slot = page.slots[i];
                const auto& asked = slot.asked;
                if (!asked.intensity) {
                    page.out[i] = page.dark[i] = byteOf(asked.value, asked.part);
                    continue;
                }
                const float dark = static_cast<float>(asked.zero.dark) / 255.0f;
                float value = dark;
                if (asked.zero.step) {
                    slot.lit = asked.force > 0.0f && !desk.blackout && (slot.lit || !refused);
                    if (slot.lit) value = asked.value;
                } else if (const float force = asked.force * share; !desk.blackout && (asked.zero.base == asked.zero.dark || std::abs(force) >= kNothing))
                    value = static_cast<float>(asked.zero.base) / 255.0f + force;
                page.out[i] = byteOf(value, asked.part);
                page.dark[i] = byteOf(dark, asked.part);
            }
            ++at;
        }
        // Un univers du projet qui a servi part jusqu'à la fin de l'envoi, même si sa scène dort : un appareil sans signal se remet
        // à zéro, ou bouge. Un boîtier nommé par un nœud n'a que des intensités : éteint, il est quitté. Celui qu'une console
        // conduit, sans personne ici pour y écrire, lui est laissé.
        const auto add = [&](const Route& route) {
            const auto at = mPages.find(route.universe);
            if (at == mPages.end()) return;
            const auto& page = at->second;
            if (!page.composed || page.heard > page.image || (route.universe >= kDirect && mClock - page.written >= kStaysUsed)) return;
            streams.push_back({route, page.out, page.dark});
        };
        if (sending && desk.mayReach()) {
            for (const auto& route : mRoutes) if (route.enabled) add(route);
            for (const auto& [to, universe] : mDirect) {
                if (mayLeave && !mayLeave(to.first)) continue;
                Route route;
                route.universe = universe;
                route.address = to.first;
                route.remote = to.second;
                add(route);
            }
        }
    }
    if (sending && desk.mayReach()) DmxSender::instance().send(std::move(streams));
    else if (sending) DmxSender::instance().pause();
    mCost = static_cast<double>(SDL_GetTicksNS() - ticks) * 1e-6;
}

// ── Regarder ──

Universe DmxUniverses::shown(int universe) const {
    const std::lock_guard lock(mGuard);
    const auto at = mPages.find(universe);
    return at == mPages.end() ? Universe{} : at->second.out;
}

bool DmxUniverses::isFed(int universe) const {
    const auto at = mPages.find(universe);
    return at != mPages.end() && mClock - at->second.written < kStaysUsed;
}

std::vector<int> DmxUniverses::used() const {
    std::vector<int> all;
    const bool sending = Desk::instance().isSending();
    for (const auto& [number, page] : mPages)
        if (number < kDirect && ((sending && page.heard <= page.image) || mClock - page.written < kStaysUsed)) all.push_back(number);
    return all;
}

/// Un second nœud sur ce canal, et le premier. Deux scènes qui se croisent ne se gênent pas : le passage les mélange.
const std::string* DmxUniverses::rivalOf(const Slot& slot, const std::string*& first) const {
    if (slot.image != mImage) return nullptr;
    for (int voice = 0; voice < 3; ++voice)
        if (slot.spoken >> voice & 1 && slot.voices[voice].rival) {
            first = &mNames[slot.voices[voice].rival];
            return &mNames[slot.voices[voice].who];
        }
    if (!(slot.spoken & 1) || slot.spoken == 1) return nullptr;
    first = &mNames[slot.voices[0].who];
    const auto* second = &mNames[slot.voices[slot.spoken >> 2 & 1 ? 2 : 1].who];
    return *first == *second ? nullptr : second;
}

std::string DmxUniverses::ownerOf(int universe, int channel) const {
    const auto at = mPages.find(universe);
    if (at == mPages.end() || channel < 1 || channel > 512) return {};
    const auto& slot = at->second.slots[static_cast<std::size_t>(channel) - 1];
    return slot.image == mImage ? mNames[slot.voices[slot.last].who] : std::string();
}

std::vector<DmxUniverses::Clash> DmxUniverses::clashes() const {
    std::vector<Clash> all;
    for (const auto& [number, page] : mPages)
        if (page.image == mImage)
            for (std::size_t i = 0; i < page.slots.size(); ++i) {
                const std::string* first = nullptr;
                if (const auto* second = rivalOf(page.slots[i], first)) all.push_back({number, static_cast<int>(i) + 1, *first, *second});
            }
    return all;
}

// ── Routes ──

std::vector<Route> DmxUniverses::routes() const {
    const std::lock_guard lock(mGuard);
    return mRoutes;
}

void DmxUniverses::setRoutes(std::vector<Route> routes) {
    const std::lock_guard lock(mGuard);
    mRoutes = std::move(routes);
}

std::vector<DmxUniverses::Sent> DmxUniverses::sent() const {
    std::vector<Sent> all;
    for (const auto& route : routes()) all.push_back(DmxSender::instance().stateOf(route));
    return all;
}

int DmxUniverses::pageFor(const std::string& address, int remote, std::string* problem) {
    const auto to = readEndpoint(address, usualPort(false));
    const char* why = !to ? trLater("This is not a network address") : remote < 0 || remote > artnet::kLastUniverse ? trLater("This universe does not exist")
                    : isBroadcast(to->ip) ? kToAll : nullptr;
    if (why) {
        if (problem) *problem = tr(why);
        return 0;
    }
    const std::lock_guard lock(mGuard);
    for (const auto& route : mRoutes)
        if (route.enabled && route.protocol != "sacn" && route.remote == remote && readEndpoint(route.address, usualPort(false)) == to) return route.universe;
    return mDirect.try_emplace({boxName(address), remote}, kDirect + static_cast<int>(mDirect.size())).first->second;
}

std::vector<DmxUniverses::Direct> DmxUniverses::direct() const {
    const std::lock_guard lock(mGuard);
    std::vector<Direct> all;
    for (const auto& [to, universe] : mDirect) {
        const auto page = mPages.find(universe);
        if (mAsked.contains(universe) || (page != mPages.end() && mClock - page->second.written < kStaysUsed)) all.push_back({universe, to.first, to.second});
    }
    return all;
}

} // namespace bbfx::light
