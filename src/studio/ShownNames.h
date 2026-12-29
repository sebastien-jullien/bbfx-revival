#pragma once

#include "../core/Animator.h"
#include "../core/Language.h"
#include <string>

namespace bbfx {

/// Nom affiché d'une entrée, d'une sortie ou d'un réglage de ce nœud.
inline std::string shownPort(const std::string& node, const std::string& port) {
    const auto* animator = Animator::instance();
    const auto* found = animator ? animator->getRegisteredNode(node) : nullptr;
    return Language::instance().portName(found ? found->getTypeName() : std::string{}, port);
}

} // namespace bbfx
