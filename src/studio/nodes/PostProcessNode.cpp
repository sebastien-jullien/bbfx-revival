#include "PostProcessNode.h"
#include "../../core/Language.h"
#include "../../core/Animator.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>
#include <utility>

namespace bbfx {

static unsigned sEffects = 0;      // deux nœuds ne partagent jamais un effet, même renommés

PostProcessNode::PostProcessNode(const std::string& name, PostProcessStack* stack)
    : AnimationNode(name), mStack(stack), mEffectName("pp_" + name + "#" + std::to_string(++sEffects))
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

    ParamDef sense;
    sense.name = "calculation";
    sense.label = "Calculation";
    sense.type = ParamType::ENUM;
    sense.stringVal = "current";
    sense.choices = {"current", "before_3_9"};
    sense.tooltip = "current: shapes keep their proportions in a wide picture, and the falloff has its own effect.\nbefore_3_9: as in the projects made before BBFx 3.9.";
    mSpec.addParam(sense);

    setParamSpec(&mSpec);
    chooseEffect();
}

PostProcessNode::~PostProcessNode() { cleanup(); }

bool PostProcessNode::changedIn39(const std::string& effect) {
    static const std::set<std::string> kChanged = {"BBFx/Pixelate", "BBFx/Halftone", "BBFx/Kaleidoscope", "BBFx/FeedbackZoom", "BBFx/ChromaticAberration"};
    return kChanged.count(effectMaterial(effect)) > 0;
}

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
    mSpec.getParam("calculation")->hidden = !changedIn39(name);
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
    // Ce que la valeur d'office ne dit pas.
    static const std::map<std::pair<std::string, std::string>, std::pair<float, float>> kRanges = {
        {{"BBFx/Kaleidoscope", "rotation"}, {-180.0f, 180.0f}}, {{"BBFx/Halftone", "dot_size"}, {0.002f, 0.05f}},
        {{"BBFx/ColorLUT", "temperature"}, {-1.0f, 1.0f}}, {{"BBFx/ColorLUT", "contrast"}, {-1.0f, 1.0f}},
        {{"BBFx/ColorLUT", "saturation"}, {-1.0f, 1.0f}}, {{"BBFx/GridWarp", "bulge"}, {-1.0f, 1.0f}},
        {{"BBFx/OilPaint", "radius"}, {1.0f, 8.0f}}, {{"BBFx/RadialBlur", "samples"}, {4.0f, 32.0f}}};
    if (const auto known = kRanges.find({mMaterial, port}); known != kRanges.end()) return known->second;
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
    if (auto* effect = mStack->findEffect(mEffectName)) effect->asBefore = mSpec.getParam("calculation")->stringVal == "before_3_9";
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
