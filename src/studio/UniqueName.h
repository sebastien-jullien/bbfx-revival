#pragma once

#include <string>

namespace bbfx {

/// Nom jamais donné deux fois, pour les objets OGRE créés par le Studio.
inline std::string uniqueName(const std::string& prefix) {
    static int sCounter = 0;
    return prefix + "_" + std::to_string(++sCounter);
}

} // namespace bbfx
