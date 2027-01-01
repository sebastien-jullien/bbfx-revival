#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

/// Petits dessins animés pour panneaux de lumière. Sur un mur, ils se calculent à la place demandée ; sur une dalle de cinq
/// cellules de côté, où un trait oblique ne se lit plus, ils sont faits point par point.
struct LightDrawing {
    int kind = 0;                   ///< rang dans `names`
    double moment = 0.0;            ///< un dessin bouge une fois par tour ; le décompte change de chiffre
    int from = 4;                   ///< premier chiffre du décompte
    float edge = 0.1f;              ///< largeur d'une cellule : le bord s'étale dessus

    static const std::vector<std::string>& names();
    /// Prépare ce qui est commun à toutes les cellules.
    void prepare();
    /// Clarté à cette place, de 0 à 1. Le dessin tient dans le carré de -1 à 1, x vers la droite et y vers le haut.
    float at(float x, float y) const;

private:
    float eye(float x, float y) const;
    float cross(float x, float y) const;
    float arrow(float x, float y) const;
    float heart(float x, float y) const;
    float hourglass(float x, float y) const;
    float star(float x, float y) const;
    float digits(float x, float y) const;
    float smile(float x, float y) const;
    float cover(float distance) const;
    /// Demi-largeur d'un trait : plus d'une cellule en tout, sinon il pâlit entre deux.
    float stroke(float half) const;

    using Dots = std::array<std::uint8_t, 5>;       // cinq lignes de cinq points, du haut vers le bas ; le bit 16 est à gauche
    static constexpr float kCoarse = 0.25f;         // une cellule plus large que cela : moins de huit cellules de côté
    void choose();
    float dot(float x, float y) const;

    Dots mDots{};
    float mShift = 0.0f;            // points dont le dessin est décalé vers la droite
    float mPart = 0.0f;             // du tour en cours
    long long mTurn = 0;
    float mA = 0.0f, mB = 0.0f, mC = 0.0f, mD = 0.0f;
};

} // namespace bbfx
