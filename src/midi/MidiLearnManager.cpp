#include "MidiLearnManager.h"

#include "MidiDeviceManager.h"
#include "../core/Animator.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <utility>

#include <nlohmann/json.hpp>

namespace bbfx {

bool MidiBinding::matches(const MidiMessage& message) const {
    const bool sameType = midiType == "cc" ? message.type() == MidiMessage::ControlChange
                                           : message.isNoteOn() || message.isNoteOff();
    return sameType && number == message.data1 && (channel == 0 || channel == message.channel())
        && (deviceId < 0 || deviceId == message.deviceId);
}

MidiLearnManager& MidiLearnManager::instance() {
    static MidiLearnManager s;
    return s;
}

// ── Apprentissage ───────────────────────────────────────────────────────────

unsigned MidiLearnManager::startLearn(const MidiLearnTarget& target, Captured captured) {
    mLearning = true;
    mLearnTarget = target;
    mCaptured = std::move(captured);
    std::cout << "[MidiLearn] Waiting for MIDI input (target: " << target.type << ")" << std::endl;
    return ++mLearnNumber;
}

void MidiLearnManager::cancelLearn() {
    if (mLearning) std::cout << "[MidiLearn] Cancelled" << std::endl;
    mLearning = false;
    mCaptured = nullptr;
}

bool MidiLearnManager::capture(const MidiMessage& message) {
    const bool control = message.type() == MidiMessage::ControlChange;
    if (!control && !message.isNoteOn()) return false;
    mLearning = false;
    std::cout << "[MidiLearn] " << (control ? "CC#" : "Note ") << static_cast<int>(message.data1) << " ch"
              << message.channel() << " → " << mLearnTarget.type << std::endl;
    if (auto captured = std::exchange(mCaptured, nullptr)) {
        captured(message);
        return true;
    }
    MidiBinding binding;
    binding.deviceId = message.deviceId;
    binding.channel = message.channel();
    binding.midiType = control ? "cc" : "note";
    binding.number = message.data1;
    binding.target = mLearnTarget;
    if (const auto* before = find(mLearnTarget)) {
        binding.min = before->min;
        binding.max = before->max;
    } else if (auto* animator = Animator::instance(); animator && mLearnTarget.type == "port") {
        // Le bouton parcourt la plage de l'entrée : un tour complet pour une rotation.
        if (auto* node = animator->getRegisteredNode(mLearnTarget.nodeName))
            std::tie(binding.min, binding.max) = node->inputRange(mLearnTarget.portName);
    }
    removeBindings(mLearnTarget);
    addBinding(binding);
    return true;
}

void MidiLearnManager::process(const std::vector<MidiMessage>& messages, const Apply& apply) {
    for (const auto& message : messages) {
        if (mLearning) capture(message);
        const float value = message.isNoteOff() ? 0.0f : message.data2 / 127.0f;
        const bool pressed = message.type() == MidiMessage::ControlChange ? value >= 0.5f : message.isNoteOn();
        // Par numéro : la cible peut changer les liaisons.
        for (size_t i = 0; i < mBindings.size(); ++i) {
            if (!mBindings[i].matches(message)) continue;
            const MidiBinding binding = mBindings[i];
            mBindings[i].pressed = pressed;
            apply(binding, value, pressed);
        }
    }
}

// ── Liaisons ────────────────────────────────────────────────────────────────

void MidiLearnManager::addBinding(const MidiBinding& binding) {
    // Un contrôle ne commande qu'une cible.
    std::erase_if(mBindings, [&](const MidiBinding& other) {
        return other.midiType == binding.midiType && other.number == binding.number
            && (other.channel == 0 || binding.channel == 0 || other.channel == binding.channel)
            && (other.deviceId < 0 || binding.deviceId < 0 || other.deviceId == binding.deviceId);
    });
    mBindings.push_back(binding);
}

void MidiLearnManager::removeBinding(int index) {
    if (index >= 0 && index < static_cast<int>(mBindings.size()))
        mBindings.erase(mBindings.begin() + index);
}

void MidiLearnManager::removeBindings(const MidiLearnTarget& target) {
    std::erase_if(mBindings, [&](const MidiBinding& binding) { return binding.target == target; });
}

void MidiLearnManager::clearBindings() {
    cancelLearn();
    mBindings.clear();
}

const MidiBinding* MidiLearnManager::find(const MidiLearnTarget& target) const {
    const auto it = std::find_if(mBindings.begin(), mBindings.end(),
                                 [&](const MidiBinding& binding) { return binding.target == target; });
    return it == mBindings.end() ? nullptr : &*it;
}

// ── Enregistrement ──────────────────────────────────────────────────────────

nlohmann::json MidiLearnManager::toJson() const {
    auto* devices = MidiDeviceManager::instance();
    auto list = nlohmann::json::array();
    for (const auto& b : mBindings) {
        nlohmann::json item = {
            {"deviceId", b.deviceId}, {"channel", b.channel}, {"midiType", b.midiType}, {"number", b.number},
            {"targetType", b.target.type}, {"targetIndex", b.target.index},
            {"targetNode", b.target.nodeName}, {"targetPort", b.target.portName}, {"min", b.min}, {"max", b.max}};
        // Le numéro d'un appareil change d'une séance à l'autre, pas son nom.
        if (devices && b.deviceId >= 0) item["device"] = devices->getInputDeviceName(b.deviceId);
        list.push_back(std::move(item));
    }
    return list;
}

std::vector<MidiBinding> MidiLearnManager::read(const nlohmann::json& j) {
    // MappingProfile range la même liste sous « midi » ; un projet sans liaisons n'a rien.
    const auto& list = j.is_object() && j.contains("midi") ? j["midi"] : j;
    if (!list.is_array() && !list.is_null()) throw std::runtime_error("a MIDI mapping is a list of bindings");
    auto* devices = MidiDeviceManager::instance();
    std::vector<MidiBinding> bindings;
    for (const auto& item : list) {
        MidiBinding b;
        const std::string device = MidiDriver::steadyName(item.value("device", ""));     // les projets d'avant gardaient les numéros de Linux
        // Avant la 3.5.3, seul le numéro était enregistré : il ne désigne plus rien de sûr.
        b.deviceId = devices && !device.empty() ? devices->getInputDeviceId(device) : -1;
        b.channel = item.value("channel", 0);
        b.midiType = item.value("midiType", "cc");
        b.number = item.value("number", -1);
        b.target.type = item.value("targetType", "fader");
        b.target.index = item.value("targetIndex", -1);
        b.target.nodeName = item.value("targetNode", "");
        b.target.portName = item.value("targetPort", "");
        b.min = item.value("min", 0.0f);
        b.max = item.value("max", 1.0f);
        bindings.push_back(b);
    }
    return bindings;
}

} // namespace bbfx
