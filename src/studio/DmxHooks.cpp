#include "DmxHooks.h"
#include "nodes/DmxTapeNode.h"
#include "panels/DmxTapeBar.h"
#include "../light/ArtnetWire.h"
#include "../light/Desk.h"
#include "../light/DmxReceiver.h"
#include "../light/DmxSender.h"
#include "../light/DmxSocket.h"
#include "../light/DmxUniverses.h"
#include "../light/FixtureLibrary.h"
#include "../light/FixtureSignal.h"
#include "../light/SacnWire.h"
#include "../network/ArtnetInput.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace bbfx {

namespace {

using light::Desk;
using light::DmxUniverses;
using Bytes = std::vector<std::uint8_t>;

std::string written(const Bytes& bytes) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string out;
    for (const auto byte : bytes) out.append({kDigits[byte >> 4], kDigits[byte & 15]});
    return out;
}

Bytes bytesOf(const std::string& hex) {
    Bytes out;
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) out.push_back(static_cast<std::uint8_t>(std::stoi(hex.substr(i, 2), nullptr, 16)));
    return out;
}

Bytes valuesOf(const sol::table& given) {
    Bytes out;
    for (std::size_t i = 1; i <= given.size(); ++i) out.push_back(given.get<std::uint8_t>(i));
    return out;
}

/// Une fonction qui s'appelle sans fin.
int overflow(int depth) {
    volatile char room[4096];
    room[static_cast<std::size_t>(depth) % sizeof(room)] = static_cast<char>(depth);
    return depth < 0 ? 0 : overflow(depth + 1) + room[0];
}

