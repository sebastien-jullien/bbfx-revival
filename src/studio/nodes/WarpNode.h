#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include "../WarpProfile.h"
#include <optional>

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
    /// Rend à la sortie le calage qu'elle avait avant ce nœud.
    void giveBack();

    ParamSpec mSpec;
    int mOutput = 0;                        // sortie conduite
    std::optional<WarpProfile> mFound;     // ce qu'elle avait
};

} // namespace bbfx
