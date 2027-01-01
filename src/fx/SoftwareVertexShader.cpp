#include "SoftwareVertexShader.h"
#include "MeshTexCoords.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <OgreSkeletonInstance.h>
#include <utility>

namespace bbfx {

using namespace Ogre;

SoftwareVertexShader::SoftwareVertexShader(const String& meshName, const String& cloneName) {
    mMeshName = cloneName;
    _loadMesh(meshName);
}

SoftwareVertexShader::~SoftwareVertexShader() {
    disable();
    // Libère le mesh cloné (createManual) — les appelants détruisent l'entité avant
    // de détruire le shader, donc plus aucune entité ne référence ce mesh ici.
    if (clonedMesh) {
        std::string n = clonedMesh->getName();
        clonedMesh.reset();
        if (MeshManager::getSingletonPtr() && MeshManager::getSingleton().getByName(n))
            MeshManager::getSingleton().remove(n);
    }
}

bool SoftwareVertexShader::frameStarted(const FrameEvent& e) {
    // En mode DAG-driven, c'est le node propriétaire qui appelle renderOneFrame(dt)
    // depuis son port `dt` — on n'avance pas ici pour éviter le double-avancement.
    if (!mDagDrivenTime) renderOneFrame(e.timeSinceLastFrame);
    return true;
}

void SoftwareVertexShader::enable() {
    if (!mCloneReady) {
        _prepareClonedMesh();
        mCloneReady = true;
    }
    Root::getSingleton().addFrameListener(this);
}
void SoftwareVertexShader::disable() {
    if (Root::getSingletonPtr()) Root::getSingleton().removeFrameListener(this);
}

HardwareVertexBufferSharedPtr SoftwareVertexShader::_cloneBuffer(HardwareVertexBufferSharedPtr) {
    return {}; // Not used — cloning is done manually
}
bool SoftwareVertexShader::_isDynamic(VertexElementSemantic) { return true; }
void SoftwareVertexShader::_reorganizeVertexBuffers(VertexData*) {}
VertexData* SoftwareVertexShader::_prepareVertexData(VertexData*) { return nullptr; }
void SoftwareVertexShader::_extractPositions(VertexData*, CpuMeshData&) {}
void SoftwareVertexShader::_extractCpuData(VertexData*, IndexData*, CpuMeshData&) {}
void SoftwareVertexShader::_fillCloneFromCpu(VertexData*, VertexData*, const CpuMeshData&) {}

void SoftwareVertexShader::_prepareClonedMesh() {
    // Step 1: Read ALL vertex/index data from original mesh into CPU arrays
    // This happens once at load time. Shadow buffers ensure no GPU stall.

    struct BufferSnapshot {
        std::vector<uint8_t> data;
        size_t vertexSize;
        size_t numVertices;
    };

    // Snapshot all unique vertex buffers from original mesh
    auto snapshotVertexData = [](VertexData* vd) -> std::map<unsigned short, BufferSnapshot> {
        std::map<unsigned short, BufferSnapshot> snaps;
        if (!vd) return snaps;
        const auto& elems = vd->vertexDeclaration->getElements();
        for (const auto& e : elems) {
            unsigned short src = e.getSource();
            if (snaps.count(src)) continue;
            auto buf = vd->vertexBufferBinding->getBuffer(src);
            snaps[src] = { readBuffer(buf), buf->getVertexSize(), buf->getNumVertices() };
        }
        return snaps;
    };

    // Extract positions from a buffer snapshot
    auto extractPositions = [](VertexData* vd, const std::map<unsigned short, BufferSnapshot>& snaps, CpuMeshData& out) {
        if (!vd) return;
        const auto* posElem = vd->vertexDeclaration->findElementBySemantic(VES_POSITION);
        if (!posElem) return;
        auto it = snaps.find(posElem->getSource());
        if (it == snaps.end()) return;
        const auto& snap = it->second;
        out.vertexCount = snap.numVertices;
        out.positions.resize(out.vertexCount * 3);
        for (size_t v = 0; v < out.vertexCount; v++) {
            const float* src = reinterpret_cast<const float*>(
                snap.data.data() + v * snap.vertexSize + posElem->getOffset());
            out.positions[v*3]   = src[0];
            out.positions[v*3+1] = src[1];
            out.positions[v*3+2] = src[2];
        }
    };

    // Extract indices
    auto extractIndices = [](IndexData* id, CpuMeshData& out) {
        if (!id || !id->indexBuffer) return;
        auto ibuf = id->indexBuffer;
        out.indexCount = id->indexCount;
        out.indices.resize(out.indexCount);
        auto raw = readBuffer(ibuf);
        if (ibuf->getType() == HardwareIndexBuffer::IT_32BIT) {
            std::memcpy(out.indices.data(), raw.data() + id->indexStart * sizeof(uint32_t), out.indexCount * sizeof(uint32_t));
        } else {
            const uint16_t* idx16 = reinterpret_cast<const uint16_t*>(raw.data()) + id->indexStart;
            for (size_t i = 0; i < out.indexCount; i++) out.indices[i] = idx16[i];
        }
    };

    ensureTexCoords(*originalMesh);         // avant la copie : elle en reprend les points

    // Snapshot shared vertex data
    auto sharedSnaps = snapshotVertexData(originalMesh->sharedVertexData);
    extractPositions(originalMesh->sharedVertexData, sharedSnaps, mSharedCpuData);

    // Snapshot per-submesh
    mSubMeshCpuData.resize(originalMesh->getNumSubMeshes());
    std::vector<std::map<unsigned short, BufferSnapshot>> subSnaps(originalMesh->getNumSubMeshes());

    for (unsigned sm = 0; sm < originalMesh->getNumSubMeshes(); sm++) {
        auto* sub0 = originalMesh->getSubMesh(sm);
        VertexData* srcVd = sub0->useSharedVertices ? originalMesh->sharedVertexData : sub0->vertexData;
        auto& snaps = sub0->useSharedVertices ? sharedSnaps : subSnaps[sm];
        if (!sub0->useSharedVertices) snaps = snapshotVertexData(sub0->vertexData);
        extractPositions(srcVd, snaps, mSubMeshCpuData[sm]);
        if (srcVd) mSubMeshCpuData[sm].seams = seamsOf(*srcVd);
        if (sub0->operationType == RenderOperation::OT_TRIANGLE_LIST) extractIndices(sub0->indexData, mSubMeshCpuData[sm]);     // des lignes n'ont pas de face
    }
    // Des parties qui partagent leurs points se déforment en une fois, avec toutes leurs faces.
    CpuMeshData* common = nullptr;
    for (unsigned sm = 0; sm < originalMesh->getNumSubMeshes(); ++sm) {
        if (!originalMesh->getSubMesh(sm)->useSharedVertices) continue;
        auto& mine = mSubMeshCpuData[sm];
        if (!common) { common = &mine; continue; }
        common->indices.insert(common->indices.end(), mine.indices.begin(), mine.indices.end());
        common->indexCount = common->indices.size();
        mine = {};              // sans point : elle est déjà faite
    }
    for (auto& part : mSubMeshCpuData) part.keepEdges();

    // Step 2: Create clone mesh with CPU_ONLY buffers, filled from snapshots
    clonedMesh = MeshManager::getSingleton().createManual(
        mMeshName, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    clonedMesh->_setBounds(originalMesh->getBounds());
    clonedMesh->_setBoundingSphereRadius(originalMesh->getBoundingSphereRadius());

    auto createCloneVD = [](VertexData* orig, const std::map<unsigned short, BufferSnapshot>& snaps) -> VertexData* {
        if (!orig) return nullptr;
        auto* vd = new VertexData();
        vd->vertexCount = orig->vertexCount;
        vd->vertexStart = orig->vertexStart;
        std::set<unsigned short> done;
        for (const auto& elem : orig->vertexDeclaration->getElements()) {
            unsigned short src = elem.getSource();
            if (!done.count(src)) {
                auto it = snaps.find(src);
                if (it != snaps.end()) {
                    auto buf = HardwareBufferManager::getSingleton().createVertexBuffer(
                        it->second.vertexSize, it->second.numVertices, HBU_CPU_TO_GPU, true);
                    // Write snapshot data into the new CPU buffer
                    void* dst = buf->lock(HardwareBuffer::HBL_DISCARD);
                    std::memcpy(dst, it->second.data.data(), it->second.data.size());
                    buf->unlock();
                    vd->vertexBufferBinding->setBinding(src, buf);
                }
                done.insert(src);
            }
            vd->vertexDeclaration->addElement(src, elem.getOffset(),
                elem.getType(), elem.getSemantic(), elem.getIndex());
        }
        return vd;
    };

    clonedMesh->sharedVertexData = createCloneVD(originalMesh->sharedVertexData, sharedSnaps);

    for (unsigned sm = 0; sm < originalMesh->getNumSubMeshes(); sm++) {
        auto* sub0 = originalMesh->getSubMesh(sm);
        auto* sub = clonedMesh->createSubMesh();
        if (!sub0->getMaterialName().empty()) sub->setMaterialName(sub0->getMaterialName());
        sub->useSharedVertices = sub0->useSharedVertices;
        sub->operationType = sub0->operationType;
        if (!sub0->useSharedVertices) {
            sub->vertexData = createCloneVD(sub0->vertexData, subSnaps[sm]);
        }
        sub->indexData->indexBuffer = sub0->indexData->indexBuffer;
        sub->indexData->indexStart = sub0->indexData->indexStart;
        sub->indexData->indexCount = sub0->indexData->indexCount;
    }

    // Finalize the manual mesh — required for GL3Plus to properly set up
    // internal buffer bindings, vertex declaration compilation, and resource state.
    clonedMesh->load();
}

void SoftwareVertexShader::pose(const Ogre::Entity& object) {
    if (!object.hasSkeleton() || !object.getAllAnimationStates() || !originalMesh || object.getMesh() != originalMesh) return;
    if (mRest.empty())
        for (unsigned s = 0; s < originalMesh->getNumSubMeshes(); ++s) {
            const auto* part = originalMesh->getSubMesh(s);
            mRest.push_back(mSubMeshCpuData[s].positions);
            auto& joints = mJoints.emplace_back();
            for (const auto& [vertex, link] : part->useSharedVertices ? originalMesh->getBoneAssignments() : part->getBoneAssignments())
                joints.push_back({static_cast<std::uint32_t>(vertex), link.boneIndex, link.weight});
        }
    // L'objet est caché : OGRE ne fait pas avancer son squelette.
    auto* skeleton = object.getSkeleton();
    skeleton->setAnimationState(*object.getAllAnimationStates());
    mBones.resize(skeleton->getNumBones());
    skeleton->_getBoneMatrices(mBones.data());
    for (std::size_t s = 0; s < mRest.size(); ++s) {
        const auto& rest = mRest[s];
        auto& places = mSubMeshCpuData[s].positions;
        places = rest;                  // un point sans os garde sa place
        std::uint32_t last = ~0u;
        for (const auto& joint : mJoints[s]) {
            const std::size_t at = std::size_t{joint.vertex} * 3;
            if (joint.bone >= mBones.size() || at + 2 >= places.size()) continue;
            if (std::exchange(last, joint.vertex) != joint.vertex) places[at] = places[at + 1] = places[at + 2] = 0.0f;
            const Vector3 moved = mBones[joint.bone] * Vector3(rest[at], rest[at + 1], rest[at + 2]) * joint.weight;
            places[at] += moved.x;
            places[at + 1] += moved.y;
            places[at + 2] += moved.z;
        }
    }
    posed();
}

void CpuMeshData::keepEdges() {
    if (seams.empty()) return;
    const auto joined = std::exchange(seams, {});
    std::vector<float> own;
    normals(positions.data(), own);
    const auto facing = [&](std::uint32_t v) { return Vector3(own[3 * v], own[3 * v + 1], own[3 * v + 2]); };
    std::map<std::uint32_t, std::vector<std::uint32_t>> sides;      // par groupe de points confondus, un point par côté
    seams.resize(vertexCount);
    for (std::uint32_t v = 0; v < seams.size(); ++v) {
        auto& known = sides[joined[v]];
        const auto same = std::ranges::find_if(known, [&](std::uint32_t k) { return facing(k).dotProduct(facing(v)) > 0.5f; });
        seams[v] = same == known.end() ? known.emplace_back(v) : *same;
    }
}

void CpuMeshData::normals(const float* places, std::vector<float>& out) const {
    if (out.size() < vertexCount * 3) out.resize(vertexCount * 3);
    std::fill_n(out.begin(), vertexCount * 3, 0.0f);
    const auto at = [&](std::uint32_t v) { return Vector3(places[3 * v], places[3 * v + 1], places[3 * v + 2]); };
    const auto of = [&](std::uint32_t v) { return seams.empty() ? v : seams[v]; };
    for (std::size_t f = 0; f + 2 < indexCount; f += 3) {
        const auto a = at(indices[f]), b = at(indices[f + 1]), c = at(indices[f + 2]);
        const Vector3 across = (b - c).crossProduct(b - a);
        for (std::size_t k = f; k < f + 3; ++k) {
            float* sum = out.data() + std::size_t{of(indices[k])} * 3;
            sum[0] += across.x; sum[1] += across.y; sum[2] += across.z;
        }
    }
    for (std::size_t v = 0; v < vertexCount; ++v) {
        float* own = out.data() + v * 3;
        if (const auto first = of(static_cast<std::uint32_t>(v)); first != v) { std::copy_n(out.data() + std::size_t{first} * 3, 3, own); continue; }
        Vector3 n(own[0], own[1], own[2]);
        n.normalise();
        own[0] = n.x; own[1] = n.y; own[2] = n.z;
    }
}

void SoftwareVertexShader::reach(const Vector3& more, float times) {
    const Vector4 now(more.x, more.y, more.z, times);
    if (!clonedMesh || std::exchange(mReached, now) == now) return;
    const auto& still = originalMesh->getBounds();
    if (!still.isFinite()) return;
    AxisAlignedBox box(still.getMinimum() * times - more, still.getMaximum() * times + more);
    box.merge(still);
    clonedMesh->_setBounds(box, false);
    clonedMesh->_setBoundingSphereRadius(originalMesh->getBoundingSphereRadius() * times + more.length());
}

void SoftwareVertexShader::_loadMesh(const String& meshName) {
    // Simply get or load the mesh — no unload, no remove, no special params.
    // readBuffer() has GL state guards to handle readData() safely.
    originalMesh = MeshManager::getSingleton().getByName(meshName);
    if (!originalMesh) {
        originalMesh = MeshManager::getSingleton().load(
            meshName, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    }
    assert(originalMesh);
    mCloneReady = false;
}

} // namespace bbfx
