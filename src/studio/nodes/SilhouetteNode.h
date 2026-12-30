#pragma once

#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../fx/OwnedTexture.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Sépare une personne de son fond dans une image reliée, et mesure le mouvement (person_*.frag). Sans modèle d'IA :
/// par un fond appris, une couleur de fond, ou la clarté.
class SilhouetteNode : public AnimationNode {
public:
    explicit SilhouetteNode(const std::string& name);
    ~SilhouetteNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void cleanup() override;
    std::string getTypeName() const override { return "SilhouetteNode"; }

    /// Mesure du mouvement : largeur et hauteur de la petite image comparée à la précédente.
    static constexpr int kWide = 96, kHigh = 54;

private:
    float in(const char* name) const { return valueOf(*this, name); }
    int pick(const char* name) const;
    bool rises(const char* name, bool& before) const;
    void learn(GLuint image, float dt);
    void separate(GLuint image);
    void look(GLuint image);
    void watch(GLuint image, float dt);
    void compare();
    void give(const char* name, float value) { mOutputs.at(name)->setValue(value); }

    ParamSpec mSpec;
    std::string mName, mShown;
    std::unique_ptr<ColorSetting> mGround, mColor;
    OwnedTexture mTexture;
    int mWidth = 0, mHeight = 0;

    std::array<gl::Texture, 2> mStage, mShape;
    int mStageNow = 0, mShapeNow = 0;
    bool mAsked = false, mForgot = false, mKnown = false;
    float mWait = 0.0f, mLearning = 0.0f;       // secondes qui restent
    int mTaken = 0;                             // images déjà apprises

    gl::Texture mSmall;
    GLuint mReader = 0;
    int mAge = -1;                              // images depuis la demande de lecture ; -1 : aucune
    double mClock = 0.0;
    long long mLooks = 0;
    std::vector<std::uint8_t> mBefore, mNow;
    float mMotion = 0.0f, mPresence = 0.0f, mX = 0.5f, mY = 0.5f;

    gl::Program mLearn{"person_learn.frag"}, mApart{"person_apart.frag"}, mClean{"person_clean.frag"}, mLook{"person_look.frag"}, mCopy{"person_small.frag"};
};

} // namespace bbfx
