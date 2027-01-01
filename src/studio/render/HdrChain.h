#pragma once

#include "../../core/Gl.h"
#include "../../fx/Atmosphere.h"
#include "../../fx/Look.h"
#include "../../fx/OwnedTexture.h"

#include <OgreColourValue.h>
#include <OgreMatrix4.h>

#include <functional>
#include <memory>
#include <string>

namespace Ogre { class Camera; class MultiRenderTarget; class SceneManager; }

namespace bbfx {

/// Ce qu'un décor garde d'une image à l'autre.
struct HdrHistory {
    gl::Texture exposure[2];        ///< un seul pixel : exposition atteinte
    int turn = 0;
    Ogre::Matrix4 viewProj;
    bool fresh = true;              ///< rien d'utilisable encore
    void release() { exposure[0].release(); exposure[1].release(); fresh = true; }
};

/// Rendu à grande plage de lumière d'un décor, puis courbe de film, halo et couleurs.
///
/// Les objets écrivent leur couleur telle qu'elle s'affiche (racine 2,2) mais sans la couper à 1 :
/// les matières d'avant la 3.6 y gardent leur teinte et leurs mélanges, et tout ce qui dépasse 1
/// devient vraiment lumineux. Les calculs de lumière se font ensuite sur les valeurs linéaires.
class HdrChain {
public:
    explicit HdrChain(std::string name) : mName(std::move(name)) {}
    ~HdrChain() { release(); }

    struct View {
        Ogre::SceneManager& scene;
        Ogre::Camera& camera;
        Ogre::ColourValue background;
        const Look& look;
        const Atmosphere& air;
        Lens lens;
        float time = 0.0f, dt = 0.0f;
        bool keep = true;           ///< faux : même image redessinée, rien n'avance
    };
    /// Dessine le décor et écrit l'image finie dans `target`, une texture RVB à 8 bits.
    void draw(const View& view, HdrHistory& history, OwnedTexture& target);
    void release();

    /// Appelés autour du dessin des objets : lumières, ombres et reflets à préparer, brume à ajouter.
    std::function<void(const View&, uint32_t width, uint32_t height)> beforeScene;
    struct Buffers { GLuint color, depth; int width, height; Ogre::Matrix4 invViewProj; };
    /// Rend la brume (couleur ajoutée, part de lumière qui passe) ou 0.
    std::function<GLuint(const View&, const Buffers&)> haze;
    /// Calcule, à demi-taille, la lumière des appareils dans l'air. Vrai si `shine` a quelque chose à ajouter.
    std::function<bool(const View&, const Buffers&)> beams;
    /// Ajoute à l'image linéaire ce qui brille par lui-même : les appareils de lumière.
    std::function<void(const View&, const Buffers&, const gl::Texture&)> shine;
    /// La brume vient d'être posée au milieu du décor : ce qui se dessine ensuite s'y voile lui-même.
    std::function<void()> afterHaze;
    /// Distance des points de la dernière image dessinée.
    const Ogre::TexturePtr& getDepth() const { return mDepth.get(); }
    /// Pourquoi cette table de couleurs ne peut pas servir ; vide si elle est bonne.
    static std::string tableProblem(const std::string& file);

private:
    void fit(uint32_t width, uint32_t height, Ogre::Camera& camera);
    void dropTarget();
    GLuint colorTable(const std::string& file);

    std::string mName;
    OwnedTexture mColor, mDepth;                    // rendu des objets
    Ogre::MultiRenderTarget* mTarget = nullptr;
    static constexpr int kGlowLevels = 7, kFineLevels = 2;      // les secondes, au-dessus du 1080p : même largeur de halo à l'écran
    // Une texture par rôle : une passe que le pilote coupe y laisse l'image d'avant, presque la même (gl::drawScreen).
    gl::Texture mSettled, mLinear[2], mShade[2], mGlow[kGlowLevels + kFineLevels], mRise[kGlowLevels + kFineLevels], mGraded, mReady, mBlurred;
    std::string mTableName;
    GLuint mTable = 0;
    Ogre::Vector3 mTableLow, mTableHigh;            // DOMAIN_MIN, DOMAIN_MAX

    gl::Program mShadeProgram{"hdr_occlusion.frag"}, mSoftenProgram{"hdr_occlusion_blur.frag"};
    gl::Program mResolve{"hdr_resolve.frag"}, mCopy{"copy.frag"}, mBack{"hdr_back.frag"}, mStreak{"hdr_motion.frag"}, mFocusReady{"hdr_focus_ready.frag"}, mFocus{"hdr_focus.frag"}, mFocusMix{"hdr_focus_mix.frag"};
    gl::Program mDown{"hdr_bloom_down.frag"}, mUp{"hdr_bloom_up.frag"}, mMeter{"hdr_exposure.frag"};
    gl::Program mGrade{"hdr_grade.frag"}, mFinish{"hdr_finish.frag"};
};

} // namespace bbfx
