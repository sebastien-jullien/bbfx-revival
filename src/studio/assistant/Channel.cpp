#include "Channel.h"
#include "../../core/PlainText.h"
#include "../../core/Version.h"
#include "../../network/Secret.h"
#include "../../network/TcpServer.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <utility>

namespace bbfx::assistant {

namespace fs = std::filesystem;
using nlohmann::json;

static constexpr int kGuests = 8;               // programmes branchés à la fois
static constexpr std::size_t kRemembered = 200; // appels montrés par le panneau Network
static constexpr int kDaysKept = 14;            // fichiers du journal

static std::string now(const char* format) {
    const std::time_t at = std::time(nullptr);
    char text[32] = {};
    std::strftime(text, sizeof(text), format, std::localtime(&at));
    return text;
}

/// Une ligne de JSON. Un texte mal codé n'arrête rien : la lettre fautive est remplacée.
static std::string lineOf(const json& value) { return value.dump(-1, ' ', false, json::error_handler_t::replace); }

Channel::Channel(fs::path folder) : mFolder(std::move(folder)) {}

Channel::~Channel() { close(); }

bool Channel::open() {
    if (mServer) return true;
    std::error_code ec;
    fs::create_directories(pictures(), ec);
    // Restées d'un arrêt brutal. Un autre BBFx ouvert se sert du même dossier : ce qui est récent reste.
    const auto old = fs::file_time_type::clock::now() - std::chrono::hours(1);
    const auto clean = [&](const fs::path& folder, const std::string& start) {
        std::error_code none;
        for (const auto& entry : fs::directory_iterator(folder, ec))
            if (entry.path().filename().string().starts_with(start) && fs::last_write_time(entry.path(), none) < old && !none) fs::remove(entry.path(), none);
    };
    clean(pictures(), "");
    clean(mFolder, "canal-");                                   // un BBFx ouvert récrit le sien aussitôt
    // Un journal par jour ; les plus vieux s'en vont.
    std::vector<fs::path> days;
    for (const auto& entry : fs::directory_iterator(mFolder, ec))
        if (entry.path().filename().string().rfind("journal-", 0) == 0) days.push_back(entry.path());
    std::sort(days.begin(), days.end());
    for (std::size_t i = 0; i + kDaysKept < days.size(); ++i) fs::remove(days[i], ec);

    auto server = std::make_unique<TcpServer>(0, kGuests);
    server->reportVisits(true);
    if (!server->start()) return false;
    mPort = server->port();
    mKey = secret::hex(secret::random(32));
    if (!publish(ownFile()) || !publish(file())) {
        std::cerr << "[Assistant] " << file().string() << " could not be written" << std::endl;
        fs::remove(ownFile(), ec);
        server->stop();
        mPort = 0;
        mKey.clear();
        return false;
    }
    mServer = std::move(server);
    return true;
}

bool Channel::publish(const fs::path& to) const {
    return secret::writeForMeOnly(to, json{{"address", TcpServer::LOCAL_ONLY}, {"port", mPort}, {"key", mKey}, {"version", kVersionString}}.dump(2));
}

void Channel::close() {
    if (!mServer) return;
    while (!mGuests.empty()) leave(mGuests.begin()->first);
    mServer->stop();
    mServer.reset();
    *std::exchange(mAlive, std::make_shared<bool>(true)) = false;        // une réponse tardive n'a plus où aller
    std::error_code ec;
    fs::remove(ownFile(), ec);
    for (const auto& one : std::exchange(mGiven, {})) fs::remove(pictures() / one, ec);
    // Un BBFx ouvert depuis y a mis sa propre clé : ce fichier est le sien.
    std::ifstream in(file(), std::ios::binary);
    const auto place = json::parse(in, nullptr, false);
    in.close();
    if (!place.is_object() || place.value("key", json()) == json(mKey)) fs::remove(file(), ec);
    mPort = 0;
    mKey.clear();
}

void Channel::poll() {
    if (!mServer) return;
    for (const auto& message : mServer->poll()) {
        if (message.kind == TcpServer::Kind::Arrived) mGuests[message.clientId];
        else if (message.kind == TcpServer::Kind::Left) leave(message.clientId);
        else if (mServer && mGuests.contains(message.clientId)) read(message.clientId, message.text);
    }
    // Un autre BBFx fermé a pu emporter ce fichier : celui qui reste ouvert le remet.
    if (const auto at = std::chrono::steady_clock::now(); mServer && at - mLooked > std::chrono::seconds(2)) {
        mLooked = at;
        std::error_code ec;
        for (const auto& one : {ownFile(), file()})
            if (!fs::exists(one, ec)) publish(one);
    }
}

void Channel::leave(int client) {
    const auto guest = mGuests.find(client);
    if (guest == mGuests.end()) return;
    for (auto& [id, dropped] : guest->second.pending) *dropped = true;
    std::error_code ec;
    for (const auto& picture : guest->second.pictures) fs::remove(pictures() / picture, ec);
    mGuests.erase(guest);
}

void Channel::send(int client, const json& line) {
    if (mServer) mServer->send(client, lineOf(line));
}

void Channel::read(int client, const std::string& line) {
    auto& guest = mGuests.at(client);
    const auto asked = json::parse(line, nullptr, false);
    const auto textOf = [&](const char* name) {
        const auto it = asked.find(name);
        return it != asked.end() && it->is_string() ? it->get<std::string>() : std::string();
    };
    if (!guest.inside) {
        if (!asked.is_object() || !secret::same(textOf("key"), mKey)) {
            note(asked.is_object() ? textOf("client") : std::string(), {}, "wrong key");
            send(client, {{"ok", false}, {"code", "key"}, {"error", "The key is wrong."}});
            mServer->disconnect(client);
            return;
        }
        guest.inside = true;
        guest.client = beginningOf(textOf("client"), 60);
        guest.conversation = textOf("conversation");
        send(client, {{"ok", true}, {"version", kVersionString}});
        return;
    }
    if (!asked.is_object() || !asked.contains("id")) {
        send(client, {{"ok", false}, {"code", "invalid"}, {"error", "One JSON object per line, with an id."}});
        return;
    }
    const json id = asked["id"];
    const std::string key = lineOf(id);
    if (asked.value("cancel", json(false)) == json(true)) {
        if (const auto it = guest.pending.find(key); it != guest.pending.end()) {
            *it->second = true;
            guest.pending.erase(it);
        }
        return;
    }
    Call call;
    call.conversation = guest.conversation;
    call.client = guest.client;
    call.name = textOf("tool");
    call.args = asked.contains("args") ? asked["args"] : json::object();
    call.dropped = std::make_shared<bool>(false);
    guest.pending[key] = call.dropped;
    call.waiting = [this, alive = mAlive, client, id, dropped = call.dropped] {
        if (*alive && !*dropped) send(client, {{"id", id}, {"waiting", "card"}});
    };
    call.answer = [this, alive = mAlive, client, id, key, dropped = call.dropped](const Reply& reply) {
        if (!*alive || *dropped) return;
        const auto it = mGuests.find(client);
        if (it == mGuests.end()) return;
        it->second.pending.erase(key);
        json out = {{"id", id}, {"ok", reply.ok}, {reply.ok ? "text" : "error", reply.text}};
        if (!reply.ok) out["code"] = reply.code;
        if (!reply.picture.empty()) {
            out["picture"] = reply.picture;
            it->second.pictures.push_back(reply.picture);
        }
        send(client, out);
    };
    submit(std::move(call));
}

void Channel::submit(Call call) {
    // Une seule réponse, notée au journal, et jamais plus longue que prévu.
    const auto deliver = [this, alive = mAlive, answered = std::make_shared<bool>(false), answer = std::move(call.answer), seen = std::make_shared<const Call>(call)](Reply reply) {
        if (*answered) return;
        *answered = true;
        if (const Tool* tool = findTool(seen->name)) reply.text = shortened(reply.text, tool->most);
        if (*alive) {
            if (!reply.picture.empty()) mGiven.push_back(reply.picture);
            note(seen->client, seen->name, reply.ok ? "ok" : reply.code + ": " + beginningOf(reply.text, 160));
            if (ended) ended(*seen, reply);
        }
        if (answer) answer(std::move(reply));
    };
    call.answer = deliver;
    if (!call.dropped) call.dropped = std::make_shared<bool>(false);
    if (!call.waiting) call.waiting = [] {};
    if (forbids)
        if (auto refusal = forbids(call)) return deliver(std::move(*refusal));
    call.tool = findTool(call.name);
    if (!call.tool) return deliver(Reply::refused("closed", "\"" + call.name + "\" is not a tool of BBFx."));
    if (auto why = wrongArgument(*call.tool, call.args); !why.empty()) return deliver(Reply::refused("invalid", std::move(why)));
    if (began) began(call);
    try {
        if (run) run(std::move(call));
        else deliver(Reply::refused("busy", "BBFx is not ready."));
    } catch (const std::exception& e) {
        deliver(Reply::refused("invalid", e.what()));
    }
}

fs::path Channel::journalFile() const { return mFolder / ("journal-" + now("%Y-%m-%d") + ".log"); }

void Channel::note(const std::string& client, const std::string& tool, const std::string& outcome) {
    std::string said = outcome;
    std::replace(said.begin(), said.end(), '\n', ' ');
    mJournal.push_back({now("%H:%M:%S"), client, tool, said});
    if (mJournal.size() > kRemembered) mJournal.pop_front();
    std::error_code none;
    fs::create_directories(mFolder, none);           // un appel refusé avant la première ouverture se note aussi
    if (std::ofstream out{journalFile(), std::ios::app}) out << now("%Y-%m-%d %H:%M:%S") << '\t' << client << '\t' << tool << '\t' << said << '\n';
}

} // namespace bbfx::assistant
