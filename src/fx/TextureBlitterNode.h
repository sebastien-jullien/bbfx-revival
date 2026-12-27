#pragma once

#include "../core/AnimationNode.h"
#include "TextureBlitter.h"
#include <array>
#include <memory>

namespace bbfx {

class TextureBlitterNode : public AnimationNode {
public:
    explicit TextureBlitterNode(const string& textureName, const std::string& nodeName = "TextureBlitterNode");
    ~TextureBlitterNode() override;
    void update() override;
    std::string getTypeName() const override { return "TextureBlitterNode"; }

private:
    std::unique_ptr<TextureBlitter> mBlitter;
    std::array<float, 5> mDrawn{-1.0f, -1.0f, -1.0f, -1.0f, -1.0f};     ///< réglages de l'image en place
};

} // namespace bbfx
