#pragma once

#include <array>
#include <atomic>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/// La prise UDP du DMX et les cartes réseau du PC, sous Windows et Linux : seul fichier de src/light avec un `#ifdef`.
namespace bbfx::light {

/// Une adresse IPv4 et son port, tels qu'ils se lisent : 192.168.1.20 vaut 0xC0A80114.
struct Endpoint {
    std::uint32_t ip = 0;
    std::uint16_t port = 0;
    auto operator<=>(const Endpoint&) const = default;
    bool isHere() const { return (ip >> 24) == 127; }           ///< ce PC lui-même
    bool isGroup() const { return (ip >> 28) == 14; }           ///< envoi groupé (224 à 239)
    std::string address() const;                                ///< sans le port
};
/// « 192.168.1.20 » ou « 192.168.1.20:7000 ». Vide si ce n'est pas une adresse.
std::optional<Endpoint> readEndpoint(const std::string& text, std::uint16_t port);

/// Port d'une norme : 6454 pour Art-Net, 5568 pour le sACN. Un essai les déplace, car un logiciel de lumière ouvert sur le même
/// PC prendrait les paquets : `BBFX_DMX_PORT=47600` donne 47600 et 47601.
std::uint16_t usualPort(bool sacn);
void setUsualPort(std::uint16_t artnet);                        ///< 0 : ceux des normes

struct NetworkCard {
    std::string name;
    std::uint32_t ip = 0, mask = 0;
    std::array<std::uint8_t, 6> mac{};
    bool wireless = false;
    std::uint32_t broadcast() const { return ip | ~mask; }
    bool reaches(std::uint32_t other) const { return ((ip ^ other) & mask) == 0; }
};
/// Les cartes en service, sans la boucle locale. Relues toutes les cinq secondes dans un autre fil : Windows y met parfois un tiers
/// de seconde. Seule la toute première demande attend.
std::vector<NetworkCard> networkCards();
/// Vrai pour une adresse de diffusion : tout le réseau la reçoit, ce que la norme Art-Net interdit aux données.
bool isBroadcast(std::uint32_t ip);
/// Pourquoi une telle adresse est refusée ; traduite quand on la montre.
extern const char* const kToAll;
/// Une de ces cartes est sur le même réseau que cette adresse. Sinon le paquet part vers la passerelle sans la moindre erreur.
bool isNear(std::uint32_t ip, const std::vector<NetworkCard>& cards);
std::string computerName();
/// Combien de BBFx étaient déjà ouverts sur ce PC quand celui-ci l'a demandé pour la première fois.
int programRank();

class DmxSocket {
public:
    DmxSocket() = default;
    ~DmxSocket() { close(); }
    DmxSocket(const DmxSocket&) = delete;
    DmxSocket& operator=(const DmxSocket&) = delete;

    /// Port 0 : n'importe lequel, pour envoyer. Un port d'écoute se partage avec les autres programmes du PC.
    bool open(std::uint16_t port = 0, std::uint32_t only = 0);  ///< `only` : ce qui arrive à cette seule adresse du PC
    /// Un autre programme de ce PC tient déjà ce port, qu'il accepte ou non de le partager.
    static bool isTaken(std::uint16_t port);
    void close();
    bool isOpen() const { return mHandle != kNone; }
    /// Un envoi groupé part par la carte `card` ; 0 : celle que choisit le système.
    bool send(const Endpoint& to, const void* data, std::size_t size, std::uint32_t card = 0);
    /// Le paquet qui attend, ou -1. Ne bloque jamais.
    int receive(void* data, std::size_t size, Endpoint& from);
    /// Écoute un envoi groupé sur cette carte, ou cesse.
    bool join(std::uint32_t group, std::uint32_t card, bool on = true);
    /// Attend un paquet sur l'une de ces prises, au plus `milliseconds`.
    static void wait(std::initializer_list<const DmxSocket*> sockets, int milliseconds);
    /// Raison du dernier échec, dans la langue du système.
    const std::string& getError() const { return mError; }

    using Handle = std::intptr_t;
    static constexpr Handle kNone = -1;
    Handle handle() const { return mHandle; }
    /// Envoie sans rien réserver ni attendre : permis pendant un arrêt brutal.
    static void sendBare(Handle handle, const Endpoint& to, const void* data, std::size_t size) noexcept;
    static void pauseBare(int milliseconds) noexcept;
    /// La dernière adresse hors de ce PC à qui un paquet est parti ; 0 : aucune. Un essai n'en a jamais.
    static std::uint32_t wentOut() { return sWentOut; }

private:
    static std::atomic<std::uint32_t> sWentOut;
    bool fail(const char* what);
    Handle mHandle = kNone;
    std::uint32_t mCard = 0;            // carte des envois groupés
    std::string mError;
};

} // namespace bbfx::light
