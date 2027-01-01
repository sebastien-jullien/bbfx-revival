#pragma once

#include "Cards.h"
#include "Channel.h"
#include "Photographer.h"
#include "../commands/CommandManager.h"

#include <sol/forward.hpp>

#include <chrono>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace bbfx {
class AnimationNode;
class StudioApp;
struct MidiLearnTarget;
struct ParamDef;
struct PortRef;
}

namespace bbfx::assistant {

class Documentation;
class Pointer;
class Tools;
struct Outcome;

/// Un accord à demander, et ce qui est fait une fois qu'il est donné.
struct Request {
    std::string title;
    std::vector<std::string> lines;
    std::string note;               ///< ce que le modèle en dit
    std::string code;
    std::string accept;             ///< texte du bouton qui valide
    std::function<Outcome()> act;
};

/// Une réponse qui demande plusieurs images : appelée à chacune, jusqu'à ce qu'elle rende quelque chose.
using Later = std::function<std::optional<Reply>()>;

/// Ce que donne un outil : sa réponse, une attente, ou une carte.
struct Outcome {
    std::variant<Reply, Later, Request> is;
    Outcome(Reply reply) : is(std::move(reply)) {}
    Outcome(Later later) : is(std::move(later)) {}
    Outcome(Request request) : is(std::move(request)) {}
};

/// Ce qu'un outil a sous la main.
struct Desk {
    StudioApp& app;
    sol::state& lua;
    Tools& tools;
    const Call& call;
};

/// Ce qui va être fait, en clair : le titre et les lignes d'une carte. Sans titre, aucune carte n'est utile.
struct Told {
    std::string title;
    std::vector<std::string> lines;
};

/// Un outil : son travail, et comment l'annoncer quand un spectacle est en cours.
struct Work {
    std::function<Outcome(const Desk&, const nlohmann::json&)> run;
    std::function<Told(const Desk&, const nlohmann::json&)> tell;
};
using Works = std::map<std::string, Work, std::less<>>;

void addSeeing(Works& works);       // voir : état, nœuds, image, musique, matériel
void addFinding(Works& works);      // chercher : contenus, types, commandes, documentation
void addBuilding(Works& works);     // construire, régler, relier
void addPlaying(Works& works);      // jouer et montrer
void addFiling(Works& works);       // sorties, fichiers, code
void addLighting(Works& works);     // lumière de scène : bibliothèque, lampes, adresses, couches, looks, pupitre

/// Fait les outils demandés par la boucle locale, dans le fil de l'image, et tient les cartes d'accord.
class Tools {
public:
    Tools(StudioApp& app, sol::state& lua, Channel& channel);
    ~Tools();

    /// À brancher sur `Channel::run`.
    void run(Call call);
    /// Une fois par image, entre deux images.
    void update();
    /// La fenêtre vient d'être dessinée, avant d'être montrée.
    void windowDrawn(int width, int height) { mPhotographer.windowDrawn(width, height); }
    /// Pendant le dessin de l'interface : le cadre autour d'un réglage montré.
    void draw();
    /// À appeler tant que le contexte graphique existe.
    void release();

    Cards& cards() { return mCards; }
    Photographer& photographer() { return mPhotographer; }
    Channel& channel() { return mChannel; }
    Pointer& pointer() { return *mPointer; }
    const Documentation& documentation();

    /// En mode Performance, ce qui change l'image demande un accord.
    bool asksWhilePlaying = true;

    // ── Groupes d'annulation ── Une réponse de l'assistant n'a qu'une entrée dans l'historique.
    struct Group { std::string key, title; };
    /// La réponse en cours de cette conversation ; donné par l'assistant.
    std::function<std::optional<Group>(const Call&)> groupOf;
    /// Annule le dernier groupe de cet appelant s'il est tout en haut de l'historique.
    enum class Undone { Yes, Part, Nothing, Covered };
    Undone undoLast(const Call& call);

    /// La dernière commande bougée sur un contrôleur.
    struct Moved { std::string text; std::chrono::steady_clock::time_point at; };
    const std::optional<Moved>& lastMoved() const { return mMoved; }

private:
    struct Running { Call call; Group group; Later later; };
    struct Accepted { Call call; Group group; std::function<Outcome()> act; };

    Group groupFor(const Call& call);
    std::string busy(const Tool& tool) const;
    void settle(Call call, Group group, Outcome outcome);
    void ask(Call call, Group group, Request request);
    void followControllers();

    StudioApp& mApp;
    sol::state& mLua;
    Channel& mChannel;
    Cards mCards;
    Photographer mPhotographer;
    std::unique_ptr<Pointer> mPointer;
    std::unique_ptr<Documentation> mDocumentation;
    Works mWorks;
    std::vector<Running> mRunning;
    std::vector<Accepted> mAccepted;
    std::map<std::string, std::vector<std::string>> mKeys;      // groupes des autres programmes, par nom
    int mCalls = 0;
    std::optional<Moved> mMoved;
    std::vector<float> mGamepad;                                // manette à l'image d'avant
};

/// Ce qui ne va pas dans le projet, et quoi faire.
struct Problem { std::string what, cure; };
std::vector<Problem> findProblems(StudioApp& app);
void addLampProblems(std::vector<Problem>& found);
/// Les lampes du projet en une ligne ; vide s'il n'y en a pas.
std::string lampsState();

// ── Aides communes aux outils ──

/// Un nombre court : 0.25, 12, 1.5e+06.
std::string shortNumber(double value);
/// « bar 12, beat 2 ».
std::string barText(double beat);
/// Une ligne de plus.
void addLine(std::string& text, const std::string& line);
/// Les mots d'une liste, séparés par des virgules.
std::string joined(const std::vector<std::string>& words, const char* between = ", ");
/// Une cible du MIDI : « fader 1 », « pad 3 », « wave.amplitude ».
std::string midiPlace(const MidiLearnTarget& target);
/// Ce nom entre guillemets, et ceux de la liste qui lui ressemblent : « no node is called "x"; close names: … ».
std::string unknownName(const std::string& what, const std::string& wanted, const std::vector<std::string>& known);

/// Le nœud de ce nom. Lève une exception, avec les noms proches, s'il n'existe pas.
AnimationNode& nodeNamed(const std::string& name);
/// Une entrée, ou une sortie, écrite « nœud.port ». Lève une exception qui dit ce que ce nœud propose.
PortRef inputNamed(const std::string& place);
PortRef outputNamed(const std::string& place);
/// « crystal.scale » : ses trois axes ; « lamp.diffuse » : ses trois couleurs ; « crystal.scale.x » : cette entrée seule.
std::vector<PortRef> inputsNamed(const std::string& place);

/// La valeur d'un réglage, telle qu'elle s'écrit dans `set`.
std::string valueText(const ParamDef& param);
/// Le nom d'un nœud pour l'utilisateur : « crystal (Objet 3D) ».
std::string shownNode(const AnimationNode& node);

/// Note d'une recherche : les mots de `asked` trouvés dans `text`, 0 si aucun. Sans accents ni majuscules.
double matchOf(const std::string& asked, const std::string& title, const std::string& text);

} // namespace bbfx::assistant
