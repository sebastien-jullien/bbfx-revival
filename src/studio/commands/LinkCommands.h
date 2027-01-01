#pragma once

#include "CommandManager.h"
#include "../../core/PortRef.h"
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

class CreateLinkCommand : public Command {
public:
    CreateLinkCommand(const std::string& fromNode, const std::string& fromPort,
                      const std::string& toNode, const std::string& toPort);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mFromNode, mFromPort, mToNode, mToPort;
    // Auto entity→entity link (created automatically when linking data ports
    // between a SceneObjectNode and a node with entity input)
    std::string mAutoEntityFrom, mAutoEntityTo;
    bool mAutoEntityCreated = false;
    std::vector<PortRef> mReplaced;     // liens que celui-ci a remplacés
    std::optional<float> mHeld;         // valeur de l'entrée avant le lien
    bool mAlready = false;              // le lien existait : l'annulation le laisse
};

class DeleteLinkCommand : public Command {
public:
    DeleteLinkCommand(const std::string& fromNode, const std::string& fromPort,
                      const std::string& toNode, const std::string& toPort);
    void execute() override;
    void undo() override;
    std::string description() const override;
private:
    std::string mFromNode, mFromPort, mToNode, mToPort;
    std::vector<std::string> mOver;     // ce qui habillait l'objet par-dessus : repasse devant à l'annulation
};

/// Range les effets reliés à cet objet : le dernier relié l'emporte à l'image. S'annule d'un coup.
void orderEffects(const std::string& object, const std::vector<std::string>& wanted);

} // namespace bbfx
