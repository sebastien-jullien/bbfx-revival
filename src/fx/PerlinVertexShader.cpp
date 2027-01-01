#include "PerlinVertexShader.h"
#include "Perlin.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace bbfx {

using namespace Ogre;

PerlinVertexShader::PerlinVertexShader(const String& meshName, const String& cloneName)
    : SoftwareVertexShader(meshName, cloneName) {}

PerlinVertexShader::~PerlinVertexShader() = default;

void PerlinVertexShader::_applyNoise(VertexData* data, const CpuMeshData& cpuData) {
    const float* srcPos = cpuData.positions.data();
    size_t nVerts = cpuData.vertexCount;
    if (nVerts == 0) return;

    // Ensure pre-allocated buffers are sized (one-time resize per submesh)
    size_t needed = nVerts * 3;
    if (mDstPos.size() < needed) {
        mDstPos.resize(needed);
    }

    // 1. Compute displaced positions on CPU (float-only, zero alloc)
    float* dstPos = mDstPos.data();
    // À 0, une division donnerait des points sans place : l'objet disparaîtrait.
    const float wide = std::copysign(std::max(std::abs(density), 1e-3f), density);
    for (size_t i = 0; i < needed; i += 3) {
        float nv = 1.0f + displacement * softNoise(
            srcPos[i]   / wide + phase,
            srcPos[i+1] / wide + phase,
            srcPos[i+2] / wide + phase, creased);
        dstPos[i]   = srcPos[i]   * nv;
        dstPos[i+1] = srcPos[i+1] * nv;
        dstPos[i+2] = srcPos[i+2] * nv;
    }

    // 2. Compute normals from displaced positions + CPU indices
    cpuData.normals(dstPos, mNormals);
    const float* norms = mNormals.data();

    // 3. Write back into the clone buffer using lock (clone is HBU_CPU_TO_GPU)
    const auto* posElem = data->vertexDeclaration->findElementBySemantic(VES_POSITION);
    const auto* normElem = cpuData.indexCount ? data->vertexDeclaration->findElementBySemantic(VES_NORMAL) : nullptr;    // sans face, les normales du modèle restent
    if (!posElem) return;

    auto posBuf = data->vertexBufferBinding->getBuffer(posElem->getSource());
    size_t vertexSize = posBuf->getVertexSize();
    size_t posOffset = posElem->getOffset();

    // Use HBL_NORMAL (not HBL_DISCARD) to preserve UV/tangent data in interleaved buffers
    uint8_t* raw = static_cast<uint8_t*>(posBuf->lock(HardwareBuffer::HBL_NORMAL));

    for (size_t v = 0; v < nVerts; v++) {
        float* dst = reinterpret_cast<float*>(raw + v * vertexSize + posOffset);
        dst[0] = dstPos[v*3]; dst[1] = dstPos[v*3+1]; dst[2] = dstPos[v*3+2];
    }

    if (normElem && normElem->getSource() == posElem->getSource()) {
        size_t normOffset = normElem->getOffset();
        for (size_t v = 0; v < nVerts; v++) {
            float* dst = reinterpret_cast<float*>(raw + v * vertexSize + normOffset);
            dst[0] = norms[v*3]; dst[1] = norms[v*3+1]; dst[2] = norms[v*3+2];
        }
    }

    posBuf->unlock();

    // If normals are in a separate buffer
    if (normElem && normElem->getSource() != posElem->getSource()) {
        auto normBuf = data->vertexBufferBinding->getBuffer(normElem->getSource());
        size_t nVertexSize = normBuf->getVertexSize();
        size_t nOff = normElem->getOffset();
        uint8_t* nraw = static_cast<uint8_t*>(normBuf->lock(HardwareBuffer::HBL_DISCARD));
        for (size_t v = 0; v < nVerts; v++) {
            float* dst = reinterpret_cast<float*>(nraw + v * nVertexSize + nOff);
            dst[0] = norms[v*3]; dst[1] = norms[v*3+1]; dst[2] = norms[v*3+2];
        }
        normBuf->unlock();
    }
}

void PerlinVertexShader::renderOneFrame(Real dt) {
    if (!clonedMesh) return;
    reach(Vector3::ZERO, 1.0f + std::abs(displacement));

    for (unsigned m = 0; m < clonedMesh->getNumSubMeshes(); m++) {
        auto* subMesh = clonedMesh->getSubMesh(m);
        VertexData* vdata = subMesh->useSharedVertices
            ? clonedMesh->sharedVertexData : subMesh->vertexData;
        if (vdata) {
            _applyNoise(vdata, mSubMeshCpuData[m]);
        }
    }
    idle(dt);
}

} // namespace bbfx
