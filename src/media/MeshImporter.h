#pragma once

#include <string>

namespace bbfx {

/// Importe les modèles 3D du commerce (OBJ, FBX, glTF, STL, DAE, 3DS, PLY…) par Assimp. Chaque matière du modèle
/// devient une partie, qui garde son nom. Compilé sans Assimp, tout rend un nom vide.
class MeshImporter {
public:
    /// Importe ce fichier sur place et rend le nom du maillage, vide s'il est illisible. Un fichier déjà importé n'est pas relu.
    static std::string import(const std::string& path);

    /// Le maillage que nomme un réglage : le nom lui-même, sauf si c'est un fichier de modèle. Celui-ci est lu dans un
    /// autre fil, puis importé ; le nom est vide d'ici là. Illisible : son chemin, que celui qui l'ouvre signalera.
    static std::string meshOf(const std::string& setting);
    /// Vrai si ce texte est le chemin d'un fichier de modèle présent sur le disque.
    static bool isModelFile(const std::string& path);
    /// Filtre de la boîte de dialogue qui choisit un modèle.
    static constexpr const char* kFiles = "3D model (*.obj;*.glb;*.gltf;*.fbx;*.dae;*.stl;*.3ds)\0*.obj;*.glb;*.gltf;*.fbx;*.dae;*.stl;*.3ds\0All Files\0*.*\0";

    static bool isAvailable();
};

} // namespace bbfx
