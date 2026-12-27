#pragma once

#include <algorithm>
#include <array>

namespace bbfx {

/// Baisse la taille du rendu quand la carte graphique ne suit plus, et la remonte dès qu'elle le peut
/// (OBJ-360-422). Au plus un changement par seconde ; jamais d'aller-retour : on ne remonte que si le
/// temps prévu à la taille du dessus laisse de la marge.
class AdaptiveScale {
public:
    static constexpr std::array<float, 5> kSteps = {1.0f, 0.85f, 0.72f, 0.6f, 0.5f};
    static constexpr float kTooLong = 15.5f, kComfortable = 12.0f;     ///< millisecondes, pour une image de 16,6

    /// Une image a passé : `gpu` millisecondes de carte graphique, `dt` secondes. Rend l'échelle à employer.
    float advance(float gpu, float dt) {
        mSince += dt;
        if (gpu <= 0.0f) return get();
        // Une seule image longue ne compte pas : il en faut une demi-seconde d'affilée.
        mLong = gpu > kTooLong ? mLong + dt : 0.0f;
        const float grow = mStep > 0 ? kSteps[mStep - 1] / kSteps[mStep] : 1.0f;
        mShort = mStep > 0 && gpu * grow * grow < kComfortable ? mShort + dt : 0.0f;
        if (mSince < 1.0f) return get();
        if (mLong > 0.5f && mStep + 1 < static_cast<int>(kSteps.size())) change(1);
        else if (mShort > 3.0f) change(-1);
        return get();
    }
    float get() const { return kSteps[mStep]; }
    void reset() { *this = {}; }

private:
    void change(int by) { mStep += by; mSince = mLong = mShort = 0.0f; }
    int mStep = 0;
    float mSince = 0.0f, mLong = 0.0f, mShort = 0.0f;
};

} // namespace bbfx
