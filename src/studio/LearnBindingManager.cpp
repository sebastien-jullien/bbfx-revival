#include "LearnBindingManager.h"
#include "commands/CommandManager.h"
#include "ReadNumber.h"
#include "../core/Language.h"
#include "../midi/MidiDeviceManager.h"
#include "../midi/MidiMessage.h"

#include <memory>
#include <utility>

namespace bbfx {

LearnBindingManager& LearnBindingManager::instance() {
    static LearnBindingManager s;
    return s;
}

bool LearnBindingManager::Binding::hears(const MidiMessage& message) const {
    const bool sameKind = sourceType == SourceType::MidiCC ? message.type() == MidiMessage::ControlChange
                                                           : sourceType == SourceType::MidiNote && (message.isNoteOn() || message.isNoteOff());
    return sameKind && message.data1 == sourceId && (channel == 0 || channel == message.channel()) && (deviceId < 0 || deviceId == message.deviceId);
}

void LearnBindingManager::change(const std::string& title, const std::function<void()>& gesture) {
    const auto before = toJson();
    gesture();
    const auto after = toJson();
    if (before == after) return;
    // Le geste est déjà fait : seul « rétablir » relit la liste, qui oublie où en est chaque commande.
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(title,
        [this, after, done = true]() mutable { if (!std::exchange(done, false)) fromJson(after); },
        [this, before] { fromJson(before); }));
}

void LearnBindingManager::addBinding(const Binding& b) {
    mBindings.push_back(b);
}

bool LearnBindingManager::removeBindingAt(size_t index) {
    if (index >= mBindings.size()) return false;
    mBindings.erase(mBindings.begin() + index);
    return true;
}

void LearnBindingManager::clearAll() {
    mBindings.clear();
}

float LearnBindingManager::applyTransform(const Binding& b, float rawValue) {
    float v = rawValue * b.scale + b.offset;
    if (b.invert) v = (1.0f - v);
    return v;
}

int LearnBindingManager::findBindingIndex(SourceType type, int sourceId) const {
    for (size_t i = 0; i < mBindings.size(); ++i) {
        if (mBindings[i].sourceType == type && mBindings[i].sourceId == sourceId)
            return static_cast<int>(i);
    }
    return -1;
}

nlohmann::json LearnBindingManager::toJson() const {
    const auto* devices = MidiDeviceManager::instance();
    nlohmann::json j;
    j["version"] = 2;
    j["bindings"] = nlohmann::json::array();
    for (auto& b : mBindings) {
        nlohmann::json e;
        e["node"]        = b.target.node;
        e["port"]        = b.target.port;
        e["source_type"] = static_cast<int>(b.sourceType);
        e["source_id"]   = b.sourceId;
        e["scale"]       = b.scale;
        e["offset"]      = b.offset;
        e["invert"]      = b.invert;
        if (b.channel > 0) e["channel"] = b.channel;
        // Le numéro d'un appareil change d'une séance à l'autre, pas son nom.
        if (devices && b.deviceId >= 0) e["device"] = devices->getInputDeviceName(b.deviceId);
        j["bindings"].push_back(e);
    }
    return j;
}

void LearnBindingManager::fromJson(const nlohmann::json& j, std::vector<std::string>* problems) {
    mBindings.clear();
    if (!j.is_object()) return;
    if (!j.contains("bindings") || !j["bindings"].is_array()) return;
    auto* devices = MidiDeviceManager::instance();
    std::size_t place = 0;
    for (const auto& e : j["bindings"]) {
        ++place;
        try {
            Binding b;
            if (e.contains("port_path")) b.target = PortRef::split(e.value("port_path", ""));   // version 1
            else                         b.target = {e.value("node", ""), e.value("port", "")};
            const int source = e.value("source_type", 0);
            if (source < 0 || source > static_cast<int>(SourceType::KeyboardKey)) continue;        // d'une autre version, ou abîmée
            b.sourceType = static_cast<SourceType>(source);
            b.sourceId   = e.value("source_id", 0);
            b.scale      = numberIn(e, "scale", 1.0f);
            b.offset     = numberIn(e, "offset", 0.0f);
            b.invert     = e.value("invert", false);
            b.channel    = e.value("channel", 0);
            const std::string device = e.value("device", "");
            if (devices && !device.empty()) b.deviceId = devices->getInputDeviceId(device);
            mBindings.push_back(b);
        } catch (const nlohmann::json::exception& why) {
            if (problems) problems->push_back(trWith("Binding {}: {}", place, why.what()));
        }
    }
}

} // namespace bbfx
