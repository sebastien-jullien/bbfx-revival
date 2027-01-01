#pragma once

#include "../core/AnimationNode.h"
#include "../core/NodeSettings.h"
#include "../core/ParamSpec.h"
#include "ClipOpening.h"
#include "PictureLook.h"
#include "TheoraClip.h"

#include <future>
#include <memory>
#include <string>

namespace bbfx {

/// Une vidéo Theora dans le graphe. Seule, elle joue à sa vitesse ; avec une durée en temps (`beats`),
/// son image est celle du temps en cours, quel que soit le tempo. Le saut, la répétition et la marche
/// arrière attendent le temps choisi par `quantize`.
///
/// `material_out` et `texture_out` donnent l'image aux autres nœuds, retouchée si on l'a demandé ;
/// vides quand la vidéo n'a pas pu s'ouvrir.
class TheoraClipNode : public AnimationNode {
public:
    /// Un seul argument : le nœud s'appelle « TheoraClipNode » (anciens scripts).
    explicit TheoraClipNode(const std::string& filename);
    TheoraClipNode(const std::string& name, const std::string& filename);
    ~TheoraClipNode() override;
    void update() override;
    void restartAt(double seconds) override;
    std::string getTypeName() const override { return "TheoraClipNode"; }

    void play() { if (mClip) mClip->play(); }
    void pause() { if (mClip) mClip->pause(); }
    void stop() { if (mClip) mClip->stop(); }

    /// Un découpeur place cette vidéo : elle ne suit ni le tempo ni le départ d'une partie. À redire à chaque image.
    void setSliced() { mSliced = true; }

    /// Nul tant que la première vidéo s'ouvre, ou si elle n'a pas pu l'être : getErrorText() dit pourquoi.
    TheoraClip* getClip() { return mClip.get(); }

private:
    /// Ce qui se déclenche au temps : l'ordre attend le prochain temps de la grille.
    struct Gesture {
        bool wanted = false, waiting = false;
        /// Vrai à l'image où le geste se fait ; `at` reçoit son temps exact.
        bool due(bool on, double beat, double before, double grid, double& at);
    };

    /// Ouvre la vidéo sans arrêter l'image ; celle d'avant reste montrée d'ici là.
    void open(const std::string& filename);
    /// Prend la vidéo ouverte dès qu'elle est prête ; illisible, le nœud reste et dit pourquoi.
    void receive();
    void follow(double beat, double secondsPerBeat, bool locked);
    double placeAtBeat(double beat, double secondsPerBeat) const { return mFromTime + (mBackwards ? -1.0 : 1.0) * (beat - mFromBeat) * secondsPerBeat; }
    void showPicture();

    std::string                 mLoadedFile;
    ParamSpec                   mSpec;
    std::unique_ptr<TheoraClip> mClip;
    ClipOpening                 mOpening;
    std::unique_ptr<PictureLook> mLook;
    PictureLook::Setting        mLooked;
    std::unique_ptr<ColorSetting> mKeyColor;
    bool                        mLastPlay = false;
    bool                        mSliced = false;
    std::string                 mLoadedReverseFile;
    std::future<TheoraClip::Opened> mTwin;      // fichier inversé en route
    float                       mLastTimeControl = -1.0f;

    Gesture mJump, mRepeat, mTurn;
    double mFromBeat = 0.0, mFromTime = 0.0;    // la lecture part de là
    double mBeatBefore = 0.0, mPace = 0.0;
    double mRepeatBeat = 0.0, mRepeatTime = 0.0;
    bool mBackwards = false, mRepeating = false, mWasLocked = false;
    bool mOver = false, mLastLoop = true;       // calée et sans boucle : arrivée au bout ; dernier état de « loop »
};

} // namespace bbfx
