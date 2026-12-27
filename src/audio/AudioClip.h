#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Un fichier son décodé en mémoire, en stéréo.
struct AudioClip {
    std::string path;
    int sampleRate = 0;
    std::vector<std::int16_t> samples;   ///< gauche, droite, gauche, droite…

    std::int64_t frames() const { return static_cast<std::int64_t>(samples.size() / 2); }
    double duration() const { return sampleRate > 0 ? static_cast<double>(frames()) / sampleRate : 0.0; }
    /// `count` valeurs mono (de -1 à 1) qui se terminent à cet instant ; silence hors du morceau.
    std::vector<float> monoBefore(double seconds, int count) const;
    std::vector<float> mono() const;

    /// Lit un fichier WAV, FLAC, MP3 ou Ogg Vorbis, reconnu à son contenu (OBJ-360-101).
    /// Lève std::runtime_error, avec la cause, si le fichier est illisible.
    static AudioClip read(const std::string& path);
    /// L'extension est celle d'un fichier son que BBFx sait lire.
    static bool isKnown(const std::string& path);
    static constexpr const char* kFileFilter =
        "Music (*.wav;*.flac;*.mp3;*.ogg)\0*.wav;*.flac;*.mp3;*.ogg;*.oga\0All Files\0*.*\0";
    /// Écrit ces parties [from, to[ bout à bout, en WAV 16 bits ; hors du morceau : du silence (OBJ-360-140).
    void writeWav(const std::string& target, const std::vector<std::pair<double, double>>& pieces) const;
};

} // namespace bbfx
