#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <optional>
namespace bbfx {
class TriggerNode : public AnimationNode {
public:
    explicit TriggerNode(const std::string& name);
    void update() override;
    void restartAt(double) override { mWasAbove.reset(); mHoldTimer = 0.0f; }
    std::string getTypeName() const override { return "TriggerNode"; }
private:
    ParamSpec mSpec;
    std::optional<bool> mWasAbove;          // côté du seuil à l'image d'avant ; vide au départ, où l'entrée compte pour 0
    float mHoldTimer = 0.0f;
};
} // namespace bbfx
