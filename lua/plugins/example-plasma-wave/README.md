# Plasma Wave

A wave in time with the music, and the plasma shader it drives.

## Usage

1. Enable the plugin in the Plugin Manager (Ctrl+Shift+X).
2. In the Presets panel, pick **plasma_wave**: a sphere covered with the plasma, whose colours
   follow a `PlasmaWave` node.
3. To make it follow the sound, link a band of a `BandSplitNode` to the `audio` input of the
   `PlasmaWave` node.

## Ports of `PlasmaWave`

| Port        | Kind   | Range    | Description                                      |
|-------------|--------|----------|--------------------------------------------------|
| `speed`     | input  | 0..10    | Speed, in waves per beat times `scale`           |
| `scale`     | input  | 0.01..1  | Waves per beat                                   |
| `audio`     | input  | 0..1     | Level that pushes the wave forward; link it      |
| `audioGain` | input  | 0..4     | How strongly `audio` pushes                      |
| `value`     | output | -1..1    | The wave                                         |
| `r` `g` `b` | output | 0..1     | A colour that turns with it                      |

## Settings of `shaders/plasma_wave.frag`

| Setting | Default | Description                       |
|---------|---------|-----------------------------------|
| `speed` | 1       | Speed of the waves                |
| `zoom`  | 1       | How many waves fit on the surface |
| `push`  | 0       | Shifts the colours, -1..1         |

No permission is requested: the sound comes through a link.
