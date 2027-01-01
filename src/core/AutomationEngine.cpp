#include "AutomationEngine.h"
#include "AutomationData.h"
#include "Animator.h"
#include "AnimationNode.h"
#include "AnimationPort.h"

namespace bbfx {

AutomationEngine::AutomationEngine(AutomationData* data)
    : mData(data) {}

void AutomationEngine::evaluate(float currentBeat, Animator* animator, bool onlyChanges) {
    if (!mEnabled || !mData || !animator) return;

    // De deux pistes sur la même entrée, la dernière l'emporte.
    std::map<std::pair<std::string, std::string>, float> given;
    for (const auto& lane : mData->lanes)
        if (!lane.muted && !lane.nodeName.empty() && !lane.portName.empty() && !lane.keyframes.empty())
            given[{lane.nodeName, lane.portName}] = mData->evaluate(lane, currentBeat);

    for (const auto& [target, value] : given) {
        const auto before = mGiven.find(target);
        if (onlyChanges && (!mStarted || (before != mGiven.end() && before->second == value))) continue;
        // Un nœud éteint reçoit aussi ses valeurs : rallumé par une piste, il se montre tout de suite à sa place.
        const auto* node = animator->getRegisteredNode(target.first);
        if (!node) continue;
        if (const auto it = node->getInputs().find(target.second); it != node->getInputs().end()) it->second->setValue(value);
    }
    mGiven = std::move(given);
    mStarted = true;
}

} // namespace bbfx
