#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <array>
#include <chrono>
#include <string>

namespace bbfx {

/// Envoie ses valeurs par OSC : une fois au départ, puis à chaque changement de valeur ou de
/// destination, et à la demande sur l'entrée `send`.
class OscOutputNode : public AnimationNode {
public:
    explicit OscOutputNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "OscOutputNode"; }

private:
    ParamSpec mSpec;
    std::array<float, 8> mSent{};
    std::string mSentTo;                // destination du dernier envoi ; vide : rien d'envoyé
    bool mSendDown = false;
    std::chrono::steady_clock::time_point mNextSend;
};

} // namespace bbfx
