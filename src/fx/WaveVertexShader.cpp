#include "WaveVertexShader.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace bbfx {

using namespace Ogre;

WaveVertexShader::WaveVertexShader(const std::string& defaultMesh, const std::string& clonePrefix, const std::string& nodeName)
    : MeshFxNode(nodeName, defaultMesh, clonePrefix)
{
    addInput(new AnimationPort("dt", 0.016f));
    addInput(new AnimationPort("amplitude", 5.0f));
    addInput(new AnimationPort("frequency", 0.1f));     // des radians par unité : une onde fait 60 unités
    addInput(new AnimationPort("speed", 3.0f));
    addInput(new AnimationPort("axis", 1.0f));
    setPortTooltip("amplitude", "Height of the wave, in units of the model.");
    setPortTooltip("frequency", "How tight the waves are along X: 0.1 makes one wave every 60 units. Too tight for the triangles of the model, it only crumples it.");
    setPortTooltip("speed", "How fast the wave travels.");
    setPortTooltip("axis", "Direction of the movement: 0 = X, 1 = Y, 2 = Z.");
    addOutput(new AnimationPort("mesh_dirty", 0.0f));
    declareTarget();
    ParamDef model; model.name = "model"; model.label = "Model"; model.type = ParamType::ENUM;
    model.stringVal = "linked"; model.choices = {"linked", "ogre_head"};
    model.tooltip = "What the wave moves. linked: the linked object.\nogre_head: an ogre head in its place, as in the projects made before BBFx 3.6.1.";
    mSpec.addParam(model);
}

bool WaveVertexShader::wearsTarget() const {
    return mSpec.getParam("model")->stringVal != "ogre_head";
}

std::unique_ptr<SoftwareVertexShader> WaveVertexShader::makeShader(const std::string& mesh, const std::string& clone) {
    return std::make_unique<WaveDeformer>(mesh, clone);
}

void WaveVertexShader::renderOneFrame(float dt) {
    const auto& inputs = getInputs();
    for (auto& [name, clone] : mClones) {
        auto& wave = static_cast<WaveDeformer&>(*clone.shader);
        wave.amplitude = inputs.at("amplitude")->getValue();
        wave.frequency = inputs.at("frequency")->getValue();
        wave.speed = inputs.at("speed")->getValue();
        wave.axis = std::clamp(static_cast<int>(inputs.at("axis")->getValue()), 0, 2);
        if (clone.shown) wave.renderOneFrame(dt);
        else wave.idle(dt);
    }
}

/// Jusqu'à la 3.6.0, l'onde avançait deux fois par image : la vitesse enregistrée garde ainsi son allure.
static constexpr float kPace = 2.0f;

void WaveVertexShader::restartAt(double seconds) {
    const double speed = getInputs().at("speed")->getValue();
    for (auto& [name, clone] : mClones) static_cast<WaveDeformer&>(*clone.shader).phase = static_cast<float>(kPace * seconds * speed);
}

void WaveVertexShader::update() {
    follow();
    for (auto& [name, clone] : mClones) clone.shader->setDagDrivenTime(true);
    renderOneFrame(kPace * getInputs().at("dt")->getValue());
    getOutputs().at("mesh_dirty")->setValue(1.0f);
}

void WaveDeformer::applyWave(VertexData* data, const CpuMeshData& cpuData) {
    const float* srcPos = cpuData.positions.data();
    size_t nVerts = cpuData.vertexCount;
    if (nVerts == 0) return;

    size_t needed = nVerts * 3;
    if (mDstPos.size() < needed) {
        mDstPos.resize(needed);
    }

    float* dstPos = mDstPos.data();
    for (size_t i = 0; i < needed; i += 3) {
        dstPos[i]   = srcPos[i];
        dstPos[i+1] = srcPos[i+1];
        dstPos[i+2] = srcPos[i+2];
        dstPos[i + axis] += amplitude * std::sin(frequency * srcPos[i] + phase);
    }

    cpuData.normals(dstPos, mNormals);
    const float* norms = mNormals.data();

    const auto* posElem = data->vertexDeclaration->findElementBySemantic(VES_POSITION);
    const auto* normElem = cpuData.indexCount ? data->vertexDeclaration->findElementBySemantic(VES_NORMAL) : nullptr;    // sans face, les normales du modèle restent
    if (!posElem) return;

    auto posBuf = data->vertexBufferBinding->getBuffer(posElem->getSource());
    size_t vertexSize = posBuf->getVertexSize();
    size_t posOffset = posElem->getOffset();

    // HBL_NORMAL (et non HBL_DISCARD) : le buffer position est souvent entrelacé
    // (position + UV + tangentes). DISCARD invaliderait les UV/tangentes qu'on ne
    // réécrit pas → texture perdue sur le mesh déformé. Parité avec PerlinVertexShader.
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

void WaveDeformer::renderOneFrame(Real dt) {
    if (!clonedMesh) return;
    Vector3 more(0.0f);
    more[static_cast<std::size_t>(axis)] = std::abs(amplitude);
    reach(more);
    for (unsigned m = 0; m < clonedMesh->getNumSubMeshes(); m++) {
        auto* subMesh = clonedMesh->getSubMesh(m);
        VertexData* vdata = subMesh->useSharedVertices
            ? clonedMesh->sharedVertexData : subMesh->vertexData;
        if (vdata) {
            applyWave(vdata, mSubMeshCpuData[m]);
        }
    }
    idle(dt);
}

} // namespace bbfx
