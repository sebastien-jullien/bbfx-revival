#pragma once

#include "TunnelWay.h"
#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../../fx/OwnedTexture.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"

#include <OgreHardwareVertexBuffer.h>

#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Un conduit sans fin autour de la vue : sa section, ses virages, ses embranchements, et des parois qui se
/// déplient exactement, pour y tendre des images. Le trajet est calculé ici (TunnelWay), la paroi par la carte
/// graphique (tunnel.vert), son habillage par la matière commune (tunnel.glsl dans pbr.frag).
class TunnelNode : public AnimationNode {
public:
    TunnelNode(const std::string& name, Ogre::SceneManager* scene);
    ~TunnelNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "TunnelNode"; }

    static constexpr std::size_t kMostRings = 8192; ///< tronçons dessinés, toutes branches comprises
    static constexpr int kPictures = 4;

private:
    /// Un tronçon de paroi, d'un anneau au suivant.
    struct Piece { float grain[4], placeA[4], placeB[4], turnA[4], turnB[4], shapeA[4], shapeB[4], more[4]; };
    /// Un point de la section : place, part du tour, 0 anneau proche ou 1 anneau lointain ; normale.
    struct Corner { float place[4], normal[3]; };

    void build();
    void makeRoom(std::size_t pieces);                  // le tampon des tronçons grandit avec le besoin
    void takeSection();                                 // la section du moment, mélange de deux
    void cutSection(int first, int second, float passage);      // refaite seulement quand elle change
    int chosen(long long fork);
    void placeRings(double here, double beat);
    void paper(double here, double beat);               // images, dalles et lumières
    void keepPast(const std::string& picture, double beat);     // les images d'avant, pour la descente
    float pick(const char* name) const;
    float in(const char* name) const { return valueOf(*this, name); }
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    std::unique_ptr<OwnMatter> mMatter;
    Ogre::HardwareVertexBufferSharedPtr mSection, mPieces;
    std::vector<Piece> mDrawn;
    std::size_t mRoom = 0;
    std::vector<float> mAngles;                         // directions des points de la section
    TunnelWay mWay;
    std::map<long long, int> mSides;                    // côtés déjà pris
    float mReach = 1.0f, mAround = 6.28f, mMiddle = 0.125f;      // de la section, pour une taille de 1 : rayon, tour, part de la paroi de droite
    int mWalls = 4;
    std::tuple<int, int, float> mCut{-1, -1, 0.0f};     // sections et mélange du tampon
    double mRing = 40.0, mHere = 0.0, mPictureLength = 40.0;      // longueur d'un anneau, place le long du trajet, longueur d'une image

    OwnedTexture mPast;                                 // les dernières images, en damier
    gl::Program mCopy{"copy.frag"};
    std::string mPastOf;                                // l'image gardée
    long long mPastAt = 0;
    double mPastStep = 0.0;

    ParamSpec mSpec;
    Pace mPace, mRoll, mWaves, mScroll, mShift;
    // Ce qui se répète le long du trajet : changé en direct, il s'étire autour de l'œil au lieu de défiler depuis le départ.
    Pace mTwists{16.0}, mSqueezes{16.0}, mRipples{16.0}, mPictures{16.0}, mBends{16.0};
    std::unique_ptr<ColorSetting> mColor, mSecond, mDarks, mLights;
};

} // namespace bbfx
