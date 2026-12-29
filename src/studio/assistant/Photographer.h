#pragma once

#include "../../core/Gl.h"

#include <filesystem>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {
class StudioEngine;
}

namespace bbfx::assistant {

/// Des photos de l'image sans faire attendre l'affichage : la carte réduit l'image, la rend trois images plus tard,
/// et un autre fil écrit le fichier.
class Photographer {
public:
    /// Une image en rouge, vert, bleu, ligne du haut d'abord.
    struct Photo {
        int width = 0, height = 0;
        std::vector<unsigned char> pixels;
    };
    using Got = std::function<void(Photo)>;

    ~Photographer();

    /// L'image envoyée au public, au plus large de `width` points.
    void show(int width, Got got) { mAsked.push_back({false, width, std::move(got)}); }
    /// Toute la fenêtre de BBFx, panneaux compris.
    void window(int width, Got got) { mAsked.push_back({true, width, std::move(got)}); }

    /// Une fois par image, entre deux images : rend les photos arrivées.
    void update();
    /// Vrai si une photo de l'image du public attend : cette image se dessine alors sans les repères de l'éditeur.
    bool wantsShow() const;
    /// L'image du public vient d'être dessinée, sans ces repères.
    void showDrawn(StudioEngine& engine);
    /// La fenêtre est dessinée, juste avant d'être montrée.
    void windowDrawn(int width, int height);
    /// À appeler tant que le contexte graphique existe.
    void release();

    /// Écrit une photo en PNG dans un autre fil. Rend vrai si le fichier est bon.
    static std::future<bool> write(Photo photo, std::filesystem::path file);

private:
    struct Asked { bool window; int width; Got got; };
    /// Une place sur la carte : la petite image et le tampon qui la rapporte.
    struct Plate {
        GLuint framebuffer = 0, texture = 0, buffer = 0;
        int width = 0, height = 0, age = 0;
        Got got;                    ///< vide : la place est libre
    };
    /// Réduit ce cadre dans une place libre et demande ses points. `upsideDown` : la première ligne est en bas.
    void take(GLuint framebuffer, int width, int height, int wanted, bool upsideDown, Got got);

    std::vector<Asked> mAsked;
    std::vector<std::unique_ptr<Plate>> mPlates;
    GLuint mSource = 0;             // pour lire la texture de l'image
};

/// Ce qu'on voit sur une photo, en chiffres.
struct Sight {
    double brightness = 0.0;        ///< clarté moyenne, 0 à 255
    double lit = 0.0;               ///< part de l'image au-dessus du noir, 0 à 1
    double burnt = 0.0;             ///< part de l'image au blanc, 0 à 1
    int colours = 0;                ///< couleurs qui comptent
    static Sight of(const Photographer::Photo& photo);
    /// Écart moyen de deux photos de même taille, 0 à 255.
    static double change(const Photographer::Photo& a, const Photographer::Photo& b);
};

} // namespace bbfx::assistant
