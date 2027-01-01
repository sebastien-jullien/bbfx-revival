#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/Drawable.h"
#include "../render/Shapes.h"
#include "../../core/Gl.h"
#include "../../fx/OwnedTexture.h"

#include <OgreMaterial.h>

#include <cstdint>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Jusqu'à 500 000 grains dont le mouvement est calculé par la carte graphique (particles_step.frag)
/// et qui sont dessinés sans passer par le processeur (particles.vert). Ils naissent d'un endroit, ou
/// se rangent sur une forme : un modèle, un texte, une image, un relevé 3D, ou l'image vivante d'un nœud relié.
class GpuParticleNode : public AnimationNode {
public:
    GpuParticleNode(const std::string& name, Ogre::SceneManager* scene);
    ~GpuParticleNode() override;
    void update() override;
    void restartAt(double) override {
        mFresh = true;
        mLastBlow = mPushed = 0.0f;
        mReading = false;       // les places relevées sont celles d'avant
        mLeaders.clear();
        mFlowing.restart();
    }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "GpuParticleNode"; }

    static constexpr int kMost = 500000, kMostWithoutGpu = 20000;

    /// Où sont les premiers grains, relevés une image plus tôt pour ne pas attendre la carte.
    /// Un ruban les suit (RibbonNode). `wanted` au plus 256.
    const std::vector<Ogre::Vector3>& follow(int wanted);

private:
    /// Une forme rangée comme la carte la lit, ou ce qui a empêché de la faire.
    struct Laid { int high = 0; float foot = -0.5f, wide = 0.5f; std::vector<float> places; std::vector<std::uint8_t> colors; std::string error; };
    struct Shape {
        std::string shown, making;                      // forme montrée, forme en route
        std::future<std::shared_ptr<const Laid>> coming;
        std::shared_ptr<const Laid> laid;               // calculée, en route vers la carte
        OwnedTexture places, colors, nextPlaces, nextColors;
        std::optional<gl::Sending> sendingPlaces, sendingColors;
        bool live = false;                              // l'image reliée, lue à chaque image
        float foot = -0.5f, wide = 0.5f;                // bas et demi-largeur de la forme
        int turn = 0;                                   // les textures d'une forme et de la suivante ont chacune leur nom
        std::string error;
        void forget() { sendingPlaces.reset(); sendingColors.reset(); nextPlaces.release(); nextColors.release(); laid.reset(); making.clear(); }
    };
    struct Step;
    static std::shared_ptr<const Laid> layOut(const ShapeRecipe& recipe, int count, bool flat, bool relief);
    void resize(int count);
    bool prepare(Shape& shape, const std::string& kind, bool second, int count);
    bool send(Shape& shape, bool atOnce);
    void settle(Shape& shape);
    bool isShaped(const Step& step) const;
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
    float mPushed = 0.0f;                   // part de la montée en cours déjà donnée
    Pace mFlowing;                          // le courant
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
