#include "MidiDriver.h"

#include <cstdlib>
#include <iostream>

#include <rtmidi/RtMidi.h>

namespace bbfx {

namespace {

/// Une entrée ouverte : l'objet RtMidi s'arrête avant que sa fonction de réception disparaisse.
struct OpenedInput {
    MidiDriver::Receive receive;
    RtMidiIn port;
};

struct OpenedOutput : MidiDriver::Output {
    RtMidiOut port;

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
    std::vector<std::string> inputs() override { return names(mInputs); }
    std::vector<std::string> outputs() override { return names(mOutputs); }

    std::shared_ptr<void> openInput(int port, Receive receive) override {
        try {
            auto input = std::make_shared<OpenedInput>();
            input->receive = std::move(receive);
            input->port.setCallback([](double elapsed, std::vector<unsigned char>* bytes, void* data) {
                if (bytes && !bytes->empty()) static_cast<OpenedInput*>(data)->receive(elapsed, *bytes);
            }, input.get());
            input->port.ignoreTypes(true, false, true);     // garde l'horloge
            input->port.openPort(port);
            return input;
        } catch (const RtMidiError& e) {
            std::cerr << "[MIDI] Cannot open input " << port << ": " << e.what() << std::endl;
            return nullptr;
        }
    }

    std::shared_ptr<Output> openOutput(int port) override {
        try {
            auto output = std::make_shared<OpenedOutput>();
            output->port.openPort(port);
            return output;
        } catch (const RtMidiError& e) {
            std::cerr << "[MIDI] Cannot open output " << port << ": " << e.what() << std::endl;
            return nullptr;
        }
    }

private:
    /// Windows ajoute le numéro du port au nom ; il change selon ce qui est branché.
    static std::vector<std::string> names(RtMidi& midi) {
        std::vector<std::string> result;
        const unsigned count = midi.getPortCount();
        for (unsigned i = 0; i < count; ++i) {
            std::string name = midi.getPortName(i);
            const std::string number = " " + std::to_string(i);
            if (name.size() > number.size() && name.ends_with(number)) name.resize(name.size() - number.size());
            result.push_back(std::move(name));
        }
        return result;
    }

    RtMidiIn mInputs;       // servent seulement à lister
    RtMidiOut mOutputs;
};

class NoDriver : public MidiDriver {
public:
    std::vector<std::string> inputs() override { return {}; }
    std::vector<std::string> outputs() override { return {}; }
    std::shared_ptr<void> openInput(int, Receive) override { return nullptr; }
    std::shared_ptr<Output> openOutput(int) override { return nullptr; }
};

} // namespace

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
