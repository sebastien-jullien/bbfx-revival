#include "MeshTexCoords.h"

#include <OgreHardwareBufferManager.h>
#include <OgreSubMesh.h>
#include <OgreVertexIndexData.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>

#include <SDL3/SDL.h>

// GL types — avoid linking opengl32.lib in headless mode
typedef unsigned int GLenum;
typedef int GLint;
typedef unsigned int GLuint;
#ifndef APIENTRY
#ifdef _WIN32
#define APIENTRY __stdcall
#else
#define APIENTRY
#endif
#endif

// GL constants not in gl.h
#ifndef GL_COPY_READ_BUFFER
#define GL_COPY_READ_BUFFER 0x8F36
#endif
#ifndef GL_ARRAY_BUFFER_BINDING
#define GL_ARRAY_BUFFER_BINDING 0x8894
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER_BINDING
#define GL_ELEMENT_ARRAY_BUFFER_BINDING 0x8895
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif

namespace bbfx {

// GL State Guard for readBuffer — saves/restores buffer bindings
// that OGRE's GL3Plus readData() clobbers without restoring.
static SDL_FunctionPointer sGLBindBuffer = nullptr;
static void ensureGLGuard() {
    if (!sGLBindBuffer)
        sGLBindBuffer = SDL_GL_GetProcAddress("glBindBuffer");
}
// Load glGetIntegerv dynamically to avoid link error in headless mode
static SDL_FunctionPointer sGLGetIntegerv = nullptr;
static void glGuardSave(GLint& copyRead, GLint& arrayBuf) {
    if (!sGLGetIntegerv) sGLGetIntegerv = SDL_GL_GetProcAddress("glGetIntegerv");
    if (!sGLGetIntegerv) return;
    using GetIntFn = void(APIENTRY*)(GLenum, GLint*);
    auto fn = reinterpret_cast<GetIntFn>(sGLGetIntegerv);
    fn(GL_COPY_READ_BUFFER, &copyRead);
    fn(GL_ARRAY_BUFFER_BINDING, &arrayBuf);
}
static void glGuardRestore(GLint copyRead, GLint arrayBuf) {
    ensureGLGuard();
    using BindBufFn = void(APIENTRY*)(unsigned int, unsigned int);
    auto bindBuf = reinterpret_cast<BindBufFn>(sGLBindBuffer);
    if (bindBuf) {
        bindBuf(GL_COPY_READ_BUFFER, static_cast<unsigned int>(copyRead));
        bindBuf(GL_ARRAY_BUFFER, static_cast<unsigned int>(arrayBuf));
    }
}

template <class Buffer>
static std::vector<uint8_t> readRaw(const Buffer& buffer) {
    std::vector<uint8_t> data(buffer->getSizeInBytes());
    GLint savedCopyRead = 0, savedArrayBuf = 0;
    glGuardSave(savedCopyRead, savedArrayBuf);
    if (buffer->hasShadowBuffer()) {
        const void* source = buffer->lock(0, buffer->getSizeInBytes(), Ogre::HardwareBuffer::HBL_READ_ONLY);
        std::memcpy(data.data(), source, data.size());
        buffer->unlock();
    } else {
        buffer->readData(0, data.size(), data.data());
    }
    glGuardRestore(savedCopyRead, savedArrayBuf);
    return data;
}

std::vector<uint8_t> readBuffer(const Ogre::HardwareVertexBufferSharedPtr& buffer) { return readRaw(buffer); }
std::vector<uint8_t> readBuffer(const Ogre::HardwareIndexBufferSharedPtr& buffer) { return readRaw(buffer); }

/// Un sommet recopié pour une face : le même, avec une autre place dans l'image.
struct Twin { std::uint32_t of; float u, v; };

/// Donne leurs propres sommets aux faces qui passent la couture, d'après `coords` et les pôles.
static std::vector<Twin> cutSeam(const std::vector<Ogre::SubMesh*>& parts, const std::vector<float>& coords, const std::vector<bool>& poles) {
    const auto count = static_cast<std::uint32_t>(poles.size());
    std::vector<Twin> twins;
    std::map<std::uint32_t, std::uint32_t> beyond;          // le même sommet, un tour plus loin
    for (auto* part : parts) {
        auto& list = *part->indexData;
        if (part->operationType != Ogre::RenderOperation::OT_TRIANGLE_LIST || !list.indexBuffer) continue;
        const auto raw = readBuffer(list.indexBuffer);
        const std::size_t size = list.indexBuffer->getIndexSize();
        std::vector<std::uint32_t> corners(list.indexCount);
        for (std::size_t i = 0; i < corners.size(); ++i) std::memcpy(&corners[i], raw.data() + (list.indexStart + i) * size, size);
        const std::size_t before = twins.size();
        for (std::size_t i = 0; i + 2 < corners.size(); i += 3) {
            const auto face = corners.data() + i;
            if (std::any_of(face, face + 3, [&](std::uint32_t v) { return v >= count; })) continue;
            float most = 0.0f, sum = 0.0f;
            for (int k = 0; k < 3; ++k) if (!poles[face[k]]) most = std::max(most, coords[face[k] * 2]);
            int others = 0;
            std::uint32_t wanted[3] = {face[0], face[1], face[2]};
            for (int k = 0; k < 3; ++k) {
                if (poles[face[k]]) continue;
                float u = coords[face[k] * 2];
                if (most - u > 0.5f) {
                    const auto [known, fresh] = beyond.try_emplace(face[k], count + static_cast<std::uint32_t>(twins.size()));
                    if (fresh) twins.push_back({face[k], u + 1.0f, coords[face[k] * 2 + 1]});
                    wanted[k] = known->second;
                    u += 1.0f;
                }
                sum += u;
                ++others;
            }
            // Un pôle n'a pas de côté à lui : chaque face y prend le milieu de ses deux autres sommets.
            for (int k = 0; k < 3; ++k)
                if (poles[face[k]] && others) {
                    wanted[k] = count + static_cast<std::uint32_t>(twins.size());
                    twins.push_back({face[k], sum / static_cast<float>(others), coords[face[k] * 2 + 1]});
                }
            std::copy(wanted, wanted + 3, face);
        }
        if (twins.size() == before && beyond.empty()) continue;
        // Un tampon d'indices à elle : d'autres parties peuvent lire l'ancien.
        const bool wide = size == 4 || count + twins.size() > 0xffff;
        const auto made = Ogre::HardwareBufferManager::getSingleton().createIndexBuffer(
            wide ? Ogre::HardwareIndexBuffer::IT_32BIT : Ogre::HardwareIndexBuffer::IT_16BIT, corners.size(), Ogre::HBU_GPU_ONLY, true);
        if (wide) made->writeData(0, corners.size() * 4, corners.data(), true);
        else {
            const std::vector<std::uint16_t> small(corners.begin(), corners.end());
            made->writeData(0, small.size() * 2, small.data(), true);
        }
        list.indexBuffer = made;
        list.indexStart = 0;
    }
    return twins;
}

/// Recopie ces sommets à la suite des autres, dans chaque tampon.
static void append(Ogre::VertexData& vertices, const std::vector<Twin>& twins) {
    const auto held = vertices.vertexBufferBinding->getBindings();
    for (const auto& [slot, old] : held) {
        auto raw = readBuffer(old);
        const std::size_t stride = old->getVertexSize(), count = old->getNumVertices();
        raw.resize((count + twins.size()) * stride);
        for (std::size_t i = 0; i < twins.size(); ++i) std::memcpy(raw.data() + (count + i) * stride, raw.data() + twins[i].of * stride, stride);
        const auto made = Ogre::HardwareBufferManager::getSingleton().createVertexBuffer(stride, count + twins.size(), old->getUsage(), old->hasShadowBuffer());
        made->writeData(0, raw.size(), raw.data(), true);
        vertices.vertexBufferBinding->setBinding(slot, made);
    }
    vertices.vertexCount += static_cast<Ogre::uint32>(twins.size());
}

/// `parts` : les parties qui se dessinent avec ces sommets. `whole` : elles peuvent recevoir des sommets de plus.
static void giveCoords(Ogre::VertexData* vertices, const std::vector<Ogre::SubMesh*>& parts, bool whole) {
    if (!vertices || vertices->vertexDeclaration->findElementBySemantic(Ogre::VES_TEXTURE_COORDINATES)) return;
    const auto* position = vertices->vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION);
    if (!position || Ogre::VertexElement::getBaseType(position->getType()) != Ogre::VET_FLOAT1) return;

