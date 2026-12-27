#pragma once

#include "CommandManager.h"
#include "../nodes/SceneObjectNode.h"
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>
#include <sol/forward.hpp>

namespace bbfx {

class Animator;

/// Generate a readable name for a SceneObjectNode from a mesh filename.
/// Pattern: "Ogre", "Ogre.001", "Ogre.002" (auto-incremented suffix on duplicates).
std::string generateSceneObjectName(const std::string& meshFile, Animator* animator);

/// Attache un objet à un autre (nom vide : le détache). Il ne bouge pas à l'image ; l'annulation rend ses valeurs.
class ReparentNodeCommand : public Command {
public:
    ReparentNodeCommand(const std::string& childName, const std::string& newParentName);
    /// Vrai si l'objet `child` peut être porté par `parent` (vide : toujours).
    static bool isPossible(const std::string& child, const std::string& parent);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mChildName, mNewParent;
    std::optional<SceneObjectNode::Hold> mBefore;
};

} // namespace bbfx
