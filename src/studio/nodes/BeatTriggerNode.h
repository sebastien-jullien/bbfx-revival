#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
namespace bbfx {
class BeatTriggerNode : public AnimationNode {
public:
    explicit BeatTriggerNode(const std::string& name);
    void update() override;
    /// Une relecture ou un export part sans impulsion en cours : la même partie rend la même image.
    void restartAt(double) override { mEnvelope = 0.0f; mAttacking = false; mLastSubBeat = -1.0f; }
    std::string getTypeName() const override { return "BeatTriggerNode"; }
private:
    ParamSpec mSpec;
    float mLastSubBeat = -1.0f;  // dernière subdivision franchie (beat * multiplicateur)
    float mEnvelope = 0.0f;
    bool  mAttacking = false;    // phase d'attaque en cours (rampe vers intensity)
};
} // namespace bbfx
