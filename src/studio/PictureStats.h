#pragma once

#include <cstddef>
#include <vector>

namespace bbfx {

/// Ce que les essais retiennent d'une image. Ils la lisent des milliers de fois : le calcul passe une seule fois sur
/// les points, et son fichier est optimisé en Debug aussi (CMakeLists.txt, « bbfx-pictures »).
struct PictureStats {
    static constexpr int kColumns = 16, kRows = 9;

    double busy = 0.0;          ///< part des points qui se détachent de la couleur la plus répandue
    double mean = 0.0;          ///< clarté moyenne, de 0 à 255
    double grain = 0.0;         ///< écart de chaque point avec ses voisins de gauche et de droite : une trame en a, un dégradé non
    int colors = 0;             ///< teintes occupant plus de 1/500 de l'image
    std::vector<int> thumb;     ///< vignette de 16 × 9 cases, rouge, vert, bleu de 0 à 255

    /// Image de points rouge, vert, bleu, un octet chacun, sans marge entre les lignes.
    static PictureStats of(const unsigned char* pixels, int width, int height);
    /// Écart moyen entre deux images de `count` octets, de 0 à 255.
    static double change(const unsigned char* one, const unsigned char* other, std::size_t count);
};

} // namespace bbfx
