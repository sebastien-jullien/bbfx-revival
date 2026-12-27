#include "BlendNode.h"
#include "../../core/AnimationPort.h"
#include "../../core/Engine.h"
#include "../StudioEngine.h"
#include <algorithm>

namespace bbfx {

BlendNode::BlendNode(const std::string& name) : AnimationNode(name) {
    { ParamDef d; d.name = "output_id"; d.label = "Output ID"; d.type = ParamType::INT;
      d.intVal = 0; d.minVal = 0.f; d.maxVal = 7.f; mSpec.addParam(d); }
    { ParamDef d; d.name = "counted_from"; d.label = "Counted from"; d.type = ParamType::ENUM;
      d.stringVal = "top"; d.choices = {"top", "bottom"};
      d.tooltip = "Top: the edges are named as you see them on the wall. Bottom: upside down, as in projects made before 3.6.1.";
      mSpec.addParam(d); }
    setParamSpec(&mSpec);

    addInput(new AnimationPort("output_id", 0.0f));
    addInput(new AnimationPort("left",   0.0f));
    addInput(new AnimationPort("right",  0.0f));
    addInput(new AnimationPort("top",    0.0f));
    addInput(new AnimationPort("bottom", 0.0f));
    addInput(new AnimationPort("gamma",  2.2f));
}

static OutputManager* outputs() {
    auto* engine = dynamic_cast<StudioEngine*>(Engine::instance());
    return engine ? engine->getOutputManager() : nullptr;
}

void BlendNode::giveBack() {
    auto* manager = outputs();
    auto* slot = manager && mFound ? manager->getSlot(mOutput) : nullptr;
    if (slot) {
        slot->blendProfile = *mFound;
    }
    mFound.reset();
}

void BlendNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) giveBack();
}

void BlendNode::update() {
    auto& in = getInputs();
    auto safeGet = [&](const char* name, float def) -> float {
        auto it = in.find(name);
        return it != in.end() ? it->second->getValue() : def;
    };
    int outputId = static_cast<int>(safeGet("output_id", 0.0f));

    auto* mgr = outputs();
    if (!mgr) return;
    if (outputId != mOutput) giveBack();
    auto* slot = mgr->getSlot(outputId);
    if (!slot) return;
    mOutput = outputId;
    if (!mFound) mFound = slot->blendProfile;

    BlendProfile wanted;
    wanted.left   = std::clamp(safeGet("left",   0.0f), 0.0f, 0.5f);
    wanted.right  = std::clamp(safeGet("right",  0.0f), 0.0f, 0.5f);
    wanted.top    = std::clamp(safeGet("top",    0.0f), 0.0f, 0.5f);
    wanted.bottom = std::clamp(safeGet("bottom", 0.0f), 0.0f, 0.5f);
    wanted.gamma  = std::clamp(safeGet("gamma",  2.2f), 1.0f, 3.0f);

    slot->blendProfile = mSpec.getParam("counted_from")->stringVal == "bottom" ? wanted.flipped() : wanted;
}

} // namespace bbfx
