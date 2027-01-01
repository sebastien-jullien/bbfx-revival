#pragma once

#include "DmxUniverses.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace bbfx::light {

/// Un show envoyé par une console, gardé avec ses heures d'arrivée. Fichier `.bbfx-dmx`, écrit par DmxRecorder :
///
///     « BBFXDMX1 », un octet (1 : fini ; 0 : en cours d'écriture), le moment du morceau ou du projet où il commence
///     une entrée par changement : temps depuis la précédente, page, plages de canaux changées
///     la fin : temps, page 0, contrôle de ce qui suit le premier octet (CRC-32, octet faible d'abord)
///
/// Les temps sont en microsecondes ; tout nombre tient sur des paquets de sept bits, les plus faibles d'abord. Une page est un
/// univers : son numéro × 2 + 1, un de plus en sACN. Après elle vient le nombre de plages plus un (zéro : plus personne
/// n'envoie cet univers), puis pour chacune les canaux sautés, sa longueur et ses valeurs.
class DmxTape {
public:
    using Key = std::pair<bool, int>;                           ///< sACN, univers
    struct Page { Universe values{}; bool heard = false; std::uint64_t arrivals = 0; };

    /// Lit et contrôle tout : lève une exception qui dit ce qui ne va pas. Un fichier que l'arrêt du PC a laissé en cours
    /// d'écriture se joue jusqu'à sa dernière entrée entière.
    explicit DmxTape(const std::filesystem::path& file);
    DmxTape(const DmxTape&) = delete;
    DmxTape& operator=(const DmxTape&) = delete;

    double seconds() const { return static_cast<double>(mLength) * 1e-6; }
    double startedAt() const { return static_cast<double>(mStarted) * 1e-6; }
    const std::vector<Key>& universes() const { return mKeys; }

    /// Une tête de lecture : ce que la console envoyait à un instant de l'enregistrement.
    class Head {
    public:
        explicit Head(std::shared_ptr<const DmxTape> tape);
        void go(double seconds);                                ///< plus loin ou n'importe où
        const Page* page(bool sacn, int universe) const;        ///< nulle : cet enregistrement ne connaît pas cet univers
        const DmxTape& getTape() const { return *mTape; }

    private:
        std::shared_ptr<const DmxTape> mTape;
        const std::uint8_t* mAt;
        std::uint64_t mTime = 0;
        std::vector<Page> mPages;
    };

    static constexpr const char* kExtension = ".bbfx-dmx";
    static constexpr std::string_view kMagic = "BBFXDMX1";
    static constexpr std::uint64_t kLargest = 2ull << 30;       ///< tenu en mémoire ; 54 minutes de 32 univers dont tous les canaux bougent sans arrêt
    static constexpr std::size_t kMostPages = 1024;
    static std::uint64_t numberOf(const Key& key) { return static_cast<std::uint64_t>(key.second) * 2 + 1 + (key.first ? 1 : 0); }
    /// Le contrôle, à la suite de `before`.
    static std::uint32_t checked(std::uint32_t before, const std::uint8_t* from, const std::uint8_t* to);

private:
    /// L'état entier de temps en temps : aller n'importe où ne relit que ce qui suit.
    struct Mark { std::uint64_t time; const std::uint8_t* at; std::vector<Page> pages; };

    std::vector<std::uint8_t> mBytes;
    const std::uint8_t* mEnd = nullptr;                         // après la dernière entrée entière
    std::uint64_t mStarted = 0, mLength = 0;
    std::vector<Key> mKeys;
    std::map<std::uint64_t, std::size_t> mPlaces;               // par numéro de page
    std::vector<Mark> mMarks;
};

} // namespace bbfx::light
