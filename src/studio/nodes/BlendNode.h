#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include "../BlendProfile.h"
#include <optional>

namespace bbfx {

/// DAG node — drives the BlendProfile of an output slot.
/// Inputs: output_id (int), left, right, top, bottom, gamma
/// update() pushes values directly to the OutputManager.
class BlendNode : public AnimationNode {
public:
    explicit BlendNode(const std::string& name);
    void update() override;
    void setEnabled(bool en) override;
    void cleanup() override { giveBack(); }
    std::string getTypeName() const override { return "BlendNode"; }
private:
    /// Rend à la sortie le fondu qu'elle avait avant ce nœud.
    void giveBack();

    ParamSpec mSpec;
    int mOutput = 0;                        // sortie conduite
    std::optional<BlendProfile> mFound;     // ce qu'elle avait
};

} // namespace bbfx
