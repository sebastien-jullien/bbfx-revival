#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"

namespace bbfx {

/// DAG node — drives the WarpProfile of an output slot.
/// Inputs: output_id (int), tl_x/tl_y, tr_x/tr_y, bl_x/bl_y, br_x/br_y
/// update() pushes corner values directly to the OutputManager.
class WarpNode : public AnimationNode {
public:
    explicit WarpNode(const std::string& name);
    void update() override;
    void setEnabled(bool en) override;
    void cleanup() override { giveBack(); }
    std::string getTypeName() const override { return "WarpNode"; }
private:
    /// Rend à la sortie le calage réglé à la main, que ce nœud n'a jamais changé.
    void giveBack();

    ParamSpec mSpec;
    int mOutput = 0;                        // sortie conduite
    bool mDrives = false;
};

} // namespace bbfx
