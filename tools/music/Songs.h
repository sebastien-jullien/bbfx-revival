#pragma once
#include "Song.h"

namespace music {

Song ignition();
Song revival();       // « Ignition » en version longue, pour la bande-annonce ; pas dans le pack
Song cathedrale();
Song nuee();
Song neon();
Song xray();
Song organique();
Song regie();
Song facade();
Song vertige();
Song encre();
Song lumiere();

// ── Gestes communs ───────────────────────────────────────────────────────────
/// Joue un accord entier avec un même instrument.
template <class Voice>
Song::PlayChord together(Song::Track& track, const Voice& voice, double velocity, double gate = 1.0) {
    return [&track, voice, velocity, gate](double at, double held, const std::vector<double>& notes, int) {
        for (std::size_t i = 0; i < notes.size(); ++i)
            voice.play(track.audio, at, held * gate, notes[i], velocity, notes.size() > 1 ? (i % 2 ? 0.25 : -0.25) : 0.0);
    };
}
template <class Voice>
Song::Play solo(Song::Track& track, const Voice& voice, double pan = 0.0) {
    return [&track, voice, pan](double at, double held, double midi, double velocity, double previous) {
        if constexpr (requires { voice.glide; }) voice.play(track.audio, at, held, midi, velocity, pan, previous);
        else voice.play(track.audio, at, held, midi, velocity, pan);
    };
}
/// Roulement qui accélère jusqu'à la fin de la mesure `to` : noires, croches, doubles croches.
void roll(Song& song, Song::Track& track, int from, int to, const std::string& name, const Snare& snare);
/// Arpège : les notes de l'accord montent et redescendent, un pas tous les `step` battements.
Song::PlayChord arpeggio(Song& song, Song::Play play, double step, double gate, int octaves, const std::vector<int>& order = {});

} // namespace music
