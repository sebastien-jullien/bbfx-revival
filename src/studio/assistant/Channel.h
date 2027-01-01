#pragma once

#include "Catalogue.h"

#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {
class TcpServer;
}

namespace bbfx::assistant {

/// Ce que rend un outil.
struct Reply {
    bool ok = true;
    std::string text;           ///< pour le modèle, en anglais
    std::string code;           ///< d'un refus : closed, invalid, refused, expired, limit, busy
    std::string picture;        ///< nom d'une image du dossier `pictures`
    std::string said;           ///< pour la conversation : « a créé 4 nœuds », dans la langue de l'interface

    static Reply done(std::string text, std::string said = {}) { return {true, std::move(text), {}, {}, std::move(said)}; }
    static Reply refused(std::string code, std::string text) { return {false, std::move(text), std::move(code), {}, {}}; }
};

/// Un outil demandé. La réponse se donne tout de suite ou plus tard, une seule fois.
struct Call {
    std::string conversation;       ///< vide : un autre programme d'IA
    std::string client;             ///< le nom qu'il a donné
    std::string name;               ///< l'outil demandé, même s'il n'existe pas
    const Tool* tool = nullptr;     ///< donné par `submit`, une fois le nom reconnu
    nlohmann::json args;
    std::function<void(Reply)> answer;
    std::function<void()> waiting;          ///< dit au programme qu'une carte attend l'utilisateur
    std::shared_ptr<bool> dropped;          ///< vrai quand plus personne n'attend la réponse
};

/// La boucle locale : le point d'entrée du pont, sur ce PC seulement. Du JSON, une demande par ligne ; la
/// première présente la clé. Port et clé sont neufs à chaque ouverture.
class Channel {
public:
    explicit Channel(std::filesystem::path folder);
    ~Channel();

    /// Ouvre, ou ferme. Rend faux si le système refuse.
    bool open();
    void close();
    bool isOpen() const { return mServer != nullptr; }

    int port() const { return mPort; }
    const std::string& key() const { return mKey; }
    /// L'adresse et la clé, pour un autre programme d'IA. Avec deux BBFx ouverts, ce sont celles du dernier ouvert.
    std::filesystem::path file() const { return mFolder / "canal.json"; }
    /// Les mêmes, pour l'assistant de ce BBFx : deux BBFx ouverts ont chacun le leur.
    std::filesystem::path ownFile() const { return mFolder / ("canal-" + std::to_string(mPort) + ".json"); }
    std::filesystem::path pictures() const { return mFolder / "pictures"; }

    /// Une fois par image : lit les demandes et les passe, dans l'ordre.
    void poll();
    int visitors() const { return static_cast<int>(mGuests.size()); }

    /// Ce qui interdit cet appel : autres programmes refusés, trop d'outils demandés… Rien s'il peut passer.
    std::function<std::optional<Reply>(const Call&)> forbids;
    std::function<void(Call)> run;
    /// Un appel accepté commence ; n'importe quel appel a sa réponse. Pour le montrer dans la conversation.
    std::function<void(const Call&)> began;
    std::function<void(const Call&, const Reply&)> ended;

    /// Passe un appel par les mêmes contrôles, sans le réseau : c'est le chemin d'un service en ligne.
    void submit(Call call);

    /// Les derniers appels, refus compris ; le fichier du jour les garde aussi.
    struct Entry { std::string at, client, tool, outcome; };
    const std::deque<Entry>& journal() const { return mJournal; }
    std::filesystem::path journalFile() const;

private:
    struct Guest {
        bool inside = false;
        std::string client, conversation;
        std::map<std::string, std::shared_ptr<bool>> pending;       // demandes en attente, sous leur identifiant
        std::vector<std::string> pictures;                          // photos qui lui ont été rendues
    };
    void read(int client, const std::string& line);
    void send(int client, const nlohmann::json& line);
    void leave(int client);
    void note(const std::string& client, const std::string& tool, const std::string& outcome);
    bool publish(const std::filesystem::path& to) const;

    std::filesystem::path mFolder;
    std::unique_ptr<TcpServer> mServer;
    std::shared_ptr<bool> mAlive = std::make_shared<bool>(true);
    std::string mKey;
    int mPort = 0;
    std::map<int, Guest> mGuests;
    std::deque<Entry> mJournal;
    std::chrono::steady_clock::time_point mLooked;              // dernier contrôle des deux fichiers
    std::vector<std::string> mGiven;                            // photos rendues par ce BBFx, à effacer en partant
};

} // namespace bbfx::assistant
