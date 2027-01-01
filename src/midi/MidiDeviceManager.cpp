#include "MidiDeviceManager.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>

namespace bbfx {

MidiDeviceManager* MidiDeviceManager::sInstance = nullptr;

MidiDeviceManager* MidiDeviceManager::instance() { return sInstance; }

MidiDeviceManager::MidiDeviceManager(std::unique_ptr<MidiDriver> driver)
    : mDriver(std::move(driver)), mControls(16 * 128), mNotes(16 * 128) {
    sInstance = this;
    scan();
}

MidiDeviceManager::~MidiDeviceManager() {
    mInputs.clear();        // plus aucun message ne peut arriver ensuite
    if (sInstance == this) sInstance = nullptr;
}

void MidiDeviceManager::setDriver(std::unique_ptr<MidiDriver> driver) {
    for (auto& input : mInputs) close(input);
    mInputs.clear();
    mOutputs.clear();
    mDriver = std::move(driver);
    scan();
}

// ── Appareils ───────────────────────────────────────────────────────────────

template <class D>
bool MidiDeviceManager::match(std::vector<D>& devices, std::vector<std::string> ports) {
    // Deux appareils de même nom se distinguent par leur rang. Quand l'un part, rien ne dit
    // lequel : les deux sont à rouvrir.
    std::map<std::string, int> count;
    std::vector<std::string> plain = ports;
    for (auto& name : ports)
        if (const int rank = ++count[name]; rank > 1) name += " (" + std::to_string(rank) + ")";

    bool changed = false;
    for (auto& device : devices) {
        const auto it = std::find(ports.begin(), ports.end(), device.name);
        const int port = it == ports.end() ? -1 : static_cast<int>(it - ports.begin());
        const int twins = port < 0 ? 0 : count[plain[port]];
        changed |= (port < 0) != (device.port < 0);
        device.lost = twins != device.twins;
        device.port = port;
        device.twins = twins;
    }
    for (size_t i = 0; i < ports.size(); ++i) {
        if (std::any_of(devices.begin(), devices.end(), [&](const D& d) { return d.name == ports[i]; })) continue;
        D device;
        device.name = ports[i];
        device.port = static_cast<int>(i);
        device.twins = count[plain[i]];
        devices.push_back(std::move(device));
        changed = true;
    }
    return changed;
}

void MidiDeviceManager::scan() {
    const size_t known = mInputs.size();
    if (match(mInputs, mDriver->inputs())) {
        std::cout << "[MIDI] Inputs:";
        for (const auto& name : getInputDeviceNames()) std::cout << " \"" << name << "\"";
        std::cout << (getInputDeviceCount() == 0 ? " none" : "") << std::endl;
    }
    for (size_t i = known; i < mInputs.size(); ++i) mInputs[i].wanted = mOpenNew;
    if (match(mOutputs, mDriver->outputs())) {
        std::cout << "[MIDI] Outputs:";
        for (const auto& name : getOutputDeviceNames()) std::cout << " \"" << name << "\"";
        std::cout << (getOutputDeviceCount() == 0 ? " none" : "") << std::endl;
    }
    for (auto& output : mOutputs) {
        if (!output.lost) continue;
        output.opened.reset();
        output.refused = false;
    }
    for (size_t i = 0; i < mInputs.size(); ++i) {
        auto& input = mInputs[i];
        if (input.lost) {
            close(input);
            input.next = {};
        }
        if (input.port >= 0 && input.wanted && !input.opened && std::chrono::steady_clock::now() >= input.next) open(static_cast<int>(i));
    }
}

std::string MidiDeviceManager::getInputDeviceName(int id) const {
    return id >= 0 && id < static_cast<int>(mInputs.size()) ? mInputs[id].name : std::string();
}

int MidiDeviceManager::getInputDeviceId(const std::string& name) {
    const auto it = std::find_if(mInputs.begin(), mInputs.end(), [&](const Input& input) { return input.name == name; });
    if (it != mInputs.end()) return static_cast<int>(it - mInputs.begin());
    Input input;
    input.name = name;
    input.wanted = mOpenNew;
    mInputs.push_back(std::move(input));
    return static_cast<int>(mInputs.size()) - 1;
}

int MidiDeviceManager::getOutputDeviceId(const std::string& name) const {
    const auto it = std::find_if(mOutputs.begin(), mOutputs.end(), [&](const auto& output) { return output.name == name; });
    return it != mOutputs.end() ? static_cast<int>(it - mOutputs.begin()) : -1;
}

void MidiDeviceManager::open(int id) {
    auto& input = mInputs[id];
    double clock = 0.0;     // le pilote ne donne que l'écart avec le message précédent
    input.opened = mDriver->openInput(input.port, [this, id, clock](double elapsed, const std::vector<uint8_t>& bytes) mutable {
        clock += elapsed;
        MidiMessage message;
        message.deviceId = id;
        message.timestamp = clock;
        message.arrived = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();   // et non quand l'image le lira
        message.status = bytes[0];
        message.data1 = bytes.size() > 1 ? bytes[1] : 0;
        message.data2 = bytes.size() > 2 ? bytes[2] : 0;
        receive(message);
    });
    if (input.opened) std::cout << "[MIDI] Opened input " << id << ": " << input.name << std::endl;
    else input.next = std::chrono::steady_clock::now() + std::chrono::seconds(5);
}

void MidiDeviceManager::close(Input& input) {
    if (!input.opened) return;
    input.opened.reset();
    std::cout << "[MIDI] Closed input: " << input.name << std::endl;
    // Les notes que tenait cet appareil ne seront jamais relâchées par lui.
    const int id = static_cast<int>(&input - mInputs.data());
    std::vector<MidiMessage> held;
    {
        std::lock_guard<std::mutex> lock(mMutex);
        for (size_t i = 0; i < mNotes.size(); ++i) {
            if (mNotes[i].velocity <= 0.0f || mNotes[i].device != id) continue;
            MidiMessage release;
            release.deviceId = id;
            release.status = static_cast<uint8_t>(MidiMessage::NoteOff | (i / 128));
            release.data1 = static_cast<uint8_t>(i % 128);
            held.push_back(release);
        }
    }
    for (const auto& release : held) receive(release);
}

bool MidiDeviceManager::openInput(int id) {
    if (id < 0 || id >= static_cast<int>(mInputs.size())) return false;
    auto& input = mInputs[id];
    input.wanted = true;
    if (input.port >= 0 && !input.opened) open(id);
    return input.opened != nullptr;
}

void MidiDeviceManager::closeInput(int id) {
    if (id < 0 || id >= static_cast<int>(mInputs.size())) return;
    mInputs[id].wanted = false;
    close(mInputs[id]);
}

void MidiDeviceManager::openAll() {
    mOpenNew = true;
    for (size_t i = 0; i < mInputs.size(); ++i) openInput(static_cast<int>(i));
}

// ── Réception ───────────────────────────────────────────────────────────────

void MidiDeviceManager::beginFrame() {
    const auto now = std::chrono::steady_clock::now();
    if (now >= mNextScan) {
        mNextScan = now + std::chrono::milliseconds(500);
        scan();
    }
    mMessages.clear();
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mMessages.swap(mReceived);
    }
    if (mDeaf) mMessages.clear();
    if (!mMonitor) return;
    for (const auto& m : mMessages) {
        char line[64];
        std::snprintf(line, sizeof(line), "[MIDI] dev %d ch %d  %02X %d %d", m.deviceId, m.channel(), m.status, m.data1, m.data2);
        std::cout << line << std::endl;
    }
}

