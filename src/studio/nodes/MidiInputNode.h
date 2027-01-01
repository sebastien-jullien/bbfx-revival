#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include "../../midi/MidiMessage.h"
#include <chrono>
#include <deque>
#include <vector>

namespace bbfx {

/// DAG node that receives MIDI messages and exposes them as output ports.
/// CC values → normalized 0.0-1.0 float outputs
/// Notes → gate/velocity/note outputs + configurable triggers
/// Pitch bend → -1.0 to 1.0
class MidiInputNode : public AnimationNode {
public:
    explicit MidiInputNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "MidiInputNode"; }

private:
    void receive(const MidiMessage& msg);
    /// Horloge et transport. Ces messages n'ont pas de canal.
    void receiveSystem(const MidiMessage& msg);
    void setTriggers(int note, float value);
    /// Après une absence (nœud éteint, scène endormie, export) : relâche ce qui n'est plus tenu, relit les boutons.
    void catchUp(int channel);

    ParamSpec mSpec;
    std::vector<MidiMessage> mLater;    // relâchements d'une note jouée à la même image
    unsigned long mSeen = 0;            // dernière image calculée ; 0 : aucune
    unsigned mSilences = 0;

    // Horloge reçue : 24 tops par battement
    std::deque<double> mClocks;         // derniers tops, sur l'horloge de l'appareil
    int mClockCount = 0;
    int mClockDevice = -1;
    std::chrono::steady_clock::time_point mLastClock;
};

} // namespace bbfx
