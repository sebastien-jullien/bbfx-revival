# BBFx gamepad mapping guide

BBFx reads every gamepad that SDL3 knows :
**PlayStation 4 / 5**, **Xbox One / Series**, **Switch Pro** and any
generic controller with stick + trigger + button inputs.

This guide covers :
- Setup (plug, detect, visualise)
- Shipped mapping profiles
- Haptic feedback best practices
- Gyro → camera tricks
- Touchpad gestures

## Setup

1. Plug the controller via USB or pair Bluetooth.
2. **Connect > Gamepad...** (Ctrl+Shift+G) opens the visualiser. Sticks,
   triggers, buttons, gyroscope sphere, touchpad fingers, LED color
   picker and battery bar are all live.
3. In the Studio Console : `print(bbfx.gamepad.count())`.

## Shipped profiles

Open the **Gamepad** panel, choose a **Mapping preset**, then press **Apply preset**. The three shipped
profiles drive the eight faders and the sixteen pads of the Performance Mode, so they work in every
project : give a node input to a fader and an action to a pad, and the controller plays them. Pushing a
stick up raises its fader ; a stick at rest leaves its fader in the middle.

| Control | PS5 DualSense — VJ default | Xbox — DJ setup | Switch Pro — Performance |
|---|---|---|---|
| Left stick, X / Y | faders 3 / 4 | faders 1 / 2 | faders 1 / 2 |
| Right stick, X / Y | faders 5 / 6 | faders 3 / 4 | faders 3 / 4 |
| Left / right trigger | faders 1 / 2 | faders 5 / 6 | pads 11 / 12 |
| Bottom, right, left, top buttons (`buttonA`, `B`, `X`, `Y`) | pads 1 to 4 | pads 1 to 4 | pads 1 to 4 |
| Directional pad : up, right, down, left | pads 5 to 8 | — | pads 5 to 8 |
| Left / right bumper | — | pads 5 / 6 | pads 9 / 10 |

A pad plays on the page that is shown. Applying a profile replaces the gamepad bindings of the project
and leaves MIDI and keyboard alone.

A profile is a text file of `resources/mappings/`. A target is written `node.input`, or
`performance.fader1` to `performance.fader8` and `performance.pad1` to `performance.pad16`. The
gyroscope and the touchpad are read with a `GamepadNode`, or in Lua (see below).

## Haptic feedback

All three families support rumble via `bbfx.gamepad.rumble(idx, low,
high, durationMs)`. Best practices :

- **Beat-driven** : call `rumble(0, 0.6, 0.9, 120)` inside a
  `bbfx.tempo.onNextBeat` callback. 120 ms is short enough to avoid
  overlap at 120 BPM.
- **Accent hits** : longer rumble (500 ms) for bar boundaries or
  chord changes.
- **Stop on disable** : always call `stopRumble(idx)` in your
  plugin's `onDisable` hook — a vibrating controller after unload
  is a bug.

**Trigger haptics (PS5 only)** : `rumbleTriggers(idx, left, right,
durationMs)`. Use for tension ramps (hold trigger longer = stronger
vibration).

## Gyro → camera

The gyroscope returns degrees/s. For a live link, wire the gyro outputs of a `GamepadNode` to the
rotation inputs of an object or a camera. From Lua :

```lua
-- In the console, once. Values are already filtered.
local gx, gy, gz = bbfx.gamepad.getGyro(0)
dbg.set("object", "rotation.x", gy)   -- pitch
dbg.set("object", "rotation.y", gx)   -- yaw
dbg.set("object", "rotation.z", gz)   -- roll
```

**Calibration** : Gamepad panel → **Calibrate gyro** : hold the
controller flat, hit the button, 3-second countdown, and the gyro
rest pose is zeroed. Persist a new calibration per user.

## Touchpad (PS4 / PS5)

```lua
local t = bbfx.gamepad.getTouchpadFingers(0)
if t.count > 0 and t.fingers[1] then
    dbg.set("mixer", "fade", t.fingers[1].x)
end
```

Typical VJ uses :
- **1 finger, X axis** → fader / crossfader.
- **2 fingers, distance** → scale / zoom.
- **Finger pressure** → intensity.

## LED color sync

PS5 has an addressable light bar around the touchpad. Use it for
visual feedback :

```lua
-- Pulse red on the kick, blue on the snare.
bbfx.tempo.onSubdivision(4, function()
    local beat = bbfx.tempo.getBeat() % 4
    if beat < 1 then bbfx.gamepad.setLED(0, 255, 0, 0)
    else             bbfx.gamepad.setLED(0, 0, 0, 255) end
end)
```

## Learn mode

Two places learn a gamepad control:

- **Learn Panel** (Ctrl+Shift+L): choose a node and one of its inputs, start learning, then move the
  stick, trigger, button or D-pad you want. The first control that moves is kept, with the range of
  the input it drives.
- **Effect Rack** (F9): press the **G** button of an effect, then a gamepad button. That button
  switches the effect on and off.

The Gamepad panel shows every control live, and "Last control moved" names the one you just used.

## Battery

```lua
local pct   = bbfx.gamepad.getBatteryPercent(0)   -- -1 if unknown
local state = bbfx.gamepad.getBatteryState(0)      -- "OnBattery" / "Charging" / ...
if pct >= 0 and pct < 20 then
    print("Low battery : " .. pct .. "%")
end
```

## Troubleshooting

- **Multiple controllers : which index ?** The Gamepad panel combo
  lists all connected devices with their SDL type (PS5 / Xbox /
  SwitchPro / Generic). Index 0 is always the first plugged.
- **Gyro values drift while controller is still** : call
  `calibrateGyro(0)` once at startup (or every user-visible boot).
- **Rumble doesn't work** : some Xbox controllers need an
  up-to-date driver. Older generic USB pads have no rumble support
  — BBFx returns `false` from `rumble()` silently.