void MidiDeviceManager::injectMessage(const MidiMessage& message) { receive(message); }

void MidiDeviceManager::receive(const MidiMessage& message) {
    std::lock_guard<std::mutex> lock(mMutex);
    mReceived.push_back(message);
    if (message.type() == MidiMessage::Start || message.type() == MidiMessage::Continue) mPlaying = true;
    else if (message.type() == MidiMessage::Stop) mPlaying = false;
    if (message.channel() == 0 || message.data1 > 127) return;
    const size_t index = (message.channel() - 1) * 128 + message.data1;
    if (message.type() == MidiMessage::ControlChange) mControls[index] = {message.data2 / 127.0f, ++mControlCount};
    else if (message.isNoteOn()) mNotes[index] = {message.data2 / 127.0f, message.deviceId};
    else if (message.isNoteOff()) mNotes[index] = {};
}

float MidiDeviceManager::getLastCCValue(int channel, int cc) const {
    if (channel < 0 || channel > 16 || cc < 0 || cc > 127) return 0.0f;
    std::lock_guard<std::mutex> lock(mMutex);
    Control last;
    for (int c = std::max(channel, 1); c <= (channel ? channel : 16); ++c)
        if (const auto& control = mControls[static_cast<size_t>((c - 1) * 128 + cc)]; control.when > last.when) last = control;
    return last.value;
}

float MidiDeviceManager::getNoteVelocity(int channel, int note) const {
    if (channel < 0 || channel > 16 || note < 0 || note > 127) return 0.0f;
    std::lock_guard<std::mutex> lock(mMutex);
    float loudest = 0.0f;
    for (int c = std::max(channel, 1); c <= (channel ? channel : 16); ++c)
        loudest = std::max(loudest, mNotes[static_cast<size_t>((c - 1) * 128 + note)].velocity);
    return loudest;
}

// ── Envoi ───────────────────────────────────────────────────────────────────

void MidiDeviceManager::sendMessage(int outputId, uint8_t status, uint8_t data1, uint8_t data2) {
    if (outputId < 0 || outputId >= static_cast<int>(mOutputs.size())) return;
    auto& output = mOutputs[outputId];
    if (output.port < 0) return;
    if (!output.opened) {
        if (output.refused) return;
        output.opened = mDriver->openOutput(output.port);
        output.refused = !output.opened;
        if (output.refused) return;
        std::cout << "[MIDI] Opened output " << outputId << ": " << output.name << std::endl;
    }
    MidiMessage message;
    message.status = status;
    std::vector<uint8_t> bytes{status, data1, data2};
    bytes.resize(message.size());
    output.opened->send(bytes);
}

} // namespace bbfx
