#pragma once

#include "../light/DmxUniverses.h"
#include "../light/FixtureProfile.h"

#include <nlohmann/json_fwd.hpp>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

/// Le parc tel qu'il est adressé : le tableau, la carte DMX et la feuille de patch du panneau Lights. Rien ici ne dessine.
namespace bbfx {

class FixtureNode;

class LightPatch {
public:
    /// Un nœud d'appareils.
    struct Line {
        std::string name, profile, maker, model, kind, mode;
        std::string scene;                                  ///< vide : décor commun
        int count = 0, footprint = 0;
        bool known = true, automatic = false, network = false, enabled = true;
        std::vector<light::Address> addresses;              ///< une par appareil
        std::vector<std::string> rivals;                    ///< nœuds de la même scène qui prennent les mêmes canaux
        float watts = 0.0f, weight = 0.0f;                  ///< de tous les appareils de la ligne
        int rank = 0;                                       ///< ordre d'arrivée : sa couleur
        light::Address last() const;                        ///< dernier canal de la ligne
    };
    /// Les lignes, par adresse. Refaites quand le graphe change, et cinq fois par seconde au plus sinon.
    static const LightPatch& now();
    static LightPatch read();                               ///< refait tout de suite

    std::vector<Line> lines;
    int lamps = 0;
    std::vector<int> universes;                             ///< ceux où se trouve un appareil
    float watts = 0.0f, weight = 0.0f;
    bool hasScenes = false;

    const Line* find(const std::string& name) const;
    /// Une case de la carte : quelle ligne, quel appareil, quel canal de sa fiche. -1 : rien.
    struct Cell { int line = -1, lamp = -1, channel = -1; bool twice = false; };       ///< `twice` : deux groupes prennent ce canal
    /// Les 512 cases d'un univers, pour la scène à l'image et le décor commun.
    std::array<Cell, 512> cellsOf(int universe) const;

    /// La feuille de patch : un appareil par ligne, rangés par univers. `comma` : séparateur, et virgule des nombres.
    std::string sheet(char separator, char decimal) const;

    /// Ce que fait chaque canal de ce mode, en clair, dans la langue de l'interface ; autant de textes que de canaux.
    static std::vector<std::string> channelNames(const light::Mode& mode);
    /// D'où vient une fiche, dans la langue de l'interface : le texte d'une fiche de BBFx, ou l'auteur chez QLC+ et Open Fixture Library.
    static std::string sourceText(const std::string& source);
    static const char* kindName(const std::string& kind);   ///< « Moving beam »…

    /// Les univers du projet qui ne partent nulle part : ceux d'un appareil ou d'un nœud, sans ligne allumée qui ait une
    /// destination. Un appareil que commande une console n'attend rien de BBFx.
    std::vector<int> unrouted() const;
    static bool leaves(const light::Route& route);          ///< allumée, avec une destination ; en sACN, sans adresse, l'envoi groupé
    static std::string rangesOf(const std::vector<int>& universes);     ///< « 1, 3 - 14 »

    // ── Adresses : des commandes annulables ──
    /// Des adresses fixes, l'une après l'autre, dans l'ordre des lignes, à partir de cet univers.
    static void numberFrom(int universe);
    static void keepAddresses();                            ///< les adresses automatiques deviennent fixes
    static void setAutomatic();
    static void setAddress(const std::string& name, light::Address at);     ///< canal 0 : la suite, à partir de cet univers
};

/// Des lampes neuves éclairent la scène dès leur arrivée : tournées vers le public si elles se regardent, vers le sol sinon,
/// au-dessus du sol, et jamais à la place d'un autre groupe. Ne remplit que ce que l'appel ne dit pas.
void fillPlace(nlohmann::json& values, const light::FixtureProfile& lamp, int count, const std::string& scene);

} // namespace bbfx
