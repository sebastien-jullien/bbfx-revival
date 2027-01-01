#pragma once

#include "Conversations.h"
#include "Programs.h"
#include "Provider.h"
#include "Tools.h"
#include "../SettingsManager.h"

#include <chrono>
#include <deque>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bbfx { class StudioApp; }

namespace bbfx::assistant {

class Channel;

/// L'assistant : une question part chez le fournisseur choisi, sa réponse s'écrit au fil de l'eau, ses outils passent
/// par la boucle locale. Une réponse à la fois ; tout se fait dans le fil de l'image, sans jamais attendre.
class Assistant {
public:
    Assistant(StudioApp& app, Channel& channel, Tools& tools, std::filesystem::path folder);
    ~Assistant();

    /// Une fois par image, après la boucle locale.
    void update();
    /// Avant l'arrêt du Studio : rien ne reste lancé.
    void close();

    // ── Demander ──
    /// Prêt à répondre : allumé, avec un fournisseur qui a répondu à la question d'essai.
    bool isReady() const;
    void ask(const std::string& text);
    void stop();
    bool isAnswering() const { return mAnswer != nullptr && mCheckConversation.empty(); }
    /// Une question écrite pendant une réponse : elle attend son tour.
    const std::deque<std::string>& waiting() const { return mQueue; }
    void forgetWaiting(std::size_t index);
    /// Secondes écoulées, sans le temps passé à attendre l'utilisateur sur une carte.
    double elapsed() const { return mElapsed; }

    // ── Conversations ──
    const Conversation& conversation() const { return mConversation; }
    Conversations& conversations() { return mConversations; }
    void startNew();
    bool open(const std::string& id);
    void rename(const std::string& id, const std::string& title);
    void pin(const std::string& id, bool on);
    void remove(const std::string& id);
    /// L'écrit en Markdown dans `Documents\BBFx\Assistant`. Rend son chemin.
    std::filesystem::path save(const std::string& id);
    /// Change à chaque modification : un panneau relit alors la liste.
    unsigned version() const { return mVersion; }

    /// Annule d'un coup ce que cette réponse a changé, si rien n'est venu après.
    void undo(const std::string& group);

    /// Des questions pour commencer, selon ce qui est à l'écran.
    enum class Situation { Empty, Trouble, Chosen, Project };
    Situation situation() const;
    std::vector<std::string> starters() const;

    // ── Fournisseurs ──
    /// L'autre fournisseur déjà vérifié, quand celui-ci n'a plus de quota ; vide s'il n'y en a pas.
    std::string otherProvider() const;
    /// Reprend la dernière question avec lui.
    void continueWith(const std::string& provider);

    /// La vérification d'un fournisseur : son programme, sa connexion, puis une vraie question.
    struct Checking {
        std::string provider;
        std::vector<Check> steps;
        bool over = false, passed = false;
    };
    void check(const std::string& provider, const AssistantChoice& choice, const std::string& address, std::optional<std::string> key = {});
    const std::optional<Checking>& checking() const { return mChecking; }
    void forgetCheck();
    /// La boucle locale doit être ouverte, même si l'assistant n'est pas encore allumé.
    bool needsChannel() const { return mAnswer != nullptr; }
    /// La clé du service en ligne pour cette séance, quand ce PC ne sait pas la garder.
    std::string serviceKey;
    /// Le pont et ses arguments, pour un programme qui veut rejoindre BBFx.
    static std::pair<std::string, std::vector<std::string>> bridgeFor(const Channel& channel);

    // ── Pour les essais ──
    /// Les prochaines réponses, écrites d'avance ; elles remplacent le fournisseur.
    std::deque<std::deque<TrialStep>> trial;
    std::vector<std::string> trialHeard;
    /// Ce qui a été envoyé avec la dernière question, contexte compris.
    const std::string& lastSent() const { return mSent; }

private:
    void send(const std::string& text);
    std::string contextFor(const std::string& provider) const;
    std::string guide() const;
    void hear(std::vector<Signal> signals);
    void finish(const std::string& trouble, bool quota);
    void hearCheck(std::vector<Signal> signals);
    Message& answer() { return mConversation.messages.back(); }
    std::unique_ptr<Answering> start(const std::string& provider, Question question);

    void dropCheck();
    /// Plus personne n'attend les outils de cette réponse.
    void dropCalls();

    CallTool toolsFor(const std::string& conversation, const char* client);
    std::optional<Reply> forbids(const Call& call);
    std::optional<Tools::Group> groupOf(const Call& call) const;
    void toolBegan(const Call& call);
    void toolEnded(const Call& call, const Reply& reply);
    void cardAsked(const Card& card);
    void cardAnswered(const Card& card, Answer given);

    StudioApp& mApp;
    Channel& mChannel;
    Tools& mTools;
    std::filesystem::path mFolder;
    Conversations mConversations;
    Conversation mConversation;
    unsigned mVersion = 1;

    std::unique_ptr<Answering> mAnswer;
    std::vector<std::unique_ptr<Answering>> mLeaving;       // arrêtées, encore à lire jusqu'au bout
    std::string mProvider, mGroup, mGroupTitle, mSent;
    std::shared_ptr<bool> mDropped;             // de la réponse en cours, pour ses outils
    bool mResumed = false;                      // cette question reprend une session du fournisseur
    bool mHold = false;                         // une réponse s'est mal finie : la file attend un geste
    std::deque<std::string> mQueue;
    int mCalls = 0;
    double mElapsed = 0.0;
    std::chrono::steady_clock::time_point mLast;
    std::optional<Checking> mChecking;
    std::future<std::vector<Check>> mLocalCheck;
    AssistantChoice mCheckedChoice;
    std::string mCheckConversation, mCheckSaid, mCheckedAddress, mCheckedKey;
    bool mCheckTool = false;
};

/// Ce qu'un outil a lu, ou ce qu'il veut faire, en quelques mots, pour la ligne discrète de la conversation.
std::string saidOf(const std::string& tool, const nlohmann::json& args);

} // namespace bbfx::assistant
