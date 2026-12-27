#pragma once

#include <OgreVector.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

struct stbtt_fontinfo;

namespace bbfx {

/// Une police `.ttf` ou `.otf`, lue une fois. Unités : la hauteur d'une majuscule vaut 1.
class Font {
public:
    using Contour = std::vector<Ogre::Vector2>;
    struct Glyph {
        std::vector<Contour> contours;      ///< pleins et trous, y vers le haut
        float advance = 0.0f;
    };
    struct Letter {
        const Glyph* glyph;
        Ogre::Vector2 at;                   ///< coin bas gauche, sur la ligne d'écriture
        int line = 0;
    };

    /// Un fichier des ressources (`Anton-Regular.ttf`) ou un chemin complet. Lève std::runtime_error si illisible.
    static std::shared_ptr<const Font> get(const std::string& file);
    /// Polices des ressources, par nom de fichier.
    static std::vector<std::string> library();
    ~Font();

    /// Place un texte UTF-8, à la ligne sur `\n`, centré sur l'origine. `spacing` s'ajoute entre les lettres.
    std::vector<Letter> place(const std::string& text, float spacing = 0.0f, float lineHeight = 1.5f) const;

private:
    Font(const std::string& file, std::vector<unsigned char> data);
    const Glyph& glyph(int index) const;

    std::vector<unsigned char> mData;
    std::unique_ptr<stbtt_fontinfo> mInfo;
    float mScale = 1.0f;
    mutable std::map<int, Glyph> mGlyphs;
};

/// Remplit une forme faite de pleins et de trous : trois numéros de point par triangle, les points
/// étant ceux des contours mis bout à bout.
std::vector<int> fillShape(const std::vector<Font::Contour>& contours);
/// Aire signée : positive si le contour tourne dans le sens inverse des aiguilles d'une montre.
float signedArea(const Font::Contour& contour);
/// Rend chaque plein dans le sens inverse des aiguilles et chaque trou dans l'autre.
void orient(std::vector<Font::Contour>& contours);

} // namespace bbfx
