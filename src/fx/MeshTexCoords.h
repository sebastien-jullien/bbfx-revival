#pragma once

#include <OgreHardwareIndexBuffer.h>
#include <OgreHardwareVertexBuffer.h>
#include <OgreMesh.h>
#include <cstdint>
#include <vector>

namespace bbfx {

/// Contenu d'un tampon, sans déranger les tampons liés côté OpenGL.
std::vector<uint8_t> readBuffer(const Ogre::HardwareVertexBufferSharedPtr& buffer);
std::vector<uint8_t> readBuffer(const Ogre::HardwareIndexBufferSharedPtr& buffer);

/// Ajoute des coordonnées de texture sphériques aux sommets qui n'en ont pas : sans elles, une
/// texture ou un shader n'affiche qu'un aplat.
void ensureTexCoords(Ogre::VertexData* vertices);
void ensureTexCoords(Ogre::Mesh& mesh);

} // namespace bbfx
