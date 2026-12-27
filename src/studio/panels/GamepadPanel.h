#pragma once
#include "../../input/GamepadManager.h"

#include <array>
#include <functional>
#include <string>

namespace bbfx {

/// v3.5 Lot L — Gamepad visualisation / calibration / learn panel.
///
/// One dockable window that surfaces everything the Lot J/K backend can
/// report: per-gamepad header (name + type + battery), sticks, triggers,
/// buttons, a small 3D gyroscope cube (rotated live from accumulated
/// gyro samples), the touchpad pad with two fingers drawn at their
/// actual position and pressure-scaled radius, LED colour picker,
/// rumble/trigger-rumble/LED test buttons, gyro calibration flow, and
/// the name of the control last moved, as profiles and bindings write it.
///
/// Opened from menu Input > Gamepad... (Ctrl+Shift+G).
class GamepadPanel {
public:
    GamepadPanel();
    ~GamepadPanel();

    void render(bool* open);
    /// Relie la manette comme le dit ce fichier, à la place de ses liaisons d'avant.
    static void applyProfile(const std::string& path);

private:
    // Selected gamepad (index into GamepadManager; -1 = none).
    int mIndex = 0;

    // Accumulated rotation from gyro samples (degrees), decayed softly.
    float mGyroAccumX = 0.0f;
    float mGyroAccumY = 0.0f;
    float mGyroAccumZ = 0.0f;
    double mLastUpdateSec = 0.0;

    // LED picker state (0..1 linear RGB).
    float mLedRgb[3] = { 1.0f, 0.0f, 0.5f };

    // Calibration: 3s countdown before freezing gyro offset.
    bool   mCalibrating     = false;
    double mCalibStartSec   = 0.0;

    // LED cycle test (rotates hue over ~3s once armed).
    bool   mLedCycling      = false;
    double mLedCycleStart   = 0.0;

    GamepadListener mListener;
    std::string mLastMoved;         ///< nom de la dernière commande bougée

    // Renderers ------------------------------------------------------
    void renderHeader(GamepadManager& gm);
    void renderSticks(GamepadManager& gm);
    void renderTriggers(GamepadManager& gm);
    void renderButtons(GamepadManager& gm);
    void renderGyroSphere(GamepadManager& gm, double dt);
    void renderTouchpad(GamepadManager& gm);
    void renderLED(GamepadManager& gm, double now);
    void renderTestButtons(GamepadManager& gm, double now);
    void renderCalibration(GamepadManager& gm, double now);
    void renderPresets();
    void renderNames(GamepadManager& gm);

};

} // namespace bbfx