    const auto source = vertices->vertexBufferBinding->getBuffer(position->getSource());
    const size_t count = source->getNumVertices(), stride = source->getVertexSize();
    const auto raw = readBuffer(source);
    std::vector<float> coords(count * 2);
    std::vector<bool> poles(count);
    for (size_t v = 0; v < count; ++v) {
        Ogre::Vector3 p;
        std::memcpy(p.ptr(), raw.data() + v * stride + position->getOffset(), sizeof(float) * 3);
        p.normalise();
        poles[v] = p.x * p.x + p.z * p.z < 1e-8f;
        coords[v * 2] = 0.5f + std::atan2(p.z, p.x) / Ogre::Math::TWO_PI;
        coords[v * 2 + 1] = 0.5f - std::asin(std::clamp(p.y, -1.0f, 1.0f)) / Ogre::Math::PI;
    }
    bool even = whole && vertices->vertexStart == 0 && vertices->vertexCount == count;
    for (const auto& [slot, buffer] : vertices->vertexBufferBinding->getBindings()) even = even && buffer->getNumVertices() == count;
    if (even)
        if (const auto twins = cutSeam(parts, coords, poles); !twins.empty()) {
            append(*vertices, twins);
            for (const auto& twin : twins) coords.insert(coords.end(), {twin.u, twin.v});
        }

