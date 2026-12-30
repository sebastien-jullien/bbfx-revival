#pragma once

#include "OwnMatter.h"

#include <OgreAxisAlignedBox.h>

#include <optional>
#include <string>

namespace bbfx {

/// Comment une image se pose sur un objet : comme il a été déplié (`model`), projetée comme une diapositive
/// (`projected`, de face ou depuis un endroit), ou enveloppée de trois côtés (`wrapped`).
struct LaidPicture {
    std::string place = "model";
    std::string picture;
    Ogre::AxisAlignedBox bounds;                ///< l'objet dans la scène
    std::optional<Ogre::Vector3> from;          ///< le projecteur
    float size = 0.0f;                          ///< 0 : la taille de l'objet
    float repeat = 1.0f;

    void on(const OwnMatter& matter) const;
};

} // namespace bbfx
