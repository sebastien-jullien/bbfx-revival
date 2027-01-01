#include "MidiDriver.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <set>
#include <utility>

#include <rtmidi/RtMidi.h>

namespace bbfx {

namespace {

constexpr const char* kProgram = "BBFx";        // sous Linux, le nom de nos propres ports

/// Une entrée ouverte : l'objet RtMidi s'arrête avant que sa fonction de réception disparaisse.
struct OpenedInput {
    MidiDriver::Receive receive;
    RtMidiIn port{RtMidi::UNSPECIFIED, kProgram};
};

struct OpenedOutput : MidiDriver::Output {
    RtMidiOut port{RtMidi::UNSPECIFIED, kProgram};

    void send(const std::vector<uint8_t>& bytes) override {
        try {
            port.sendMessage(&bytes);
        } catch (const RtMidiError& e) {
            std::cerr << "[MIDI] Send error: " << e.what() << std::endl;
        }
    }
};

class SystemDriver : public MidiDriver {
public:
    std::vector<std::string> inputs() override { return names(mInputs, mInputPorts); }
    std::vector<std::string> outputs() override { return names(mOutputs, mOutputPorts); }

    std::shared_ptr<void> openInput(int port, Receive receive) override {
        try {
            auto input = std::make_shared<OpenedInput>();
            input->receive = std::move(receive);
            input->port.setCallback([](double elapsed, std::vector<unsigned char>* bytes, void* data) {
                if (bytes && !bytes->empty()) static_cast<OpenedInput*>(data)->receive(elapsed, *bytes);
            }, input.get());
            input->port.ignoreTypes(true, false, true);     // garde l'horloge
            input->port.openPort(mInputPorts.at(port));
            mRefused.clear();
            return input;
        } catch (const std::exception& e) {
            // Redemandé toutes les cinq secondes : dit une fois.
            const std::string text = "Cannot open input " + std::to_string(port) + ": " + e.what();
            if (mRefused.insert(text).second) std::cerr << "[MIDI] " << text << std::endl;
            return nullptr;
        }
    }

    std::shared_ptr<Output> openOutput(int port) override {
        try {
            auto output = std::make_shared<OpenedOutput>();
            output->port.openPort(mOutputPorts.at(port));
            return output;
        } catch (const std::exception& e) {
            std::cerr << "[MIDI] Cannot open output " << port << ": " << e.what() << std::endl;
            return nullptr;
        }
    }

private:
    /// Sous Linux, les ports de BBFx se voient aussi dans les listes : relié à lui-même, il s'entendrait.
    static std::vector<std::string> names(RtMidi& midi, std::vector<unsigned>& ports) {
        std::vector<std::string> result;
        ports.clear();
        const unsigned count = midi.getPortCount();
        for (unsigned i = 0; i < count; ++i) {
            std::string name = midi.getPortName(i);
            if (name.starts_with(std::string(kProgram) + ':')) continue;
            ports.push_back(i);
            result.push_back(steadyName(std::move(name), static_cast<int>(i)));
        }
        return result;
    }

    std::vector<unsigned> mInputPorts, mOutputPorts;            // numéro de RtMidi pour chaque nom rendu
    std::set<std::string> mRefused;
    RtMidiIn mInputs{RtMidi::UNSPECIFIED, kProgram};            // servent seulement à lister
    RtMidiOut mOutputs{RtMidi::UNSPECIFIED, kProgram};
};

class NoDriver : public MidiDriver {
public:
    std::vector<std::string> inputs() override { return {}; }
    std::vector<std::string> outputs() override { return {}; }
    std::shared_ptr<void> openInput(int, Receive) override { return nullptr; }
    std::shared_ptr<Output> openOutput(int) override { return nullptr; }
};

} // namespace

std::string MidiDriver::steadyName(std::string name, int port) {
    const auto cut = name.rfind(' ');
    if (cut == std::string::npos || cut == 0) return name;
    const std::string last = name.substr(cut + 1);
    const auto isNumber = [](const std::string& text) { return !text.empty() && text.find_first_not_of("0123456789") == std::string::npos; };
    const auto colon = last.find(':');
    const bool twoNumbers = colon != std::string::npos && isNumber(last.substr(0, colon)) && isNumber(last.substr(colon + 1));
    if (twoNumbers || (port >= 0 && last == std::to_string(port))) name.resize(cut);
    return name;
}

std::unique_ptr<MidiDriver> MidiDriver::system() {
    const char* wanted = std::getenv("BBFX_MIDI");
    if (wanted && std::string(wanted) == "off") return std::make_unique<NoDriver>();
    try {
        return std::make_unique<SystemDriver>();
    } catch (const RtMidiError& e) {
        std::cerr << "[MIDI] Not available: " << e.what() << std::endl;
        return std::make_unique<NoDriver>();
    }
}

} // namespace bbfx
