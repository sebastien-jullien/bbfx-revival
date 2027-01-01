#include "MidiOutputNode.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../midi/MidiMessage.h"
#include "../../core/AnimationPort.h"
#include "../../core/PrimitiveNodes.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <iostream>

namespace bbfx {

/// Une valeur MIDI, de 0 à 127 : au-delà, elle reste au bout au lieu de repartir de zéro.
static uint8_t seven(float value) { return std::isfinite(value) ? static_cast<uint8_t>(std::clamp(value, 0.0f, 127.0f)) : uint8_t{0}; }

MidiOutputNode::MidiOutputNode(const std::string& name) : AnimationNode(name) {
    addInput(new AnimationPort("note", 60.0f));
    addInput(new AnimationPort("velocity", 100.0f));
    addInput(new AnimationPort("cc_number", 0.0f));
    addInput(new AnimationPort("cc_value", 0.0f));
    addInput(new AnimationPort("send_note", 0.0f));  // trigger: 0→1 = note-on
    addInput(new AnimationPort("send_cc", 0.0f));     // trigger: 0→1 = send CC
    addInput(new AnimationPort("led_note", -1.0f));  // LED feedback: note number (-1=off)
    addInput(new AnimationPort("led_velocity", 0.0f)); // LED feedback: velocity (0=off, color)
    addInput(new AnimationPort("dt", 0.016f));
    addInput(new AnimationPort("bpm", 120.0f)); // BPM for clock master mode

    {
        ParamDef d;
        d.name = "channel"; d.type = ParamType::INT;
        d.intVal = 1; d.minVal = 1; d.maxVal = 16;
        d.label = "Channel";
        mSpec.addParam(d);
    }
    {
        // mode: 0 = note_cc (default), 1 = clock_master
        ParamDef d;
        d.name = "mode"; d.type = ParamType::INT;
        d.intVal = 0; d.minVal = 0; d.maxVal = 1;
        d.label = "Mode (0=Note/CC, 1=Clock Master)";
        mSpec.addParam(d);
    }
    {
        // N5 — sélection du device de sortie (avant : toujours device 0 codé en dur).
        ParamDef d;
        d.name = "output_device"; d.type = ParamType::INT;
        d.intVal = 0; d.minVal = 0; d.maxVal = 15;
        d.label = "Output Device";
        d.tooltip = "Its number, when Device says By number";
        mSpec.addParam(d);
    }
    {
        // Un numéro change quand on branche un autre appareil ; un nom, non.
        ParamDef d;
        d.name = "device"; d.type = ParamType::ENUM;
        d.stringVal = "by_number"; d.choices = {"by_number"};
        d.label = "Device";
        d.tooltip = "The MIDI output, by its name: it is found again wherever it is plugged";
        d.open = true;
        mSpec.addParam(d);
    }

    setParamSpec(&mSpec);
}

/// La sortie choisie ; -1 si son appareil n'est pas là.
int MidiOutputNode::chooseOutput() {
    const auto* devices = MidiDeviceManager::instance();
    auto* chosen = mSpec.getParam("device");
    std::vector<std::string> choices{"by_number"};
    for (const auto& name : devices->getOutputDeviceNames()) choices.push_back(name);
    if (std::ranges::find(choices, chosen->stringVal) == choices.end()) choices.push_back(chosen->stringVal);
    chosen->choices = std::move(choices);
    return chosen->stringVal == "by_number" ? mSpec.getParam("output_device")->intVal : devices->getOutputDeviceId(chosen->stringVal);
}

void MidiOutputNode::releaseNote() {
    if (!mHeld) return;
    if (auto* devices = MidiDeviceManager::instance()) devices->sendMessage(mHeld->device, MidiMessage::NoteOff | mHeld->channel, mHeld->note, 0);
    mHeld.reset();
}

void MidiOutputNode::putOut() {
    if (!mLed) return;
    if (auto* devices = MidiDeviceManager::instance()) devices->sendMessage(mLed->device, MidiMessage::NoteOn | mLed->channel, mLed->note, 0);
    mLed.reset();
}

void MidiOutputNode::hush() {
    releaseNote();
    putOut();
    mClock.stop();
    mLastSendNote = mLastSendCC = 0.0f;
}

void MidiOutputNode::setEnabled(bool en) {
    if (!en) hush();
    AnimationNode::setEnabled(en);
}

void MidiOutputNode::update() {
    auto* mgr = MidiDeviceManager::instance();
    if (!mgr) return;
    // Un export ou une partie rejouée à pas fixe ne joue pas les instruments de la salle.
    if (const auto* time = RootTimeNode::instance(); time && time->getFixedStep() > 0.0f) return hush();

    auto& ins = getInputs();

    const int device = chooseOutput();
    if (device != std::exchange(mDevice, device)) hush();       // l'ancienne sortie se tait avant de la quitter
    mClock.setOutput(device);
    if (mSpec.getParam("mode")->intVal == 1) {
        releaseNote();
        putOut();
        const float bpm = std::clamp(ins["bpm"]->getValue(), 20.0f, 300.0f);
        if (!mClock.isRunning()) mClock.start(bpm);
        else if (bpm != mClock.getBpm()) mClock.setBpm(bpm);
        mClock.update();
        return;
    }
    mClock.stop();

    int channel = 1;
    auto* chanParam = mSpec.getParam("channel");
    if (chanParam) channel = chanParam->intVal;
    uint8_t chanByte = static_cast<uint8_t>((channel - 1) & 0x0F);

    float sendNote = ins["send_note"]->getValue();
    float sendCC = ins["send_cc"]->getValue();

    // Note on/off detection
    if (sendNote > 0.5f && mLastSendNote <= 0.5f) {
        // Transition 0→1: send note-on
        uint8_t note = seven(ins["note"]->getValue());
        uint8_t vel = seven(ins["velocity"]->getValue());
        releaseNote();
        mgr->sendMessage(device, MidiMessage::NoteOn | chanByte, note, vel);
        mHeld = {device, chanByte, note};
    }
    else if (sendNote <= 0.5f && mLastSendNote > 0.5f) {
        releaseNote();      // celle qui a été jouée, même si l'entrée en demande une autre
    }
    mLastSendNote = sendNote;

    // CC send
    if (sendCC > 0.5f && mLastSendCC <= 0.5f) {
        uint8_t ccNum = seven(ins["cc_number"]->getValue());
        uint8_t ccVal = seven(ins["cc_value"]->getValue() * 127.0f);
        mgr->sendMessage(device, MidiMessage::ControlChange | chanByte, ccNum, ccVal);
    }
    mLastSendCC = sendCC;

    // Voyants d'un contrôleur (Launchpad, APC…) : un seul à la fois, éteint avant le suivant.
    const float ledNote = ins["led_note"]->getValue(), ledVel = ins["led_velocity"]->getValue();
    const uint8_t led = seven(ledNote);
    if (mLed && (ledNote < 0.0f || mLed->note != led || mLed->channel != chanByte)) putOut();
    if (ledNote >= 0.0f && (!mLed || ledVel != mLastLedVel)) {
        mgr->sendMessage(device, MidiMessage::NoteOn | chanByte, led, seven(ledVel));
        mLed = {device, chanByte, led};
        mLastLedVel = ledVel;
    }
}

} // namespace bbfx
