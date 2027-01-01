#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include "../../midi/MidiClockGenerator.h"

#include <cstdint>
#include <optional>

namespace bbfx {

/// DAG node that sends MIDI messages based on input port values.
/// When send_note transitions 0→1, sends note-on; 1→0 sends note-off.
/// When send_cc transitions 0→1, sends CC message.
///
/// Mode: "note_cc" (default) or "clock_master" (v3.4 Lot L).
/// In clock_master mode: generates MIDI Timing Clock (24 PPQN) at the tempo of the `bpm` input.
class MidiOutputNode : public AnimationNode {
public:
    explicit MidiOutputNode(const std::string& name);
    ~MidiOutputNode() override { hush(); }
    /// Éteint, le nœud relâche la note qu'il tient et arrête son horloge.
    void setEnabled(bool en) override;
    void update() override;
    std::string getTypeName() const override { return "MidiOutputNode"; }

    bool isClockRunning() const { return mClock.isRunning(); }
    float getClockBpm() const { return mClock.getBpm(); }

private:
    int chooseOutput();
    void releaseNote();
    void putOut();
    void hush();

    ParamSpec mSpec;
    struct Held { int device; uint8_t channel, note; };
    int mDevice = -1;
    std::optional<Held> mHeld;          // la note tenue, là où elle a été jouée
    float mLastSendNote = 0.0f;
    float mLastSendCC = 0.0f;
    std::optional<Held> mLed;           // le voyant allumé
    float mLastLedVel = -1.0f;

    MidiClockGenerator mClock;
};

} // namespace bbfx
