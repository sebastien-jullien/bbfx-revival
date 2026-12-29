#include "SceneCommands.h"
#include "../../core/Language.h"
#include "NodeCommands.h"
#include "../project/NodeState.h"
#include "../../core/Animator.h"
#include "../NodeTypeRegistry.h"
#include "../nodes/SceneObjectNode.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <sol/sol.hpp>

namespace bbfx {

// ─── SceneObjectNamer ────────────────────────────────────────────────────────

static std::string meshToBaseName(const std::string& meshFile) {
    // Known mapping table
    static const std::map<std::string, std::string> kMapping = {
        {"ogrehead.mesh",       "Ogre"},
        {"geosphere4500.mesh",  "Geosphere"},
        {"geosphere8000.mesh",  "Geosphere"},
        {"torus.mesh",          "Torus"},
        {"cylinder.mesh",       "Cylinder"},
        {"cone.mesh",           "Cone"},
        {"plane_1m.mesh",       "Plane"},
        {"ninja.mesh",          "Ninja"},
        {"torusknot.mesh",      "TorusKnot"},
        {"cube_1m.mesh",        "Cube"},
    };

    auto it = kMapping.find(meshFile);
    if (it != kMapping.end()) return it->second;

    // Fallback: extract filename without extension, capitalize first letter
    std::string base = meshFile;
    auto dotPos = base.rfind('.');
    if (dotPos != std::string::npos) base = base.substr(0, dotPos);
    // Remove trailing digits
    while (!base.empty() && std::isdigit(static_cast<unsigned char>(base.back())))
        base.pop_back();
    // Remove trailing underscore
    while (!base.empty() && base.back() == '_')
        base.pop_back();
    if (base.empty()) base = "Object";
    // Capitalize first letter
    base[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(base[0])));
    return base;
}

std::string generateSceneObjectName(const std::string& meshFile, Animator* animator) {
    std::string baseName = meshToBaseName(meshFile);

    if (!animator) return baseName;

    // Check if base name is available
    if (!animator->getRegisteredNode(baseName)) return baseName;

    // Find first available suffix .001, .002, ...
    for (int i = 1; i < 1000; ++i) {
        std::ostringstream oss;
        oss << baseName << "." << std::setw(3) << std::setfill('0') << i;
        std::string candidate = oss.str();
        if (!animator->getRegisteredNode(candidate)) return candidate;
    }

    // Extreme fallback
    static int sFallbackCounter = 0;
    return baseName + "_" + std::to_string(++sFallbackCounter);
}

// ─── ReparentNodeCommand ─────────────────────────────────────────────────────

ReparentNodeCommand::ReparentNodeCommand(const std::string& childName, const std::string& newParentName)
    : mChildName(childName), mNewParent(newParentName) {}

static SceneObjectNode* objectNamed(const std::string& name) {
    auto* animator = Animator::instance();
    return animator ? dynamic_cast<SceneObjectNode*>(animator->getRegisteredNode(name)) : nullptr;
}

bool ReparentNodeCommand::isPossible(const std::string& child, const std::string& parent) {
    const auto* object = objectNamed(child);
    const auto* carrier = objectNamed(parent);
    return object && (parent.empty() || (carrier && object->canHangFrom(*carrier)));
}

void ReparentNodeCommand::execute() {
    mBefore.reset();
    if (!isPossible(mChildName, mNewParent)) {
        std::cerr << "[Reparent] '" << mChildName << "' cannot be carried by '" << mNewParent << "'" << std::endl;
        return;
    }
    auto* child = objectNamed(mChildName);
    mBefore = child->getHold();
    child->attachTo(mNewParent);
}

void ReparentNodeCommand::undo() {
    if (auto* child = mBefore ? objectNamed(mChildName) : nullptr) child->setHold(*mBefore);
}

std::string ReparentNodeCommand::description() const {
    if (mNewParent.empty())
        return trWith("Unparent {}", mChildName);
    return trWith("Reparent {} under {}", mChildName, mNewParent);
}

} // namespace bbfx
