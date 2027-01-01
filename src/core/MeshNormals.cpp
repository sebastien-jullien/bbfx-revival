#include "MeshNormals.h"

#include <OgreMeshManager.h>
#include <OgreSubMesh.h>
#include <OgreVector.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <string_view>

namespace bbfx {

namespace {

constexpr std::array<std::string_view, 4> kTurned = {"cube.mesh", "geosphere4500.mesh", "geosphere8000.mesh", "star3d.mesh"};

/// Les sommets d'un modèle ou d'une de ses parties, avec les faces qui s'y rapportent.
struct Skin {
    Ogre::HardwareVertexBufferSharedPtr buffer;
    std::vector<unsigned char> bytes;
    std::size_t place = 0, normal = 0, stride = 0, count = 0;
    std::vector<std::array<std::uint32_t, 3>> faces;

    Ogre::Vector3f at(std::size_t offset, std::size_t i) const {
        Ogre::Vector3f v;
        std::memcpy(v.ptr(), bytes.data() + i * stride + offset, sizeof(float) * 3);
        return v;
    }
    /// Normale d'une face, longue du double de son étendue.
    Ogre::Vector3f across(const std::array<std::uint32_t, 3>& f) const {
        const auto a = at(place, f[0]);
        return (at(place, f[1]) - a).crossProduct(at(place, f[2]) - a);
    }
};

std::vector<Skin> skinsOf(const Ogre::Mesh& mesh) {
    std::vector<Skin> skins;
    std::map<const Ogre::VertexData*, std::size_t> known;
    for (const auto* part : mesh.getSubMeshes()) {
        const auto* data = part->useSharedVertices ? mesh.sharedVertexData : part->vertexData;
        if (!data || !part->indexData || !part->indexData->indexBuffer || part->operationType != Ogre::RenderOperation::OT_TRIANGLE_LIST) continue;
        auto found = known.find(data);
        if (found == known.end()) {
            const auto* place = data->vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION);
            const auto* normal = data->vertexDeclaration->findElementBySemantic(Ogre::VES_NORMAL);
            if (!place || !normal || place->getSource() != normal->getSource() || place->getType() != Ogre::VET_FLOAT3 || normal->getType() != Ogre::VET_FLOAT3) continue;
            Skin skin;
            skin.buffer = data->vertexBufferBinding->getBuffer(place->getSource());
            skin.stride = skin.buffer->getVertexSize();
            skin.place = place->getOffset() + data->vertexStart * skin.stride;
            skin.normal = normal->getOffset() + data->vertexStart * skin.stride;
            skin.count = data->vertexCount;
            skin.bytes.resize(skin.buffer->getSizeInBytes());
            skin.buffer->readData(0, skin.bytes.size(), skin.bytes.data());
            found = known.emplace(data, skins.size()).first;
            skins.push_back(std::move(skin));
        }
        auto& skin = skins[found->second];
        const auto& list = *part->indexData;
        const std::size_t size = list.indexBuffer->getIndexSize();
        std::vector<unsigned char> raw(list.indexCount * size);
        list.indexBuffer->readData(list.indexStart * size, raw.size(), raw.data());
        const auto index = [&](std::size_t i) {
            std::uint32_t value = 0;
            std::memcpy(&value, raw.data() + i * size, size);
            return value;
        };
        for (std::size_t i = 0; i + 2 < list.indexCount; i += 3) {
            const std::array<std::uint32_t, 3> face = {index(i), index(i + 1), index(i + 2)};
            if (std::ranges::all_of(face, [&](std::uint32_t v) { return v < skin.count; })) skin.faces.push_back(face);
        }
    }
    return skins;
}

float agreementOf(const std::vector<Skin>& skins) {
    float sum = 0.0f, whole = 0.0f;
    for (const auto& skin : skins)
        for (const auto& face : skin.faces) {
            const auto across = skin.across(face);
            const auto told = skin.at(skin.normal, face[0]) + skin.at(skin.normal, face[1]) + skin.at(skin.normal, face[2]);
            sum += across.dotProduct(told.normalisedCopy());
            whole += across.length();
        }
    return whole > 0.0f ? sum / whole : std::numeric_limits<float>::quiet_NaN();
}

/// Les sommets d'origine. Ceux ajoutés depuis, à une couture d'image, reprennent la normale du sommet de même place.
std::vector<unsigned char> restored(const Skin& skin, const std::vector<unsigned char>& before) {
    if (before.size() > skin.bytes.size() || before.size() % skin.stride) return {};
    auto bytes = skin.bytes;
    std::copy(before.begin(), before.end(), bytes.begin());
    const std::size_t known = before.size() / skin.stride;
    for (std::size_t i = known; i < skin.count; ++i)
        for (std::size_t k = 0; k < known; ++k)
            if (skin.at(skin.place, k) == skin.at(skin.place, i)) {
                std::memcpy(bytes.data() + i * skin.stride + skin.normal, before.data() + k * skin.stride + skin.normal, sizeof(float) * 3);
                break;
            }
    return bytes;
}

} // namespace

