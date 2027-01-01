#pragma once

#include "../bbfx.h"
#include <SDL3/SDL.h>
#include <set>

namespace bbfx {

class KeyboardManager {
public:
    KeyboardManager();
    void update();

    bool isKeyDown(SDL_Keycode key) const;
    bool wasKeyPressed(SDL_Keycode key) const;

    void handleEvent(const SDL_Event& evt);
    /// Une touche rejouée par une prise. L'appui se voit pendant toute l'image qui suit.
    void play(SDL_Keycode key, bool down);
    void releasePlayed();

private:
    const bool* mKeyState = nullptr;
    int mNumKeys = 0;
    std::map<SDL_Keycode, bool> mJustPressed;
    std::map<SDL_Keycode, bool> mArriving;      // appuis rejoués, pour l'image suivante
    std::set<SDL_Keycode> mPlayed;              // touches qu'une prise tient enfoncées
};

} // namespace bbfx
