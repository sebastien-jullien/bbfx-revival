#pragma once

#include "ArtnetWire.h"
#include "DmxRecorder.h"
#include "DmxSocket.h"
#include "DmxTape.h"
#include "DmxUniverses.h"

#include <condition_variable>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace bbfx::light {

/// Ce qui arrive du réseau, Art-Net et sACN confondus : par univers, la source qui a la priorité.
/// Deux sources de même priorité se mélangent, la plus haute valeur gagnant. Une source muette est oubliée après 2,5 secondes
/// en sACN, dix en Art-Net, comme le demandent les deux normes.
class DmxReceiver {
public:
    static DmxReceiver& instance();
    void listen(const std::string& protocol, int universe);     ///< "artnet" ou "sacn" ; sans effet si c'est déjà le cas
    std::optional<Universe> get(const std::string& protocol, int universe) const;   ///< vide : personne n'envoie
    struct Source { std::string protocol, name, address; int universe = 0, priority = 0; double age = 0.0; };
    std::vector<Source> sources() const;
    /// `style` 0 : boîtier, 1 : pupitre, 6 : visualiseur. `age` : secondes depuis sa dernière réponse.
    struct Node { std::string name, address; std::vector<int> outputs; std::string longName, report; int style = 0; double age = 0.0; };
    void search();                                              ///< cherche les boîtiers Art-Net (ArtPoll)
    std::vector<Node> nodes() const;

    /// Pour `listen` : tous les univers qui arrivent en Art-Net, tous ceux qu'une source annonce en sACN.
    static constexpr int kEvery = -1;

    ~DmxReceiver() { stop(); }
    /// `listen` se redemande à chaque image : un univers que personne n'a demandé depuis dix secondes n'est plus écouté,
    /// et le port se ferme quand plus rien ne l'est.
    static constexpr double kKeeps = 10.0;
    /// Secondes depuis la dernière trame de cet univers ; vide : personne n'envoie.
    std::optional<double> age(const std::string& protocol, int universe) const;
    /// Trames reçues pour cet univers depuis qu'il est écouté.
    std::uint64_t arrivals(const std::string& protocol, int universe) const;
    /// Pourquoi rien n'arrive peut-être : le port est tenu par un autre logiciel de lumière de ce PC. La phrase dit alors à
    /// quelle adresse BBFx l'entend quand même (127.0.0.2). Vide si tout va bien.
    std::string problem(const std::string& protocol) const;
    void stop();

    // ── Enregistrer ──
    /// Garde tout ce qui arrive du réseau, à partir de ce qu'il dit maintenant. Faux si c'est impossible.
    bool record(const std::filesystem::path& file, double startedAt);
    void stopRecording() { mRecorder.stop(); }
    DmxRecorder::State getRecording() const { return mRecorder.getState(); }

    // ── Rejouer ── Au fil principal seul.
    /// Un enregistrement, à la place du réseau pour les univers qu'il connaît. `stage` : sa scène, qui l'entend avant tout autre ;
    /// nulle pour le décor commun. `shown` : cette scène est à l'image, et les autres l'entendent aussi.
    struct Tape { std::shared_ptr<const DmxTape::Head> head; const Stage* stage; bool shown; std::string name, file; };
    /// Ceux de cette image, avant que les nœuds se calculent.
    void play(std::vector<Tape> tapes) { mTapes = std::move(tapes); }

private:
    DmxReceiver() = default;
    using Key = DmxTape::Key;                                   // sACN, univers
    struct Voice { Source source; Universe values{}; double at = 0.0; std::uint8_t sequence = 0; bool settled = false; };      // `settled` : plus d'une trame
    struct Input {
        std::map<std::string, Voice> voices;                    // par adresse et port (Art-Net) ou identité (sACN)
        Universe mixed{};
        std::uint64_t arrivals = 0;
        double asked = 0.0, last = -1.0;
        void mix();
    };
    struct Owed { double when; Endpoint to; };                  // réponses à une recherche, étalées sur une seconde

    void start();
    void run();
    void openPorts(double now);
    void follow();
    void readArtnet(const std::uint8_t* data, std::size_t size, const Endpoint& from, double now);
    void readSacn(const std::uint8_t* data, std::size_t size, const Endpoint& from, double now);
    void mix(const Key& key, Input& input, double now);
    const DmxTape::Page* played(bool sacn, int universe) const; // nulle : aucun enregistrement ne connaît cet univers
    bool isFollowing(bool sacn, double now) const { return now - mEvery[sacn] <= kKeeps; }
    void hear(const Key& key, Input& input, const std::string& id, const Source& source, const std::uint8_t* values, std::size_t count, std::uint8_t sequence, bool counted, double now);
    void askAround(double now);
    void reply(double now);
    void forgetOld(double now);

    mutable std::mutex mGuard;
    std::condition_variable mWake;
    std::map<Key, Input> mInputs;
    std::map<std::string, Node> mNodes;                         // par adresse et rang
    std::map<std::string, double> mAnswers;                     // heure de leur dernière réponse
    enum class State { fine, shared, refused };
    State mStates[2] = {State::fine, State::fine};
    bool mBesideOpen = false;                                   // Linux ne laisse pas toujours prendre 127.0.0.2 à côté d'un autre
    double mSearchUntil = -1.0, mEvery[2] = {-100.0, -100.0};   // dernière demande de tous les univers
    bool mQuit = false;
    DmxRecorder mRecorder;
    std::vector<Tape> mTapes;                                   // au fil principal
    std::thread mThread;

    // Au fil de réception seul
    DmxSocket mSockets[2];                                      // Art-Net, sACN
    DmxSocket mBeside;                                          // Art-Net, à 127.0.0.2 seulement : à côté d'un autre logiciel
    std::uint16_t mPorts[2] = {};                               // ouverts en ce moment
    double mRetry[2] = {-100.0, -100.0}, mUnused[2] = {0.0, 0.0}, mAsked = -100.0;
    /// Une adhésion à l'envoi groupé d'un univers : par quelle carte, et quelle prise l'a demandée ; nulle : refusée, à cette heure.
    struct Member { std::uint32_t card; DmxSocket* by; double at; };
    std::map<int, std::vector<Member>> mGroups;                 // univers sACN suivis
    std::vector<std::unique_ptr<DmxSocket>> mJoiners;           // Linux n'accorde que vingt adhésions à une prise : celles-ci n'écoutent rien
    void leaveGroups();
    DmxSocket* join(std::uint32_t group, std::uint32_t card);
    std::vector<Owed> mOwed;
    int mReplies = 0;
};

} // namespace bbfx::light
