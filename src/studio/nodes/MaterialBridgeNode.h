#pragma once
#include "Covering.h"
#include <map>
#include <string>

namespace bbfx {

/// MaterialBridgeNode — universal material/texture → mesh router (Lot T, v3.5.2 S5).
///
/// Bridges any `material_out` mirror produced by upstream nodes (TextureBlendNode,
/// VideoCrossfadeNode, NoiseTextureNode, SpectrogramTextureNode, VideoSlicerNode,
/// TheoraClipNode post-Lot V) onto a SceneObjectNode 3D mesh.
///
/// Two input modes:
///   1. Static ParamSpec `material_in` — set via `dbg.set_param`.
///   2. Dynamic `material_source` port — linked to an upstream node; this node
///      polls the upstream's ParamSpec `material_out` mirror each update().
///
/// Auto-wrap: if `material_in` is a TEXTURE name (not a Material), wraps it
/// in `MatBridge_<node>_<tex>_<lighting>` with a single TextureUnitState.
///
/// Il habille aussi un plan plein écran ou une couche de panneaux, par leur réglage `material`.
class MaterialBridgeNode : public Covering {
public:
    MaterialBridgeNode(const std::string& name);
    std::string getTypeName() const override { return "MaterialBridgeNode"; }
    /// Le réglage `material` d'un plan à qui un pont prête sa matière ; nul s'il montre la sienne.
    static const std::string* lentOver(const AnimationNode& plan);

private:
    void takeSettings() override;
    /// Un plan plein écran ou une couche de panneaux reçoit la matière dans son réglage `material`, rendu ensuite.
    void dress(AnimationNode& target, bool mine) override;

    /// Returns the effective `material_in` value, considering the `material_source`
    /// dynamic input first (if linked), then falling back to the static ParamSpec.
    std::string resolveMaterialIn() const;

    ParamSpec mSpec;
    std::map<std::string, std::string> mLent;      // réglage `material` d'avant, par plan ou couche
};

} // namespace bbfx
