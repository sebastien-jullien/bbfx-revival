#pragma once

#include "BySize.h"
#include "../../core/Gl.h"
#include "../../light/LightOutput.h"

#include <OgreMatrix4.h>
#include <OgreQuaternion.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Ogre { class SceneManager; }

namespace bbfx {

/// Les appareils de lumière d'un décor, dessinés en nombre : lumière reçue par les surfaces, faisceaux dans l'air, lentilles.
/// À côté des 24 lampes de StageLight, qui ne changent pas : sans appareil, rien ici ne travaille.
///
/// La vue est coupée en cases ; chacune a la liste des lampes qui la touchent, faite par le processeur. Une matière ne
/// calcule que les lampes de sa case (field.glsl). Un panneau est une seule lampe, qui montre l'image de ses cellules :
/// une cellule à 1, partout allumée, éclaire devant le panneau comme une lampe de BBFx à puissance 1.
class StageField {
public:
    ~StageField() { release(); }
    void release();

    /// Motifs de la planche, dans l'ordre de `BeamSource::gobo` : le rang 0 est « none ».
    static const std::vector<std::string>& goboNames();

    /// Relève ce qui brille dans ce décor. Faux : rien, et la suite est sans effet.
    bool gather(Ogre::SceneManager& scene);
    bool isLit() const { return mLamps > 0; }

    static constexpr int kShadows = 8;
    /// Une ombre accordée : d'où la dessiner. Les plus fortes des lampes qui en demandent une.
    struct Caster { Ogre::Vector3 place = Ogre::Vector3::ZERO, way = Ogre::Vector3::NEGATIVE_UNIT_Y, up = Ogre::Vector3::UNIT_Z; float angle = 0.5f, nearest = 1.0f, farthest = 400.0f; };
    const std::vector<Caster>& getCasters() const { return mCasters; }
    /// Du monde à la planche d'ombre, pour ce rang.
    void castBy(std::size_t rank, const Ogre::Matrix4& toSheet);

    /// Range les lampes par case de cette vue et les donne à lire aux matières (places 14 et 15).
    void lookFrom(const Ogre::Vector3& eye, const Ogre::Matrix4& viewProj, float pixel);
    void bind() const;
    /// Ce que le bloc BbfxScene dit d'elles : uField et uFieldMore.
    using Vec4 = std::array<float, 4>;
    Vec4 getField(bool tallSheet) const;
    Vec4 getFieldMore() const { return {kNearest, mShells, mPixel, static_cast<float>(mFixed.size())}; }

    /// Ajoute à une image linéaire les faisceaux, les tubes et les lentilles de la vue en cours.
    struct Picture { GLuint texture = 0, depth = 0; int width = 0, height = 0; float floor = -1.0e6f; bool mirrored = false; };
    void shine(const Picture& picture, float dust);
    /// Ce qui s'y prépare à demi-taille : à appeler avant que l'image à éclairer ne soit écrite, puisque la passe qui suit grandit (gl::drawScreen).
    void lightAir(const Picture& picture, float dust);

    /// Ce que porte la dernière vue, pour les essais.
    /// `refused` : sources allumées qui ne se dessinent pas, faute de place.
    struct Count { int beams = 0, panels = 0, tubes = 0, cells = 0, shadows = 0, longest = 0, refused = 0; float average = 0.0f, milliseconds = 0.0f; };
    const Count& getCount() const { return mCount; }
    /// Combien de fois ses textures de travail ont été faites depuis le début.
    int getMade() const { return mMade; }

    static constexpr int kColumns = 32, kRows = 18, kDepths = 16;

private:
    static constexpr float kNearest = 12.0f, kFarthest = 1300.0f;       // rayons de la première coquille et de la dernière
    static constexpr float kMelt = 0.3f;        // part d'une case où elle se fond dans la voisine (FIELD_SOFT dans field.glsl) : ses lampes sont cherchées jusque-là
    static constexpr int kMost = 256, kPanels = 128, kTubes = 40, kBeams = 128;  // par case et par sorte : relevées, puis gardées. Les autres tubes et faisceaux comptent dans la force des gardés

