#include "NetworkConsole.h"

#include "SettingsManager.h"
#include "ShowCamera.h"
#include "StudioApp.h"
#include "../core/Preload.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../core/UserPaths.h"
#include "../midi/MidiClock.h"
#include "../timing/TempoManager.h"

#include <sol/sol.hpp>

#include <chrono>
#include <memory>

namespace bbfx {

namespace {

/// Un autre PC qui envoie des commandes, joué depuis celui-ci.
struct TestVisitor {
    LineClient client;
    Visitor visitor;
    std::string password, refusal;
    std::vector<std::string> answers;
    std::vector<std::string> wire;      // tout ce qui a voyagé, dans les deux sens
    bool asked = false, inside = false;

    void send(const std::string& line) {
        wire.push_back(line);
        client.send(line);
    }

    void update() {
        for (const auto& event : client.poll()) {
            if (event.kind == LineClient::Kind::Line) wire.push_back(event.text);
            if (event.kind == LineClient::Kind::Lost) {
                inside = asked = false;
            } else if (event.kind == LineClient::Kind::Line && inside) {
                answers.push_back(visitor.lines().open(event.text).value_or("unsigned: " + event.text));
            } else if (event.kind == LineClient::Kind::Line && asked) {
                inside = visitor.settle(event.text);
                refusal = visitor.getRefusal();
            } else if (event.kind == LineClient::Kind::Line) {
                answers.push_back(event.text);
                const auto greeting = Visitor::parse(event.text);
                if (!greeting) refusal = event.text;
                asked = greeting.has_value();
                if (asked) send(visitor.answer(*greeting, "password", password, false));
            }
        }
    }
};

} // namespace

void NetworkConsole::install(sol::state& lua, StudioApp& app) {
    sol::table dbg = lua["dbg"];
    static auto* studio = &app;
    const auto link = []() -> ShowLink& { return studio->getSharedShow().getLink(); };

    // ── Un spectacle, plusieurs PC ──
    dbg["link_lead"] = [link] { return link().lead(); };
    dbg["link_join"] = [link](const std::string& address, const sol::optional<std::string>& code) { link().join(address, code.value_or("")); };
    dbg["link_stop"] = [link] { link().stop(); };
    dbg["link_forget"] = [link] { link().forgetAll(); };
    dbg["link_friends"] = [link](const sol::optional<std::string>& text) {
        if (text) link().fromJson(nlohmann::json::parse(*text, nullptr, false));
        return link().toJson().dump();
    };
    dbg["link_look"] = [link](bool on) { link().look(on); };
    dbg["link_dismiss"] = [link](int client) { link().dismiss(client); };
    dbg["link_name"] = [link](const std::string& name) { link().setName(name); };
    dbg["link_mute"] = [link](bool on) { link().cut(on); };
    dbg["link_version"] = [link](const std::string& version) { link().setVersion(version); };
    dbg["link_skew"] = [](double seconds) { LinkClock::setSkew(seconds); };
    dbg["link_fader"] = [](int index, bool on) { studio->getSharedShow().faders.at(static_cast<std::size_t>(index - 1)) = on; };
    dbg["link_state"] = [&lua, link] {
        auto& l = link();
        sol::table out = lua.create_table();
        out["role"] = l.getRole() == ShowLink::Role::Leader ? "leader" : l.getRole() == ShowLink::Role::Follower ? "follower" : "alone";
        out["code"] = l.getCode();
        out["linked"] = l.isLinked();
        out["leader"] = l.getLeaderName();
        out["error"] = l.getError();
        out["paired"] = l.getFriendCount();
        out["round_trip"] = l.getRoundTrip();
        const auto& transport = Transport::instance();
        out["following"] = transport.isFollowing();
        out["beat_error"] = transport.getError();
        sol::table guests = lua.create_table(), found = lua.create_table();
        for (const auto& guest : l.getGuests())
            guests.add(lua.create_table_with("client", guest.client, "name", guest.name, "address", guest.address, "error", guest.error, "round_trip", guest.roundTrip));
        for (const auto& one : l.getFound())
            found.add(lua.create_table_with("name", one.name, "address", one.address, "version", one.version, "port", one.port));
        out["guests"] = guests;
        out["found"] = found;
        return out;
    };
    dbg["link_notes"] = [] {
        const auto& notes = studio->getNetworkPanel().getNotes();
        return sol::as_table(std::vector<std::string>(notes.begin(), notes.end()));
    };

    // ── Commandes venues d'un autre PC ──
    dbg["remote_set"] = [](bool on, const sol::optional<std::string>& password, const sol::optional<bool>& full) {
        auto settings = SettingsManager::instance().get();
        settings.remoteCommands = on;
        settings.remoteFullAccess = full.value_or(false);
        if (password) settings.remoteKey = password->empty() ? std::string() : DoorLock::forPassword(*password).toText();     // vide : oublié
        SettingsManager::instance().set(settings);
        SettingsManager::instance().save();
        studio->applyCommandPort();
    };
    dbg["remote_open"] = [] { return studio->getCommandPort().isRemote(); };
    dbg["remote_visitors"] = [&lua] {
        sol::table out = lua.create_table();
        for (const auto& v : studio->getCommandPort().getVisitors())
            out.add(lua.create_table_with("client", v.client, "address", v.address, "this_pc", v.local, "inside", v.inside));
        return out;
    };
    dbg["remote_dismiss"] = [](int client) { studio->getCommandPort().dismiss(client); };

    static std::vector<std::unique_ptr<TestVisitor>> visitors;
    dbg["visitor"] = [](const std::string& password, const sol::optional<std::string>& from) {
        visitors.push_back(std::make_unique<TestVisitor>());
        visitors.back()->password = password;
        visitors.back()->client.start("127.0.0.1", CommandPort::port(), from.value_or("127.0.0.2"));
        return visitors.size();
    };
    dbg["visitor_say"] = [](std::size_t index, const std::string& text, const sol::optional<bool>& unsignedLine) {
        auto& one = *visitors.at(index - 1);
        one.send(unsignedLine.value_or(false) ? text : one.visitor.lines().wrap(text));
    };
    dbg["visitor_state"] = [&lua](std::size_t index) {
        auto& one = *visitors.at(index - 1);
        one.update();
        return lua.create_table_with("connected", one.client.isConnected(), "inside", one.inside, "refusal", one.refusal, "answers", sol::as_table(one.answers), "wire", sol::as_table(one.wire));
    };
    dbg["visitors_leave"] = [] { visitors.clear(); };

    // ── Horloges ──
    /// Secondes de l'horloge du PC, la même pour tous les programmes ouverts.
    dbg["loading"] = [] { return Preload::instance().getPending(); };
    /// Vrai tant que quelque chose de demandé n'est pas encore à l'image.
    dbg["waiting"] = [] { return Preload::instance().isWaiting(); };
    dbg["steady"] = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    /// Qui bat la mesure : « manual » ou « midi_clock ».
    dbg["clock_source"] = [](const sol::optional<std::string>& source) {
        auto& tempo = TempoManager::instance();
        if (source) tempo.setSource(TempoManager::sourceFromString(*source));
        return TempoManager::sourceName(tempo.getSource());
    };
    /// Ce que joue le show à cet instant.
    dbg["show_state"] = [&lua] {
        const auto* time = RootTimeNode::instance();
        const auto& scene = Stages::instance().getMix().to;
        const auto shot = ShowCamera::instance().getShown();
        return lua.create_table_with("beat", time->getExactBeat(), "bpm", time->getBPM(), "paused", Transport::instance().isPaused(), "at", Transport::instance().getInstant(),
                                     "scene", scene ? scene->getName() : "", "shot", shot ? shot->first : "");
    };
    dbg["settings_path"] = [] { return UserPaths::settingsFile("settings.json").generic_string(); };
    dbg["midi_clock"] = [&lua] {
        auto& clock = MidiClock::instance();
        const auto now = clock.now();
        return lua.create_table_with("heard", clock.isHeard(), "bpm", clock.getBPM(), "beat", now ? now->beat : -1.0, "playing", now && now->playing);
    };
}

} // namespace bbfx
