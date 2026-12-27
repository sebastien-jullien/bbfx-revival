#pragma once

#include <OgreTexture.h>
#include <string>

namespace bbfx {

/// Texture calculée par un nœud et connue des autres sous un nom public (`texture_out`).
///
/// Elle existe dès la création du nœud : annoncer un nom avant de l'avoir créé laisse un
/// matériau en fabriquer une vide à sa place. Changer de taille garde le même objet, pour
/// que les matériaux qui l'affichent déjà suivent.
class OwnedTexture {
public:
    OwnedTexture() = default;
    OwnedTexture(const OwnedTexture&) = delete;
    OwnedTexture& operator=(const OwnedTexture&) = delete;
    ~OwnedTexture() { release(); }

    /// Crée la texture ou la met à cette taille. Rend vrai si son contenu est à refaire.
    bool ensure(const std::string& name, unsigned width, unsigned height);
    /// Refait la texture, même à taille égale. Une cible de rendu se demande par
    /// `TU_RENDERTARGET` ; ses anciens pointeurs ne valent plus rien après l'appel.
    void rebuild(const std::string& name, unsigned width, unsigned height,
                 Ogre::PixelFormat format = Ogre::PF_BYTE_RGBA,
                 int usage = Ogre::TU_DYNAMIC_WRITE_ONLY_DISCARDABLE);
    /// Rend la mémoire tout de suite, même si un matériau cite encore la texture. OGRE détruit
    /// une cible de rendu par son nom : une ancienne qui s'attarde emporterait la nouvelle.
    void release();

    /// Prend la place de l'autre : une texture remplie à part devient celle qu'on montre.
    void swap(OwnedTexture& other) noexcept { mTexture.swap(other.mTexture); }

    Ogre::RenderTexture* target() const;
    const Ogre::TexturePtr& get() const { return mTexture; }
    Ogre::Texture* operator->() const { return mTexture.get(); }
    explicit operator bool() const { return static_cast<bool>(mTexture); }

private:
    Ogre::TexturePtr mTexture;
};

} // namespace bbfx
