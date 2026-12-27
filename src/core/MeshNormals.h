#pragma once

#include <OgreMesh.h>
#include <OgreMeshSerializer.h>

#include <map>
#include <vector>

namespace bbfx {

/// Trois modèles livrés depuis 2006 ont des normales fausses : celles des deux géosphères sont tournées d'un quart
/// de tour, celles de `cube.mesh` vont toutes en Z. La lumière du dessus y tombe sur le côté. Les projets d'avant gardent leur image ;
/// ceux en haute dynamique reçoivent des normales refaites d'après la surface. Les fichiers ne changent pas.
class MeshNormals : public Ogre::MeshSerializerListener {
public:
    static MeshNormals& instance();

    /// Redresse les modèles déjà lus et ceux qui viendront, ou leur rend leurs normales d'origine.
    void straighten(bool on);
    /// Accord des normales avec la surface, pesé par l'étendue des faces : 1 quand tout est juste, NaN sans normales.
    static float agreement(const Ogre::Mesh& mesh);

    void processMaterialName(Ogre::Mesh*, Ogre::String*) override {}
    void processSkeletonName(Ogre::Mesh*, Ogre::String*) override {}
    void processMeshCompleted(Ogre::Mesh* mesh) override;

private:
    void repair(Ogre::Mesh& mesh);

    bool mOn = false;
    std::map<Ogre::ResourceHandle, std::vector<std::vector<unsigned char>>> mBefore;    // les sommets d'origine
};

} // namespace bbfx
