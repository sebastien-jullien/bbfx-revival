#include "CommandPort.h"
#include "../core/Language.h"
#include "../core/Version.h"

#include <cstdlib>
#include <iostream>

namespace bbfx {

static constexpr const char* kThisPC = "127.0.0.1";
static constexpr int kClients = 2, kRemoteClients = 6;

int CommandPort::port() {
    static const int chosen = [] {
        const char* asked = std::getenv("BBFX_COMMAND_PORT");
        const int number = asked ? std::atoi(asked) : 0;
        return number > 1023 && number < 65536 ? number : kPort;
    }();
    return chosen;
}

bool CommandPort::apply(const Access& wanted) {
    Access access = wanted;
    access.remote = wanted.remote && wanted.lock;       // jamais de réseau sans mot de passe
    if (isOpen() && access == mAccess) return true;
    // Changer le mot de passe ou les droits ferme les connexions des autres PC.
    close();
    mAccess = access;
    if (!access.local && !access.remote) return true;
    mServer = std::make_unique<TcpServer>(port(), access.remote ? kRemoteClients : kClients,
                                          access.remote ? TcpServer::ALL_INTERFACES : TcpServer::LOCAL_ONLY);
    mServer->reportVisits(true);
    mServer->waitAnswers(true);
    if (access.remote)
        mDoor = std::make_unique<Door>("commands", BBFX_VERSION_STRING, "-", *access.lock,
                                       [lock = *access.lock](const std::string& who) { return who == "password" ? std::optional(lock) : std::nullopt; });
    if (mServer->start()) {
        std::cout << "[ShellServer] TCP server started on port " << port() << std::endl;
        return true;
    }
    close();
    std::cerr << "[ShellServer] port " << port() << " is not available" << std::endl;
    return false;
}

void CommandPort::close() {
    if (mServer) {
        mServer->stop();
        std::cout << "[ShellServer] Stopped" << std::endl;
    }
    mServer.reset();
    mDoor.reset();
    mLocal.clear();
}

std::vector<CommandPort::Visitor> CommandPort::getVisitors() const {
    std::vector<Visitor> out;
    for (const auto& [client, address] : mLocal) out.push_back({client, address, true, true});
    if (mDoor)
        for (const auto& [client, guest] : mDoor->getGuests()) out.push_back({client, guest.address, false, guest.inside});
    return out;
}

void CommandPort::dismiss(int client) {
    if (!mServer) return;
    mServer->disconnect(client);
    if (mDoor) mDoor->leave(client);
    mLocal.erase(client);
}

void CommandPort::answer(int client, const std::string& text) {
    if (mLocal.count(client)) mServer->send(client, text);
    else if (const auto line = mDoor ? mDoor->wrap(client, text) : std::string(); !line.empty()) mServer->send(client, line);
}

void CommandPort::poll() {
    if (!isOpen()) return;
    const auto news = [this](const std::string& text) {
        std::cout << "[ShellServer] " << text << std::endl;
        if (onNews) onNews(text);
    };
    for (const auto& message : mServer->poll()) {
        // Une commande a pu fermer le port.
        if (!isOpen()) return;
        const int client = message.clientId;
        const bool local = mAccess.local && message.address == kThisPC;
        if (message.kind == TcpServer::Kind::Left) {
            if (mDoor) {
                const auto guest = mDoor->getGuests().find(client);
                if (guest != mDoor->getGuests().end() && guest->second.inside) news(trWith("{} disconnected", message.address));
                mDoor->leave(client);
            }
            mLocal.erase(client);
            continue;
        }
        if (message.kind == TcpServer::Kind::Arrived) {
            if (local) {
                mLocal[client] = message.address;
                continue;
            }
            if (!mDoor) {
                mServer->disconnect(client);
                continue;
            }
        }
        std::string text = message.text;
        if (!local) {
            if (!mDoor) continue;
            const auto reading = message.kind == TcpServer::Kind::Arrived ? mDoor->arrive(client, message.address) : mDoor->read(client, text);
            if (!reading.answer.empty()) mServer->send(client, reading.answer);
            if (!reading.why.empty()) news(trWith("{} was refused: {}", message.address, spokenRefusal(reading.why)));
            if (reading.entered) news(trWith("{} can send commands", message.address));
            if (reading.close) mServer->disconnect(client);
            if (!reading.text) continue;
            text = *reading.text;
        }
        if (text.empty() || !run) continue;
        std::cout << "[ShellServer] Client " << client << ": " << text << std::endl;
        answer(client, run(text, !local && !mAccess.full));
    }
    if (mDoor)
        for (const int client : mDoor->late()) {
            mDoor->leave(client);
            mServer->disconnect(client);
        }
}

} // namespace bbfx
