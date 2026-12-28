#pragma once
// Un morceau : ses sections, ses pistes, sa partition exacte, son mixage.

#include "Synth.h"

#include <algorithm>
#include <map>
#include <string>

namespace music {

/// Une note écrite : rang du pas, durée en pas, hauteur MIDI (0 = silence).
struct Step { int at = 0, length = 1; double midi = 0.0; double velocity = 1.0; };

/// « A3 . C#4 - - . » : une note par pas, « . » silence, « - » prolonge, « ' » accentue, « , » adoucit.
std::vector<Step> parseLine(const std::string& text);
/// « A3 C4 E4 » en hauteurs MIDI.
std::vector<double> parseChord(const std::string& text);
double parseNote(const std::string& name);

inline Curve constant(double value) { return [value](double) { return value; }; }
/// Segments droits entre des points (battement, valeur). Les hertz se donnent avec `geometric`.
Curve points(std::vector<std::pair<double, double>> list, bool geometric = false);

class Song {
public:
    Song(std::string id, std::string title, double bpm, std::string key);

    // ── Structure ────────────────────────────────────────────────────────
    /// Ajoute une section et rend sa première mesure.
    int section(const std::string& name, const std::string& kind, int bars);
    int bars() const { return mBars; }
    double seconds(double beat) const { return beat * 60.0 / mBpm; }
    double beatsPerSecond() const { return mBpm / 60.0; }
    double tail = 3.0;                     // secondes de résonance après la dernière mesure
    double swing = 0.0;                    // retard des doubles croches paires, en part de pas
    double target = -14.0;                 // niveau perçu du mixage, en LUFS

    // ── Pistes ───────────────────────────────────────────────────────────
    /// Un canal. mix() le règle au niveau demandé et l'ajoute à sa piste.
    class Track {
    public:
        Stereo audio;
        /// `lufs` : niveau perçu voulu, avant le réglage final. `room` : part envoyée dans la salle de la piste.
        void mix(double lufs, double room = 0.0);
    private:
        friend class Song;
        Track(Song& song, std::string stem) : audio(song.length()), mSong(song), mStem(std::move(stem)) {}
        Song& mSong;
        std::string mStem;
    };
    Track track(const std::string& stem) { return Track(*this, stem); }
    std::size_t length() const { return static_cast<std::size_t>((seconds(mBars * 4) + tail) * kRate); }

    // ── Écriture ─────────────────────────────────────────────────────────
    /// Rythme sur `from`..`to` (mesures) : un caractère par double croche, « x » fort, « o » moyen,
    /// « - » léger. Le motif se répète. Chaque coup va dans la partition s'il porte un nom.
    using Hit = std::function<void(double seconds, double velocity)>;
    void rhythm(int from, int to, const std::string& pattern, const std::string& name, const Hit& hit);
    /// Mélodie : un pas dure `stepBeats` battements ; répétée de `from` à `to`.
    using Play = std::function<void(double seconds, double held, double midi, double velocity, double previousMidi)>;
    void melody(int from, int to, const std::string& line, double stepBeats, double gate, const Play& play, const std::string& name = "");
    /// Accords séparés par « | », un par `barsEach` mesures ; répétés de `from` à `to`.
    using PlayChord = std::function<void(double seconds, double held, const std::vector<double>& notes, int index)>;
    void chords(int from, int to, const std::string& progression, double barsEach, const PlayChord& play);
    void note(const std::string& name, double beat, double velocity) { if (!hushed(beat)) mScore[name].emplace_back(beat, velocity); }
    /// Un arrêt, à demander avant d'écrire : entre ces battements, les pistes nommées se taisent d'un coup et rien ne va dans la
    /// partition ; leur salle résonne encore.
    void hush(double from, double to, std::vector<std::string> stems) { mHushes.push_back({from, to, std::move(stems)}); }
    /// Instants d'une famille de coups, en secondes.
    std::vector<double> times(const std::string& name) const;

    /// Salle de chaque piste : durée, taille, aigus gardés.
    void room(const std::string& stem, double seconds, double size, double dampHz, double preDelay = 0.012);

    /// Écrit le mixage, les pistes et la partition dans `folder`. Rend le niveau obtenu, en LUFS.
    double write(const std::string& folder);

private:
    struct Section { std::string name, kind; int start, bars; };
    struct Hush { double from, to; std::vector<std::string> stems; };
    bool hushed(double beat) const { return std::any_of(mHushes.begin(), mHushes.end(), [beat](const Hush& h) { return beat > h.from - 1e-6 && beat < h.to - 1e-6; }); }
    struct Room { double seconds = 1.6, size = 1.0, damp = 5200, preDelay = 0.012; };
    std::string mId, mTitle, mKey;
    double mBpm;
    int mBars = 0;
    std::vector<Section> mSections;
    std::vector<Hush> mHushes;
    std::map<std::string, std::vector<std::pair<double, double>>> mScore;   // famille → (battement, force)
    std::map<std::string, Stereo> mStems, mSends;
    std::map<std::string, Room> mRooms;
};

} // namespace music
