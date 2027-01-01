#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../../fx/SmallPicture.h"
#include "../../light/LightLayer.h"
#include "LitGroup.h"

#include <string>
#include <vector>

namespace bbfx {

/// Image sur les lumières : une image de BBFx, lue à la vraie place de chaque cellule.
///
/// La carte réduit l'image à une case par cellule, puis la donne quelques images plus tard, sans que rien ne l'attende. Un
/// export lit sur place : ses lumières montrent l'image du moment.
class PictureLightsNode : public AnimationNode, public light::LightLayer {
public:
    explicit PictureLightsNode(const std::string& name);
    ~PictureLightsNode() override { cleanup(); }
    void update() override;
    void cleanup() override;
    void restartAt(double seconds) override;
    void paint(const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) override;
    std::string getTypeName() const override { return "PictureLightsNode"; }
    /// L'image du spectacle conduit ces lampes : il faut la leur donner sitôt dessinée, sans les repères de l'éditeur.
    bool readsShow() const;
    void readShown(const Ogre::TexturePtr& shown);

private:
    float in(const char* name) const;
    int pick(const char* name) const;
    Ogre::TexturePtr source(bool& seeThrough);
    void ask(const Ogre::TexturePtr& from, bool seeThrough);

    ParamSpec mSpec;
    LitGroup mGroup;
    Pace mAcross, mDown, mSpin;
    Ogre::Vector2 mSlid = Ogre::Vector2::ZERO;
    float mTurn = 0.0f;

    std::string mShown;                         // image montrée ; la suivante attend d'être prête
    SmallPicture mPicture;                      // une case par cellule
    unsigned mRounds = 0;                       // images depuis le départ d'un export
    unsigned long mFrame = 0;                   // dernière image calculée
    bool mLinked = false;                       // une image est reliée, même si rien n'en est encore arrivé
};

} // namespace bbfx
