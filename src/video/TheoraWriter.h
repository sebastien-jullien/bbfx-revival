#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace bbfx {

/// Écrit une vidéo Ogg Theora, image par image. Les conversions passent par ici : l'encodeur Theora de
/// certaines versions de ffmpeg rend des images illisibles.
class TheoraWriter {
public:
    struct Shape {
        int width = 0, height = 0;                  // pairs
        int rateTop = 30, rateBottom = 1;           // images par seconde
        int quality = 48;                           // de 0 à 63
        int keyEvery = 24;                          // images d'une image clé à la suivante
    };

    /// Lance une std::runtime_error si le fichier ou l'encodeur ne s'ouvre pas.
    TheoraWriter(const std::string& path, const Shape& shape);
    ~TheoraWriter();
    TheoraWriter(const TheoraWriter&) = delete;
    TheoraWriter& operator=(const TheoraWriter&) = delete;

    /// Une image : le plan Y puis Cb et Cr deux fois plus petits, serrés, de haut en bas.
    void write(const std::uint8_t* planes);
    /// Termine le fichier. À appeler après la dernière image ; sans lui, le fichier reste incomplet.
    void finish();

private:
    struct State;
    std::unique_ptr<State> mState;
};

} // namespace bbfx
