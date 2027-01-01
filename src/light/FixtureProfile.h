#pragma once

#include <OgreColourValue.h>
#include <OgreVector.h>

#include <string>
#include <utility>
#include <vector>

/// La lumière de scène : fiches d'appareils, univers DMX, pupitre. Rien ici ne dessine.
namespace bbfx::light {

/// Un mètre du monde réel, en unités de la scène. Fiches et maillages d'appareils sont en mètres.
inline constexpr float kMetre = 20.0f;

/// Ce que fait un canal.
enum class Does {
    fixed, dimmer, strobe, red, green, blue, white, warm, amber, uv, cyan, magenta, yellow, temperature,
    colorWheel, gobo, goboTurn, prism, prismTurn, pan, tilt, zoom, focus, iris, frost, speed, cell, effect
};
const std::vector<std::string>& doesNames();            ///< dans l'ordre de Does : "fixed", "dimmer", "strobe"…
Does doesOf(const std::string& name);                   ///< `effect` pour un nom inconnu
bool isIntensity(Does does);                            ///< ce qu'un noir éteint : gradateur, couleurs, cellule

/// Une plage de valeurs d'un canal, de 0 à 255.
struct Range {
    int from = 0, to = 255;
    std::string is;                                     ///< closed, open, flashes, pulses, random, color, gobo, turn, stop, value, other
    float low = 0.0f, high = 1.0f;                      ///< aux deux bouts : éclats par seconde, rang du motif, tours par seconde…
    Ogre::ColourValue color = Ogre::ColourValue::White;
    std::string label;
};
struct Channel {
    Does does = Does::fixed;
    int bytes = 1;                                      ///< 1, ou 2 : le canal fin suit aussitôt
    float rest = 0.0f;                                  ///< valeur au repos, de 0 à 1 : celle d'un appareil dans le noir
    int cell = -1;                                      ///< cellule conduite ; -1 : tout l'appareil
    bool inverted = false;
    std::string label;
    std::vector<Range> ranges;
    int fineAt = -1;                                    ///< place du canal fin dans le mode, comptée à partir de 0 ; -1 : juste après
};
struct Mode {
    std::string name;
    std::vector<Channel> channels;
    /// Canaux d'une alimentation commune à plusieurs appareils : des adresses à la suite ne la coupent jamais entre
    /// deux univers. ELIDY : 225 pour neuf dalles, donc deux alimentations par univers, aux adresses 1 et 226. 0 : aucune.
    int block = 0;
    int shared = 1;                                     ///< appareils à la suite qui lisent les mêmes canaux
    /// Place de chaque canal, dans l'ordre de `channels` et à partir de 0. Des canaux fins peuvent être rangés ailleurs que
    /// derrière le leur (pan, tilt, pan fin, tilt fin) : n'ajouter jamais `bytes` soi-même.
    std::vector<int> places() const;
    int footprint() const { int sum = 0; for (const auto& c : channels) sum += c.bytes; return sum; }
    bool has(Does does) const { for (const auto& c : channels) if (c.does == does) return true; return false; }
};

/// Faisceau d'une source. Pour une matrice, celui de chaque cellule.
struct Beam {
    float narrow = 20.0f, wide = 20.0f;                 ///< ouverture entière, en degrés ; égales : pas de zoom
    float softness = 0.4f;                              ///< 0 : bord net, 1 : tout en dégradé
    float lens = 0.05f;                                 ///< rayon de la source, en mètres
    float lumens = 5000.0f;                             ///< de tout l'appareil
    float temperature = 6500.0f;                        ///< du blanc, en kelvins
    float warmUp = 0.0f;                                ///< secondes qu'un filament met à chauffer ou à refroidir ; 0 : immédiat (LED)
};
/// Cellules rangées en grille, de gauche à droite puis de haut en bas, l'appareil vu de face.
struct Cells {
    int columns = 1, rows = 1;
    float across = 0.0f, down = 0.0f;                   ///< écart entre deux cellules, en mètres
    bool colored = true;                                ///< faux : un seul blanc par cellule
    int count() const { return columns * rows; }
};
struct Moves {
    float pan = 0.0f, tilt = 0.0f;                      ///< course entière, en degrés ; 0 : fixe
    float panSeconds = 2.5f, tiltSeconds = 1.5f;        ///< pour toute la course
};
/// Le corps : des maillages en mètres. Origine de l'embase : son point d'accroche ; origine de la lyre : l'axe
/// vertical, au bas de l'embase ; origine de la tête : l'axe de bascule. La tête regarde vers -Y au repos, son haut vers -Z.
struct Body {
    std::string base, yoke, head;                       ///< noms de fichiers ; vides : pièce absente
    float yokeDrop = 0.0f;                              ///< de l'accroche à l'origine de la lyre, vers le bas
    float headDrop = 0.0f;                              ///< de l'origine de la lyre à l'axe de bascule, vers le bas
    float lensDrop = 0.0f;                              ///< de l'axe de bascule à la lentille, vers le bas
    float scale = 1.0f;                                 ///< agrandit les maillages et les trois cotes ci-dessus, d'un bloc
    std::string like;                                   ///< fiche dont l'appareil prend le corps ; FixtureLibrary remplit alors tout le reste
};

/// La fiche d'un appareil, telle qu'elle est dans resources/fixtures ou Documents/BBFx/fixtures.
struct FixtureProfile {
    std::string id;                                     ///< "ereimul/elidy-big" : nom du fichier sans `.json`
    std::string maker, model;
    std::string kind = "spot";                          ///< beam, spot, wash, par, profile, bar, tube, matrix, strobe, blinder, single, dimmer
    std::string source;                                 ///< d'où vient la fiche, avec sa licence
    Ogre::Vector3 size = Ogre::Vector3(0.3f, 0.4f, 0.3f);
    float weight = 0.0f, watts = 0.0f;
    Beam beam;
    Cells cells;
    Moves moves;
    Body body;
    std::vector<Ogre::ColourValue> wheel;               ///< couleurs de la roue, dans l'ordre
    std::vector<std::string> gobos;                     ///< motifs, par leur nom dans la planche de gobos
    std::vector<Mode> modes;
    std::string curve = "linear";                       ///< lumière émise selon la commande : `linear`, ou `eye` si la lampe s'adapte déjà à l'œil (à 50 %, elle n'éclaire qu'à quelques centièmes)
    bool estimated = false;                             ///< angle ou flux absents de la fiche d'origine, donnés d'après le genre
    float joined = 0.0f;                                ///< écart entre deux appareils assemblés, en mètres, quand leurs pièces d'accroche s'emboîtent ; 0 : leur taille

