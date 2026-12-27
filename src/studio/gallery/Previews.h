#pragma once

#include "../../core/Gl.h"

#include <imgui.h>

#include <future>
#include <map>
#include <string>
#include <vector>

namespace bbfx {

/// Aperçus animés de la galerie. Chacun est une planche `resources/pack/thumbs/<nom>.jpg` de vingt-cinq
/// petites images qui se suivent ; elle est lue à côté, et rendue dès que plus personne ne la regarde.
class Previews {
public:
    static constexpr int kColumns = 5, kRows = 5;
    static constexpr float kRate = 10.0f;       ///< images par seconde
    static constexpr float kRatio = 16.0f / 9.0f;

    struct Frame { ImTextureID texture; ImVec2 from, to; };
    /// L'image à montrer à cet instant ; `texture` est nulle tant que la planche se lit, ou s'il n'y en a pas.
    /// `backAndForth` : l'aperçu repart en arrière au lieu de sauter au début.
    Frame at(const std::string& name, double seconds, bool backAndForth);
    /// À chaque image : prend les planches lues, rend celles qu'on ne regarde plus.
    void update(float dt);
    void clear();
    int loadedCount() const;
    /// Les planches dont la texture ne montre plus leur fichier (essais seulement : tout est relu).
    std::vector<std::string> spoiled() const;

private:
    struct Pixels { int width = 0, height = 0; std::vector<unsigned char> data; };
    struct Sheet {
        std::future<Pixels> reading;
        gl::Texture texture;
        bool ready = false, missing = false;
        float unseen = 0.0f;        // secondes depuis le dernier regard
    };
    static Pixels read(const std::string& file);

    std::map<std::string, Sheet> mSheets;
    int mReading = 0;
};

} // namespace bbfx
