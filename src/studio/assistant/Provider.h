#pragma once

#include "Channel.h"

#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace bbfx::assistant {

/// Ceux qui peuvent répondre : deux programmes du PC, sur l'abonnement de l'utilisateur, un service en ligne avec sa
/// clé, et des réponses écrites d'avance pour les essais.
inline constexpr const char* kClaude = "claude";
inline constexpr const char* kCodex = "codex";
inline constexpr const char* kService = "api";
inline constexpr const char* kTrial = "trial";

/// Son nom, tel qu'on le lit à l'écran.
std::string providerName(const std::string& provider);

/// Ce que dit un fournisseur, au fil de sa réponse.
struct Signal {
    enum class Kind {
        Session,        ///< l'identifiant qui permet de reprendre la conversation
        Block,          ///< un nouveau passage commence, après des outils
        Text,           ///< du texte de la réponse
        Tokens,         ///< ce que la réponse a consommé
        Note,           ///< une remarque de BBFx sur cette réponse, dans la langue de l'interface
        Error,          ///< elle s'arrête là ; le texte est celui du fournisseur
        Done            ///< elle est finie
    };
    Kind kind = Kind::Text;
    std::string text;
    long long sent = 0, received = 0;
    bool operator==(const Signal&) const = default;
};

/// Ce qu'il faut pour répondre.
struct Question {
    std::string text;                           ///< le message, précédé de son contexte
    std::string conversation;
    std::string session;                        ///< celle du fournisseur, pour continuer ; vide : il commence
    std::string program;                        ///< celui qu'on a choisi à la main ; vide : celui du PC
    std::string model, effort;
    std::filesystem::path workspace;            ///< dossier vide où travaille le programme
    std::filesystem::path bridge, channel, docs;    ///< le pont, et ce qu'il doit savoir
    std::string guide;                          ///< ce que l'assistant doit savoir de son rôle
};

/// Une réponse en train de s'écrire. Rien n'y attend : tout se lit une fois par image.
class Answering {
public:
    virtual ~Answering() = default;
    /// Ce qui est arrivé depuis la dernière fois.
    virtual std::vector<Signal> read() = 0;
    /// L'arrête. Elle reste à lire jusqu'à `over`.
    virtual void stop() = 0;
    virtual bool over() const = 0;
};

/// Lit ce qu'écrit un programme, une ligne à la fois.
class Reader {
public:
    explicit Reader(std::string provider) : mProvider(std::move(provider)) {}
    std::vector<Signal> read(const std::string& line);
private:
    std::vector<Signal> claude(const nlohmann::json& said);
    static std::vector<Signal> codex(const nlohmann::json& said);
    std::string mProvider;
    bool mPieces = false;                       // le message en cours est déjà venu par morceaux
};

/// Lance Claude Code ou Codex sur cette question.
std::unique_ptr<Answering> askProgram(const std::string& provider, Question question);

/// Une réponse écrite d'avance : du texte, des outils, une erreur. Rien ne part nulle part.
struct TrialStep {
    enum class Kind { Say, Tool, Fail, Wait } kind = Kind::Say;
    std::string text;                           ///< ce qu'il dit, ou le nom de l'outil
    nlohmann::json args;
    int frames = 0;
};
/// `call` demande un outil et rend sa réponse plus tard ; `heard` reçoit chacune.
using CallTool = std::function<void(const std::string& name, const nlohmann::json& args, std::function<void(Reply)> then)>;
std::unique_ptr<Answering> askTrial(std::deque<TrialStep> steps, std::string session, CallTool call, std::vector<std::string>* heard);

/// Ce qui n'a pas marché, et quoi faire, dans la langue de l'interface.
struct Trouble {
    enum class Kind { Other, Model, Quota, Login, Missing, Offline, Unsafe } kind = Kind::Other;
    std::string text;
};
Trouble explained(const std::string& provider, const std::string& raw);

} // namespace bbfx::assistant