    /// Ce qu'une lampe touche : un cône, ou tout ce qui est assez près d'un segment.
    struct Bound { Ogre::Vector3 from, way; float sine = 0.0f, cosine = 1.0f, low = 0.0f, high = 0.0f, reach = 0.0f, strength = 0.0f; bool round = false; };
    struct Tiles { std::array<int, 6> x{}; int y = 0, columns = 0, rows = 0, width = 0, height = 0; float stretch = 1.0f, force = 0.0f; std::vector<Ogre::Vector3> shown; };   // l'image, sa cellule la plus claire à 1, et sa force

    void drawSheet();
    void makeDust();
    /// Donne une place à l'image de ces cellules, à six flous, et la dessine si elle a changé. Faux : plus de place.
    bool layTiles(std::size_t rank, const Ogre::Vector3* cells, int columns, int rows, bool line, float power, float stretch);
    void sendTiles();
    void cutView(const Ogre::Vector3& eye, const Ogre::Matrix4& viewProj);

    std::vector<Vec4> mFixed, mWhole;               // lampes, couleurs, ombres ; puis les cases de la vue
    std::vector<Bound> mBounds;
    std::vector<Caster> mCasters;
    int mLamps = 0, mFirstPanel = 0, mFirstTube = 0, mShadowAt = 0;
    std::vector<int> mPanelCells;                   // cellules de chaque panneau
    float mShells = 1.0f, mPixel = 0.001f;
    Count mCount;
    int mMade = 0;
    /// Prépare un programme qui dessine les lampes à partir de `first`, pour une image de cette taille.
    bool ready(gl::Program& program, const Picture& picture, GLuint depth, int width, int height, int first) const;

    std::vector<Tiles> mTiles;
    int mShelfX = 0, mShelfY = 0, mShelfHigh = 0;
    std::vector<std::uint16_t> mSending;            // la partie changeante de la planche, rangée comme elle
    int mDirtyTop = 0, mDirtyEnd = 0, mDirtyWide = 0;
    std::vector<Ogre::Vector3> mPicture;
    std::vector<float> mFilled;                     // d'un tube : la même image, toutes ses cellules à 1
    std::vector<Ogre::Vector3> mWork, mFewer;

    // Cases de la vue, par blocs de 4 × 3 × 4 : chaque bloc se remplit dans son fil.
    static constexpr int kBlockCells = 48, kBlockAcross = 4, kBlockDown = 3, kBlockDeep = 4;
    struct Cell { int first = 0, count = 0, weak = 0; float beams = 1.0f, tubes = 1.0f; };       // sa liste, et le renfort des lampes gardées ; pour les tubes, à partir du rang `weak`
    struct Block { int rank = 0; std::array<Cell, kBlockCells> cells; std::vector<Vec4> lists; };
    void sortBlock(Block& block) const;
    struct View { Ogre::Vector3 eye; std::array<Vec4, static_cast<std::size_t>(kColumns) * kRows> middles; std::array<float, kDepths + 1> radii; } mView{};  // w : cosinus jusqu'au coin le plus écarté
    enum Line : std::size_t { kX, kY, kZ, kWayX, kWayY, kWayZ, kSine, kCosine, kLow, kHigh, kReach, kStrength, kFall, kLines };
    std::array<std::vector<float>, kLines> mLines;  // les lampes dans l'ordre de mOrder, une grandeur par ligne
    std::vector<std::uint16_t> mOrder;
    std::vector<Block> mBlocks;

    std::array<GLuint, 4> mData{};                  // à tour de rôle : la carte lit encore celle d'avant
    std::array<int, 4> mDataRows{};
    std::size_t mTurn = 0;
    gl::Texture mSheet;
    GLuint mDust = 0;
    /// L'air d'une vue, à demi-taille : la plus proche et la plus lointaine des quatre profondeurs de chaque point, les points
    /// où elles diffèrent, la lumière jusqu'à la plus lointaine et, à ces points seulement, jusqu'à la plus proche.
    struct Air { gl::Texture split, edges, whole, before; };
    BySize<Air> mAir;
    gl::Program mGobos{"gobo_sheet.frag"}, mBeam{"field_beam.frag", "field_beam.vert"}, mPanel{"field_panel.frag", "field_panel.vert"},
        mPanelNear{"field_panel_near.frag", "field_panel.vert"}, mTube{"field_tube.frag", "field_tube.vert"}, mSplit{"field_split.frag"}, mLay{"field_lay.frag"},
        mLens{"field_lens.frag", "field_lens.vert"}, mRod{"field_rod.frag", "field_rod.vert"};
};

} // namespace bbfx
