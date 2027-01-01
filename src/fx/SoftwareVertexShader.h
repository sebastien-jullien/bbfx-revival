#pragma once

#include "../bbfx.h"
#include <OgreEntity.h>
#include <OgreFrameListener.h>
#include <OgreMesh.h>
#include <OgreSubMesh.h>
#include <OgreMeshManager.h>
#include <OgreHardwareBufferManager.h>
#include <OgreRoot.h>
#include <cstdint>
#include <vector>

namespace bbfx {

using namespace Ogre;

/// CPU-side copy of vertex/index data for reading without GPU locks
struct CpuMeshData {
    std::vector<float> positions;   // 3 floats per vertex
    std::vector<uint32_t> indices;  // triangle indices
    std::vector<uint32_t> seams;    // voir seamsOf ; vide : rien à réunir
    size_t vertexCount = 0;
    size_t indexCount = 0;

    /// Sépare, parmi les points réunis, ceux dont les faces ne se suivent pas : l'arête d'un cube reste vive.
    void keepEdges();
    /// Normales d'une forme déformée, d'après ses faces, trois nombres par point.
    void normals(const float* places, std::vector<float>& out) const;
};

class SoftwareVertexShader : public Ogre::FrameListener {
public:
    SoftwareVertexShader(const String& meshName, const String& cloneName);
    ~SoftwareVertexShader() override;

    bool frameStarted(const Ogre::FrameEvent& e) override;

    void enable();
    void disable();

    virtual void renderOneFrame(Real dt) = 0;
    /// L'objet est caché : son temps passe, sans rien calculer.
    virtual void idle(Real) {}

    /// Où en est son mouvement : la copie d'un modèle refait reprend là où était l'ancienne.
    virtual float moment() const { return 0.0f; }
    virtual void resumeAt(float) {}

    /// La déformation part du personnage tel qu'il bouge, pas de sa pose de repos. Sans effet sur un objet sans squelette.
    void pose(const Ogre::Entity& object);

    /// Mode d'avance temporelle. Par défaut (false), le FrameListener OGRE appelle
    /// renderOneFrame(dt_réel) chaque frame (auto-animé). Quand un node DAG veut
    /// piloter le temps depuis son port `dt` (pause/scrub/speed), il passe ce flag
    /// à true : frameStarted() n'avance plus, et le node appelle renderOneFrame(dt)
    /// lui-même. Évite le double-avancement.
    void setDagDrivenTime(bool b) { mDagDrivenTime = b; }
    bool isDagDrivenTime() const { return mDagDrivenTime; }

    /// La taille au repos, sans la place gardée pour la déformation.
    const AxisAlignedBox& getStillBounds() const { return originalMesh->getBounds(); }

protected:
    /// Les places de départ viennent de changer (`pose`).
    virtual void posed() {}

    String mMeshName;
    MeshPtr originalMesh;
    MeshPtr clonedMesh;
    bool mCloneReady = false; // deferred: clone prepared at first frameStarted()
    bool mDagDrivenTime = false; // true = un node DAG pilote renderOneFrame() (cf. setDagDrivenTime)

    // CPU copies of original vertex data per submesh (+ shared)
    CpuMeshData mSharedCpuData;
    std::vector<CpuMeshData> mSubMeshCpuData;

    struct Joint { std::uint32_t vertex; unsigned short bone; float weight; };
    std::vector<std::vector<float>> mRest;          // places au repos d'un personnage, par partie
    std::vector<std::vector<Joint>> mJoints;        // ce que ses os tiennent, dans l'ordre des points
    std::vector<Ogre::Affine3> mBones;

    /// La boîte contient la forme déformée : sinon l'objet disparaît au bord de l'image. `more` : de combien un point s'écarte ;
    /// `times` : de combien l'objet grossit autour de l'origine du modèle.
    void reach(const Vector3& more, float times = 1.0f);
    Vector4 mReached{-1.0f, -1.0f, -1.0f, -1.0f};

    void _loadMesh(const String& meshName);
    void _prepareClonedMesh();
    VertexData* _prepareVertexData(VertexData* data0);
    HardwareVertexBufferSharedPtr _cloneBuffer(HardwareVertexBufferSharedPtr buf0);
    void _reorganizeVertexBuffers(VertexData* data0);
    bool _isDynamic(VertexElementSemantic semantic);

    void _extractCpuData(VertexData* vdata, IndexData* idata, CpuMeshData& out);
    void _extractPositions(VertexData* vdata, CpuMeshData& out);
    void _fillCloneFromCpu(VertexData* cloneData, VertexData* origData, const CpuMeshData& cpuData);
};

} // namespace bbfx
