#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Accès aux ports MIDI de la machine. Les essais en branchent un autre, sans matériel.
class MidiDriver {
public:
    /// Octets d'un message, et secondes écoulées depuis le précédent du même port.
    /// Appelé depuis le fil du pilote.
    using Receive = std::function<void(double elapsed, const std::vector<uint8_t>& bytes)>;

    struct Output {
        virtual ~Output() = default;
        virtual void send(const std::vector<uint8_t>& bytes) = 0;
    };

    virtual ~MidiDriver() = default;
    /// Noms des ports branchés, dans l'ordre de leurs numéros.
    virtual std::vector<std::string> inputs() = 0;
    virtual std::vector<std::string> outputs() = 0;
    /// Ouvre un port ; lâcher l'objet rendu le ferme. Rien si le port est refusé.
    virtual std::shared_ptr<void> openInput(int port, Receive receive) = 0;
    virtual std::shared_ptr<Output> openOutput(int port) = 0;

    /// Le nom d'un appareil, sans les numéros que le système y ajoute et qui changent d'une séance à l'autre : celui du port
    /// sous Windows (à donner), ceux du client et du port sous Linux (« nanoKONTROL2 28:0 »).
    static std::string steadyName(std::string name, int port = -1);

    /// Les appareils de la machine ; aucun si la variable BBFX_MIDI vaut « off ».
    static std::unique_ptr<MidiDriver> system();
};

} // namespace bbfx
