#pragma once
// Instruments de l'atelier musical. Chacun ajoute une note dans un canal, à un instant en secondes.

#include "Dsp.h"

namespace music {

// ── Percussions ──────────────────────────────────────────────────────────────
struct Kick {
    double high = 190, low = 47, sweep = 0.032, decay = 0.30, click = 0.35, drive = 1.8;
    void hit(Stereo& out, double at, double velocity = 1.0) const;
};
struct Snare {
    double tone = 185, toneDecay = 0.10, noiseDecay = 0.17, bright = 1800, body = 0.6, snap = 1.0;
    void hit(Stereo& out, double at, double velocity = 1.0, double pan = 0.0) const;
};
struct Clap {
    double decay = 0.16, hz = 1500, spread = 0.011;
    void hit(Stereo& out, double at, double velocity = 1.0) const;
};
/// Charleston, ride et cymbale : six carrés inharmoniques et du souffle.
struct Metal {
    double decay = 0.045, hz = 7800, noise = 0.5, pitch = 1.0, attack = 0.0004;
    void hit(Stereo& out, double at, double velocity = 1.0, double pan = 0.0) const;
};
/// Tom, conga, bloc, goutte : une hauteur qui tombe.
struct Drum {
    double hz = 120, bend = 1.8, bendTime = 0.03, decay = 0.2, noise = 0.05, overtone = 0.25;
    void hit(Stereo& out, double at, double velocity = 1.0, double pan = 0.0) const;
};
/// Choc grave et souffle : début d'une section.
struct Impact {
    double hz = 62, decay = 2.4, noise = 0.5;
    void hit(Stereo& out, double at, double velocity = 1.0) const;
};
/// Souffle qui monte (ou descend si `from` > `to`), pour annoncer une section.
struct Sweep {
    double from = 300, to = 9000, resonance = 0.55, curve = 2.0, tone = 0.0;
    void play(Stereo& out, double at, double seconds, double velocity = 1.0) const;
};

// ── Notes ────────────────────────────────────────────────────────────────────
/// Plusieurs dents de scie désaccordées, filtre et enveloppes : basses, nappes, thèmes.
struct Saws {
    int voices = 7;
    double detune = 0.16;          // demi-tons entre les voix extrêmes et le centre
    double spread = 0.8;           // largeur stéréo
    double pulse = 0.0;            // 0 = dent de scie, 1 = carré
    double sub = 0.0;              // sinus une octave dessous
    double noise = 0.0;
    Envelope amp{0.004, 0.2, 0.7, 0.12};
    double cutoff = 2500;          // hertz
    double opening = 0.0;          // octaves ajoutées par l'enveloppe du filtre
    Envelope filter{0.002, 0.18, 0.0, 0.1};
    double resonance = 0.15;
    double tracking = 0.0;         // le filtre suit la note
    double vibrato = 0.0;          // demi-tons
    double glide = 0.0;            // secondes, depuis la note précédente
    double drive = 0.0;
    void play(Stereo& out, double at, double held, double midi, double velocity, double pan = 0.0, double fromMidi = -1.0) const;
};
/// Deux opérateurs en modulation de fréquence, plus un tintement : piano électrique, cloches, basses.
struct Fm {
    double ratio = 1.0, index = 2.0, indexDecay = 0.25;
    double ratio2 = 14.0, index2 = 0.0, index2Decay = 0.05;
    double feedback = 0.0, tremolo = 0.0, spread = 0.0;
    Envelope amp{0.002, 0.9, 0.0, 0.2};
    void play(Stereo& out, double at, double held, double midi, double velocity, double pan = 0.0) const;
};
/// Somme de sinus : orgue et cloches.
struct Partials {
    struct Partial { double ratio, level, decay; };   // decay en secondes, 0 = tenu
    std::vector<Partial> partials;
    Envelope amp{0.02, 0.1, 1.0, 0.2};
    double chiff = 0.0, wander = 0.0, spread = 0.3;
    void play(Stereo& out, double at, double held, double midi, double velocity, double pan = 0.0) const;
    static Partials organ(double brightness);
    static Partials bell(double decay);
};

} // namespace music
