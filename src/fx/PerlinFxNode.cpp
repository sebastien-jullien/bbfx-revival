#include "PerlinFxNode.h"

namespace bbfx {

PerlinFxNode::PerlinFxNode(const string& defaultMesh, const string& clonePrefix, const std::string& nodeName)
    : MeshFxNode(nodeName, defaultMesh, clonePrefix)
{
    addInput(new AnimationPort("dt", 0.016f));
    addInput(new AnimationPort("displacement", 0.15f));
    addInput(new AnimationPort("density", 4.0f));
    addInput(new AnimationPort("timeDensity", 1.67f));
    addOutput(new AnimationPort("mesh_dirty", 0.0f));
    declareTarget();
}

std::unique_ptr<SoftwareVertexShader> PerlinFxNode::makeShader(const std::string& mesh, const std::string& clone) {
    return std::make_unique<PerlinVertexShader>(mesh, clone);
}

void PerlinFxNode::deformOwnCopy() {
    FxClone copy;
    copy.cloneMeshName = mPrefix;
    copy.shader = makeShader(mFallbackMesh, mPrefix);
    copy.shader->enable();
    copy.entityCreated = true;   // l'objet est au script
    mClones[""] = std::move(copy);
}

void PerlinFxNode::update() {
    follow();
    const auto& inputs = getInputs();
    for (auto& [name, clone] : mClones) {
        auto& shader = static_cast<PerlinVertexShader&>(*clone.shader);
        shader.setDisplacement(inputs.at("displacement")->getValue());
        shader.setDensity(inputs.at("density")->getValue());
        shader.setTimeDensity(inputs.at("timeDensity")->getValue());
        shader.setDagDrivenTime(true);
        shader.renderOneFrame(inputs.at("dt")->getValue());
    }
    getOutputs().at("mesh_dirty")->setValue(1.0f);
}

} // namespace bbfx
