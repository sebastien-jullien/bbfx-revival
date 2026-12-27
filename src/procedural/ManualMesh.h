#pragma once

#include <stdexcept>
#include <string>

#include <OgreMesh.h>
#include <OgreMeshManager.h>

namespace bbfx {

/// Libère le nom d'un maillage calculé, pour en publier un nouveau dessous. Les objets qui
/// l'affichent gardent l'ancien jusqu'à leur mise à jour. Refuse de cacher un fichier.
inline void releaseManualMesh(const std::string& name) {
    auto* meshes = Ogre::MeshManager::getSingletonPtr();
    if (!meshes) throw std::runtime_error("the graphics engine is not running");
    const auto known = meshes->getByName(name);
    if (!known) return;
    if (!known->isManuallyLoaded()) throw std::runtime_error("'" + name + "' is the name of a mesh file");
    meshes->remove(known);
}

} // namespace bbfx
