#pragma once

#include "../MaterialEdits.h"
#include <string>

namespace bbfx {

class ShaderPreviewRenderer;
class TextureThumbnailCache;

/// Règle les couleurs et les reflets d'une matière, avec un aperçu sur une sphère. Une matière se
/// choisit ici ou dans l'Asset Browser ; ses changements valent pour tous les objets qui la portent.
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
    void renderColours();
    void renderTextures();
    void renderCreation();

    std::string mMaterialName;
    MaterialLook mBefore;            // aspect au début du geste, pour l'annulation
    char mSearch[128] = {};
    char mNewName[128] = {};
    ShaderPreviewRenderer* mRenderer = nullptr;
    TextureThumbnailCache* mThumbCache = nullptr;
};

} // namespace bbfx
