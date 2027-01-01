#pragma once

#include "BySize.h"
#include "HdrChain.h"
#include "StageField.h"
#include "../../audio/Sound.h"
#include "ShadowMaterials.h"
#include "Surroundings.h"

#include <array>
#include <memory>

namespace Ogre { class Camera; class Light; class SceneManager; class Viewport; }

namespace bbfx {

/// Lumières, ombres, ambiance, reflets du sol et brume d'un décor, partagés par toutes les matières
/// de la 3.6 : un bloc de réglages lu par chaque programme, et trois textures toujours branchées
/// aux mêmes places (10 : alentours, 11 : ombres, 12 : reflet du sol).
class StageLight {
public:
    ~StageLight() { release(); }

    /// Avant le dessin des objets : relève les lampes, dessine leurs ombres et le reflet du sol. `classic` : le rendu des projets d'avant la 3.6.
    void prepare(const HdrChain::View& view, uint32_t width, uint32_t height, bool classic);
    /// Après : la brume et les faisceaux, ou 0 s'il n'y en a pas.
    GLuint haze(const HdrChain::View& view, const HdrChain::Buffers& buffers);
    /// Puis les appareils : leurs faisceaux dans l'air, leurs lentilles, ajoutés à cette image linéaire.
    /// La lumière des appareils dans l'air, à demi-taille ; vrai s'il y en a. Puis ce qu'ils ajoutent à l'image.
    bool beams(const HdrChain::View& view, const HdrChain::Buffers& buffers);
    void shine(const HdrChain::View& view, const HdrChain::Buffers& buffers, const gl::Texture& picture);
    /// La brume est dans l'image : ce qui se dessine encore se voile lui-même (`seenThrough`).
    void mistIsLaid();
    void release();

    /// Un décor va disparaître avec ses caméras.
    void forget(Ogre::SceneManager* scene);

    /// Objets du sol, absents de leur propre reflet.
    static constexpr unsigned kFloor = 1u << 30;
    static constexpr int kMaxLights = 24, kShadows = 5;

    const StageField& getField() const { return mField; }
    /// Textures de travail gardées : une taille d'image chacune.
    std::size_t getSizes() const { return mHazes.size(); }
    /// Combien de fois elles ont été faites depuis le début.
    int getMade() const { return mMade + mField.getMade(); }

private:
    using Vec4 = std::array<float, 4>;
    using Mat4 = std::array<float, 16>;
    /// Même disposition que le bloc BbfxScene de scene.glsl.
    struct Block {
        Mat4 viewProj, invViewProj, mirrorViewProj, shadow[kShadows];
        Vec4 eye, screen, time, counts, around, ambient, air, ground, airMore;
        Vec4 soft[9];
        Vec4 place[kMaxLights], path[kMaxLights], color[kMaxLights], more[kMaxLights];
        Vec4 bands[Sound::kBands / 4], sound, hits;
        Vec4 field, fieldMore;                      // les appareils (StageField)
    };
    void lookFrom(const Ogre::Camera& camera, uint32_t width, uint32_t height);
    void upload();
    void bind();
    void gatherLights(const HdrChain::View& view);
    void drawShadows(const HdrChain::View& view);
    void drawMirror(const HdrChain::View& view, uint32_t width, uint32_t height);

    Block mBlock{};
    GLuint mBuffer = 0;
    Surroundings mSurroundings;
    std::map<Ogre::SceneManager*, std::string> mShownAround;    // l'ambiance que montre chaque décor
    GLuint mAround = 0;

    std::unique_ptr<ShadowMaterials> mShadowMaterials;
    OwnedTexture mShadowMap, mTallMap;              // la seconde, deux fois plus haute, dès qu'un appareil fait une ombre
    GLuint mShadowShown = 0;
    OwnedTexture& shadowMap(bool tall);
    struct Caster { const Ogre::Light* light = nullptr; float angle = 0.0f, reach = 0.0f; };
    std::array<Caster, kShadows> mCasters;
    static constexpr std::size_t kHelpers = kShadows + 1 + StageField::kShadows;
    std::map<Ogre::SceneManager*, std::array<Ogre::Camera*, kHelpers>> mCameras;     // cinq ombres, un reflet, puis les ombres des appareils
    Ogre::Camera& cameraOf(Ogre::SceneManager& scene, std::size_t which);

    // Chaque vue retrouve les siennes : une sortie à sa taille ne fait pas refaire celles de la vue principale.
    struct Mirror { OwnedTexture scene, depth; gl::Texture plain, linear, picture; };
    BySize<Mirror> mMirrors;
    BySize<gl::Texture> mHazes;
    GLuint mMirrorShown = 0;
    int mMade = 0;
    bool mShiftedShine = false;                     // le sol montre les éclats où il les montrait jusqu'à la 3.8
    gl::Program mCopy{"copy.frag"}, mHazeProgram{"haze.frag"}, mToLinear{"field_mirror.frag"}, mToScreen{"hdr_back.frag"};

    StageField mField;
};

} // namespace bbfx
