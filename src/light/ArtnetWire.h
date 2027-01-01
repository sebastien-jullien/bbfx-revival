#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/// Paquets Art-Net 4, écrits et lus sans réseau. Art-Net™ Designed by and Copyright Artistic Licence.
/// Norme : https://art-net.org.uk/downloads/art-net.pdf, révision 1.4dp du 23/10/2025.
namespace bbfx::light::artnet {

inline constexpr std::uint16_t kPort = 0x1936;                  ///< 6454 ; `usualPort` donne celui qui sert
inline constexpr int kLastUniverse = 32767;                     ///< quinze bits ; la norme abandonne le 0, que lisent les anciens projets

using Bytes = std::vector<std::uint8_t>;

/// ArtDmx. Une longueur paire, de 2 à 512. `sequence` de 1 à 255 ; 0 : ordre non suivi.
Bytes dmx(int universe, const std::uint8_t* values, std::size_t count, std::uint8_t sequence);
/// ArtPoll : qui est là ?
Bytes poll();
/// ArtSync : montrez maintenant ce que vous avez reçu.
Bytes sync();

/// Un appareil du réseau, tel qu'il se présente (ArtPollReply).
struct Device {
    std::uint32_t ip = 0;
    std::string name, longName, report;
    std::array<std::uint8_t, 6> mac{};
    std::uint8_t style = 0, bindIndex = 1;                      ///< style 0 : boîtier, 1 : pupitre, 6 : visualiseur
    std::vector<int> outputs, inputs;                           ///< univers sortis en DMX, univers lus sur des prises DMX
};
/// Les réponses d'un appareil : quatre univers au plus par paquet, tous du même bloc de seize.
std::vector<Bytes> replies(const Device& device, int counter);

struct Packet {
    enum class Kind { Dmx, Poll, Reply, Sync, Other } kind = Kind::Other;
    int universe = 0;
    std::uint8_t sequence = 0;
    const std::uint8_t* values = nullptr;                       ///< dans les octets donnés à read()
    std::size_t count = 0;
    Device device;
};
/// Vide si ce n'est pas un paquet Art-Net entier.
std::optional<Packet> read(const std::uint8_t* data, std::size_t size);

} // namespace bbfx::light::artnet
