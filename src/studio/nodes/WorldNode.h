#pragma once

#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"

#include <OgreMatrix4.h>
#include <OgreVector4.h>

#include <memory>
#include <string>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Un décor sans fin qu'on traverse (world.glsl) : arcades, escaliers, canyon, grottes, tours, dunes. Il est calculé
/// point par point, en deux temps : jusqu'où le regard peut aller sans rien toucher, par groupes de seize points, puis
/// la paroi à pleine finesse. Le passage du milieu est toujours libre.
class WorldNode : public AnimationNode {
public:
    WorldNode(const std::string& name, Ogre::SceneManager* scene);
    ~WorldNode() override;
    void update() override;
    void restartAt(double) override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "WorldNode"; }

private:
    /// Ce que world.glsl demande, pour l'image comme pour les deux calculs qui la préparent.
    struct Asked { Ogre::Vector4 kind, place, wide, turn, from, more; Ogre::Matrix4 into; };

    void travel();                                      // où l'on est, et les virages autour
    void reach(Ogre::SceneManager& scene);              // avant chaque vue : jusqu'où aller sans rien toucher
    void probe();                                       // la paroi devant, et la plus proche
    void give(gl::Program& program);
    void draw();                                        // les tirages du bruit, faits une fois
    float in(const char* name) const { return valueOf(*this, name); }
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    std::unique_ptr<OwnMatter> mMatter;
    Asked mAsked{};
    double mTravelled = 0.0;                            // en unités : la moitié du passage
    float mUnit = 50.0f, mBend = -1.0f, mBendLength = -1.0f;
    double mWaves[4] = {}, mTurns[4] = {}, mBefore = 0.0, mSeed = -1.0;       // tour de chaque vague du trajet, et ce dont elle tourne par unité

    gl::Texture mReach, mProbe;
    gl::Program mReachProgram{"world_reach.frag"}, mProbeProgram{"world_probe.frag"};
    GLuint mReader = 0, mGrain = 0;
    int mAge = -1;                                      // images depuis la demande ; -1 : aucune
    Ogre::Vector3 mEye = Ogre::Vector3::ZERO;
    bool mSeen = false;

    ParamSpec mSpec;
    Pace mPace;
    std::unique_ptr<ColorSetting> mColor, mSecond, mLights, mRun;
};

} // namespace bbfx
