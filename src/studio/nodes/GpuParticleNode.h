#pragma once

#include "../../core/NodeSettings.h"
#include "../render/Drawable.h"
#include "../../core/Gl.h"
#include "../../fx/OwnedTexture.h"

#include <OgreMaterial.h>

#include <memory>
#include <string>
#include <vector>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Jusqu'à 500 000 grains dont le mouvement est calculé par la carte graphique (particles_step.frag)
/// et qui sont dessinés sans passer par le processeur (particles.vert). Ils naissent d'un endroit, ou
/// se rangent sur une forme : un modèle, un texte, une image.
class GpuParticleNode : public AnimationNode {
public:
    GpuParticleNode(const std::string& name, Ogre::SceneManager* scene);
    ~GpuParticleNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "GpuParticleNode"; }

    static constexpr int kMost = 500000, kMostWithoutGpu = 20000;

    /// Où sont les premiers grains, relevés une image plus tôt pour ne pas attendre la carte.
    /// Un ruban les suit (RibbonNode). `wanted` au plus 256.
    const std::vector<Ogre::Vector3>& follow(int wanted);

private:
    struct Shape { std::string wanted; OwnedTexture places, colors; };
    struct Step;
    void resize(int count);
    bool takeShape(Shape& shape, const std::string& kind, const char* model, int count);
    void stepOnCard(const Step& step);
    void stepOnProcessor(const Step& step);
    void readLeaders();
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    Ogre::MaterialPtr mMaterial;
    std::string mId;

    OwnedTexture mPlaces[2], mSpeeds[2];    // place et âge ; vitesse et durée de vie
    Shape mShapes[2];
    int mNow = 0, mCount = 0, mHigh = 0;
    bool mFresh = true;                     // rien n'est encore placé
    bool mOnCard = true;
    float mLastBlow = 0.0f;
    gl::Program mProgram{"particles_step.frag"};
    GLuint mFramebuffer = 0, mReader = 0;
    int mFollowed = 0;
    bool mReading = false;
    std::vector<Ogre::Vector3> mLeaders;
    std::vector<Ogre::Vector4> mCpuPlaces, mCpuSpeeds;      // sans calcul graphique
    std::vector<Ogre::Vector4> mCpuShapes[2];

    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor, mSecond;
};

} // namespace bbfx
