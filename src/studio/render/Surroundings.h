#pragma once

#include "../../core/Gl.h"

#include <OgreVector.h>

#include <array>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

/// Une ambiance lumineuse 360°, prête à éclairer : un cube dont chaque niveau est un peu plus flou
/// que le précédent, et la lumière douce qui arrive de partout.
struct SurroundingLight {
    GLuint cube = 0;
    int lastLevel = 0;
    std::array<Ogre::Vector4, 9> soft;
    ~SurroundingLight() { if (cube) glDeleteTextures(1, &cube); }
};

/// Les ambiances, préparées à leur premier usage puis gardées. La lecture de l'image se fait dans un
/// autre fil, et le calcul s'étale sur quelques images (voir Preload).
class Surroundings {
public:
    /// Ambiances calculées par BBFx, à côté des images `.hdr` des ressources.
    static const std::vector<std::string>& made();
    /// Toutes celles qu'on peut choisir.
    static std::vector<std::string> available();

    /// `shown` : ce que montre celui qui demande, et qui reste là tant que la nouvelle ambiance n'est pas
    /// prête. Nul si l'image ne se lit pas ; la raison est écrite une fois au journal.
    const SurroundingLight* get(const std::string& name, std::string& shown);
    void release();

private:
    /// Pixels en demi-précision, quatre valeurs par point.
    struct Picture { int width = 0, height = 0; std::vector<std::uint16_t> pixels; };
    struct Making {
        std::future<Picture> reading;       ///< invalide : ambiance calculée par BBFx
        Picture photo;                      ///< lue, en route vers la carte
        std::optional<gl::Sending> sending;
        GLuint picture = 0, sharp = 0, reader = 0;
        int step = 0;
        unsigned long frame = 0;            ///< dernière image où elle a avancé
        std::unique_ptr<SurroundingLight> light;
        ~Making();
    };
    static Picture readRadiance(const std::string& text);
    std::unique_ptr<Making> begin(const std::string& name) const;
    /// Un pas de plus. Vrai quand c'est fini.
    bool advance(Making& making, const std::string& name);

    std::map<std::string, std::unique_ptr<SurroundingLight>> mReady;
    std::map<std::string, std::unique_ptr<Making>> mMaking;
    gl::Program mMake{"around_make.frag"}, mSoften{"around_soften.frag"};
};

} // namespace bbfx
