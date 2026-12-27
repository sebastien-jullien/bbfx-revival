#pragma once

#include <cmath>
#include <utility>

namespace bbfx {

/// Un mouvement régulier dont la vitesse peut changer sans saut (OBJ-361-709) : `at` rend `moment` × `speed`, décalé de ce
/// qu'il faut pour continuer d'où on était. Un retour en arrière, un saut ou un départ oublie ce décalage : à vitesse tenue,
/// le même moment rend toujours la même allure. `turning` : le mouvement se répète à chaque tour ; dès que la vitesse est
/// tenue, il rejoint le battement en avançant de moitié plus vite ou moins vite, sans jamais reculer.
class Pace {
public:
    double at(double moment, double speed, bool turning = false) {
        const double before = std::exchange(mMoment, moment), was = std::exchange(mSpeed, speed);
        if (moment < before || moment > before + kJump) mShift = 0.0;
        else if (was != speed) mShift += before * (was - speed);
        else if (turning) {
            mShift -= std::round(mShift);       // un tour entier ne se voit pas
            const double most = 0.5 * (moment - before) * std::abs(speed);
            mShift = std::abs(mShift) <= most ? 0.0 : mShift - std::copysign(most, mShift);
        }
        return moment * speed + mShift;
    }
    void restart() { mMoment = kNever; }

private:
    static constexpr double kJump = 4.0, kNever = 1e18;
    double mMoment = kNever, mSpeed = 0.0, mShift = 0.0;
};

} // namespace bbfx