/// Voir `dbg.dmx.sheets`.
sol::table checkSheets(sol::state& lua) {
    using light::FixtureSignal;
    auto& library = light::FixtureLibrary::instance();
    library.wait();
    auto found = lua.create_table();
    for (const char* list : {"dark", "never", "master", "flashes", "rest", "full"}) found.create_named(list);
    int modes = 0;
    std::vector<FixtureSignal::Value> values;
    for (const auto& entry : library.entries()) {
        const auto profile = library.get(entry.id);
        if (!profile) continue;
        for (const auto& mode : profile->modes) {
            ++modes;
            const FixtureSignal signal(*profile, mode);
            const auto cells = static_cast<std::size_t>(std::max(profile->cells.count(), 1));
            std::vector<Ogre::Vector3> asked(cells, Ogre::Vector3::UNIT_SCALE), seen(cells);
            signal.fit(asked.data());
            light::LampState state, got;
            // Les octets à ce niveau du pupitre ; négatif : tout éteint.
            const auto bytesAt = [&](float level) {
                Bytes bytes(512 + static_cast<std::size_t>(signal.footprint()));
                for (const auto& v : values) {
                    float value = v.value;
                    if (v.intensity) {
                        const float force = (v.value - v.base) * std::max(level, 0.0f);
                        if (level < 0.0f) value = v.dark;
                        else if (v.step) value = level < light::kLeastLit ? v.dark : v.value;
                        else value = std::abs(force) < 0.002f ? v.dark : v.base + force;
                    }
                    const auto at = static_cast<std::size_t>(v.offset);
                    if (v.bytes < 2) bytes[at] = static_cast<std::uint8_t>(value * 255.0f + 0.5f);
                    else {
                        const auto both = static_cast<unsigned>(value * 65535.0f + 0.5f);
                        bytes[at] = static_cast<std::uint8_t>(both >> 8);
                        bytes[v.fine >= 0 ? static_cast<std::size_t>(v.fine) : at + 1] = static_cast<std::uint8_t>(both);
                    }
                }
                return bytes;
            };
            const auto lightOf = [&](const Bytes& bytes) {
                signal.decode(bytes.data(), got, seen.data());
                float most = 0.0f;
                for (const auto& cell : seen) most = std::max({most, cell.x, cell.y, cell.z});
                return got.level * most;
            };
            const auto note = [&](const char* list, const std::string& what) { found.get<sol::table>(list).add(entry.id + " / " + mode.name + " : " + what); };

            signal.encode(state, asked.data(), values);
            const bool dims = std::any_of(values.begin(), values.end(), [](const auto& v) { return v.intensity; });
            const auto still = bytesAt(1.0f);
            const auto says = [&](const char* is) {
                return std::any_of(mode.channels.begin(), mode.channels.end(), [&](const auto& c) { return std::any_of(c.ranges.begin(), c.ranges.end(), [&](const auto& r) { return r.is == is; }); });
            };
            // Une force réglable qui s'arrête aux trois quarts, la pleine lumière à part : aller de l'une à l'autre passerait par des éclats.
            float least = 0.9f;
            for (const auto& c : mode.channels)
                if (c.does == light::Does::dimmer) {
                    float top = 0.0f;
                    for (const auto& r : c.ranges) if (r.is == "value") top = std::max({top, r.low, r.high});
                    if (top > 0.0f && top < 1.0f) least = std::min(least, 0.9f * light::shownFor(top));
                }
            if (const float full = lightOf(still); signal.onlyFlashes() ? full > 0.0f : full < least) note("full", std::to_string(full));
            if (got.strobe > 0.0f) note("full", "clignote");
            if (dims) {
                if (const float left = lightOf(bytesAt(-1.0f)); left > 0.001f) note("dark", std::to_string(left));
                float before = 1.0f;
                for (int i = 19; i >= 0; --i) {
                    const float now = lightOf(bytesAt(static_cast<float>(i) / 20.0f));
                    if (got.strobe > 0.0f || now > before + 0.01f) { note("master", std::to_string(i * 5) + " %"); break; }
                    before = now;
                }
            } else note(says("closed") ? "dark" : "never", "rien ne l'éteint");
            if (signal.hasStrobe())
                for (const float wanted : {1.0f, 2.0f, 3.0f, 4.0f}) {
                    state.strobe = signal.flashesFor(wanted);
                    signal.encode(state, asked.data(), values);
                    const float seenLight = lightOf(bytesAt(1.0f));
                    if (got.strobe > wanted + (wanted < 4.0f ? 0.1f : 0.05f) || (state.strobe > 0.0f) != (got.strobe > 0.0f) || (seenLight < least && (state.strobe > 0.0f || !signal.onlyFlashes())))
                        note("flashes", std::to_string(wanted) + " : " + std::to_string(got.strobe));
                }
            // Ce que rien ne règle garde l'octet de repos de la fiche ; une roue qui ne colore pas aussi, si sa place ouverte n'est pas dite.
            const auto places = mode.places();
            for (std::size_t i = 0; i < places.size(); ++i) {
                const auto& channel = mode.channels[i];
                const auto has = [&](const char* is) { return std::any_of(channel.ranges.begin(), channel.ranges.end(), [&](const auto& range) { return range.is == is; }); };
                const bool alone = channel.does == light::Does::fixed || channel.does == light::Does::speed || channel.does == light::Does::effect || channel.does == light::Does::temperature
                                || (channel.does == light::Does::iris && !has("value")) || (channel.does == light::Does::colorWheel && !channel.ranges.empty() && !has("open") && mode.has(light::Does::red));
                if (alone && still[static_cast<std::size_t>(places[i])] != static_cast<std::uint8_t>(channel.bytes == 2 ? static_cast<unsigned>(channel.rest * 65535.0f + 0.5f) >> 8 : static_cast<unsigned>(channel.rest * 255.0f + 0.5f)))
                    note("rest", light::doesNames()[static_cast<std::size_t>(channel.does)]);
            }
        }
    }
    found["modes"] = modes;
    return found;
}

/// Rend deux fois la même place, puis en redemande : le système s'aperçoit que sa mémoire est abîmée.
void spoilHeap() {
    std::vector<void*> places;
    for (int i = 0; i < 64; ++i) places.push_back(std::malloc(64));
    for (void* place : places) std::memset(static_cast<char*>(place) - 16, 0xEE, 64);
    for (void* place : places) std::free(place);
}

