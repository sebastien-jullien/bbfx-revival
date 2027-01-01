#pragma once

#include <OgreMatrix4.h>
#include <OgreVector.h>

#include <filesystem>
#include <string>
#include <vector>

namespace bbfx::light {

/// Une pièce d'appareil (embase, lyre ou tête) réunie à partir de modèles 3D reçus. Ils peuvent venir de n'importe où :
/// tout est lu en mémoire, sans jamais ouvrir un autre fichier qu'ils nommeraient, et leur taille est bornée.
class BodyPiece {
public:
    /// Ajoute un modèle (« glb » ou « 3ds »), ramené à cette taille en mètres puis posé à cette place. Faux s'il ne se
    /// lit pas. `isLens` : la face qui éclaire, en verre.
    bool add(const std::string& bytes, const std::string& kind, const Ogre::Vector3& size, const Ogre::Affine3& at, bool isLens);
    bool isEmpty() const { return mBody.corners.empty() && mLens.corners.empty(); }
    void shift(const Ogre::Vector3& by);
    void reach(Ogre::Vector3& low, Ogre::Vector3& high) const;          ///< élargit cette boîte à la pièce
    /// L'écrit en .mesh. À appeler depuis le fil de l'image.
    void save(const std::filesystem::path& file, const std::string& name) const;

    static bool canRead();                                              ///< BBFx est-il compilé avec Assimp

private:
    struct Part { std::vector<Ogre::Vector3> places, normals; std::vector<unsigned> corners; };
    Part mBody, mLens;
};

} // namespace bbfx::light
