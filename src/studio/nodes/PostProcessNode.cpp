#include "PostProcessNode.h"
#include "../../core/Language.h"
#include "../../core/Animator.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace bbfx {

PostProcessNode::PostProcessNode(const std::string& name, PostProcessStack* stack)
    : AnimationNode(name), mStack(stack), mEffectName("pp_" + name)
{
    ParamDef effect;
    effect.name = "compositor";
    effect.label = "Effect";
    effect.type = ParamType::COMPOSITOR;
    effect.stringVal = "Vignette";
    mSpec.addParam(effect);

    ParamDef on;
    on.name = "enabled";
    on.label = "Enabled";
    on.type = ParamType::BOOL;
    on.boolVal = true;
    mSpec.addParam(on);

    ParamDef order;
    order.name = "order";
    order.label = "Order";
    order.type = ParamType::INT;
    if (const auto effects = mStack ? mStack->getEffects() : std::vector<PostProcessEffect>{}; !effects.empty())
        order.intVal = std::min(100, effects.back().order + 1);   // un nouvel effet s'applique en dernier
    order.minVal = -100.0f;
    order.maxVal = 100.0f;
    order.tooltip = "Lower values are applied first";
    mSpec.addParam(order);

    setParamSpec(&mSpec);
    chooseEffect();
}

PostProcessNode::~PostProcessNode() { cleanup(); }

void PostProcessNode::chooseEffect() {
    if (!mStack) return;
    const auto& name = mSpec.getParam("compositor")->stringVal;
    const std::string material = effectMaterial(name);
    if (material == mMaterial) return;

    // Les réglages laissés reviennent si l'on reprend le même effet (une annulation, par exemple).
    auto& kept = mKept[mMaterial];
    for (const auto& [setting, value] : mSettings) kept[setting] = getInputs().at(setting)->getValue();
    mStack->removeEffect(mEffectName);
    mMaterial = material;
    const bool known = mStack->addEffect(mEffectName, material);
    setErrorText(known ? "" : trWith("Unknown effect: {}", name));

    const auto previous = std::exchange(mSettings, known ? PostProcessStack::settings(material) : std::map<std::string, float>{});
    for (const auto& [setting, value] : previous)
        if (!mSettings.count(setting)) removeInput(setting);
    for (const auto& [setting, value] : mSettings) {
        const auto& before = mKept[material];
        const auto found = before.find(setting);
        const float start = found == before.end() ? value : found->second;
        if (previous.count(setting)) getInputs().at(setting)->setValue(start);
        else addInput(new AnimationPort(setting, start));
    }
}

int PostProcessNode::getRank() const {
    const auto effects = mStack ? mStack->getEffects() : std::vector<PostProcessEffect>{};
    const auto mine = std::find_if(effects.begin(), effects.end(), [this](const auto& effect) { return effect.name == mEffectName; });
    return static_cast<int>(mine - effects.begin());
}

std::optional<std::pair<float, float>> PostProcessNode::knownRange(const std::string& port) const {
    const auto setting = mSettings.find(port);
    if (setting == mSettings.end()) return AnimationNode::knownRange(port);
    if (mMaterial == kLookMaterial)
        if (const auto* known = findLookSetting(port)) return std::pair{known->low, known->high};
    const float value = setting->second;
    if (value == 0.0f) return std::pair{-1.0f, 1.0f};
    if (std::abs(value) <= 1.0f && value != 1.0f) return std::pair{std::min(0.0f, value), 1.0f};
    return std::pair{0.0f, 4.0f * std::abs(value)};
}

void PostProcessNode::update() {
    if (!mStack) return;
    chooseEffect();
    // La case décochée sans toucher à l'entrée (un projet d'avant) : le nœud s'éteint, et tout peut le rallumer.
    if (!mSpec.getParam("enabled")->boolVal) { setEnabled(false); return; }
    mStack->setEnabled(mEffectName, true);
    mStack->reorder(mEffectName, mSpec.getParam("order")->intVal);
    for (const auto& [setting, value] : mSettings)
        mStack->setParam(mEffectName, setting, getInputs().at(setting)->getValue());
}

void PostProcessNode::cleanup() {
    if (mStack) mStack->removeEffect(mEffectName);
    mStack = nullptr;
}

void PostProcessNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (mStack) mStack->setEnabled(mEffectName, en);
}

} // namespace bbfx
