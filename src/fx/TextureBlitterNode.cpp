#include "TextureBlitterNode.h"
#include <cmath>

namespace bbfx {

TextureBlitterNode::TextureBlitterNode(const string& textureName, const std::string& nodeName)
    : AnimationNode(nodeName)
    , mBlitter(std::make_unique<TextureBlitter>(textureName))
{
    addInput(new AnimationPort("r", 1.0f));
    addInput(new AnimationPort("g", 1.0f));
    addInput(new AnimationPort("b", 1.0f));
    addInput(new AnimationPort("a", 1.0f));
    addInput(new AnimationPort("pattern", 0.0f)); // 0=solid (default)
    addOutput(new AnimationPort("texture_dirty", 0.0f));
}

TextureBlitterNode::~TextureBlitterNode() = default;

void TextureBlitterNode::update() {
    const auto& in = getInputs();
    const auto value = [&](const char* port) { return in.at(port)->getValue(); };
    const std::array<float, 5> wanted{value("r"), value("g"), value("b"), value("a"), std::round(value("pattern"))};
    // L'image ne se redessine que si un réglage a changé.
    const bool changed = wanted != mDrawn;
    if (changed) mBlitter->blit(wanted[0], wanted[1], wanted[2], wanted[3], static_cast<int>(wanted[4]));
    mDrawn = wanted;
    getOutputs().at("texture_dirty")->setValue(changed ? 1.0f : 0.0f);
}

} // namespace bbfx