    // Tampon à part : les positions restent telles quelles pour les déformations.
    const auto buffer = Ogre::HardwareBufferManager::getSingleton().createVertexBuffer(
        sizeof(float) * 2, coords.size() / 2, Ogre::HBU_GPU_ONLY, true);
    buffer->writeData(0, buffer->getSizeInBytes(), coords.data(), true);
    const unsigned short slot = vertices->vertexBufferBinding->getNextIndex();
    vertices->vertexBufferBinding->setBinding(slot, buffer);
    vertices->vertexDeclaration->addElement(slot, 0, Ogre::VET_FLOAT2, Ogre::VES_TEXTURE_COORDINATES, 0);
}

void ensureTexCoords(Ogre::Mesh& mesh) {
    // Os et formes enregistrées visent les sommets par leur numéro : ces modèles gardent les leurs.
    const bool whole = !mesh.hasSkeleton() && !mesh.hasVertexAnimation();
    std::vector<Ogre::SubMesh*> sharing;
    for (auto* part : mesh.getSubMeshes()) {
        if (part->useSharedVertices) sharing.push_back(part);
        else giveCoords(part->vertexData, {part}, whole);
    }
    giveCoords(mesh.sharedVertexData, sharing, whole);
}

std::vector<std::uint32_t> seamsOf(const Ogre::VertexData& vertices) {
    const auto* place = vertices.vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION);
    const auto* normal = vertices.vertexDeclaration->findElementBySemantic(Ogre::VES_NORMAL);
    if (!place || !normal || place->getType() != Ogre::VET_FLOAT3 || normal->getType() != Ogre::VET_FLOAT3) return {};
    const auto places = vertices.vertexBufferBinding->getBuffer(place->getSource()), normals = vertices.vertexBufferBinding->getBuffer(normal->getSource());
    const auto rawPlaces = readBuffer(places);
    const auto rawNormals = places == normals ? rawPlaces : readBuffer(normals);
    std::map<std::array<float, 6>, std::uint32_t> first;
    if (places->getNumVertices() != normals->getNumVertices()) return {};
    std::vector<std::uint32_t> seams(places->getNumVertices());
    bool any = false;
    for (std::uint32_t v = 0; v < seams.size(); ++v) {
        std::array<float, 6> key;
        std::memcpy(key.data(), rawPlaces.data() + v * places->getVertexSize() + place->getOffset(), sizeof(float) * 3);
        std::memcpy(key.data() + 3, rawNormals.data() + v * normals->getVertexSize() + normal->getOffset(), sizeof(float) * 3);
        for (auto& number : key) number = std::isfinite(number) ? number : 0.0f;        // sans quoi la recherche n'a plus d'ordre
        seams[v] = first.try_emplace(key, v).first->second;
        any = any || seams[v] != v;
    }
    return any ? seams : std::vector<std::uint32_t>();
}

} // namespace bbfx
