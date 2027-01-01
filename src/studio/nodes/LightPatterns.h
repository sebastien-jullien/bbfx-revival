#pragma once

#include "LightDrawings.h"
#include "LightEar.h"
#include "LitGroup.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/// Les motifs de lumière : de la place d'une cellule, à un instant donné, on déduit sa clarté et sa couleur.
/// Aucun ne garde de mémoire : tout vient de l'instant, des derniers coups et du hasard tiré d'un numéro.
namespace bbfx::pattern {

enum Kind { Run, Wave, Sparkle, Spectrum, Meter, River, Drops, Fill, Lighthouse, Bounce, Clouds, Fire, Checks, Discs, Bars, Morse, Drawing };
enum Grain { Cell, Fixture, Row, Column };
enum Direction { Width, Height, Depth, Point, Axis, Around, Along, Fixtures };
enum Plane { Front, Top, Side, Each };
enum Drive { Time, Heard, Hit, Notes, Section };
enum Colors { One, Place, Level, Pass, Note };
enum FillBy { Shutter, Snake, Random, Stacked };
enum Order { Forward, Backward, Outward, Inward, Anyhow };
enum Matter { SoftClouds, Veins, Cells, Sheets };

const std::vector<std::string>& kinds();
const std::vector<std::string>& grains();
/// La première, « natural », vaut celle de `naturalOf` ; les suivantes sont dans l'ordre de `Direction`.
const std::vector<std::string>& directions();
/// Les gouttes tombent, les flammes montent, les ondes partent du milieu.
int naturalOf(int kind);
const std::vector<std::string>& planes();
const std::vector<std::string>& drives();
const std::vector<std::string>& colorings();
const std::vector<std::string>& fills();
const std::vector<std::string>& matters();
const std::vector<std::string>& orders();

/// Tout ce qui est commun aux cellules, relevé une fois par image.
struct Now {
    int kind = Run, grain = Cell, direction = Width, plane = Front, drive = Time, colors = One, fillBy = Shutter, matter = SoftClouds, order = Forward, blend = 0;
    int mirror = 0;                         ///< 0 : aucun, 1 : deux moitiés, 2 : quatre quarts
    bool cross = false, invert = false, rebound = false, ring = false, upright = false, eachBand = false, backwards = false;
    float strength = 1.0f, light = 1.0f;    ///< poids de la couche ; force de sa lumière
    float size = 0.3f, tail = 0.3f, number = 1.0f, pace = 0.25f, variety = 0.0f, fall = 0.5f, amount = 1.0f, iris = 1.0f;
    float turn = 0.0f, twist = 0.0f, orbit = 0.0f, spread = 0.0f;
    int starts = 1;
    Ogre::Vector3 shift = Ogre::Vector3::ZERO;
    std::optional<Ogre::Vector3> from;      ///< l'objet relié d'où part le motif
    Ogre::Vector3 first = Ogre::Vector3(1.0f), second = Ogre::Vector3(1.0f);

    double moment = 0.0;                    ///< tours faits
    double apart = 0.0;                     ///< tours que `variety` a fait gagner à la file la plus rapide : chacune en prend sa part
    double flow = 0.0;                      ///< chemin du courant des nuages, dans leur taille du moment ; il recule sous zéro
    float progress = 0.0f;                  ///< remplissage voulu, de 0 à 1
    long long passage = 0;                  ///< son numéro
    float heard = 0.0f;                     ///< niveau écouté à l'instant
    static constexpr int kTrace = 256;
    std::array<float, kTrace + 1> trace{};  ///< niveau passé, du présent à `traced` traversées
    float traced = 1.0f;
    float lag = 0.0f;                       ///< part de pas entre le dernier relevé et l'instant, quand les relevés tombent toujours aux mêmes moments
    static constexpr int kPeaks = 16;
    std::array<float, kPeaks + 1> level{}, peak{};      ///< jauges : du grave à l'aigu ; une seule compte sans `eachBand`
    std::array<float, 64> bands{};
    std::vector<LightCue> cues;
    std::vector<bool> code;                 ///< le mot en morse, une valeur par point
    LightDrawing drawing;
};

/// Peint une part de l'ensemble. Garde seulement ses tampons.
class Brush {
public:
    void paint(const Now& now, const LitGroup& group, const LitGroup::Share& share, const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint);

private:
    struct Spot { Ogre::Vector3 place; float along; int lamp, cell, column, row, columns, rows; };
    std::vector<Spot> mSpots;               // cellules réunies, quand le grain n'est pas la cellule
    std::vector<int> mSpotOf;
    std::vector<std::uint16_t> mColumnOf, mRowOf;       // place de chaque cellule dans son appareil
};

} // namespace bbfx::pattern
