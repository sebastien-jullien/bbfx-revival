#include "InputManager.h"
#include "../record/InputRecorder.h"

namespace bbfx {

InputManager* InputManager::sInstance = nullptr;

InputManager::InputManager() {
    assert(!sInstance);
    sInstance = this;
    mJoystick.init();
}

InputManager* InputManager::instance() {
    return sInstance;
}

void InputManager::capture() {
    mKeyboard.update();
    mMouse.update();
    // v3.5 Lot J — advance rumble timers + poll gyro/accel sensors
    // exactly once per frame.
    mJoystick.update();
}

void InputManager::play(const std::string& type, int code, const std::string& state, float value) {
    if (type == "key") mKeyboard.play(static_cast<SDL_Keycode>(code), state == "press");
    else if (type == "axis") mJoystick.playAxis(code, value);
    else if (type == "button") mJoystick.playButton(code, state == "press");
}

void InputManager::releasePlayed() {
    mKeyboard.releasePlayed();
    mJoystick.releasePlayed();
}

void InputManager::note(const SDL_Event& evt) {
    if (!InputRecorder::isAnyRecording()) return;
    const auto each = [](auto&& write) { for (auto* recorder : InputRecorder::recording()) write(*recorder); };
    const auto state = [](bool down) { return std::string(down ? "press" : "release"); };
    switch (evt.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (!evt.key.repeat) each([&](InputRecorder& r) { r.recordKey(static_cast<int>(evt.key.key), state(evt.key.down)); });
        break;
    // La première manette seulement. SDL annonce aussi ses gestes comme ceux d'un joystick simple : à ne pas compter deux fois.
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (mJoystick.isAt(0, evt.gaxis.which)) each([&](InputRecorder& r) { r.recordAxis(evt.gaxis.axis, evt.gaxis.value / 32767.0f); });
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        if (mJoystick.isAt(0, evt.gbutton.which)) each([&](InputRecorder& r) { r.recordButton(evt.gbutton.button, state(evt.gbutton.down)); });
        break;
    case SDL_EVENT_JOYSTICK_AXIS_MOTION:
        if (mJoystick.isAt(0, evt.jaxis.which) && !SDL_IsGamepad(evt.jaxis.which)) each([&](InputRecorder& r) { r.recordAxis(evt.jaxis.axis, evt.jaxis.value / 32767.0f); });
        break;
    case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
    case SDL_EVENT_JOYSTICK_BUTTON_UP:
        if (mJoystick.isAt(0, evt.jbutton.which) && !SDL_IsGamepad(evt.jbutton.which)) each([&](InputRecorder& r) { r.recordButton(evt.jbutton.button, state(evt.jbutton.down)); });
        break;
    default: break;
    }
}

void InputManager::handleSDLEvent(const SDL_Event& evt) {
    note(evt);
    mKeyboard.handleEvent(evt);
    mJoystick.handleEvent(evt);
}

KeyboardManager& InputManager::getKeyboard() { return mKeyboard; }
MouseManager& InputManager::getMouse() { return mMouse; }
JoystickManager& InputManager::getJoystick() { return mJoystick; }

} // namespace bbfx
