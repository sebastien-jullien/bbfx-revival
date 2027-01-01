#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

/// Entrée d'une connexion venue du réseau : prouver que l'on a la clé, puis signer chaque ligne.
///
/// Le visiteur ne transmet ni le mot de passe, ni rien qui permette de le rejouer. Le serveur prouve
/// à son tour qu'il connaît la clé. Une ligne ajoutée, changée ou répétée en route est refusée.
///
///   serveur   BBFX <objet> <version> <sel> <tours> <hasard> <identité>
///   visiteur  KEY <qui> <hasard> <preuve>
///   serveur   OPEN <preuve>            ou   NO <raison>
///   ensuite   <numéro> <signature> <texte>
namespace bbfx {

/// Ce que le serveur garde d'une clé : assez pour la reconnaître, pas assez pour la donner.
struct DoorLock {
    std::string salt, storedKey, serverKey;
    unsigned rounds = 0;

    static constexpr unsigned kRounds = 20000;
    static DoorLock forPassword(const std::string& password);
    /// Clé partagée déjà longue et tirée au hasard : pas besoin de la ralentir.
    static DoorLock forRoot(const std::string& root);
    std::string toText() const;                                 ///< une ligne, pour les réglages
    static std::optional<DoorLock> fromText(const std::string& text);
    bool operator==(const DoorLock&) const = default;
};

/// Ce que sait le visiteur : la clé, ou le mot de passe étiré une fois le sel connu.
struct Key {
    std::string clientKey, storedKey, serverKey;
    static Key fromRoot(const std::string& root);
};

/// Les lignes échangées une fois la porte ouverte.
class SignedLines {
public:
    SignedLines() = default;
    SignedLines(std::string key, bool server) : mKey(std::move(key)), mMine(server ? 's' : 'v'), mTheirs(server ? 'v' : 's') {}
    std::string wrap(const std::string& text);
    /// Le texte signé, ou rien si la ligne n'est pas de l'autre côté de cette connexion.
    std::optional<std::string> open(const std::string& line);
    const std::string& getKey() const { return mKey; }

private:
    std::string signature(char side, std::uint64_t number, const std::string& text) const;
    std::string mKey;
    char mMine = 's', mTheirs = 'v';
    std::uint64_t mSent = 0, mSeen = 0;
};

/// Côté serveur.
class Door {
public:
    /// Rend la serrure de celui qui se présente, ou rien s'il est inconnu.
    using Find = std::function<std::optional<DoorLock>(const std::string& who)>;
    /// `open` : la serrure annoncée à l'arrivée, celle du mot de passe ou du code.
    Door(std::string purpose, std::string version, std::string identity, DoorLock open, Find find);

    struct Guest {
        std::string address, who;
        bool inside = false;
        std::chrono::steady_clock::time_point since;
    };
    struct Reading {
        std::optional<std::string> text;    ///< ligne reçue, authentifiée
        std::string answer;                 ///< à renvoyer telle quelle
        bool entered = false, close = false;
        std::string why;                    ///< refus, pour le journal
    };
    Reading arrive(int client, const std::string& address);
    Reading read(int client, const std::string& line);
    void leave(int client);
    /// Visiteurs qui tardent à présenter leur clé.
    std::vector<int> late() const;

    /// Texte signé pour ce visiteur ; vide s'il n'est pas entré.
    std::string wrap(int client, const std::string& text);
    /// Clé de cette connexion, dont l'heure et le jumelage se servent.
    std::string sessionKey(int client) const;
    const std::map<int, Guest>& getGuests() const { return mGuests; }
    /// Secondes de blocage qu'il reste à cette adresse.
    int blockedFor(const std::string& address) const;

    static constexpr int kTries = 5;
    static constexpr std::chrono::seconds kBlock{60}, kPatience{15};

private:
    struct Watch { int failures = 0; std::chrono::steady_clock::time_point until{}; };
    Reading refuse(int client, const std::string& why);

    std::string mPurpose, mVersion, mIdentity;
    DoorLock mOpen;
    Find mFind;
    std::map<int, Guest> mGuests;
    std::map<int, std::string> mChallenges;
    std::map<int, SignedLines> mLines;
    std::map<std::string, Watch> mWatch;
};

/// La raison d'un refus, telle qu'elle voyage, dans la langue de l'interface.
std::string spokenRefusal(const std::string& why);

/// Côté visiteur : à nourrir des lignes reçues jusqu'à `isOpen()`.
class Visitor {
public:
    struct Greeting { std::string purpose, version, salt, nonce, identity; unsigned rounds = 0; };
    static std::optional<Greeting> parse(const std::string& line);
    /// Réponse à l'accueil, avec un mot de passe ou une clé partagée.
    std::string answer(const Greeting& greeting, const std::string& who, const std::string& passwordOrRoot, bool root);
    /// Lit la décision du serveur. Vrai s'il a ouvert et prouvé qu'il connaît la clé.
    bool settle(const std::string& line);
    bool isOpen() const { return mOpen; }
    const std::string& getRefusal() const { return mRefusal; }
    SignedLines& lines() { return mLines; }

private:
    std::string mTalk, mRefusal;
    Key mKey;
    SignedLines mLines;
    bool mOpen = false;
};

} // namespace bbfx
