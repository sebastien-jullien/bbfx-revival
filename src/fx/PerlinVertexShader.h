#pragma once

#include "SoftwareVertexShader.h"

namespace bbfx {

using namespace Ogre;

class PerlinVertexShader : public SoftwareVertexShader {
public:
    PerlinVertexShader(const String& meshName, const String& cloneName);
    ~PerlinVertexShader() override;
    void renderOneFrame(Real dt) override;

    float getDisplacement() const { return displacement; }
    void setDisplacement(float v) { displacement = v; }
    void setDensity(float v) { density = v; }
    void setTimeDensity(float v) { timeDensity = v; }
    void setTime(float seconds) { time = seconds; }

protected:
    float time = 0.0f;
    float displacement = 0.1f;
    float density = 50.0f;
    float timeDensity = 5.0f;

    // Pre-allocated buffers to avoid per-frame heap allocations
    std::vector<float> mDstPos;
    std::vector<float> mNormals;

    void _applyNoise(VertexData* data, const CpuMeshData& cpuData);
};

} // namespace bbfx
