#pragma once

#include "Shapes.h"

namespace bbfx {

/// Un relevé 3D au format PLY, en texte ou en binaire, avec ses couleurs s'il en a. `count` points y sont pris
/// régulièrement : un grand relevé n'est jamais gardé en entier. Quelques points perdus au loin ne comptent pas
/// dans sa taille. Le fichier est lu en suivant la recette, donc dans un autre fil.
ShapeRecipe shapeOfCloud(const std::string& file, int count);

} // namespace bbfx
