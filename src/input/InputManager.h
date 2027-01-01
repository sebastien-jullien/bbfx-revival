#pragma once

#include "KeyboardManager.h"
#include "MouseManager.h"
#include "JoystickManager.h"

namespace bbfx {

class InputManager {
public:
    InputManager();
    static InputManager* instance();

    void capture();
    void handleSDLEvent(const SDL_Event& evt);
    /// Refait un geste d'une prise ; il tient jusqu'à son contraire, ou jusqu'à releasePlayed.
    void play(const std::string& type, int code, const std::string& state, float value);
    void releasePlayed();

    KeyboardManager& getKeyboard();
    MouseManager& getMouse();
    JoystickManager& getJoystick();

private:
    /// Donne le geste aux prises en cours d'enregistrement.
    void note(const SDL_Event& evt);

    static InputManager* sInstance;
    KeyboardManager mKeyboard;
    MouseManager mMouse;
    JoystickManager mJoystick;
};

} // namespace bbfx
