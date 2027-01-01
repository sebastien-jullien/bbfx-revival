#include "GeometryGenerator.h"

#include <algorithm>
#include <iostream>

#include "ManualMesh.h"

#include <OgreEntity.h>

#include <OgreHardwareVertexBuffer.h>
#include <OgreManualObject.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreSubMesh.h>
#include <OgreVertexIndexData.h>

#include "../studio/generators/MeshGenerator.h"

namespace bbfx {

namespace {

constexpr size_t kFloatsPerVertex = 8;  // pos3 + normal3 + uv2

/// Publie sous son nom un maillage fabriqué sous un nom provisoire.
std::string publish(const Ogre::MeshPtr& mesh, const std::string& name) {
    if (!mesh || name.empty()) return {};
    try {
        releaseManualMesh(name);
        mesh->clone(name);
        Ogre::MeshManager::getSingleton().remove(mesh);
        return name;
    } catch (const std::exception& e) {
        std::cerr << "[GeometryGenerator] " << name << " failed: " << e.what() << std::endl;
        return {};
    }
}

} // anonymous

std::string GeometryGenerator::createMesh(const std::string& name,
                                                const std::vector<float>& vertices,
                                                const std::vector<uint32_t>& indices,
                                                const std::string& material) {
    if (name.empty() || vertices.empty() || indices.empty()) return {};
    if (vertices.size() % kFloatsPerVertex != 0) {
        std::cerr << "[GeometryGenerator] createMesh(" << name
                   << "): vertex buffer size "
                   << vertices.size() << " is not a multiple of 8" << std::endl;
        return {};
    }
    // Un triangle qui désigne un point absent ferait écrire les déformations hors de leur mémoire.
    const size_t vcount = vertices.size() / kFloatsPerVertex;
    if (indices.size() % 3 != 0) {
        std::cerr << "[GeometryGenerator] createMesh(" << name << "): " << indices.size() << " indices do not make whole triangles" << std::endl;
        return {};
    }
    if (const auto wrong = std::find_if(indices.begin(), indices.end(), [&](uint32_t point) { return point >= vcount; }); wrong != indices.end()) {
        std::cerr << "[GeometryGenerator] createMesh(" << name << "): triangle " << (wrong - indices.begin()) / 3 + 1 << " uses point " << *wrong
                  << ", but there are " << vcount << " points, numbered from 0" << std::endl;
        return {};
    }
    try {
        releaseManualMesh(name);
        Ogre::ManualObject mo(name);
        std::string mat = material.empty() ? "BaseWhiteNoLighting" : material;
        mo.begin(mat, Ogre::RenderOperation::OT_TRIANGLE_LIST);
        for (size_t i = 0; i < vcount; ++i) {
            const float* v = &vertices[i * kFloatsPerVertex];
            mo.position(v[0], v[1], v[2]);
            mo.normal  (v[3], v[4], v[5]);
            mo.textureCoord(v[6], v[7]);
        }
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            mo.triangle(indices[i], indices[i + 1], indices[i + 2]);
        }
        mo.end();
        auto mesh = mo.convertToMesh(name,
                     Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        if (mesh) return name;
    } catch (const std::exception& e) {
        std::cerr << "[GeometryGenerator] createMesh(" << name << ") failed: "
                   << e.what() << std::endl;
    }
    return {};
}

bool GeometryGenerator::updateVertices(const std::string& meshName,
                                             const std::vector<float>& vertices) {
    if (meshName.empty() || vertices.empty()) return false;
    auto& mm = Ogre::MeshManager::getSingleton();
    auto mesh = mm.getByName(meshName);
    if (!mesh || mesh->getNumSubMeshes() == 0) return false;

    auto* sub = mesh->getSubMesh(0);
    Ogre::VertexData* vd = sub->useSharedVertices ? mesh->sharedVertexData : sub->vertexData;
    if (!vd) return false;
    size_t vcount = vd->vertexCount;
    if (vertices.size() != vcount * kFloatsPerVertex) {
        std::cerr << "[GeometryGenerator] updateVertices: size mismatch for "
                   << meshName << " — expected " << (vcount * kFloatsPerVertex)
                   << ", got " << vertices.size() << std::endl;
        return false;
    }
    // We only update the position buffer here (binding 0). For a full
    // pipeline that also refreshes normals/uvs, the caller can ship a
    // completely new mesh via createMesh instead.
    auto binding = vd->vertexBufferBinding;
    if (!binding || binding->getBufferCount() == 0) return false;
    auto buf = binding->getBuffer(0);
    if (!buf) return false;
    size_t stride = buf->getVertexSize();
    if (stride != sizeof(float) * 3 && stride != sizeof(float) * 8) {
        std::cerr << "[GeometryGenerator] updateVertices: unsupported stride "
                   << stride << " on mesh " << meshName << std::endl;
        return false;
    }
    try {
        float* dst = static_cast<float*>(buf->lock(Ogre::HardwareBuffer::HBL_DISCARD));
        size_t perVert = stride / sizeof(float);
        Ogre::AxisAlignedBox box;
        Ogre::Real radius = 0;
        for (size_t i = 0; i < vcount; ++i) {
            const float* src = &vertices[i * kFloatsPerVertex];
            // position always first three floats
            dst[i * perVert + 0] = src[0];
            dst[i * perVert + 1] = src[1];
            dst[i * perVert + 2] = src[2];
            const Ogre::Vector3 point(src[0], src[1], src[2]);
            box.merge(point);
            radius = std::max(radius, point.length());
            if (perVert >= 8) {
                dst[i * perVert + 3] = src[3];
                dst[i * perVert + 4] = src[4];
                dst[i * perVert + 5] = src[5];
                dst[i * perVert + 6] = src[6];
                dst[i * perVert + 7] = src[7];
            }
        }
        buf->unlock();
        mesh->_setBounds(box, false);
        mesh->_setBoundingSphereRadius(radius);
        // OGRE garde la place d'un objet immobile : sans cela, une forme agrandie disparaît au bord de l'image.
        for (const auto& [name, scene] : Ogre::Root::getSingleton().getSceneManagers())
            for (const auto& [id, object] : scene->getMovableObjects(Ogre::MOT_ENTITY))
                if (static_cast<Ogre::Entity*>(object)->getMesh() == mesh && object->getParentNode()) object->getParentNode()->needUpdate();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[GeometryGenerator] updateVertices failed: " << e.what() << std::endl;
        return false;
    }
}

std::string GeometryGenerator::createSphere(const std::string& name, float radius,
                                                   int rings, int segments) {
    auto mesh = MeshGenerator::generateSphere(rings, segments, radius);
    return publish(mesh, name);
}
std::string GeometryGenerator::createPlane(const std::string& name, float w, float h,
                                                 int segX, int segY) {
    auto mesh = MeshGenerator::generatePlane(w, h, segX, segY);
    return publish(mesh, name);
}
std::string GeometryGenerator::createCylinder(const std::string& name, float radius,
                                                    float height, int segments) {
    auto mesh = MeshGenerator::generateCylinder(radius, height, segments);
    return publish(mesh, name);
}
std::string GeometryGenerator::createTorus(const std::string& name,
                                                 float majorRadius, float minorRadius,
                                                 int rings, int segments) {
    auto mesh = MeshGenerator::generateTorus(majorRadius, minorRadius, rings, segments);
    return publish(mesh, name);
}

} // namespace bbfx
