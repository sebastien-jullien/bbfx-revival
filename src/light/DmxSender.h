#pragma once

#include "DmxSocket.h"
#include "DmxUniverses.h"
#include "SacnWire.h"

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace bbfx::light {

/// Le fil d'envoi : quarante trames par seconde, quelle que soit la cadence de l'image. Un univers immobile n'est rappelé
/// que toutes les 0,8 seconde. Un univers retiré reçoit trois fois le noir, puis la fin de son flux.
class DmxSender {
public:
    static DmxSender& instance();
    ~DmxSender() { stop(); }

    static constexpr double kPerSecond = 40.0;
    static constexpr double kReminder = 0.8;                // un univers immobile est rappelé après ce temps
    static constexpr int kStill = 20;                       // immobile : la même valeur vingt trames de suite, une demi-seconde

    /// Un univers du projet et sa destination ; `dark` : le même, lampes éteintes et moteurs où ils sont.
    struct Stream { Route route; Universe data, dark; };
    /// Tout ce qui part, à chaque image. Ce qui n'y est plus s'éteint.
    void send(std::vector<Stream> streams);
    /// Plus rien ne part, pas même le noir : export, partie rejouée. Les boîtiers gardent leur dernière trame.
    void pause();
    /// Le noir, puis plus rien. N'attend pas.
    void close();
    /// Le noir, puis la fin du fil : à la fermeture de BBFx.
    void stop();

    DmxUniverses::Sent stateOf(const Route& route) const;
    /// Paquets partis depuis le lancement.
    std::uint64_t getPackets() const;

    /// Arrêt brutal : le noir préparé d'avance part vers toutes les lampes allumées. Ne réserve rien, n'attend personne.
    static void lastBreath() noexcept;
    /// Pour les essais : le fil reprend après `lastBreath`.
    static void breatheAgain();
    /// Paquets prêts à partir à un arrêt brutal.
    static std::size_t getPrepared();

    /// Qui nous sommes en sACN : la même identité à chaque lancement sur ce PC.
    static const sacn::Source& source();

private:
    DmxSender() = default;
    using Key = std::tuple<bool, std::string, int>;         // sACN, adresse, univers du boîtier
    static Key keyOf(const Route& route);

    struct Flow {
        Route route;
        Endpoint to;
        Universe data{}, dark{};
        bool wanted = false;
        int left = 0;                       // envois encore dus à cette valeur
        int farewell = 0;                   // trames d'adieu déjà parties
        std::uint8_t sequence = 0;
        double last = -1.0, tried = -1.0;   // dernière trame partie ; dernier essai, réussi ou non
        std::deque<double> times;           // de la dernière seconde
        std::string error;                  // en anglais ; traduite quand on la montre
    };
    struct Seen { double last = -1.0; float perSecond = 0.0f; std::string error; };

    void run();
    void adopt(std::vector<Stream>& streams);
    bool step(double now);
    void emit(Flow& flow, const Universe& values, bool ended, double now);
    void synchronize(double now);
    void announce(double now);
    std::vector<std::uint32_t> cardsOf(const Flow& flow) const;
    int signalOf(const Flow& flow) const;
    Endpoint signalTo(const Flow& flow) const;
    bool toCards(Flow& flow, const std::vector<std::uint8_t>& bytes, const Endpoint& to);
    DmxSocket& socketFor(std::uint32_t card);
    void prepareFarewell();
    void setError(Flow& flow, const std::string& error);

    // Partagé avec le fil principal
    mutable std::mutex mGuard;
    std::condition_variable mWake;
    std::vector<Stream> mStreams;
    bool mFresh = false, mPaused = false, mQuit = false;
    std::map<Key, Seen> mSeen;
    std::uint64_t mPackets = 0;
    std::thread mThread;

    // Au fil d'envoi seul
    std::map<Key, Flow> mFlows;
    std::map<std::uint32_t, std::unique_ptr<DmxSocket>> mSockets;    // un par carte : un envoi groupé en change
    std::vector<NetworkCard> mCards;        // relues à chaque trame qui en a besoin
    std::uint8_t mSyncSequence = 0;
    double mAnnounced = -100.0;
    std::uint64_t mSentNow = 0;
    bool mCrowded = false;                  // plus d'univers que l'arrêt brutal ne sait en éteindre
};

} // namespace bbfx::light
