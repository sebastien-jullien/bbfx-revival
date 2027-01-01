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
    /// Vrai quand la caméra reliée montre son film de remplacement.
    bool filmShown() const;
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

    /// Une scène vide apprise. La caméra et le film qui la remplace ont chacun la leur.
    struct Learned {
        std::array<gl::Texture, 2> stage;
        int now = 0, taken = 0;                 // texture du moment ; images déjà apprises
        bool known = false;
    };
    std::array<Learned, 2> mLearned;
    std::size_t mFilm = 0;                      // 1 : le film joue à la place de la caméra
    std::array<gl::Texture, 2> mShape;
    int mShapeNow = 0;
    bool mAsked = false, mForgot = false;
    float mWait = 0.0f, mLearning = 0.0f;       // secondes qui restent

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
