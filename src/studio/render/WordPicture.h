#pragma once

#include "../../core/Gl.h"

#include <string>

namespace bbfx {

/// Un texte peint en blanc sur noir dans une image de la carte graphique, bords lissés.
class WordPicture {
public:
    /// Refait l'image si quelque chose a changé. `size` : part de l'image que le texte remplit au plus, en largeur ou en hauteur.
    /// Rend faux s'il n'y a rien à montrer : texte vide, ou police illisible (`getError`).
    bool draw(const std::string& words, const std::string& font, int width, int height, float size, float spacing = 0.06f, float lineHeight = 1.3f);
    const gl::Texture& getTexture() const { return mTexture; }
    const std::string& getError() const { return mError; }
    void release();

private:
    gl::Texture mTexture;
    std::string mDrawn, mError;         // ce que montre l'image
    bool mSome = false;
};

} // namespace bbfx
