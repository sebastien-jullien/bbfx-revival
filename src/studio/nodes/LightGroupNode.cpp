#include "LightGroupNode.h"

#include <algorithm>
#include <cmath>

namespace bbfx {

LightGroupNode::LightGroupNode(const std::string& name) : AnimationNode(name) {
    NodeSettings(*this, mSpec)
        .number("dimmer", "Dimmer", 1.0f, 0.0f, 1.0f, "Master of every fixture linked to this group")
        .color("color", "Color", Ogre::ColourValue::White)
        .choice("blend", "Blend", "multiply", light::blendNames(), "How the color of the group covers what is already on the fixtures")
        .number("flash", "Flash", 0.0f, 0.0f, 1.0f, "1: every lamp of the group at full, whatever its pattern. Hold a pad on it")
        .number("amount", "Amount", 1.0f, 0.0f, 1.0f, "0: the group changes nothing");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("light"));
    setPortTooltip("light", "Link it to the Light input of the fixtures.");
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
}

void LightGroupNode::update() {
    const auto read = [this](const char* name) { const float v = valueOf(*this, name); return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.0f; };
    const auto color = mColor->read();
    const auto& names = light::blendNames();
    mPaint = {Ogre::Vector3(color.r, color.g, color.b), read("dimmer")};
    mBlend = static_cast<int>(std::find(names.begin(), names.end(), mSpec.getParam("blend")->stringVal) - names.begin()) % static_cast<int>(names.size());
    mFlash = read("flash");
    mAmount = read("amount");
}

void LightGroupNode::paint(const std::vector<light::CellSite>&, std::vector<light::CellPaint>& paint) {
    if (mAmount <= 0.0f) return;
    for (auto& cell : paint) {
        light::blend(mBlend, mAmount, mPaint, cell);
        if (mFlash > 0.0f) {
            // La couleur qu'elle a, même éteinte, à pleine force.
            const float m = std::max({cell.color.x, cell.color.y, cell.color.z});
            if (m > 1e-4f) { cell.color /= m; cell.level *= m; }
            else cell.color = Ogre::Vector3::UNIT_SCALE;
            cell.level = std::max(cell.level, cell.level + (1.0f - cell.level) * mFlash * mAmount);
        }
    }
}

} // namespace bbfx
