#include "MeshImporter.h"
#include "../core/Preload.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <system_error>
#include <future>
#include <iostream>
#include <map>
#include <memory>

#include <OgreEntity.h>
#include <OgreManualObject.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreSubMesh.h>

#ifdef BBFX_HAS_ASSIMP
#  include <assimp/Importer.hpp>
#  include <assimp/config.h>
#  include <assimp/postprocess.h>
#  include <assimp/scene.h>
#endif

namespace bbfx {

bool MeshImporter::isModelFile(const std::string& path) {
    static constexpr std::array<std::string_view, 7> kKnown = {".obj", ".glb", ".gltf", ".fbx", ".dae", ".stl", ".3ds"};
    if (!isAvailable()) return false;
    auto end = std::filesystem::path(path).extension().string();
    std::transform(end.begin(), end.end(), end.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::error_code none;
    return std::find(kKnown.begin(), kKnown.end(), end) != kKnown.end() && std::filesystem::is_regular_file(path, none);
}

#ifndef BBFX_HAS_ASSIMP

bool MeshImporter::isAvailable() { return false; }
std::string MeshImporter::meshOf(const std::string& setting) { return setting; }
std::string MeshImporter::import(const std::string&) {
    std::cerr << "[MeshImporter] built without Assimp: 3D model import is off" << std::endl;
    return {};
}

#else

bool MeshImporter::isAvailable() { return true; }

namespace {

/// Un fichier lu, et ses matières dans l'ordre où elles y servent : Assimp les range à sa façon.
struct Read {
    Assimp::Importer importer;
    std::vector<unsigned> order;
};
using Reading = std::unique_ptr<Read>;

/// Ce qu'on sait d'un fichier : en lecture, importé sous ce nom, ou illisible (nom vide).
struct Model {
    std::future<Reading> coming;
    std::string mesh;
    std::filesystem::file_time_type written;    // date du fichier lu
};

std::filesystem::file_time_type writtenAt(const std::string& path) {
    std::error_code none;
    const auto at = std::filesystem::last_write_time(path, none);
    return none ? std::filesystem::file_time_type::min() : at;
}

std::map<std::string, Model>& models() {
    static std::map<std::string, Model> all;
    return all;
}

Reading read(const std::string& path) {
    auto reading = std::make_unique<Read>();
    auto& importer = reading->importer;
    importer.SetPropertyFloat(AI_CONFIG_PP_GSN_MAX_SMOOTHING_ANGLE, 45.0f);        // une arête vive le reste
    if (const aiScene* scene = importer.ReadFile(path, 0))
        for (unsigned i = 0; i < scene->mNumMeshes; ++i)
            if (const auto matter = scene->mMeshes[i]->mMaterialIndex; std::ranges::find(reading->order, matter) == reading->order.end()) reading->order.push_back(matter);
    importer.ApplyPostProcessing(aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices | aiProcess_FlipUVs
                                 | aiProcess_PreTransformVertices);     // chaque partie à sa place dans le modèle
    return reading;
}

std::string build(const std::string& path, const Read& read) {
    const aiScene* scene = read.importer.GetScene();
    if (!scene || !scene->HasMeshes()) {
        std::cerr << "[MeshImporter] import(" << path << ") failed: " << read.importer.GetErrorString() << std::endl;
        return {};
    }
    auto& meshes = Ogre::MeshManager::getSingleton();
    // Deux fichiers du même nom dans deux dossiers sont deux modèles.
    const std::string stem = "bbfx_imported_" + std::filesystem::path(path).stem().string();
    std::string name = stem;
    for (int i = 2; meshes.resourceExists(name, Ogre::RGN_AUTODETECT); ++i) name = stem + "_" + std::to_string(i);
    try {
        Ogre::ManualObject shape(name);
        std::vector<const aiMesh*> parts;
        for (unsigned i = 0; i < scene->mNumMeshes; ++i)
            if (const aiMesh* m = scene->mMeshes[i]; m && m->mNumVertices && (m->mPrimitiveTypes & aiPrimitiveType_TRIANGLE)) parts.push_back(m);
        const auto rank = [&](const aiMesh* m) { return std::ranges::find(read.order, m->mMaterialIndex) - read.order.begin(); };
        std::ranges::stable_sort(parts, {}, rank);
        for (const aiMesh* m : parts) {
            shape.begin("BBFx/PlainMatter", Ogre::RenderOperation::OT_TRIANGLE_LIST);
            for (unsigned v = 0; v < m->mNumVertices; ++v) {
                const auto& p = m->mVertices[v];
                shape.position(p.x, p.y, p.z);
                if (m->HasNormals()) shape.normal(m->mNormals[v].x, m->mNormals[v].y, m->mNormals[v].z);
                if (m->HasTextureCoords(0)) shape.textureCoord(m->mTextureCoords[0][v].x, m->mTextureCoords[0][v].y);
            }
            for (unsigned f = 0; f < m->mNumFaces; ++f)
                if (const aiFace& face = m->mFaces[f]; face.mNumIndices == 3) shape.triangle(face.mIndices[0], face.mIndices[1], face.mIndices[2]);
            shape.end();
        }
        if (parts.empty()) return {};
        const auto mesh = shape.convertToMesh(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        // Chaque partie garde le nom de sa matière dans le modèle.
        for (unsigned short i = 0; i < parts.size(); ++i) {
            const std::string part = scene->mMaterials[parts[i]->mMaterialIndex]->GetName().C_Str();
            if (!part.empty() && !mesh->getSubMeshNameMap().contains(part)) mesh->nameSubMesh(part, i);
        }
        return name;
    } catch (const std::exception& e) {
        std::cerr << "[MeshImporter] " << path << ": " << e.what() << std::endl;
        return {};
    }
}

/// Le modèle de ce fichier, s'il est déjà importé et si son maillage existe encore.
Model* imported(const std::string& path) {
    const auto found = models().find(path);
    if (found == models().end()) return nullptr;
    auto& model = found->second;
    if (model.coming.valid()) return &model;
    // Un fichier illisible, corrigé depuis, est relu.
    if (model.mesh.empty() ? model.written == writtenAt(path) : Ogre::MeshManager::getSingleton().resourceExists(model.mesh, Ogre::RGN_AUTODETECT)) return &model;
    models().erase(found);
    return nullptr;
}

} // namespace

std::string MeshImporter::import(const std::string& path) {
    if (path.empty()) return {};
    if (const auto* known = imported(path); known && !known->coming.valid() && !known->mesh.empty()) return known->mesh;
    auto& model = models()[path];
    if (!model.coming.valid()) model.written = writtenAt(path);
    const auto reading = model.coming.valid() ? model.coming.get() : read(path);
    return model.mesh = build(path, *reading);
}

std::string MeshImporter::meshOf(const std::string& setting) {
    auto* model = imported(setting);
    if (!model) {
        if (!isModelFile(setting)) return setting;
        if (Preload::instance().isAtOnce()) {
            const auto name = import(setting);
            return name.empty() ? setting : name;
        }
        model = &models()[setting];
        model->written = writtenAt(setting);
        model->coming = std::async(std::launch::async, read, setting);
    }
    if (model->coming.valid()) {
        if (!Preload::instance().isAtOnce() && model->coming.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            Preload::instance().noteWaiting();
            return {};
        }
        model->mesh = build(setting, *model->coming.get());
    }
    return model->mesh.empty() ? setting : model->mesh;
}

#endif

} // namespace bbfx
