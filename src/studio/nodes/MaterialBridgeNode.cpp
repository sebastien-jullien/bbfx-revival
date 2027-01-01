#include "MaterialBridgeNode.h"
#include "../../fx/Picture.h"
#include "../../core/Animator.h"
#include "../../core/Preload.h"
#include <OgreMaterialManager.h>
#include <utility>

namespace bbfx {

MaterialBridgeNode::MaterialBridgeNode(const std::string& name)
    : Covering(name)
{
    // Entity port — links to the SceneObjectNode(s) we apply onto.
    addInput(new AnimationPort("entity", 0.0f, true));
    // Material source port — entity-link to an upstream node whose ParamSpec
    // exposes a `material_out` mirror string (TextureBlend, VideoCrossfade, etc.).
    addInput(new AnimationPort("material_source", 0.0f, true));

    ParamDef matInDef;
    matInDef.name = "material_in";
    matInDef.label = "Material (in, static)";
    matInDef.type = ParamType::STRING;
    matInDef.stringVal = "";
    matInDef.tooltip = "Material name to apply on linked SceneObjectNode. "
                       "If a texture name is given instead of a material, an auto-wrap "
                       "material 'MatBridge_<node>_<tex>_<lighting>' is generated.";
    mSpec.addParam(matInDef);

    ParamDef tgtDef;
    tgtDef.name = "target_entity";
    tgtDef.label = "Target Entity (mirror)";
    tgtDef.type = ParamType::STRING;
    tgtDef.stringVal = "";
    tgtDef.readOnly = true;
    tgtDef.tooltip = "Read-only: name of the first SceneObjectNode connected via 'entity' port.";
    mSpec.addParam(tgtDef);

    ParamDef lightDef;
    lightDef.name = "lighting_mode";
    lightDef.label = "Lighting";
    lightDef.type = ParamType::ENUM;
    lightDef.stringVal = "unlit";
    lightDef.choices = {"unlit", "lit", "emissive"};
    lightDef.tooltip = "unlit = pure texture (ideal for video/RTT). "
                       "lit = diffuse + ambient enabled. "
                       "emissive = self-illumination = (1,1,1) (glows in dark).";
    mSpec.addParam(lightDef);

    setParamSpec(&mSpec);

    // Sprint S6 Lot W + S8 Lot AC: port tooltips for InspectorPanel hover help.
    setPortTooltip("entity",
        "Link to a SceneObjectNode, a FullscreenOverlayNode "
        "or a BillboardLayerNode: it takes the material resolved here.");
    setPortTooltip("material_source",
        "Optional dynamic input: link to any node exposing a 'material_out' / 'texture_out' / "
        "'current_texture' mirror. Pulled each frame, overrides static material_in.");
}

// ── Helpers ──────────────────────────────────────────────────────────────────

std::string MaterialBridgeNode::resolveMaterialIn() const {
    // 1) If `material_source` port is linked, pull from upstream's ParamSpec mirror.
    auto* animator = Animator::instance();
    if (animator) {
        auto& inputs = const_cast<MaterialBridgeNode*>(this)->getInputs();
        auto it = inputs.find("material_source");
        if (it != inputs.end()) {
            // Une matière d'abord, puis une image.
            for (const auto* output : animator->getSourcePorts(it->second))
                if (const auto made = offeredBy(*output, {"material_out", "texture_out", "texture", "current_texture"}); !made.empty()) return made;
        }
    }
    // 2) Fallback to the static ParamSpec.
    auto* p = mSpec.getParam("material_in");
    return (p ? p->stringVal : std::string());
}

void MaterialBridgeNode::takeSettings() {
    const auto wanted = resolveMaterialIn();
    auto& preload = Preload::instance();
    if (wanted.empty()) cover({});
    // Ce qui n'est pas une matière est le nom d'une image : elle est montrée par une matière faite ici.
    else if (Ogre::MaterialManager::getSingleton().getByName(wanted)) {
        if (preload.ready(wanted)) cover(wanted);
    } else if (preload.readyPicture(wanted)) cover(wrapped("MatBridge_", wanted, mSpec.getParam("lighting_mode")->stringVal));
}

const std::string* MaterialBridgeNode::lentOver(const AnimationNode& plan) {
    const auto* animator = Animator::instance();
    if (!animator) return nullptr;
    const std::string* own = nullptr;
    unsigned first = 0;
    // Le premier relié a trouvé la vraie ; les suivants ont trouvé celle qu'il prêtait.
    for (const auto* bridge : animator->nodesOf<MaterialBridgeNode>())
        if (const auto lent = bridge->mLent.find(plan.getName()); lent != bridge->mLent.end())
            if (const unsigned rank = bridge->getApplySeq(plan.getName()); !own || rank < first) {
                own = &lent->second;
                first = rank;
            }
    return own;
}

void MaterialBridgeNode::dress(AnimationNode& target, bool mine) {
    const auto& type = target.getTypeName();
    auto* material = type == "FullscreenOverlayNode" || type == "BillboardLayerNode" ? target.getParamSpec()->getParam("material") : nullptr;
    if (!material) {
        Covering::dress(target, mine);
        return;
    }
    auto lent = mLent.find(target.getName());
    // Un plan renommé retrouve la matière qu'on lui avait mise de côté sous son ancien nom.
    if (lent == mLent.end() && mine && !getCover().empty() && material->stringVal == getCover())
        for (auto old = mLent.begin(); old != mLent.end(); ++old)
            if (!Animator::instance()->getRegisteredNode(old->first)) {
                auto moved = mLent.extract(old);
                moved.key() = target.getName();
                lent = mLent.insert(std::move(moved)).position;
                break;
            }
    if (mine && !getCover().empty()) {
        // Une matière faite par un autre pont n'est pas celle du plan : elle disparaîtra avec lui.
        const bool passing = material->stringVal.rfind("MatBridge_", 0) == 0 || material->stringVal.find("/wrap/") != std::string::npos;
        if (lent == mLent.end()) mLent[target.getName()] = passing ? "BaseWhite" : material->stringVal;
        material->stringVal = getCover();
    } else if (lent != mLent.end()) {
        material->stringVal = lent->second;
        mLent.erase(lent);
    }
}

} // namespace bbfx
