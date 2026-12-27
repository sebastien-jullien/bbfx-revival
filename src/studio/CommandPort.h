#pragma once

#include "../network/Door.h"
#include "../network/TcpServer.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

/// Port 33195 : des lignes de Lua venues d'autres programmes, une réponse par ligne.
///
/// Ce PC (127.0.0.1) entre sans clé. Un autre PC n'entre que si l'utilisateur l'a permis, prouve qu'il
/// connaît le mot de passe, et signe chaque ligne (Door). Il n'a alors qu'une liste de commandes sans
/// fichiers ni programmes, sauf accès complet donné à part.
class CommandPort {
public:
    static constexpr int kPort = 33195;
    /// Le port de ce BBFx : `BBFX_COMMAND_PORT` en donne un autre, pour des essais à côté d'un Studio ouvert.
    static int port();

    struct Access {
        bool local = true;
        bool remote = false;
        bool full = false;              ///< un autre PC a les mêmes droits que celui-ci
        std::optional<DoorLock> lock;       ///< mot de passe demandé aux autres PC
        bool operator==(const Access&) const = default;
    };
    /// Applique ces droits. Faux si le port est pris par un autre programme.
    bool apply(const Access& access);
    void poll();
    void close();

    bool isOpen() const { return mServer && mServer->isRunning(); }
    /// D'autres PC peuvent se présenter en ce moment.
    bool isRemote() const { return isOpen() && mAccess.remote; }

    struct Visitor { int client; std::string address; bool local, inside; };
    std::vector<Visitor> getVisitors() const;
    void dismiss(int client);

    /// Exécute une ligne et rend la réponse ; `limited` : pour un autre PC sans accès complet.
    std::function<std::string(const std::string& text, bool limited)> run;
    std::function<void(const std::string&)> onNews;

private:
    void answer(int client, const std::string& text);

    Access mAccess;
    std::unique_ptr<TcpServer> mServer;
    std::unique_ptr<Door> mDoor;
    std::map<int, std::string> mLocal;      ///< clients de ce PC, et leur adresse
};

} // namespace bbfx