MeshNormals& MeshNormals::instance() {
    static MeshNormals one;
    return one;
}

float MeshNormals::agreement(const Ogre::Mesh& mesh) { return agreementOf(skinsOf(mesh)); }

void MeshNormals::straighten(bool on) {
    auto& meshes = Ogre::MeshManager::getSingleton();
    if (!meshes.getListener()) meshes.setListener(this);
    if (on == mOn) return;
    mOn = on;
    for (const auto& [handle, resource] : meshes.getResourceIterator()) {
        auto& mesh = static_cast<Ogre::Mesh&>(*resource);
        if (std::ranges::find(kTurned, mesh.getName()) == kTurned.end() || !mesh.isLoaded()) continue;
        if (on) { repair(mesh); continue; }
        const auto before = mBefore.find(handle);
        if (before == mBefore.end()) continue;
        const auto skins = skinsOf(mesh);
        for (std::size_t i = 0; i < std::min(skins.size(), before->second.size()); ++i)
            if (auto bytes = restored(skins[i], before->second[i]); !bytes.empty()) skins[i].buffer->writeData(0, bytes.size(), bytes.data());
    }
    if (!on) mBefore.clear();
}

void MeshNormals::processMeshCompleted(Ogre::Mesh* mesh) {
    if (mOn && std::ranges::find(kTurned, mesh->getName()) != kTurned.end()) repair(*mesh);
}

void MeshNormals::repair(Ogre::Mesh& mesh) {
    auto skins = skinsOf(mesh);
    if (!(agreementOf(skins) < 0.75f)) return;      // un fichier du même nom, déjà juste, reste tel quel
    auto& before = mBefore[mesh.getHandle()];
    before.clear();
    for (auto& skin : skins) {
        before.push_back(skin.bytes);
        std::vector<Ogre::Vector3f> own(skin.count, Ogre::Vector3f::ZERO);     // d'après les faces de chaque sommet
        for (const auto& face : skin.faces) {
            const auto across = skin.across(face);
            for (const auto i : face) own[i] += across;
        }
        // Des sommets confondus dont les faces se suivent à moins de 60 degrés se lissent ; une arête vive reste vive.
        std::map<std::array<float, 3>, std::vector<std::size_t>> together;
        for (std::size_t i = 0; i < skin.count; ++i) {
            const auto p = skin.at(skin.place, i);
            together[{std::round(p.x * 1e3f), std::round(p.y * 1e3f), std::round(p.z * 1e3f)}].push_back(i);
        }
        std::vector<Ogre::Vector3f> fresh(skin.count);
        for (const auto& [place, list] : together)
            for (const auto i : list) {
                Ogre::Vector3f sum = Ogre::Vector3f::ZERO;
                for (const auto k : list)
                    if (own[i].normalisedCopy().dotProduct(own[k].normalisedCopy()) > 0.5f) sum += own[k];
                fresh[i] = sum.squaredLength() > 1e-12f ? sum.normalisedCopy() : skin.at(skin.normal, i);
            }
        for (std::size_t i = 0; i < skin.count; ++i) std::memcpy(skin.bytes.data() + i * skin.stride + skin.normal, fresh[i].ptr(), sizeof(float) * 3);
        skin.buffer->writeData(0, skin.bytes.size(), skin.bytes.data());
    }
}

} // namespace bbfx
