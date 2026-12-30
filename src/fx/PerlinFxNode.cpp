#include "PerlinFxNode.h"

namespace bbfx {

PerlinFxNode::PerlinFxNode(const string& defaultMesh, const string& clonePrefix, const std::string& nodeName)
    : MeshFxNode(nodeName, defaultMesh, clonePrefix)
{
    addInput(new AnimationPort("dt", 0.016f));
    addInput(new AnimationPort("displacement", 0.15f));
    addInput(new AnimationPort("density", 4.0f));
    addInput(new AnimationPort("timeDensity", 1.67f));
    setPortTooltip("displacement", "How far the surface moves, as a share of the size of the object: 0.25 = a quarter.");
    setPortTooltip("density", "Size of the waves: the higher, the wider.");
    setPortTooltip("timeDensity", "Slowness: the time is divided by it. 1 moves twice as fast as 2.");
    addOutput(new AnimationPort("mesh_dirty", 0.0f));
    declareTarget();
}

std::unique_ptr<SoftwareVertexShader> PerlinFxNode::makeShader(const std::string& mesh, const std::string& clone) {
    return std::make_unique<PerlinVertexShader>(mesh, clone);
}

void PerlinFxNode::restartAt(double seconds) {
    for (auto& [name, clone] : mClones) static_cast<PerlinVertexShader&>(*clone.shader).setTime(static_cast<float>(seconds));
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
