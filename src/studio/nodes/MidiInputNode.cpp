#include "MidiInputNode.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../midi/MidiMessage.h"
#include "../../core/AnimationPort.h"
#include "../../core/Animator.h"
#include <algorithm>
#include <utility>

namespace bbfx {

MidiInputNode::MidiInputNode(const std::string& name) : AnimationNode(name) {
    // Generic outputs
    addOutput(new AnimationPort("note", 0.0f));
    addOutput(new AnimationPort("velocity", 0.0f));
    addOutput(new AnimationPort("gate", 0.0f));
    addOutput(new AnimationPort("cc_number", 0.0f));
    addOutput(new AnimationPort("cc_value", 0.0f));
    addOutput(new AnimationPort("pitch_bend", 0.0f));
    addOutput(new AnimationPort("aftertouch", 0.0f));
    addOutput(new AnimationPort("program", 0.0f));
    addOutput(new AnimationPort("bank_msb", 0.0f));
    addOutput(new AnimationPort("bank_lsb", 0.0f));

    // MIDI clock outputs (v3.3)
    addOutput(new AnimationPort("clock_bpm", 0.0f));   // estimated BPM from MIDI clock
    addOutput(new AnimationPort("clock_pulse", 0.0f));  // 1.0 on each clock tick (24ppqn)
    addOutput(new AnimationPort("clock_beat", 0.0f));   // 1.0 on each beat (every 24 clocks)
    addOutput(new AnimationPort("transport", 0.0f));    // 1.0=playing, 0.0=stopped

    // 8 configurable CC outputs
    for (int i = 1; i <= 8; ++i) {
        addOutput(new AnimationPort("cc" + std::to_string(i), 0.0f));
    }

    // 4 configurable note triggers
    for (int i = 1; i <= 4; ++i) {
        addOutput(new AnimationPort("trig" + std::to_string(i), 0.0f));
    }

    // Input port for dt (required by DAG)
    addInput(new AnimationPort("dt", 0.016f));

    // ParamSpec
    {
        ParamDef d;
        d.name = "channel"; d.type = ParamType::INT;
        d.intVal = 0; d.minVal = 0; d.maxVal = 16; // 0 = omni
        d.label = "Channel (0=omni)";
        mSpec.addParam(d);
    }

    // CC assignments (cc1_number through cc8_number)
    for (int i = 1; i <= 8; ++i) {
        ParamDef d;
        d.name = "cc" + std::to_string(i) + "_number";
        d.type = ParamType::INT;
        d.intVal = -1; d.minVal = -1; d.maxVal = 127;
        d.label = "CC" + std::to_string(i) + " Number (-1=off)";
        mSpec.addParam(d);
    }

    // CC mode: absolute (0) or relative/encoder (1)
    {
        ParamDef d;
        d.name = "cc_mode"; d.type = ParamType::INT;
        d.intVal = 0; d.minVal = 0; d.maxVal = 1;
        d.label = "CC Mode (0=abs, 1=relative)";
        mSpec.addParam(d);
    }

    // Note trigger assignments
    for (int i = 1; i <= 4; ++i) {
        ParamDef d;
        d.name = "trig" + std::to_string(i) + "_note";
        d.type = ParamType::INT;
        d.intVal = -1; d.minVal = -1; d.maxVal = 127;
        d.label = "Trig" + std::to_string(i) + " Note (-1=any)";
        mSpec.addParam(d);
    }

    setParamSpec(&mSpec);
}

void MidiInputNode::update() {
    const auto* midi = MidiDeviceManager::instance();
    if (!midi) return;
    auto& outs = getOutputs();
    outs["clock_pulse"]->setValue(0.0f);
    outs["clock_beat"]->setValue(0.0f);

    const int channel = mSpec.getParam("channel")->intVal;
    const unsigned long frame = Animator::instance()->getFrame();
    const bool missed = std::exchange(mSilences, midi->getSilences()) != midi->getSilences();
    if (const auto before = std::exchange(mSeen, frame); before && (missed || frame > before + 1)) catchUp(channel);

    auto now = std::exchange(mLater, {});
    for (const auto& msg : midi->messages()) {
        if (msg.channel() == 0) receiveSystem(msg);
        else if (channel == 0 || msg.channel() == channel) now.push_back(msg);
    }
    // Jouée et relâchée dans la même image, une note dure cette image : son relâchement attend la suivante.
    std::vector<std::pair<int, int>> struck;
    for (const auto& msg : now) {
        const std::pair<int, int> key{msg.channel(), msg.data1};
        if (msg.isNoteOn()) {
            struck.push_back(key);
            std::erase_if(mLater, [&key](const MidiMessage& later) { return later.channel() == key.first && later.data1 == key.second; });
        } else if (msg.isNoteOff() && std::ranges::find(struck, key) != struck.end()) {
            mLater.push_back(msg);
            continue;
        }
        receive(msg);
    }
}

void MidiInputNode::catchUp(int channel) {
    const auto& midi = *MidiDeviceManager::instance();
    auto& outs = getOutputs();
    mLater.clear();
    // Seulement relâcher : revenir ne frappe aucune note.
    const auto held = [&](int note) { return midi.getNoteVelocity(channel, note) > 0.0f; };
    const int last = static_cast<int>(outs["note"]->getValue());
    if (!held(last)) {
        outs["gate"]->setValue(0.0f);
        outs["velocity"]->setValue(0.0f);
    }
    for (int i = 1; i <= 4; ++i) {
        const std::string trigger = "trig" + std::to_string(i);
        const int wanted = mSpec.getParam(trigger + "_note")->intVal;
        if (!held(wanted == -1 ? last : wanted)) outs[trigger]->setValue(0.0f);
    }
    outs["transport"]->setValue(midi.isPlaying() ? 1.0f : 0.0f);
    if (mSpec.getParam("cc_mode")->intVal == 1) return;         // un bouton sans fin n'a pas de place à relire
    outs["cc_value"]->setValue(midi.getLastCCValue(channel, static_cast<int>(outs["cc_number"]->getValue())));
    for (int i = 1; i <= 8; ++i) {
        const std::string output = "cc" + std::to_string(i);
        if (const int number = mSpec.getParam(output + "_number")->intVal; number >= 0) outs[output]->setValue(midi.getLastCCValue(channel, number));
    }
}

void MidiInputNode::setTriggers(int note, float value) {
    for (int i = 1; i <= 4; ++i) {
        const std::string trigger = "trig" + std::to_string(i);
        const int wanted = mSpec.getParam(trigger + "_note")->intVal;
        if (wanted == -1 || wanted == note) getOutputs()[trigger]->setValue(value);
    }
}

void MidiInputNode::receive(const MidiMessage& msg) {
    auto& outs = getOutputs();
    const float value = msg.data2 / 127.0f;
    if (msg.isNoteOn()) {
        outs["note"]->setValue(msg.data1);
        outs["velocity"]->setValue(value);
        outs["gate"]->setValue(1.0f);
        setTriggers(msg.data1, 1.0f);
    } else if (msg.isNoteOff()) {
        outs["gate"]->setValue(0.0f);
        outs["velocity"]->setValue(0.0f);
        setTriggers(msg.data1, 0.0f);
    } else if (msg.type() == MidiMessage::ControlChange) {
        const bool relative = mSpec.getParam("cc_mode")->intVal == 1;
        // Bouton sans fin : 1 à 63 monte, 64 à 127 descend.
        const float step = msg.data2 < 64 ? value : (msg.data2 - 128) / 127.0f;
        const auto write = [&](AnimationPort* port) {
            port->setValue(relative ? std::clamp(port->getValue() + step, 0.0f, 1.0f) : value);
        };
        outs["cc_number"]->setValue(msg.data1);
        write(outs["cc_value"]);
        for (int i = 1; i <= 8; ++i) {
            const std::string output = "cc" + std::to_string(i);
            if (mSpec.getParam(output + "_number")->intVal == msg.data1) write(outs[output]);
        }
        if (msg.data1 == 0) outs["bank_msb"]->setValue(msg.data2);
        if (msg.data1 == 32) outs["bank_lsb"]->setValue(msg.data2);
    } else if (msg.type() == MidiMessage::PitchBend) {
        const int bend = (msg.data2 << 7) | msg.data1;      // 0 à 16383, repos à 8192
        outs["pitch_bend"]->setValue((bend - 8192) / 8192.0f);
    } else if (msg.type() == MidiMessage::ChannelAftertouch) {
        outs["aftertouch"]->setValue(msg.data1 / 127.0f);
    } else if (msg.type() == MidiMessage::ProgramChange) {
        outs["program"]->setValue(msg.data1);
    }
}

void MidiInputNode::receiveSystem(const MidiMessage& msg) {
    auto& outs = getOutputs();
    if (msg.type() == MidiMessage::Start || msg.type() == MidiMessage::Continue) {
        if (msg.type() == MidiMessage::Start) mClockCount = 0;
        outs["transport"]->setValue(1.0f);
        return;
    }
    if (msg.type() == MidiMessage::Stop) {
        outs["transport"]->setValue(0.0f);
        return;
    }
    if (msg.type() != MidiMessage::Clock) return;

    // Une seule horloge à la fois : celle d'un autre appareil prend la suite quand la première se tait.
    const auto now = std::chrono::steady_clock::now();
    if (msg.deviceId != mClockDevice) {
        if (!mClocks.empty() && now - mLastClock < std::chrono::seconds(1)) return;
        mClocks.clear();
        mClockDevice = msg.deviceId;
    }
    mLastClock = now;

    outs["clock_pulse"]->setValue(1.0f);
    if (mClockCount == 0) outs["clock_beat"]->setValue(1.0f);
    mClockCount = (mClockCount + 1) % 24;

    // Tempo moyen des deux derniers battements : les heures d'arrivée sont à une milliseconde près.
    constexpr size_t kWindow = 48, kEnough = 12;
    if (!mClocks.empty() && (msg.timestamp < mClocks.back() || msg.timestamp - mClocks.back() > 0.25)) mClocks.clear();     // arrêtée, ou rebranchée
    mClocks.push_back(msg.timestamp);
    if (mClocks.size() > kWindow + 1) mClocks.pop_front();
    const double elapsed = mClocks.back() - mClocks.front();
    if (mClocks.size() > kEnough && elapsed > 0.0)
        outs["clock_bpm"]->setValue(static_cast<float>(60.0 / 24.0 * (mClocks.size() - 1) / elapsed));
}

} // namespace bbfx
