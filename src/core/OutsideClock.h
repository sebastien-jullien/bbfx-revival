#pragma once

#include <optional>

namespace bbfx {

/// Une horloge venue d'ailleurs, que la lecture suit : un appareil MIDI ou un autre BBFx.
class OutsideClock {
public:
    virtual ~OutsideClock() = default;
    struct Now { double beat, bpm; bool playing; };
    /// Ce qu'elle indique à cet instant ; rien tant qu'elle n'a pas parlé.
    virtual std::optional<Now> now() = 0;
};

} // namespace bbfx
