#pragma once

#include "../core/Gl.h"

#include <array>
#include <cstdint>
#include <vector>

namespace bbfx {

/// Une image ramenée à quelques points, puis relue sans attendre la carte graphique : elle arrive une ou deux images plus tard.
/// Pendant un export, elle est attendue, pour que deux exports donnent la même chose.
class SmallPicture {
public:
    ~SmallPicture() { release(); }
    /// Chaque point est la moyenne de ce qu'il couvre. `seeThrough` : l'image a des parties transparentes ; `soft`, de 0 à 1 :
    /// ses détails fondent.
    void ask(const Ogre::TexturePtr& picture, int width, int height, bool seeThrough = false, float soft = 0.0f);
    /// Vrai si des points neufs sont arrivés.
    bool collect();
    /// Rouge, vert, bleu, déjà multipliés par ce qu'on en voit, puis ce qu'on en voit ; la ligne du haut d'abord. Vide : rien n'est encore arrivé.
    const std::vector<std::uint8_t>& getPoints() const { return mPoints; }
    /// Rouge, vert, bleu seulement.
    std::vector<std::uint8_t> getColors() const;
    int getWidth() const { return mWidth; }
    int getHeight() const { return mHeight; }
    /// Largeur sur hauteur de l'image lue.
    float getAspect() const { return mAspect; }
    /// Oublie les points, et ce qui est en route n'arrivera pas.
    void forget();
    void release();

private:
    struct Trip { GLuint buffer = 0, watch = 0; int width = 0, height = 0; float aspect = 1.0f; bool pending = false; };
    void arrive(int width, int height, float aspect);

    gl::Program mReduce{"picture_lights.frag"}, mSoften{"picture_lights_soften.frag"};
    gl::Texture mSmall, mSoft;
    std::array<Trip, 3> mTrips;
    std::size_t mNext = 0;
    std::vector<std::uint8_t> mPoints;
    int mWidth = 0, mHeight = 0;
    float mAspect = 1.0f;
    bool mFresh = false;
};

} // namespace bbfx
