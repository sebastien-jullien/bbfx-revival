#pragma once

#include "OwnedTexture.h"
#include "PostProcessEffect.h"
#include <OgreTexture.h>
#include <OgreRenderTexture.h>
#include <OgreRectangle2D.h>
#include <OgreSceneManager.h>
#include <vector>
#include <string>
#include <memory>

namespace bbfx {

/// Fullscreen post-process pipeline that replaces OGRE's broken CompositorManager
/// for off-screen RenderTextures (Studio mode).
///
/// Uses ping-pong RTTs and OGRE's Rectangle2D with existing BBFx/* materials
/// to chain effects without corrupting FBO state shared with ImGui.
class PostProcessStack {
public:
    explicit PostProcessStack(Ogre::SceneManager* sm);
    ~PostProcessStack();

    /// Create/recreate the ping-pong RTTs at the given resolution.
    void init(uint32_t width, uint32_t height);

    /// Resize RTTs if dimensions changed.
    void resize(uint32_t width, uint32_t height);

    // ── Effect management ────────────────────────────────────────────────────

    /// Add an effect by display name and OGRE material name.
    /// Returns true on success (material must exist).
    bool addEffect(const std::string& name, const std::string& materialName);

    /// Remove an effect by name.
    bool removeEffect(const std::string& name);

    /// Reorder an effect to a new position.
    bool reorder(const std::string& name, int newPosition);

    /// Enable/disable an effect by name.
    bool setEnabled(const std::string& name, bool enabled);

    /// Set a uniform parameter on an effect.
    bool setParam(const std::string& effectName, const std::string& param, float value);

    /// Get the ordered list of effects (sorted by order).
    std::vector<PostProcessEffect> getEffects() const;

    /// Find an effect by name (nullptr if not found).
    PostProcessEffect* findEffect(const std::string& name);

    /// Remove all effects.
    void clear();

    // ── Rendering pipeline ───────────────────────────────────────────────────

    /// Passe l'image de la scène dans les effets actifs, puis dans le voile. `keep` : l'image
    /// compte pour les effets de traînée ; faux quand la même image est redessinée.
    void apply(const Ogre::TexturePtr& source, bool keep = true);

    /// Image traitée, ou rien si aucun effet ni voile n'est actif.
    Ogre::TexturePtr getOutput() const { return mOutputTex; }

    /// Returns true if any effects are active.
    bool hasActiveEffects() const;

    // ── Voile : passage d'une scène à la suivante ────────────────────────────

    /// Garde une copie de cette image, pour la fondre dans les suivantes.
    void hold(const Ogre::TexturePtr& image);
    /// Part de l'image gardée et part de noir, de 0 à 1.
    void setVeil(float held, float black);
    float getHeldPart() const { return mHeldPart; }
    float getBlackPart() const { return mBlackPart; }

    /// Réglages d'un effet et leur valeur d'office, dans l'ordre de leur nom.
    static std::map<std::string, float> settings(const std::string& materialName);

    /// Fait avancer les effets animés (grain, vieille télévision…) de la durée d'une image.
    void advance(float dt) { mTime += dt; }

private:
    Ogre::SceneManager* mSceneMgr = nullptr;

    // Ping-pong render textures
    OwnedTexture mPingTex;
    OwnedTexture mPongTex;
    Ogre::RenderTexture* mPingRT = nullptr;
    Ogre::RenderTexture* mPongRT = nullptr;

    // Feedback RTT — stores previous frame's output for temporal effects
    OwnedTexture mPrevFrameTex;
    Ogre::RenderTexture* mPrevFrameRT = nullptr;

    OwnedTexture mHeldTex;                  // image gardée, pour un fondu enchaîné
    float mHeldPart = 0.0f, mBlackPart = 0.0f;

    uint32_t mWidth = 0;
    uint32_t mHeight = 0;

    // Output reference (points to either ping, pong, or source)
    Ogre::TexturePtr mOutputTex;

    // Fullscreen quad for rendering effects
    std::unique_ptr<Ogre::Rectangle2D> mQuad;
    Ogre::SceneNode* mQuadNode = nullptr;

    // Effect chain
    std::vector<PostProcessEffect> mEffects;

    float mTime = 0.0f;

    /// `second` : deuxième image lue par le matériau, s'il en demande une.
    void renderQuad(Ogre::RenderTexture* target, Ogre::TexturePtr source,
                    const std::string& materialName,
                    const std::map<std::string, float>& params,
                    const Ogre::TexturePtr& second = {});

    void destroyRTTs();
};

} // namespace bbfx
