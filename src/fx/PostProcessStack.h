#pragma once

#include "OwnedTexture.h"
#include "PostProcessEffect.h"
#include "Look.h"
#include <OgreTexture.h>
#include <OgreRenderTexture.h>
#include <map>
#include <string>
#include <vector>

namespace bbfx {

/// Une image dessinée passe après passe : deux textures lues et écrites tour à tour, et
/// l'image précédente pour les effets de traînée. Créées au premier usage.
class ImageBuffers {
public:
    /// `name` : préfixe des textures, unique dans le programme.
    explicit ImageBuffers(std::string name) : mName(std::move(name)) {}

    /// Met tout à cette taille ; sans effet si elle n'a pas changé.
    void fit(uint32_t width, uint32_t height);
    /// Texture où écrire la passe suivante.
    OwnedTexture& next();
    /// L'image d'avant ; vide quand rien n'est gardé.
    Ogre::TexturePtr previous() const { return mHeld ? mPrevious.get() : Ogre::TexturePtr{}; }
    /// Garde l'image pour les traînées de la suivante ; vide, elles repartent de l'image reçue.
    void remember(const Ogre::TexturePtr& image);
    /// Ce qu'un effet a donné à l'image d'avant. La première fois, l'image qu'il reçoit.
    OwnedTexture& own(const std::string& effect, const Ogre::TexturePtr& received);
    /// Oublie l'image propre à chaque effet.
    void forgetOwn();
    /// Oublie l'image des effets qui ne sont plus allumés : la reprendre au rallumage montrerait un vieux moment.
    void keepOnly(const std::vector<PostProcessEffect>& effects);
    void release();

private:
    std::string mName;
    OwnedTexture mPing, mPong, mPrevious;
    std::map<std::string, OwnedTexture> mOwn;       // par effet
    uint32_t mWidth = 0, mHeight = 0;
    bool mToPing = true;
    bool mHeld = false;         // `mPrevious` est bien l'image d'avant
};

/// Distance des points d'une image, telle que la carte la garde, et les bornes de la caméra qui l'a prise.
struct ImageDepth {
    Ogre::TexturePtr texture;
    float nearPlane = 0.0f, farPlane = 0.0f;
};

/// Dessine un matériau sur toute une texture. `images` : textures lues par ses premières unités.
void drawFullscreen(OwnedTexture& target, const std::string& material,
                    const std::vector<Ogre::TexturePtr>& images,
                    const std::map<std::string, float>& settings, float time = 0.0f);
/// Prépare une texture où dessiner.
void makeDrawable(OwnedTexture& texture, const std::string& name, uint32_t width, uint32_t height);

/// Une suite d'effets d'image, dans un ordre choisi.
///
/// Remplace le CompositorManager d'OGRE, qui ne sait pas travailler hors de la fenêtre
/// principale sans abîmer l'état partagé avec ImGui.
class PostProcessStack {
public:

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
    /// Rend l'image traitée, ou `source` si rien n'est actif.
    Ogre::TexturePtr apply(const Ogre::TexturePtr& source, ImageBuffers& buffers, bool keep = true, const ImageDepth& depth = {});
    /// Vrai si un effet actif demande la distance des points.
    bool needsDepth() const;

    /// Rendu final du décor : celui de son effet « Look » s'il en a un, sinon celui du projet.
    Look lookOver(const Look& project) const;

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
    void advance(float dt);
    void startAt(float seconds);

private:
    OwnedTexture mHeldTex;                  // image gardée, pour un fondu enchaîné
    float mHeldPart = 0.0f, mBlackPart = 0.0f;

    // Effect chain
    std::vector<PostProcessEffect> mEffects;

    float mTime = 0.0f;
    float mFrames = 1.0f;                   // durée de l'image, en soixantièmes de seconde
};

} // namespace bbfx
