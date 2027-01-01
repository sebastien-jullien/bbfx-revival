#pragma once

#include <OgreVector.h>

#include <string>
#include <vector>

/// Une couche de lumière : un nœud relié à l'entrée `light` d'un ou plusieurs nœuds d'appareils, qui colore leurs cellules.
/// Motif, image, groupe. Les couches s'appliquent dans l'ordre des liaisons.
namespace bbfx::light {

/// Une cellule à éclairer. Un appareil sans cellules en compte une : sa lentille.
struct CellSite {
    Ogre::Vector3 place;                                ///< dans la scène
    float along = 0.5f;                                 ///< le long de l'appareil, de 0 à 1
    int lamp = 0, lamps = 1;                            ///< rang de l'appareil parmi tous ceux de la couche
    int cell = 0, columns = 1, rows = 1;                ///< rang de la cellule dans son appareil
};
/// Ce qu'elle montre. La couleur est « telle qu'affichée » (comme un ColourValue) ; `level` la multiplie.
struct CellPaint {
    Ogre::Vector3 color = Ogre::Vector3(1.0f, 1.0f, 1.0f);
    float level = 1.0f;
};

class LightLayer {
public:
    virtual ~LightLayer() = default;
    /// Peint par-dessus ce qui est déjà là. Même taille pour les deux listes ; aucune mémoire d'un appel à l'autre qui
    /// ne vienne du battement ou de la musique, sinon deux exports différeraient.
    virtual void paint(const std::vector<CellSite>& sites, std::vector<CellPaint>& paint) = 0;
};

/// Un nœud dont les cellules reçoivent des couches (FixtureNode).
class LightTarget {
public:
    virtual ~LightTarget() = default;
    virtual const std::vector<CellSite>& sites() const = 0;     ///< places connues, celles de l'image d'avant si le nœud n'est pas encore calculé
    virtual int lampCount() const = 0;
};

/// Mélange d'une couche avec ce qu'elle recouvre.
const std::vector<std::string>& blendNames();           ///< "multiply", "replace", "add", "brightest", "darkest", "cut"
void blend(int how, float strength, const CellPaint& above, CellPaint& below);
/// Le même mélange pour `count` cellules à la suite, bien plus vite : des nombres simples (LightBlend.cpp).
void blend(int how, float strength, const CellPaint* above, CellPaint* below, std::size_t count);

} // namespace bbfx::light