light::sacn::Source sourceOf(const sol::table& given) {
    light::sacn::Source source;
    const auto id = bytesOf(given.get_or("cid", std::string(32, '0')));
    std::copy_n(id.begin(), std::min(id.size(), source.id.size()), source.id.begin());
    source.name = given.get_or("name", std::string("BBFx"));
    source.priority = given.get_or("priority", 100);
    return source;
}

} // namespace

void addDmxHooks(sol::state& lua, sol::table& dbg) {
    auto dmx = dbg.create_named("dmx");

    // Jusqu'où les paquets vont : « off », « local » (ce PC), jamais plus loin depuis un essai.
    dmx["reach"] = [](sol::optional<std::string> wanted) -> std::string {
        if (wanted) Desk::setReach(*wanted == "off" ? Desk::Reach::none : Desk::Reach::local);
        const auto reach = Desk::reach();
        return reach == Desk::Reach::none ? "off" : reach == Desk::Reach::local ? "local" : "all";
    };
    // Port Art-Net ; le sACN prend le suivant.
    dmx["port"] = [](sol::optional<int> wanted) {
        if (wanted) light::setUsualPort(static_cast<std::uint16_t>(*wanted));
        return static_cast<int>(light::usualPort(false));
    };

    // ── Octets, en hexadécimal ──
    dmx["artdmx"] = [](int universe, const sol::table& values, int sequence) {
        const auto bytes = valuesOf(values);
        return written(light::artnet::dmx(universe, bytes.data(), bytes.size(), static_cast<std::uint8_t>(sequence)));
    };
    dmx["artpoll"] = [] { return written(light::artnet::poll()); };
    dmx["artsync"] = [] { return written(light::artnet::sync()); };
    dmx["artreply"] = [](const sol::table& outputs) {
        light::artnet::Device device{0x02000001, "BBFx", "BBFx of a test", "Ready", {1, 2, 3, 4, 5, 6}, 6, 1, {}, {}};
        for (std::size_t i = 1; i <= outputs.size(); ++i) device.outputs.push_back(outputs.get<int>(i));
        std::vector<std::string> all;
        for (const auto& bytes : light::artnet::replies(device, 7)) all.push_back(written(bytes));
        return sol::as_table(all);
    };
    dmx["sacn"] = [](const sol::table& source, int universe, const sol::table& values, int sequence, sol::optional<int> sync, sol::optional<bool> ended) {
        const auto bytes = valuesOf(values);
        return written(light::sacn::data(sourceOf(source), universe, bytes.data(), bytes.size(), static_cast<std::uint8_t>(sequence), sync.value_or(0), ended.value_or(false)));
    };
    dmx["sacn_sync"] = [](const sol::table& source, int universe, int sequence) { return written(light::sacn::sync(sourceOf(source), universe, static_cast<std::uint8_t>(sequence))); };
    dmx["sacn_discovery"] = [](const sol::table& source, const sol::table& universes) {
        std::vector<int> list;
        for (std::size_t i = 1; i <= universes.size(); ++i) list.push_back(universes.get<int>(i));
        std::vector<std::string> all;
        for (const auto& bytes : light::sacn::discovery(sourceOf(source), list)) all.push_back(written(bytes));
        return sol::as_table(all);
    };
    // Ce que BBFx comprend d'un paquet ; rien s'il le refuse.
    dmx["read"] = [&lua](const std::string& protocol, const std::string& hex) -> sol::optional<sol::table> {
        const auto bytes = bytesOf(hex);
        const auto listed = [](const std::uint8_t* values, std::size_t count) { return sol::as_table(std::vector<int>(values, values + count)); };
        if (protocol == "sacn") {
            const auto packet = light::sacn::read(bytes.data(), bytes.size());
            if (!packet) return sol::nullopt;
            return lua.create_table_with("kind", static_cast<int>(packet->kind), "universe", packet->universe, "sequence", packet->sequence, "options", packet->options, "code", packet->startCode,
                                         "name", packet->source.name, "priority", packet->source.priority, "sync", packet->syncUniverse, "values", listed(packet->values, packet->count),
                                         "universes", sol::as_table(packet->universes));
        }
        const auto packet = light::artnet::read(bytes.data(), bytes.size());
        if (!packet) return sol::nullopt;
        return lua.create_table_with("kind", static_cast<int>(packet->kind), "universe", packet->universe, "sequence", packet->sequence, "values", listed(packet->values, packet->count),
                                     "name", packet->device.name, "outputs", sol::as_table(packet->device.outputs));
    };

    // ── Réseau ── Vers ce PC seulement.
    dmx["push"] = [](const std::string& ip, int port, const std::string& bytes, sol::optional<bool> text) {
        if (ip.rfind("127.", 0) != 0) throw std::runtime_error("a test sends only to 127.0.0.1");
        return ArtnetInput::sendRaw(ip, port, text.value_or(false) ? Bytes(bytes.begin(), bytes.end()) : bytesOf(bytes));
    };
    // La dernière adresse hors de ce PC à qui un paquet est parti, ou un texte vide.
    dmx["outside"] = [] { const auto ip = light::DmxSocket::wentOut(); return ip ? light::Endpoint{ip, 0}.address() : std::string(); };
    dmx["packets"] = [] { return static_cast<double>(light::DmxSender::instance().getPackets()); };
    dmx["source"] = [&lua] {
        const auto& source = light::DmxSender::source();
        return lua.create_table_with("cid", written({source.id.begin(), source.id.end()}), "name", source.name);
    };
    dmx["problem"] = [](const std::string& protocol) { return light::DmxReceiver::instance().problem(protocol); };
    dmx["search"] = [] { light::DmxReceiver::instance().search(); };

    // Les routes, avec tous leurs réglages. Une adresse vide, l'envoi groupé du sACN, n'est permise qu'à un essai qui ne sort pas du PC.
    dmx["routes"] = [](const sol::table& wanted) {
        std::vector<light::Route> routes;
        for (std::size_t i = 1; i <= wanted.size(); ++i) {
            const auto one = wanted.get<sol::table>(i);
            light::Route route;
            route.universe = one.get_or("universe", route.universe);
            route.protocol = one.get_or("protocol", route.protocol);
            route.address = one.get_or("address", std::string());
            route.remote = one.get_or("remote", route.remote);
            route.priority = one.get_or("priority", route.priority);
            route.sync = one.get_or("sync", route.sync);
            routes.push_back(std::move(route));
        }
        DmxUniverses::instance().setRoutes(std::move(routes));
    };
    // L'envoi, sans la question du Studio.
    dmx["send"] = [](bool on) {
        if (on && Desk::reach() == Desk::Reach::all) throw std::runtime_error("a test sends only to this PC");
        Desk::instance().setSending(on);
    };

    // ── Enregistrement ── Le bouton de Lights : { step, seconds, universes, changes, bytes, cost, file, error }.
    dmx["record"] = [](sol::optional<bool> on) {
        if (on.value_or(true)) return DmxTapeBar::record();
        light::DmxReceiver::instance().stopRecording();
        return true;
    };
    dmx["recording"] = [&lua] {
        static constexpr const char* kSteps[] = {"idle", "recording", "finishing", "kept", "empty", "failed"};
        const auto state = light::DmxReceiver::instance().getRecording();
        return lua.create_table_with("step", kSteps[static_cast<int>(state.step)], "from", state.startedAt, "seconds", state.seconds, "universes", state.universes,
                                     "changes", static_cast<double>(state.changes), "bytes", static_cast<double>(state.bytes), "cost", state.cost, "file", state.file, "error", state.error);
    };
    // Lit un fichier et le parcourt jusqu'au bout, puis à reculons : ce qu'il dit de lui, ou pourquoi il est refusé.
    dmx["tape"] = [&lua](const std::string& file) {
        try {
            const auto tape = std::make_shared<const light::DmxTape>(file);
            light::DmxTape::Head head(tape);
            for (int i = 0; i <= 40; ++i) head.go(tape->seconds() * (i <= 20 ? i : 40 - i) / 20.0);
            return lua.create_table_with("seconds", tape->seconds(), "from", tape->startedAt(), "universes", tape->universes().size(), "error", "");
        } catch (const std::exception& e) {
            return lua.create_table_with("error", std::string(e.what()));
        }
    };
    dmx["replay_cost"] = [] { return DmxTapeNode::getCost(); };

    // ── Univers ──
    // À appeler depuis un nœud, pendant le calcul de l'image. `how` : fine, intensity, weight, glide, bytes, base, dark, step.
    dmx["write"] = [](const std::string& who, int universe, int channel, float value, sol::optional<sol::table> how) {
        const auto given = [&](const char* name, auto fallback) { return how ? how->get_or(name, fallback) : fallback; };
        auto& universes = DmxUniverses::instance();
        const float weight = given("weight", DmxUniverses::sceneShare()), base = given("base", 0.0f), dark = given("dark", base);
        const bool step = given("step", false);
        if (const int fine = given("fine", 0)) universes.writeFine(who, universe, channel, fine, value, given("intensity", true), weight, base, dark, step);
        else universes.write(who, universe, channel, value, given("bytes", 1), given("intensity", true), weight, given("glide", false), base, dark, step);
    };
    // Chaque mode de chaque fiche livrée, tel que DmxUniverses l'enverrait : { modes, dark, never, master, flashes, rest, full }, où
    // chaque liste nomme ceux qui ne s'éteignent pas, n'ont rien pour le faire, clignotent quand le maître descend, clignotent plus vite que demandé, bougent un
    // canal que rien ne règle, ou ne donnent pas leur lumière.
    dmx["sheets"] = [&lua] { return checkSheets(lua); };
    dmx["shine"] = [](const std::string& who, float light, sol::optional<float> weight) { DmxUniverses::instance().shine(who, light, weight.value_or(DmxUniverses::sceneShare())); };
    dmx["heed"] = [](int universe) { DmxUniverses::instance().heed(universe); };
    dmx["light"] = [&lua] {
        const auto& universes = DmxUniverses::instance();
        return lua.create_table_with("wanted", universes.wantedLight(), "given", universes.givenLight());
    };
    // Boîtiers nommés par les nœuds Art-Net et par Lua : { address, remote, universe }.
    dmx["pages"] = [&lua] {
        auto out = lua.create_table();
        for (const auto& one : DmxUniverses::instance().direct()) out.add(lua.create_table_with("address", one.address, "remote", one.remote, "universe", one.universe));
        return out;
    };

    // Coût : écrire `count` univers pleins (depuis un nœud), en millisecondes ; puis les composer et les remettre au fil d'envoi.
    dmx["fill"] = [](int count, int value) {
        std::vector<std::uint8_t> full(512, static_cast<std::uint8_t>(std::clamp(value, 0, 255)));
        const auto from = SDL_GetTicksNS();
        for (int universe = 1; universe <= count; ++universe) DmxUniverses::instance().writeRaw("fill", universe, 1, full.data(), 512, true, DmxUniverses::sceneShare());
        return static_cast<double>(SDL_GetTicksNS() - from) * 1e-6;
    };
    dmx["cost"] = [] { return DmxUniverses::instance().getCost(); };

    // ── Arrêt brutal ──
    dmx["last_breath"] = [] { light::DmxSender::lastBreath(); };
    dmx["breathe"] = [] { light::DmxSender::breatheAgain(); };
    dmx["prepared"] = [] { return light::DmxSender::getPrepared(); };
    // Une vraie faute : le programme s'arrête, et CrashDump fait son travail. `how` : stack, heap, ou une adresse nulle.
    dmx["crash"] = [](sol::optional<std::string> how) {
        if (how == "stack") overflow(1);
        else if (how == "heap") spoilHeap();
        volatile int* nowhere = nullptr;
        *nowhere = 1;
    };
}

} // namespace bbfx