    bool isMoving() const { return moves.pan > 0.0f || moves.tilt > 0.0f; }
    bool isMatrix() const { return cells.count() > 1; }
};

/// Lit une fiche ; lève std::runtime_error avec une phrase qui dit quoi et où.
FixtureProfile profileFromJson(const std::string& text);
std::string profileToJson(const FixtureProfile& profile);

const std::vector<std::string>& kindNames();            ///< les genres d'appareils
/// Le mode de ce nom, sinon le premier. Nul si la fiche n'en a aucun.
const Mode* modeOf(const FixtureProfile& profile, const std::string& name);

/// Un nom de canal qui parle de laser, de flamme, d'étincelles, de fumée ou de CO2 : BBFx ne le conduit jamais, il le laisse éteint.
bool isForbidden(const std::string& channel);
/// La position d'un canal pareil qui le tient éteint : « Off », « Laser off », « Blackout », « Closed ».
bool isShutOff(const std::string& place);
/// Le nom d'un appareil qui n'est que cela : une telle fiche ne se lit pas.
bool isNoLamp(const std::string& model);

/// Adresse DMX, univers et canal comptés à partir de 1.
struct Address { int universe = 1, channel = 1; };
/// Celle du énième appareil d'une suite qui commence à `first`. Un appareil ne chevauche jamais deux univers, ni une
/// alimentation (`Mode::block`) ; les appareils d'un même partage (`Mode::shared`) ont la même.
Address addressOf(const Mode& mode, int lamp, Address first);
/// La première adresse libre après `count` appareils : là où commence la suite.
Address addressAfter(const Mode& mode, int count, Address first);

} // namespace bbfx::light
