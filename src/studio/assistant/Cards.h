#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace bbfx::assistant {

/// Un accord demandé à l'utilisateur. Tout y est écrit par BBFx, dans la langue de l'interface : le modèle ne
/// choisit ni le titre, ni les lignes.
struct Card {
    int id = 0;
    std::string conversation;               ///< vide : un autre programme d'IA
    std::string client;
    std::string title;                      ///< ce qui sera fait
    std::vector<std::string> lines;         ///< les détails, un par ligne
    std::string note;                       ///< ce que le modèle en dit, montré comme tel
    std::string code;                       ///< montré en entier
    std::string accept;                     ///< texte du bouton qui valide
};

enum class Answer { Accepted, Refused, Expired };

/// Les cartes en attente. Une carte sans réponse expire ; celle que plus personne n'attend disparaît.
class Cards {
public:
    using Clock = std::chrono::steady_clock;
    using Then = std::function<void(Answer)>;

    int ask(Card card, std::shared_ptr<bool> dropped, Then then);
    void answer(int id, Answer given);
    /// Refuse les cartes de cette conversation : la réponse est arrêtée.
    void refuseAll(const std::string& conversation);
    void update();

    std::vector<const Card*> list() const;
    const Card* find(int id) const;
    /// Secondes avant que cette carte expire.
    double timeLeft(int id) const;

    std::chrono::seconds patience{600};
    /// Pour garder la trace d'un accord dans la conversation. Une carte abandonnée compte comme expirée.
    std::function<void(const Card&)> asked;
    std::function<void(const Card&, Answer)> answered;

private:
    struct Waiting { Card card; std::shared_ptr<bool> dropped; Then then; Clock::time_point until; };
    std::vector<Waiting> mWaiting;
    int mLast = 0;
};

} // namespace bbfx::assistant
