#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace bbfx::assistant {

/// Un morceau d'une réponse, dans l'ordre où il est venu : du texte, un outil appelé, un accord demandé, une remarque de BBFx.
struct Piece {
    enum class Kind { Text, Tool, Card, Note } kind = Kind::Text;
    std::string text;               ///< le texte ; pour un outil, ce qu'il a fait ; pour une carte, ce qu'elle demandait
    std::string name;               ///< l'outil
    std::string detail;             ///< ce qui a été demandé et rendu, en entier
    enum class State { Good, Bad, Running } state = State::Good;     ///< carte : validée, refusée, en attente
};

struct Message {
    bool mine = false;              ///< écrit par l'utilisateur
    std::string at;                 ///< date et heure
    std::vector<Piece> pieces;
    std::string provider, model;
    std::string trouble;            ///< ce qui a arrêté la réponse, dans la langue de l'interface
    bool quota = false;             ///< c'est la limite de l'abonnement
    long long sent = 0, received = 0;
    std::string group;              ///< ce que la réponse a changé, dans l'historique
    std::string text() const;       ///< tout son texte
};

struct Conversation {
    std::string id, title, changed;
    bool pinned = false;
    std::map<std::string, std::string> sessions;    ///< celle de chaque fournisseur
    std::map<std::string, std::size_t> known;       ///< messages que cette session connaît déjà
    std::vector<Message> messages;
    bool isEmpty() const { return messages.empty(); }
};

/// Les conversations gardées, un fichier chacune.
class Conversations {
public:
    explicit Conversations(std::filesystem::path folder) : mFolder(std::move(folder)) {}

    /// Une conversation neuve ; rien n'est écrit avant son premier message.
    static Conversation fresh();
    /// `dated` faux : un titre ou une épingle ne la rajeunit pas.
    void save(Conversation& conversation, bool dated = true) const;
    std::optional<Conversation> read(const std::string& id) const;
    void remove(const std::string& id) const;

    struct Line { std::string id, title, changed; bool pinned = false; };
    /// Les épinglées d'abord, puis les plus récentes. `asked` cherche dans les titres et les messages.
    std::vector<Line> list(const std::string& asked = {}) const;

    /// La conversation en Markdown, pour la garder ou l'envoyer.
    static std::string markdown(const Conversation& conversation);

private:
    std::filesystem::path fileOf(const std::string& id) const;
    std::filesystem::path mFolder;

    /// Une conversation déjà lue, et ses mots sans accents ni majuscules : relue seulement si son fichier a changé.
    struct Known { std::filesystem::file_time_type at; Line line; std::string words; };
    mutable std::map<std::string, Known> mKnown;
};

} // namespace bbfx::assistant
