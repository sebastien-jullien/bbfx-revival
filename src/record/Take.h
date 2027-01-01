#pragma once

#include "../core/PortRef.h"

#include <array>
#include <cmath>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace bbfx {

struct TrackMap;

/// Une prise : tout ce qu'une personne a fait pendant un spectacle, et l'état d'où elle est partie
/// (OBJ-360-720). Fichier `.bbfx-session` : une ligne d'état, puis une ligne par geste, écrite aussitôt.
struct Take {
    enum class Kind { Value, Heard, Fader, Pad, Crossfader, Chord, Scene, Shot, Tempo, Play, Jump, Panic, Sound, Key, Light, End };

    struct Gesture {
        Kind kind = Kind::End;
        double time = 0.0;                                          ///< secondes depuis le début de la prise
        double beat = std::numeric_limits<double>::quiet_NaN();     ///< battement du show ; absent des prises de la 3.5
        PortRef port;           ///< Value : entrée ; Heard : sortie d'un nœud qui écoute l'extérieur
        std::string name;       ///< accord, scène, plan, geste du pupitre de lumière ; Sound : ce que le micro entendait
        float value = 0.0f;
        double land = 0.0;      ///< Jump : battement d'arrivée
        int page = 0, slot = 0; ///< pad ; `slot` : fader ; `page` : touche du clavier
        bool on = false;        ///< pad, accord, touche, lecture ; Panic : aussi les projecteurs
    };

    /// L'état de départ.
    double beat = 0.0;
    float bpm = 120.0f;
    bool playing = true;
    PortValues values, heard;
    std::array<float, 8> faders{};
    std::vector<std::pair<int, int>> pads;
    std::vector<std::string> chords;
    std::vector<std::string> lights;    ///< le pupitre de lumière, en gestes
    bool crossfading = false;
    float crossfader = 0.0f;
    std::string scene, shot;
    double shotBeat = 0.0;

    std::vector<Gesture> gestures;      ///< dans l'ordre ; le dernier est la fin
    std::string file;

    double seconds() const { return gestures.empty() ? 0.0 : gestures.back().time; }

    /// Les morceaux de musique entendus l'un après l'autre, en secondes ; avant zéro : du silence.
    std::vector<std::pair<double, double>> soundPieces(const TrackMap& map) const;

    /// Lève une exception qui dit ce qui ne va pas.
    static Take read(const std::string& file);
};

/// Écrit une prise au fur et à mesure : elle est entière jusqu'au dernier geste, même si le PC s'arrête.
class TakeWriter {
public:
    bool open(const Take& start);
    /// Faux si le disque refuse : plus rien ne s'écrira.
    bool write(const Take::Gesture& gesture);
    /// Faux si la prise n'est pas entière sur le disque.
    bool close() { mFile.close(); return !mFile.fail(); }
    bool isOpen() const { return mFile.is_open(); }
    /// Comme un disque plein (essais).
    void refuse() { mFile.setstate(std::ios::badbit); }

private:
    std::ofstream mFile;
};

} // namespace bbfx
