#pragma once

#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx {

/// Un mouvement régulier dont la vitesse peut changer sans saut (OBJ-361-709) : `at` rend `moment` × `speed`, décalé de ce
/// qu'il faut pour continuer d'où on était. Un retour en arrière, un saut ou un départ oublie ce décalage : à vitesse tenue,
/// le même moment rend toujours la même allure. `turning` : le mouvement se répète à chaque tour ; dès que la vitesse est
/// tenue, il rejoint le battement en avançant de moitié plus vite ou moins vite, sans jamais reculer. `forgets` : faux pour un
/// mouvement dont chaque tour est différent (un mot, un décompte, des tirages) ; il rejoint alors le battement sans que son
/// numéro de tour ne saute.
/// `moment` peut être une place, où l'on va dans les deux sens : `back` dit alors jusqu'où un recul n'est pas un saut.
class Pace {
public:
    explicit Pace(double back = 0.0) : mBack(back) {}
    double at(double moment, double speed, bool turning = false, bool forgets = true) {
        const double before = std::exchange(mMoment, moment), was = std::exchange(mSpeed, speed);
        if (moment < before - mBack || moment > before + std::max(kJump, mBack)) mShift = 0.0;
        else if (was != speed) mShift += before * (was - speed);
        else if (turning) {
            const double whole = std::round(mShift), rest = mShift - whole, most = 0.5 * (moment - before) * std::abs(speed);
            mShift = (std::abs(rest) <= most ? 0.0 : rest - std::copysign(most, rest)) + (forgets ? 0.0 : whole);      // un tour entier ne se voit pas
        }
        return moment * speed + mShift;
    }
    void restart() { mMoment = kNever; }

private:
    static constexpr double kJump = 4.0, kNever = 1e18;
    double mMoment = kNever, mSpeed = 0.0, mShift = 0.0, mBack;
};

} // namespace bbfx
