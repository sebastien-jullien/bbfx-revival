#pragma once

#include "../../core/NodeSettings.h"
#include "SceneObjectNode.h"
#include "../../core/Animator.h"

#include <optional>

namespace bbfx {

/// Où se trouve un nœud dans son décor : l'objet 3D tel qu'il est affiché, sinon ses entrées de position.
inline std::optional<Ogre::Vector3> placeOf(const AnimationNode& node) {
    if (const auto* object = dynamic_cast<const SceneObjectNode*>(&node))
        return object->getSceneNode() ? std::optional(object->getSceneNode()->_getDerivedPosition()) : std::nullopt;
    const auto& in = node.getInputs();
    if (!in.count("position.x") || !in.count("position.y") || !in.count("position.z")) return std::nullopt;
    return placeAt(node, "position");
}

/// Endroit du premier nœud relié à cette entrée.
inline std::optional<Ogre::Vector3> linkedPlace(const AnimationNode& node, const char* port) {
    auto* animator = Animator::instance();
    if (!animator) return std::nullopt;
    for (const auto* source : animator->getSourceNodes(node.getInputs().at(port)))
        if (source)
            if (const auto place = placeOf(*source)) return place;
    return std::nullopt;
}

} // namespace bbfx
