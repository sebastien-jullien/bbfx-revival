#include "BodyPieces.h"

#include <OgreManualObject.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreMeshSerializer.h>
#include <OgreResourceGroupManager.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#ifdef BBFX_HAS_ASSIMP
#  include <assimp/IOStream.hpp>
#  include <assimp/IOSystem.hpp>
#  include <assimp/Importer.hpp>
#  include <assimp/config.h>
#  include <assimp/postprocess.h>
#  include <assimp/scene.h>
#endif

namespace bbfx::light {

void BodyPiece::shift(const Ogre::Vector3& by) { for (auto* part : {&mBody, &mLens}) for (auto& place : part->places) place += by; }

void BodyPiece::reach(Ogre::Vector3& low, Ogre::Vector3& high) const {
    for (const auto* part : {&mBody, &mLens})
        for (const auto& place : part->places) { low.makeFloor(place); high.makeCeil(place); }
}

#ifndef BBFX_HAS_ASSIMP

bool BodyPiece::canRead() { return false; }
bool BodyPiece::add(const std::string&, const std::string&, const Ogre::Vector3&, const Ogre::Affine3&, bool) { return false; }

#else

bool BodyPiece::canRead() { return true; }

namespace {

constexpr std::size_t kMostPoints = 400000;

/// Aucun autre fichier : un modèle reçu n'ouvre pas ceux du PC.
class ShutDoor : public Assimp::IOSystem {
public:
    bool Exists(const char*) const override { return false; }
    char getOsSeparator() const override { return '/'; }
    Assimp::IOStream* Open(const char*, const char*) override { return nullptr; }
    void Close(Assimp::IOStream*) override {}
};

} // namespace

bool BodyPiece::add(const std::string& bytes, const std::string& kind, const Ogre::Vector3& size, const Ogre::Affine3& at, bool isLens) {
    Assimp::Importer importer;
    importer.SetIOHandler(new ShutDoor);                                // l'importeur le détruit
    importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_POINT | aiPrimitiveType_LINE);
    const auto* scene = importer.ReadFileFromMemory(bytes.data(), bytes.size(), aiProcess_Triangulate | aiProcess_SortByPType | aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices, kind.c_str());
    if (!scene || !scene->HasMeshes()) return false;
    Ogre::Vector3 low(std::numeric_limits<float>::max()), high(-std::numeric_limits<float>::max());
    std::size_t points = 0;
    for (unsigned i = 0; i < scene->mNumMeshes; ++i) {
        const auto& mesh = *scene->mMeshes[i];
        points += mesh.HasNormals() ? mesh.mNumVertices : mesh.mNumFaces * 3;
        for (unsigned v = 0; v < mesh.mNumVertices; ++v) {
            const Ogre::Vector3 place(mesh.mVertices[v].x, mesh.mVertices[v].y, mesh.mVertices[v].z);
            if (!std::isfinite(place.x) || !std::isfinite(place.y) || !std::isfinite(place.z)) return false;
            low.makeFloor(place);
            high.makeCeil(place);
        }
    }
    if (!points || points + mBody.places.size() + mLens.places.size() > kMostPoints) return false;
    // La fiche dit la taille du modèle : son fichier peut être en millimètres comme en mètres.
    const auto span = high - low;
    Ogre::Vector3 scale;
    const float widest = std::max({span.x, span.y, span.z}), wanted = std::max({size.x, size.y, size.z});
    const float all = widest > 1e-9f && wanted > 0.0f ? wanted / widest : 1.0f;
    for (int i = 0; i < 3; ++i) scale[i] = span[i] > widest * 1e-3f && size[i] > 1e-4f ? size[i] / span[i] : all;

    auto& part = isLens ? mLens : mBody;
    const auto turn = at.linear();
    for (unsigned i = 0; i < scene->mNumMeshes; ++i) {
        const auto& mesh = *scene->mMeshes[i];
        if (!(mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE)) continue;
        const auto first = static_cast<unsigned>(part.places.size());
        const auto placeOf = [&](unsigned v) { return Ogre::Vector3(mesh.mVertices[v].x, mesh.mVertices[v].y, mesh.mVertices[v].z); };
        if (!mesh.HasNormals()) {                                       // sans normales, glTF veut des faces plates
            for (unsigned f = 0; f < mesh.mNumFaces; ++f) {
                const auto& face = mesh.mFaces[f];
                if (face.mNumIndices != 3) continue;
                for (int k = 0; k < 3; ++k) if (face.mIndices[k] >= mesh.mNumVertices) return false;
                const Ogre::Vector3 a = placeOf(face.mIndices[0]), b = placeOf(face.mIndices[1]), c = placeOf(face.mIndices[2]);
                const auto normal = (turn * ((b - a).crossProduct(c - a) / scale)).normalisedCopy();
                for (const auto& corner : {a, b, c}) {
                    part.corners.push_back(static_cast<unsigned>(part.places.size()));
                    part.places.push_back(at * (corner * scale));
                    part.normals.push_back(normal);
                }
            }
            continue;
        }
        for (unsigned v = 0; v < mesh.mNumVertices; ++v) {
            part.places.push_back(at * (placeOf(v) * scale));
            part.normals.push_back((turn * (Ogre::Vector3(mesh.mNormals[v].x, mesh.mNormals[v].y, mesh.mNormals[v].z) / scale)).normalisedCopy());
        }
        for (unsigned f = 0; f < mesh.mNumFaces; ++f) {
            const auto& face = mesh.mFaces[f];
            if (face.mNumIndices != 3) continue;
            for (int k = 0; k < 3; ++k) if (face.mIndices[k] >= mesh.mNumVertices) return false;
            for (int k = 0; k < 3; ++k) part.corners.push_back(first + face.mIndices[k]);
        }
    }
    return true;
}

#endif

void BodyPiece::save(const std::filesystem::path& file, const std::string& name) const {
    Ogre::ManualObject shape(name + "/draft");
    for (const auto* part : {&mBody, &mLens}) {
        if (part->corners.empty()) continue;
        shape.begin(part == &mBody ? "Stage/Black" : "Stage/Glass", Ogre::RenderOperation::OT_TRIANGLE_LIST);
        for (std::size_t i = 0; i < part->places.size(); ++i) {
            shape.position(part->places[i]);
            shape.normal(part->normals[i]);
            shape.textureCoord(part->places[i].x, part->places[i].y + part->places[i].z);
        }
        for (std::size_t i = 0; i + 2 < part->corners.size(); i += 3) shape.triangle(part->corners[i], part->corners[i + 1], part->corners[i + 2]);
        shape.end();
    }
    auto& meshes = Ogre::MeshManager::getSingleton();
    const auto mesh = shape.convertToMesh(name + "/draft", Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    try {
        Ogre::MeshSerializer().exportMesh(mesh, file.string());
    } catch (...) {
        meshes.remove(mesh);
        throw;
    }
    meshes.remove(mesh);
}

} // namespace bbfx::light
