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
/// texture ou un shader n'affiche qu'un aplat. Une face à cheval sur la couture, ou qui touche un pôle, reçoit des
/// sommets à elle : l'image y continue au lieu d'être rejouée à l'envers.
void ensureTexCoords(Ogre::Mesh& mesh);

/// Pour chaque point, le premier de même place et de même normale : lui-même, sauf aux coutures d'image, où un
/// calcul de normales doit réunir les deux bords. Vide si le modèle n'en a pas.
std::vector<std::uint32_t> seamsOf(const Ogre::VertexData& vertices);

} // namespace bbfx
