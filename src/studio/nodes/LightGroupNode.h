#pragma once

#include "../../core/NodeSettings.h"
#include "../../light/LightLayer.h"

#include <memory>

namespace bbfx {

/// Le maître d'un groupe d'appareils : gradateur, couleur et éclat par-dessus tout ce que font ceux qui lui sont reliés.
class LightGroupNode : public AnimationNode, public light::LightLayer {
public:
    explicit LightGroupNode(const std::string& name);
    void update() override;
    void paint(const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) override;
    std::string getTypeName() const override { return "LightGroupNode"; }

private:
    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor;
    light::CellPaint mPaint;
    int mBlend = 0;
    float mFlash = 0.0f, mAmount = 1.0f;
};

} // namespace bbfx
