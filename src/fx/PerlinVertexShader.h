#pragma once

#include "SoftwareVertexShader.h"

namespace bbfx {

using namespace Ogre;

class PerlinVertexShader : public SoftwareVertexShader {
public:
    PerlinVertexShader(const String& meshName, const String& cloneName);
    ~PerlinVertexShader() override;
    void renderOneFrame(Real dt) override;
    void idle(Real dt) override { phase += dt / slowness(); }
    float moment() const override { return phase; }
    void resumeAt(float at) override { phase = at; }

    float getDisplacement() const { return displacement; }
    void setDisplacement(float v) { displacement = v; }
    void setDensity(float v) { density = v; }
    void setTimeDensity(float v) { timeDensity = v; }
    void setCreased(bool v) { creased = v; }
    /// Repart comme si l'effet tournait depuis ce temps, à la lenteur présente.
    void restart(double seconds) { phase = static_cast<float>(seconds / slowness()); }

protected:
    float phase = 0.0f;             // temps écoulé, divisé par la lenteur : elle change sans saut
    bool creased = false;
    float displacement = 0.1f;
    float density = 50.0f;
    float timeDensity = 5.0f;
    float slowness() const { return timeDensity > 1e-4f ? timeDensity : 1.0f; }

    // Pre-allocated buffers to avoid per-frame heap allocations
    std::vector<float> mDstPos;
    std::vector<float> mNormals;

    void _applyNoise(VertexData* data, const CpuMeshData& cpuData);
};

} // namespace bbfx
