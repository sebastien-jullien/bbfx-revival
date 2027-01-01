#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/// Paquets sACN (ANSI E1.31-2018), écrits et lus sans réseau. Tous les nombres vont octet fort d'abord.
/// Places vérifiées dans deux réalisations publiques : ETCLabs/sACN (src/sacn/pdu.c) et hhromic/libe131 (src/e131.h).
namespace bbfx::light::sacn {

inline constexpr std::uint16_t kPort = 5568;                    ///< `usualPort` donne celui qui sert
inline constexpr int kLastUniverse = 63999;
inline constexpr int kDiscoveryUniverse = 64214;                ///< où chacun annonce ses univers, toutes les dix secondes
inline constexpr int kHighestPriority = 200;

using Bytes = std::vector<std::uint8_t>;
using Identity = std::array<std::uint8_t, 16>;                  ///< toujours la même pour un programme sur un PC

struct Source {
    Identity id{};
    std::string name;                                           ///< 63 octets au plus
    int priority = 100;                                         ///< de 0 à 200 ; la plus haute est suivie
};

/// Les données d'un univers. `syncUniverse` : elles attendent le signal de cet univers ; 0 : montrées aussitôt.
/// `ended` : fin de flux, le récepteur n'attend plus rien de cette source.
Bytes data(const Source& source, int universe, const std::uint8_t* values, std::size_t count, std::uint8_t sequence, int syncUniverse = 0, bool ended = false);
/// Le signal commun de plusieurs univers.
Bytes sync(const Source& source, int syncUniverse, std::uint8_t sequence);
/// L'annonce des univers envoyés, 512 par page.
std::vector<Bytes> discovery(const Source& source, std::vector<int> universes);
/// Adresse d'envoi groupé d'un univers : 239.255.x.y.
constexpr std::uint32_t groupOf(int universe) { return 0xEFFF0000u | static_cast<std::uint32_t>(universe); }

/// Places à retoucher dans un paquet de données déjà écrit.
inline constexpr std::size_t kSequenceAt = 111, kOptionsAt = 112, kValuesAt = 126;
inline constexpr std::uint8_t kPreview = 0x80, kEnded = 0x40, kForceSync = 0x20;

struct Packet {
    enum class Kind { Data, Sync, Discovery } kind = Kind::Data;
    Source source;
    int universe = 0, syncUniverse = 0;
    std::uint8_t sequence = 0, options = 0, startCode = 0;
    const std::uint8_t* values = nullptr;                       ///< dans les octets donnés à read()
    std::size_t count = 0;
    std::vector<int> universes;                                 ///< annonce
};
/// Vide si ce n'est pas un paquet sACN entier.
std::optional<Packet> read(const std::uint8_t* data, std::size_t size);
/// Vrai pour un paquet arrivé après un plus récent : de 0 à 19 rangs de retard. Plus loin, la source a recommencé.
inline bool isLate(std::uint8_t sequence, std::uint8_t last) {
    const auto ahead = static_cast<std::int8_t>(static_cast<std::uint8_t>(sequence - last));
    return ahead <= 0 && ahead > -20;
}

} // namespace bbfx::light::sacn
