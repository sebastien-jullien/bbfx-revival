#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"

namespace bbfx {

/// Quatre variantes de couleur et une place entre elles : tout ce qui y est relié change de couleur ensemble.
class PaletteNode : public AnimationNode {
public:
    explicit PaletteNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "PaletteNode"; }
    bool restsWhenStill() const override { return true; }

private:
    ParamSpec mSpec;
};

} // namespace bbfx
