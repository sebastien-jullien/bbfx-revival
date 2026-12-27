#pragma once

#include "../MaterialEdits.h"
#include <string>

namespace bbfx {

class ShaderPreviewRenderer;
class TextureThumbnailCache;

/// Règle une matière, avec un aperçu sur une sphère : couleurs et reflets d'une matière classique, métal,
/// rugosité, relief, lumière et images d'une matière physique. Une matière se choisit ici ou dans l'Asset
/// Browser ; ses changements valent pour tous les objets qui la portent.
class MaterialEditorPanel {
public:
    void render();
    /// Ouvre une matière ; un nom vide ferme celle qui l'était.
    void setMaterial(const std::string& materialName);
    void setPreviewRenderer(ShaderPreviewRenderer* renderer) { mRenderer = renderer; }
    void setThumbCache(TextureThumbnailCache* cache) { mThumbCache = cache; }

    const std::string& getMaterialName() const { return mMaterialName; }

private:
    void renderPicker();
    void renderLook();
    void renderClassic(MaterialLook& look);
    void renderPhysical(MaterialLook& look);
    void renderPicture(MaterialLook& look, std::size_t index);
    /// Après chaque réglage : applique, et n'écrit qu'une étape d'annulation par geste.
    void follow(const MaterialLook& look, bool changed);
    void renderTextures();
    void renderCreation();

    std::string mMaterialName;
    MaterialLook mShown;             // aspect à l'ouverture de cette image
    MaterialLook mBefore;            // aspect au début du geste, pour l'annulation
    int mStart = 0;                  // départ d'une nouvelle matière : physique, classique, copie
    char mSearch[128] = {};
    char mNewName[128] = {};
    ShaderPreviewRenderer* mRenderer = nullptr;
    TextureThumbnailCache* mThumbCache = nullptr;
};

} // namespace bbfx
