#pragma once

#include <OgreColourValue.h>
#include <OgrePrerequisites.h>
#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

struct MeshSurface;

/// Un point pris sur une forme. La forme est ramenée à une taille de 1 et centrée sur l'origine.
struct ShapePoint {
    Ogre::Vector3 at = Ogre::Vector3::ZERO;
    Ogre::Vector3 up = Ogre::Vector3::UNIT_Y;       ///< vers l'extérieur de la forme
    Ogre::Vector2 cell = Ogre::Vector2::ZERO;       ///< place dans la forme vue de face, de 0 à 1
    Ogre::ColourValue color = Ogre::ColourValue::White;
};
using ShapePoints = std::vector<ShapePoint>;

/// De quoi répartir des points également sur une forme. Ce que seul OGRE peut lire est lu en faisant la recette ;
/// la suivre prend jusqu'à un tiers de seconde et peut se faire dans un autre fil. La même recette rend toujours
/// les mêmes points. L'une comme l'autre lèvent std::runtime_error si la forme est introuvable ou vide.
using ShapeRecipe = std::function<ShapePoints()>;
ShapeRecipe shapeOfMesh(const std::string& mesh, int count);
ShapeRecipe shapeOfText(const std::string& font, const std::string& text, int count);
ShapeRecipe shapeOfPicture(const std::string& picture, int count);

/// Sens de l'image sur la face d'un modèle tournée vers le haut, une fois le modèle tourné de `turn` et vu d'au-dessus :
/// 1 = de droite à gauche, 2 = de bas en haut, 4 = couchée. 0 : droite, ou aucune face de ce côté.
int pictureTurn(const std::vector<MeshSurface>& surfaces, const Ogre::Quaternion& turn);

} // namespace bbfx
