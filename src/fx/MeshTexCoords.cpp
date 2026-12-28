#include "MeshTexCoords.h"

#include <OgreHardwareBufferManager.h>
#include <OgreSubMesh.h>
#include <OgreVertexIndexData.h>
#include <algorithm>
#include <cmath>
#include <cstring>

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

void ensureTexCoords(Ogre::VertexData* vertices) {
    if (!vertices || vertices->vertexDeclaration->findElementBySemantic(Ogre::VES_TEXTURE_COORDINATES)) return;
    const auto* position = vertices->vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION);
    if (!position || Ogre::VertexElement::getBaseType(position->getType()) != Ogre::VET_FLOAT1) return;

    const auto source = vertices->vertexBufferBinding->getBuffer(position->getSource());
    const size_t count = source->getNumVertices(), stride = source->getVertexSize();
    const auto raw = readBuffer(source);
    std::vector<float> coords(count * 2);
    for (size_t v = 0; v < count; ++v) {
        Ogre::Vector3 p;
        std::memcpy(p.ptr(), raw.data() + v * stride + position->getOffset(), sizeof(float) * 3);
        p.normalise();
        coords[v * 2] = 0.5f + std::atan2(p.z, p.x) / Ogre::Math::TWO_PI;
        coords[v * 2 + 1] = 0.5f - std::asin(std::clamp(p.y, -1.0f, 1.0f)) / Ogre::Math::PI;
    }

    // Tampon à part : les positions restent telles quelles pour les déformations.
    const auto buffer = Ogre::HardwareBufferManager::getSingleton().createVertexBuffer(
        sizeof(float) * 2, count, Ogre::HBU_GPU_ONLY, true);
    buffer->writeData(0, buffer->getSizeInBytes(), coords.data(), true);
    const unsigned short slot = vertices->vertexBufferBinding->getNextIndex();
    vertices->vertexBufferBinding->setBinding(slot, buffer);
    vertices->vertexDeclaration->addElement(slot, 0, Ogre::VET_FLOAT2, Ogre::VES_TEXTURE_COORDINATES, 0);
}

void ensureTexCoords(Ogre::Mesh& mesh) {
    ensureTexCoords(mesh.sharedVertexData);
    for (auto* part : mesh.getSubMeshes())
        if (!part->useSharedVertices) ensureTexCoords(part->vertexData);
}

} // namespace bbfx
