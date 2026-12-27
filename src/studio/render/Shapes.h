#pragma once

#include <OgreColourValue.h>
#include <OgreVector.h>

#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Un point pris sur une forme. La forme est ramenée à une taille de 1 et centrée sur l'origine.
struct ShapePoint {
    Ogre::Vector3 at = Ogre::Vector3::ZERO;
    Ogre::Vector3 up = Ogre::Vector3::UNIT_Y;       ///< vers l'extérieur de la forme
    Ogre::Vector2 cell = Ogre::Vector2::ZERO;       ///< place dans la forme vue de face, de 0 à 1
    Ogre::ColourValue color = Ogre::ColourValue::White;
};
using ShapePoints = std::vector<ShapePoint>;

/// Points répartis également. Le même appel rend toujours les mêmes points.
/// Chacun lève std::runtime_error si la forme est introuvable ou vide.
ShapePoints pointsOfMesh(const std::string& mesh, int count);
ShapePoints pointsOfText(const std::string& font, const std::string& text, int count);
ShapePoints pointsOfPicture(const std::string& picture, int count);

} // namespace bbfx
