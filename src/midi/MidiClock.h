#pragma once

#include "MidiMessage.h"
#include "../core/OutsideClock.h"

#include <deque>
#include <vector>

namespace bbfx {

/// L'horloge MIDI d'un appareil, suivie par la lecture : 24 tops par temps, départ, arrêt, reprise et
/// position dans le morceau.
///
/// Les tops arrivent par paquets et avec du retard, mais l'appareil les date. Une droite posée sur les
/// derniers donne le battement à tout instant de son heure, à mieux qu'un top près ; le plus petit
/// retard des derniers tops relie son heure à celle de ce PC.
class MidiClock : public OutsideClock {
public:
    static MidiClock& instance();

    /// Lit les messages de l'image. `beat` : place de la lecture, d'où part un appareil qui n'envoie que des tops.
    void read(const std::vector<MidiMessage>& messages, double beat);
    std::optional<Now> now() override;
    void reset();

    double getBPM() const;
    /// Des tops arrivent.
    bool isHeard() const;
    int getDevice() const { return mDevice; }

private:
    struct Tick { double index, time, delay; };      // time : heure de l'appareil
    void tick(const MidiMessage& message, double beat);
    void fit();
    double beatAt(double seconds) const;

    std::deque<Tick> mTicks;
    double mIndex = 0.0;                    ///< rang du prochain top depuis `mBase`
    double mBase = 0.0;                     ///< battement du top de rang 0
    double mFirst = 0.0, mStep = 0.0;       ///< droite : heure du rang 0 chez l'appareil, et durée d'un top
    double mDelay = 0.0;                    ///< de l'heure de l'appareil à celle de ce PC
    int mDevice = -1, mSurprises = 0;
    double mHeard = -10.0;
    bool mCommanded = false;                ///< cet appareil envoie départ et arrêt
    bool mPlaced = false;                   ///< cet appareil a dit où il en est
    bool mRunning = false, mWaiting = false;
};

} // namespace bbfx
