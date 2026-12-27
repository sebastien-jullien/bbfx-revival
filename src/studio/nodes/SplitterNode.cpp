#include "SplitterNode.h"
#include <algorithm>
#include <string>
namespace bbfx {

SplitterNode::SplitterNode(const std::string& name) : AnimationNode(name) {
    ParamDef numDef; numDef.name = "outputs"; numDef.label = "Outputs"; numDef.type = ParamType::INT;
    numDef.intVal = 4; numDef.minVal = 2; numDef.maxVal = 8;
    mSpec.addParam(numDef);
    setParamSpec(&mSpec);

    addInput(new AnimationPort("in", 0.0f));
    for (int i = 1; i <= mNumOutputs; i++)
        addOutput(new AnimationPort("out_" + std::to_string(i), 0.0f));
}

int SplitterNode::wantedOutputs() const {
    const auto* p = mSpec.getParam("outputs");
    return p ? std::clamp(p->intVal, 2, 8) : 4;
}

// Les ports ne sont que créés, jamais retirés : les liens existants restent valides.
void SplitterNode::rebuildFromParams() {
    for (; mNumOutputs < wantedOutputs(); ++mNumOutputs)
        addOutput(new AnimationPort("out_" + std::to_string(mNumOutputs + 1), 0.0f));
}

void SplitterNode::update() {
    // D3 — le param `outputs` pilote le nombre de sorties actives. Les sorties au-delà du
    // compte courant sont mises à 0 (inertes mais conservées).
    rebuildFromParams();
    const int want = wantedOutputs();

    float val = getInputs().at("in")->getValue();
    for (int i = 1; i <= mNumOutputs; ++i) {
        auto it = getOutputs().find("out_" + std::to_string(i));
        if (it != getOutputs().end())
            it->second->setValue(i <= want ? val : 0.0f);
    }
}
} // namespace bbfx
