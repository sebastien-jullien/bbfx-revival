#include "TransformCommands.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../nodes/LightNode.h"
#include "../nodes/ParticleNode.h"
#include "../nodes/SceneObjectNode.h"

namespace bbfx {

namespace {

constexpr const char* kPosition[] = {"position.x", "position.y", "position.z"};

} // namespace

Ogre::SceneNode* sceneNodeOf(AnimationNode* node) {
    if (auto* object = dynamic_cast<SceneObjectNode*>(node)) return object->getSceneNode();
    if (auto* light = dynamic_cast<LightNode*>(node)) return light->getSceneNode();
    if (auto* particles = dynamic_cast<ParticleNode*>(node)) return particles->getSceneNode();
    return nullptr;
}

bool canTurnAndScale(const AnimationNode* node) { return dynamic_cast<const SceneObjectNode*>(node) != nullptr; }

Placement placementOf(const AnimationNode& node) {
    if (const auto* object = dynamic_cast<const SceneObjectNode*>(&node))
        return {object->getOffsetPos(), object->getOffsetRot(), object->getOffsetScale()};
    Placement found;
    const auto& inputs = node.getInputs();
    for (int axis = 0; axis < 3; ++axis)
        if (const auto it = inputs.find(kPosition[axis]); it != inputs.end()) found.pos[axis] = it->second->getValue();
    return found;
}

void place(AnimationNode& node, const Placement& placement) {
    if (auto* object = dynamic_cast<SceneObjectNode*>(&node)) {
        object->setOffsetPos(placement.pos);
        object->setOffsetRot(placement.rot);
        object->setOffsetScale(placement.scale);
        return;
    }
    auto& inputs = node.getInputs();
    for (int axis = 0; axis < 3; ++axis)
        if (const auto it = inputs.find(kPosition[axis]); it != inputs.end()) it->second->setValue(placement.pos[axis]);
}

TransformNodeCommand::TransformNodeCommand(std::string nodeName, const Placement& before, const Placement& after)
    : mNodeName(std::move(nodeName)), mBefore(before), mAfter(after) {}

void TransformNodeCommand::apply(const Placement& placement) {
    auto* animator = Animator::instance();
    if (auto* node = animator ? animator->getRegisteredNode(mNodeName) : nullptr) place(*node, placement);
}

} // namespace bbfx
