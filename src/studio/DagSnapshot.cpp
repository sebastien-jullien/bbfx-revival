#include "DagSnapshot.h"
#include "../core/Animator.h"
#include "../core/AnimationNode.h"
#include "../core/AnimationPort.h"
#include "../core/PrimitiveNodes.h"

#include <functional>

namespace bbfx {

void DagSnapshot::capture(Animator& animator) {
    PortValues all;
    for (const auto& name : animator.getRegisteredNodeNames())
        if (const auto* node = animator.getRegisteredNode(name))
            for (const auto& [port, input] : node->getInputs()) all[{name, port}] = input->getValue();
    setData(std::move(all));
}

/// Le tempo appartient au spectacle, pas à la scène : l'horloge n'est jamais dans un instantané.
void DagSnapshot::setData(PortValues data) {
    mData = std::move(data);
    if (const auto* time = RootTimeNode::instance())
        std::erase_if(mData, [&](const auto& one) { return one.first.node == time->getName(); });
}

void DagSnapshot::apply(const DagSnapshot& a, const DagSnapshot& b, float t,
                         Animator&,
                         std::function<bool(const std::string&, const std::string&)> isAutomated) {
    // Collect all keys from both snapshots
    PortValues result;

    for (auto& [key, valA] : a.mData) {
        auto itB = b.mData.find(key);
        if (itB != b.mData.end()) {
            // Key in both: lerp
            result[key] = valA == itB->second ? valA : isChoice(key) ? (t < 0.5f ? valA : itB->second) : valA * (1.0f - t) + itB->second * t;
        } else {
            // Key only in A: keep A's value (no snap to 0)
            result[key] = valA;
        }
    }

    for (auto& [key, valB] : b.mData) {
        if (a.mData.find(key) == a.mData.end()) {
            // Key only in B: keep B's value (no snap from 0)
            result[key] = valB;
        }
    }

    // Les ports automatisés gardent la valeur de leur piste.
    if (isAutomated) std::erase_if(result, [&](const auto& v) { return isAutomated(v.first.node, v.first.port); });
    applyValues(result);
}

} // namespace bbfx
