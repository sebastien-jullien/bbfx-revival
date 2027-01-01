#pragma once
#include <cstddef>
#include <cstdint>

namespace bbfx {

/// Un message MIDI reçu d'un appareil.
struct MidiMessage {
    int deviceId = -1;          // appareil d'origine ; -1 = injecté
    uint8_t status = 0;         // genre et canal
    uint8_t data1 = 0;          // numéro de note ou de contrôle
    uint8_t data2 = 0;          // force ou valeur
    double timestamp = 0.0;     // secondes, sur l'horloge de l'appareil
    double arrived = 0.0;       // secondes, à l'horloge du PC (`steady_clock`) ; 0 : inconnue

    /// Genre du message, sans son canal.
    uint8_t type() const { return status < System ? status & 0xF0 : status; }
    /// Canal de 1 à 16 ; 0 pour les messages du système (horloge, départ, arrêt), qui n'en ont pas.
    int channel() const { return status < System ? (status & 0x0F) + 1 : 0; }
    bool isNoteOn() const { return type() == NoteOn && data2 > 0; }
    bool isNoteOff() const { return type() == NoteOff || (type() == NoteOn && data2 == 0); }
    /// Longueur en octets, une fois envoyé.
    size_t size() const {
        if (status == SongPosition) return 3;
        if (status >= System) return 1;
        return type() == ProgramChange || type() == ChannelAftertouch ? 2 : 3;
    }

    static constexpr uint8_t NoteOff       = 0x80;
    static constexpr uint8_t NoteOn        = 0x90;
    static constexpr uint8_t PolyAftertouch = 0xA0;
    static constexpr uint8_t ControlChange = 0xB0;
    static constexpr uint8_t ProgramChange = 0xC0;
    static constexpr uint8_t ChannelAftertouch = 0xD0;
    static constexpr uint8_t PitchBend     = 0xE0;
    static constexpr uint8_t System        = 0xF0;

    // Horloge et transport
    static constexpr uint8_t SongPosition = 0xF2;   // en doubles croches, sur deux fois sept bits
    static constexpr uint8_t Clock    = 0xF8;
    static constexpr uint8_t Start    = 0xFA;
    static constexpr uint8_t Continue = 0xFB;
    static constexpr uint8_t Stop     = 0xFC;
};

} // namespace bbfx
