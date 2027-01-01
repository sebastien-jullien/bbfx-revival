# BBFx Demos (v3.9.0)

Two kinds of demos: **ten projects** to open in the Studio, and **22 scripts** to start from a terminal. For the
options of the programs, the keyboard and the console, read [USAGE.md](../../USAGE.md).

## Technical examples

Open them with **File → Technical Examples**, from the **Technical examples** page of the Gallery, or with
`.\bbfx-studio --demo <name>`. Each one is built by its Lua script, `projects/<name>_builder.lua`.

| Name | Shows |
|---|---|
| `demo_studio_base` | The simplest scene: objects, light, camera, one deformation |
| `demo_mesh_morph` | Computed shapes and their deformations |
| `demo_particle_garden` | Particle systems |
| `demo_texture_set` | Pictures that follow and blend into each other, as in the 2006 set |
| `demo_video_wall` | Videos on panels and objects |
| `demo_audio_reactive` | The spectrum of the sound turned into a picture and a relief |
| `demo_shader_lab` | Shaders on objects |
| `demo_vj_full` | A complete VJ setup: videos, textures, feedback, sound |
| `demo_projection_mapping` | Several outputs, each with its warp |
| `demo_anim_joystick` | An animated character driven by the left stick of a gamepad |

`projects/bake_demos.lua` writes them again as `.bbfx-project` files, and `projects/inspect_demos.lua` takes a picture
of each. Both run in the Studio, from the folder of the program.

## Scripts

From the root of the repository:

```powershell
.\run-demo.ps1 demo_geosphere.lua            # engine alone; add -Build the first time, -Release for the fast version
.\bbfx-studio lua\demos\demo_gamepad.lua     # with the Studio
```

On Linux: `bash run-demo.sh demo_geosphere.lua` and `bash bbfx-studio lua/demos/demo_gamepad.lua`.

From the delivered folder: `bbfx.exe lua\demos\demo_geosphere.lua` and `bbfx-studio.exe lua\demos\demo_gamepad.lua`;
on Linux, `./bbfx lua/demos/demo_geosphere.lua` and `./bbfx-studio lua/demos/demo_gamepad.lua`.
Started with the wrong program, a Studio script says so and stops. With the engine alone, **Esc** quits, **F3** shows the
frame rate, **F11** switches to full screen and **F12** saves a picture.

### With the engine alone

| Script | You see | Controls |
|---|---|---|
| `demo_geosphere.lua` | The signature effect of BBFx: an ogre head deformed by Perlin noise, with a turning camera. In 2006 it was a geosphere | **↑ ↓** deformation, **← →** rotation speed; gamepad: vertical axis of the left stick |
| `demo_gpu.lua` | The same deformation computed by the graphics card, pushed by the microphone | **[ ]** deformation, **H** sound levels, **P** measures |
| `demo_audio.lua` | A deformation that follows the microphone, with tempo and frequency bands on screen | **[ ]** speed of the wave, **H** levels |
| `demo_declarative.lua` | A graph written in fifteen lines with `build({ nodes, links })` | **[ ]** speed of the wave |
| `demo_v25.lua` | The temporal nodes: a pulse, an object that follows a curve, a set of textures | **[ ]** speed, **P** play or pause, **R** speed as at the start, **N** next textures |
| `demo_particles.lua` | An ogre head among three particle systems, and two picture effects | **1 2 3** particles, **B** Bloom, **N** black and white |
| `demo_compositor_test.lua` | A head without, then with Bloom. Three pictures are kept in `Documents\BBFx\screenshots` | — |
| `demo_video.lua` | A video on a panel, forward and backward | **P** play or pause, **R** start again, **B** direction |
| `demo_media.lua` | A video read by ffmpeg (if installed), a picture, a picture sequence, a GIF and an OBJ model | — |
| `demo_procedural.lua` | Five computed shapes and a tree, with noise and fractal textures. No file is read | — |
| `demo_rtt.lua` | A second camera films the head onto a screen of the same scene | — |
| `demo_shell.lua` | A Lua console in the terminal (`bbfx>`), open to `python lua/shell/client.py` too (`python3` on Linux) | `graph()`, `ports('name')`, `set('name', 'port', value)`, `reload('script.lua')`, `watch('file.lua')`, `help()`, `quit()` |
| `demo_production.lua` | Records your gestures, plays them again at a fixed step, writes the pictures | **R** record, **P** play again, **E** write pictures |

`demo_production.lua` keeps its takes in `Documents\BBFx\recordings` and its pictures in a dated folder of
`Documents\BBFx\exports` (on Linux, the folder `BBFx` of your documents). To make a film of them:
`ffmpeg -framerate 60 -i frame_%06d.png -c:v libx264 -pix_fmt yuv420p film.mp4`.

Two older scripts are next to this folder: `lua/bbfx_minimal.lua`, a single turning object, and `lua/demo.lua`, which
takes a mode (`minimal`, `perlin`, `wave`, `colorshift`, `combined`; keys **1** to **5**).

### With the Studio

These scripts add their nodes to the project that opens. Start with **File → New Project** in the Studio, or with
`--default`, to see them alone.

| Script | You see | What to do |
|---|---|---|
| `demo_studio.lua` | The camera and the light of an empty scene. The Studio runs it when it starts | — |
| `demo_gamepad.lua` | An ogre head that a gamepad turns, deforms and lights | Left stick, right trigger, button **A**. The gamepad can be plugged in at any time |
| `demo_midi_live.lua` | A deformation driven by MIDI | Move controller CC 1, or type `dbg.midi_inject(1, 0xB0, 1, 64)` in the console |
| `demo_osc_control.lua` | The same, driven by OSC | Send `/bbfx/amplitude` and a number from 0 to 1 to port 9000 |
| `demo_live_protocols.lua` | Nothing in the picture: the terminal tells what arrives by MIDI, OSC and Art-Net, and passes some of it on | Send `/bbfx/preset "name"` to port 8000 |
| `demo_dual_output.lua` | A second window, for a projector | **Stage → Output Manager** |
| `demo_multi_output.lua` | Three windows, each with its own warp | The same; **Ctrl+Shift+1** straightens everything |
| `demo_projection_mapping.lua` | Two zones on two windows, warped, with a soft edge between them, and two saved states of the outputs | The same, and **Stage → Surface Editor** |
| `demo_network_sync.lua` | A ball that goes up and down, to compare two PCs | Start it on both, then **Stage → Network**: one leads, the other follows |
