#pragma once

#include "MeshFxNode.h"
#include <vector>

namespace bbfx {

/// Une onde qui parcourt une copie de maillage.
class WaveDeformer : public SoftwareVertexShader {
public:
    using SoftwareVertexShader::SoftwareVertexShader;
    void renderOneFrame(Real dt) override;
    void idle(Real dt) override { phase += dt * speed; }
    float moment() const override { return phase; }
    void resumeAt(float at) override { phase = at; }

    float amplitude = 5.0f, frequency = 2.0f, speed = 1.0f;
    int axis = 1;                       // 0=X, 1=Y, 2=Z
    float phase = 0.0f;                 // temps × vitesse : la vitesse change sans saut

private:
    void applyWave(VertexData* data, const CpuMeshData& cpuData);

    std::vector<float> mDstPos, mNormals;
};

/// Fait onduler les objets reliés à son entrée `entity`.
class WaveVertexShader : public MeshFxNode {
public:
    WaveVertexShader(const std::string& defaultMesh, const std::string& clonePrefix, const std::string& nodeName = "WaveVertexShader");
    void update() override;
    void restartAt(double seconds) override;
    std::string getTypeName() const override { return "WaveVertexShader"; }
    /// Avance l'onde, avec les valeurs présentes de ses entrées.
    void renderOneFrame(float dt);

protected:
    std::unique_ptr<SoftwareVertexShader> makeShader(const std::string& mesh, const std::string& clone) override;
    std::string meshOf(const std::string& targetName) override { return wearsTarget() ? MeshFxNode::meshOf(targetName) : mFallbackMesh; }
    bool wearsTarget() const override;
};

} // namespace bbfx
