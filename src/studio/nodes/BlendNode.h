#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"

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
    /// Rend à la sortie le fondu réglé à la main, que ce nœud n'a jamais changé.
    void giveBack();

    ParamSpec mSpec;
    int mOutput = 0;                        // sortie conduite
    bool mDrives = false;
};

} // namespace bbfx
