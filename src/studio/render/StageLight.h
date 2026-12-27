#pragma once

#include "HdrChain.h"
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

    /// Avant le dessin des objets : relève les lampes, dessine leurs ombres et le reflet du sol.
    void prepare(const HdrChain::View& view, uint32_t width, uint32_t height);
    /// Après : la brume et les faisceaux, ou 0 s'il n'y en a pas.
    GLuint haze(const HdrChain::View& view, const HdrChain::Buffers& buffers);
    /// La brume est dans l'image : ce qui se dessine encore se voile lui-même (`seenThrough`).
    void mistIsLaid();
    void release();

    /// Un décor va disparaître avec ses caméras.
    void forget(Ogre::SceneManager* scene);

    /// Objets du sol, absents de leur propre reflet.
    static constexpr unsigned kFloor = 1u << 30;
    static constexpr int kMaxLights = 24, kShadows = 5;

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
    OwnedTexture mShadowMap;
    struct Caster { const Ogre::Light* light = nullptr; float angle = 0.0f, reach = 0.0f; };
    std::array<Caster, kShadows> mCasters;
    std::map<Ogre::SceneManager*, std::array<Ogre::Camera*, kShadows + 1>> mCameras;    // cinq ombres et un reflet
    std::array<Ogre::Camera*, kShadows + 1>& camerasOf(Ogre::SceneManager& scene);

    OwnedTexture mMirrorScene;
    gl::Texture mMirror, mHaze;
    gl::Program mCopy{"copy.frag"}, mHazeProgram{"haze.frag"};
};

} // namespace bbfx
