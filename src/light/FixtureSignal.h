#pragma once

#include "Desk.h"
#include "FixtureProfile.h"

#include <OgreVector.h>

#include <cstdint>
#include <vector>

namespace bbfx::light {

/// Ce que fait un appareil, demandé par le show ou lu sur les canaux d'une console. Une valeur sans canal reste sans effet.
struct LampState {
    float level = 1.0f;                                 ///< gradateur général, de 0 à 1
    Ogre::Vector3 hue = Ogre::Vector3(1.0f, 1.0f, 1.0f);    ///< sa couleur, tenue pendant qu'il est éteint
    float pan = 0.0f, tilt = 0.0f;                      ///< degrés depuis le milieu de la course
    float zoom = 0.0f, focus = 0.5f, frost = 0.0f;      ///< de 0 à 1 ; mise au point nette à 0,5
    float strobe = 0.0f;                                ///< éclats par seconde ; 0 : lumière fixe
    int gobo = 0;                                       ///< rang dans la fiche, à partir de 1 ; 0 : aucun
    float goboTurn = 0.0f, prismTurn = 0.0f;            ///< tours par seconde ; à l'arrêt, l'angle qui suit
    float goboAngle = 0.0f, prismAngle = 0.0f;          ///< degrés
    int prism = 0;                                      ///< rang du prisme de l'appareil, à partir de 1 ; 0 : aucun
};

/// D'une valeur telle qu'affichée, comme un ColourValue, à la lumière émise, et l'inverse : une puissance 2,2, comme partout
/// dans le rendu. La première se lit dans une table : des milliers de cellules par image.
float lightFor(float shown);
float shownFor(float light);

/// La langue d'un appareil dans un de ses modes : de l'état aux canaux, et des canaux à l'état.
/// Les couleurs de cellules sont « telles qu'affichées », de 0 à 1, niveau compris.
class FixtureSignal {
public:
    FixtureSignal() = default;
    FixtureSignal(const FixtureProfile& profile, const Mode& mode);

    /// `fine` : place du canal fin quand il n'est pas juste derrière, sinon -1. `glide` : fond pendant un passage, au lieu de basculer.
    /// D'une intensité, `base` est la valeur à force nulle et `dark` celle de la lampe éteinte ; `step` : elle n'a pas de milieu.
    struct Value { int offset, fine; float value; int bytes; bool intensity, glide; float base = 0.0f, dark = 0.0f; bool step = false; };

    int footprint() const { return mFootprint; }
    bool has(Does does) const { return mHas[static_cast<std::size_t>(does)]; }
    /// Faux quand le mode conduit tout l'appareil d'un bloc : ses cellules montrent alors la même couleur.
    bool drivesCells() const { return mDrivesCells; }
    /// Ce que ce niveau du pupitre, qui baisse l'ordre envoyé, devient à l'œil.
    float shownAtDesk(float level) const { return !mDims || mLeaps ? (level >= kLeastLit ? 1.0f : 0.0f) : mSuitsEye ? level : shownFor(level); }
    bool isWhiteOnly() const { return mColors == Colors::white; }
    /// Un éclat par le canal de l'appareil ; sinon, c'est la lumière qui clignote.
    bool hasStrobe() const { return mFlashes; }
    /// La cadence que l'appareil tiendra vraiment pour celle-ci : jamais plus vite, 0 s'il ne sait pas aller si lentement.
    float flashesFor(float wanted) const;
    /// Faux : ni gradateur ni couleur à doser. Cette lampe est allumée ou éteinte.
    bool dims() const { return mDims; }
    /// Une lampe à éclats, et rien d'autre : sans éclat demandé, elle reste noire.
    bool onlyFlashes() const { return mOnlyFlashes; }

    int prisms() const { return static_cast<int>(mPrisms.size()); }
    /// Nombre d'images que donne ce prisme ; 1 sans prisme.
    int facets(int prism) const { return prism > 0 && prism <= prisms() ? mPrisms[static_cast<std::size_t>(prism) - 1] : 1; }

    /// Ramène des couleurs à ce que cet appareil sait montrer : un seul blanc, la roue, un seul bloc.
    void fit(Ogre::Vector3* cells) const;
    /// Rend la lumière ordonnée à l'appareil, de 0 à 1 : ce que compte la limite d'éclats. Le pupitre s'applique après, dans
    /// DmxUniverses.
    float encode(const LampState& state, const Ogre::Vector3* cells, std::vector<Value>& out) const;
    /// `bytes` : au moins `footprint()` octets, à partir de l'adresse de l'appareil.
    void decode(const std::uint8_t* bytes, LampState& state, Ogre::Vector3* cells) const;

private:
    enum class Colors { white, mixed, filters, wheel };
    struct Wire { Channel channel; int offset = 0, fine = -1, group = 0; bool intensity = false, glide = false, main = true, step = false; float base = 0.0f, dark = 0.0f; };   // main : faux, il reste au repos
    /// Une cellule, ou tout l'appareil (groupe 0) : quelles lampes elle porte.
    struct Group { bool rgb = false, white = false, warm = false, amber = false, dimmer = false, lit = false; };
    struct Parts { float red = 0, green = 0, blue = 0, white = 0, warm = 0, amber = 0, dimmer = 0; };
    /// Un canal qui donne tel quel une de ces forces : la plupart, et presque tous ceux d'un appareil à cellules.
    struct Plain { int offset, group; float Parts::* part; bool intensity, glide; };
    /// Ce qu'il faut demander à une lampe pour qu'elle paraisse à `shown` : sa lumière, ou `shown` si elle s'adapte déjà à l'œil.
    float command(float shown) const;
    /// La même, depuis la lumière voulue.
    float order(float light) const;
    float lightOf(float order) const;                   ///< l'inverse
    Parts split(const Group& group, const Ogre::Vector3& color) const;
    static void findZero(Wire& wire);                   ///< où un canal de lumière est nul, et où la lampe est éteinte
    /// La place de cette roue qui montre le mieux cette teinte, et de combien elle s'en écarte.
    const Range* nearestColor(const Channel& channel, const Ogre::Vector3& hue, float& gap) const;

    std::vector<Wire> mWires;
    std::vector<Plain> mPlain;
    std::vector<std::size_t> mOthers;                   ///< les rangs, dans `mWires`, de ceux qui demandent un calcul
    std::vector<Group> mGroups;                         ///< le premier : tout l'appareil ; puis une cellule chacun
    std::vector<Ogre::Vector3> mWheel;                  ///< couleurs que la roue sait montrer
    std::vector<int> mPrisms;                           ///< facettes de chacun de ses prismes
    std::vector<bool> mHas = std::vector<bool>(static_cast<std::size_t>(Does::effect) + 1, false);
    Colors mColors = Colors::white;
    Moves mMoves;
    int mFootprint = 0, mCells = 1, mGobos = 0;
    bool mDrivesCells = false, mSuitsEye = false, mDims = false, mFlashes = false;
    bool mLeaps = false;                                ///< son gradateur général est lui aussi allumé ou éteint, sans milieu
    bool mOnlyFlashes = false;
};

/// Couleur, telle qu'affichée, d'un blanc de cette température ; 6 500 K donne le blanc de l'écran.
Ogre::Vector3 whiteOf(float kelvin);

} // namespace bbfx::light
