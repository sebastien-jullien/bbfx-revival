#pragma once

#include <OgreMatrix4.h>
#include <OgrePrerequisites.h>
#include <OgreVector.h>

#include <cstdint>
#include <vector>

namespace bbfx {

/// Une partie d'un maillage, sortie des tampons de la carte.
struct MeshSurface {
    std::vector<float> places, normals, coords;
    std::vector<std::uint32_t> indexes;
    std::size_t count = 0;
    std::size_t part = 0;       ///< numéro dans le modèle
};
/// Les surfaces d'un maillage, relues point par point. Une partie qui n'est pas faite de triangles est laissée de côté.
std::vector<MeshSurface> surfacesOf(const Ogre::Mesh& mesh);

/// Place que prend une image sur une partie d'un modèle, en largeur et en hauteur, axe par axe : le nœud y met son échelle.
struct PictureSpan {
    Ogre::Vector3 across{0.0f}, down{0.0f};
    bool covers = false;                        ///< le modèle y pose une image entière, une seule fois
    /// La partie vue bien en face : sa largeur, sa hauteur, et de là le passage du modèle à l'image.
    Ogre::Vector3 wide{0.0f}, high{0.0f};
    Ogre::Matrix4 flat = Ogre::Matrix4::IDENTITY;       ///< x, y : dans l'image ; z : devant la partie, en hauteurs d'image

    /// Largeur sur hauteur, à cette échelle. 0 : la partie n'a pas de coordonnées d'image.
    float shape(const Ogre::Vector3& scale) const { return ratio(across * scale, down * scale); }
    float flatShape(const Ogre::Vector3& scale) const { return ratio(wide * scale, high * scale); }

private:
    static float ratio(const Ogre::Vector3& a, const Ogre::Vector3& b) { return b.length() > 1e-6f ? a.length() / b.length() : 0.0f; }
};
/// Une par partie du modèle, dans l'ordre.
std::vector<PictureSpan> pictureSpans(const Ogre::Mesh& mesh);

} // namespace bbfx
