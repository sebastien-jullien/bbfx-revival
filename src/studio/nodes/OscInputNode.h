#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <chrono>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

class OscReceiver;
struct OscMessage;

/// N4 — file des presets demandés via OSC (`/bbfx/preset/load/<name>`). Drainée
/// par la boucle principale du Studio (qui appelle dbg.preset). Avant, le handler
/// OSC ne faisait que pulser un trigger sans charger le preset nommé.
extern std::vector<std::string> gPendingOscPresetLoads;

/// DAG node that receives OSC messages and exposes float values as output ports.
/// Listens on a configurable UDP port (shared with the other nodes set to the same port),
/// filters by address pattern.
class OscInputNode : public AnimationNode {
public:
    explicit OscInputNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "OscInputNode"; }

private:
    ParamSpec mSpec;
    /// Exécute une commande /bbfx/…, même si plusieurs nœuds l'ont reçue.
    void runCommand(OscMessage& msg);

    std::shared_ptr<OscReceiver> mReceiver;
    int mCurrentPort = 0;
    std::chrono::steady_clock::time_point mNextTry;     // un autre programme tient le port
};

} // namespace bbfx
