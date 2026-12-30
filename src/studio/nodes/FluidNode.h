#pragma once

#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../fx/OwnedTexture.h"
#include "../render/WordPicture.h"

#include <array>
#include <memory>
#include <string>

namespace bbfx {

/// Un fluide calculé sur la carte graphique (fluid_*.frag) : vitesse, pression, tourbillons, et l'encre qu'il emporte.
/// Il donne une image, à relier partout où une vidéo se relie. Il avance à pas fixe de 1/60 s, quelle que soit la cadence.
class FluidNode : public AnimationNode {
public:
    explicit FluidNode(const std::string& name);
    ~FluidNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void cleanup() override;
    std::string getTypeName() const override { return "FluidNode"; }

    static constexpr int kJets = 8;
    /// Les vitesses, en hauteurs d'image par seconde, vers le bas : pour ce que le courant emporte. 0 si rien n'est calculé.
    GLuint getCurrent() const { return mSpeed[mSpeedNow].id(); }
    /// Largeur de l'image sur sa hauteur.
    float getShape() const { return mShape; }

private:
    /// Une image reliée, prête à être lue ; `fit` la fait couvrir celle du fluide sans la déformer.
    struct Linked { GLuint id = 0; Ogre::Vector2 fit = Ogre::Vector2::UNIT_SCALE; };
    struct Jet { Ogre::Vector4 way = Ogre::Vector4::ZERO; Ogre::ColourValue ink = Ogre::ColourValue::Black; float level = 0.0f; int throws = 0; };

    float in(const char* name) const { return valueOf(*this, name); }
    int pick(const char* name) const;
    Linked linked(const char* port, std::string& shown);
    void prepare();                                             // tailles et bords des textures
    void empty();
    void placeJets(const Ogre::Vector2& centre);
    void step(const Linked& picture, const Linked& film, const Ogre::Vector4& hand);
    void sum(const gl::Texture& ink, gl::Texture& into);        // toute l'encre, en un point
    void readMovement();
    /// Suite d'un calcul : la passe écrit dans l'autre texture, qui devient la bonne.
    static void flip(std::array<gl::Texture, 2>& pair, int& now) { now = 1 - now; gl::drawInto(pair[static_cast<std::size_t>(now)]); }

    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor, mSecond, mPaper;
    OwnedTexture mTexture;
    std::string mName, mShown[3];                               // images reliées en cours : fondue, film, obstacle
    WordPicture mWords;
    std::string mTold;                                          // erreur de police déjà dite

    int mWide = 0, mHigh = 0, mBorders = -1;                    // points de l'encre
    float mShape = 16.0f / 9.0f;
    std::array<gl::Texture, 2> mSpeed, mPress, mInk, mWatch;
    int mSpeedNow = 0, mPressNow = 0, mInkNow = 0, mWatchNow = 0;
    gl::Texture mCurl, mSpread, mSolid, mPart, mSmall, mBefore, mAfter, mCalm, mMean;
    bool mWatching = false;
    std::array<Jet, kJets> mJets;
    double mClock = 0.0;
    long long mDone = 0;                                        // pas déjà faits
    Ogre::Vector2 mCentre = Ogre::Vector2::ZERO;
    bool mCentred = false;
    GLuint mReader = 0;
    bool mReading = false;

    gl::Program mMove{"fluid_move.frag"}, mTurn{"fluid_curl.frag"}, mPush{"fluid_push.frag"}, mDiverge{"fluid_spread.frag"}, mSearch{"fluid_press.frag"},
        mEven{"fluid_even.frag"}, mCarry{"fluid_carry.frag"}, mSum{"fluid_sum.frag"}, mPour{"fluid_pour.frag"}, mWall{"fluid_solid.frag"},
        mWatcher{"fluid_watch.frag"}, mLook{"fluid_look.frag"};
};

} // namespace bbfx
