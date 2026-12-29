#pragma once
#include "../../core/Language.h"
#include "CommandManager.h"
#include <OgreVector.h>
#include <string>

namespace Ogre { class SceneNode; }

namespace bbfx {

class AnimationNode;

/// Place d'un nœud telle que les poignées de la vue la règlent : les décalages d'un objet 3D,
/// les entrées `position.x/y/z` d'une lampe ou d'un nœud de particules.
struct Placement {
    Ogre::Vector3 pos{0, 0, 0};
    Ogre::Vector3 rot{0, 0, 0};      ///< degrés
    Ogre::Vector3 scale{1, 1, 1};
};

/// Ce que le nœud montre dans la scène, ou nullptr s'il n'y a pas de place.
Ogre::SceneNode* sceneNodeOf(AnimationNode* node);
/// Une lampe et des particules se déplacent seulement.
bool canTurnAndScale(const AnimationNode* node);
Placement placementOf(const AnimationNode& node);
void place(AnimationNode& node, const Placement& placement);

/// Déplacement fait avec les poignées, annulable.
class TransformNodeCommand : public Command {
public:
    TransformNodeCommand(std::string nodeName, const Placement& before, const Placement& after);

    void execute() override { apply(mAfter); }
    void undo() override { apply(mBefore); }
    std::string description() const override { return trWith("Transform {}", mNodeName); }

private:
    void apply(const Placement& placement);

    std::string mNodeName;
    Placement mBefore, mAfter;
};

} // namespace bbfx
