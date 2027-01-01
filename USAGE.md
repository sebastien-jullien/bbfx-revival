# BBFx — Usage (v3.9.0)

Options, variables, folders and everyday commands, on one page. To learn BBFx, start with the
[user manual](docs/user_manual.md); in French, with [your first show](docs/documentation/demarrer/premier-show.md) and the
[complete documentation](docs/documentation/index.md).

- [Start](#start)
- [Write a video without opening the interface](#write-a-video-without-opening-the-interface)
- [Your files](#your-files)
- [Environment variables](#environment-variables)
- [Keyboard](#keyboard)
- [The console](#the-console)
- [Write a scene in Lua](#write-a-scene-in-lua)
- [Link things together](#link-things-together)
- [Stage lighting](#stage-lighting)
- [Drive BBFx from outside](#drive-bbfx-from-outside)
- [Shared files](#shared-files)
- [Plugins](#plugins)
- [Tests](#tests)

---

## Start

From the root of the repository, in PowerShell:

| Command | Effect |
|---|---|
| `.\bbfx-studio` | Starts the working version (Debug) |
| `.\bbfx-studio -Release` | Starts the fast version |
| `.\bbfx-studio --build` | Configures if needed, compiles, then starts. With `-Release`, the fast version |
| `.\bbfx-studio "D:\shows\my show.bbfx-project"` | Opens a project |
| `.\bbfx-studio --show ignition` | Plays a delivered show |
| `.\bbfx-studio lua\demos\demo_midi_live.lua` | Runs a script |
| `.\run-demo.ps1 demo_geosphere.lua` | Runs a script with the engine alone (`-Build` the first time, `-Release` for the fast version) |

On Linux and in Git Bash: `bash bbfx-studio`, `bash bbfx` and `bash run-demo.sh`, with `--build` and `--release`. From the delivered
folder, call `bbfx-studio` and `bbfx` directly (`.exe` on Windows).

Everything else is passed on to the program:

| Option | Effect |
|---|---|
| `--show <name>` | Opens a show and plays it: `ignition`, `cathedrale`, `neon`, `xray`, `nuee`, `organique`, `regie`, `facade`, `vertige`, `encre`, `lumiere` |
| `--showcase` | Plays every show, one after the other, until **Esc** |
| `--demo <name>` | Opens a technical example, for instance `demo_mesh_morph` |
| `--render <project or show> <file.mp4>` | Writes a video, then quits: see [below](#write-a-video-without-opening-the-interface) |
| `--fullscreen`, `-f` | Starts full screen |
| `--silent` | No sound at all |
| `--default`, `--reset` | Fresh start: no last project, panels back in place. Settings are kept |
| `--clear` | Erases settings, panel layout, recent projects and the GitHub account, and turns the plugins off. Projects are kept |
| `--install <zip or folder>` | Installs a plugin, **without showing its permissions**, then quits |
| `--uninstall <id>`, `--list-plugins`, `--validate-plugin <folder>` | Removes a plugin, lists them, checks one, then quits. The code is 0 when all is well, 1 otherwise |
| `--deep-link <address>` | Follows a `bbfx://` address |

Two options belong to the engine alone (`bbfx`): `--d3d11`, on Windows, draws with Direct3D 11 (the Studio always draws with OpenGL), and
`--dmx` sends to the real lamps **without asking**. Without it, the engine sends nothing to them.

---

## Write a video without opening the interface

```powershell
.\bbfx-studio -Release --render ignition D:\ignition.mp4 --section Drop
.\bbfx-studio -Release --render "D:\shows\mine.bbfx-project" D:\mine.mp4 --size 3840x2160 --fps 60
```

| Option, after `--render` | Effect |
|---|---|
| `--size 1920x1080` | Size of the picture |
| `--fps 60` | Pictures per second |
| `--section Drop` | One section of the score |
| `--bars 9-16` | These bars |
| `--seconds 10` | The first ten seconds |
| `--loop` | A loop without a cut |

[ffmpeg](https://ffmpeg.org) must be installed. The file ends in `.mp4` or `.mov`. In the Studio, the same
thing is **File → Export...** (Ctrl+E).

---

## Your files

On Linux, `Documents\BBFx` is the folder `BBFx` of your documents, and `%APPDATA%\BBFx` is `~/.config/BBFx`.

| In `Documents\BBFx` | Content |
|---|---|
| `projects`, `presets`, `scenes`, `sets` | What you make |
| `mappings` | MIDI mappings |
| `fixtures` | The models of lamps you imported |
| `exports`, `recordings`, `screenshots` | Videos and pictures; takes, and recordings of a lighting desk; captures |
| `videos` | Your videos, once converted |
| `plugins` | Installed plugins |
| `Assistant` | Conversations saved as text |
| `autosave` | The safety copy of a project never saved. Those of the others are next to them, ending in `.autosave` |

| In `%APPDATA%\BBFx` | Content |
|---|---|
| `settings.json`, `imgui.ini`, `set.json` | Settings, panel layout, current set |
| `session.json` | What is needed to resume after a crash |
| `known_code.txt` | The Lua code of projects you have accepted |
| `music` | Tempo and sections found in your tracks |
| `assistant` | Conversations with the assistant, and its working files |
| `bbfx.log`, `crashes` | To join to a problem report |

The `.bbfx` folder of your user folder keeps the history of the console and [shared files](#shared-files). Nothing
is written in the folder of the program.

---

## Environment variables

| Variable | Effect |
|---|---|
| `BBFX_USER_DIR=D:\try` | Moves all the folders above elsewhere: yours stay untouched |
| `SDL_AUDIO_DRIVER=dummy` | No sound, played or heard. A show still follows its track |
| `BBFX_MIDI=off` | No MIDI |
| `BBFX_CAMERA=off` | No camera: a film plays in its place |
| `BBFX_DMX=off` | Nothing goes to the lamps, nothing is received. With `local`, nothing leaves this PC |
| `BBFX_DMX_PORT=47600` | Art-Net on this port and sACN on the next one, for a try beside another lighting program |
| `BBFX_LANGUAGE=en` | The language of the interface, for this launch: `en` or `fr` |
| `BBFX_COMMAND_PORT=33196` | Another command port, to run two BBFx at once |
| `BBFX_NO_GPU_SIM=1` | Computes the particles of `GpuParticleNode` on the processor, to compare |
| `BBFX_GL_DEBUG=1` | Writes in the log what the graphics driver refuses |
| `BBFX_DEBUG_LOG=1` | More details in the terminal |
| `BBFX_DEV=1` | Adds the window of the automatic interface tests to the View menu |

```powershell
$env:BBFX_USER_DIR = "D:\try"; .\bbfx-studio     # until this PowerShell window is closed
```

```sh
BBFX_USER_DIR=~/try bash bbfx-studio             # Linux: for this launch only
```

---

## Keyboard

| Key | Effect |
|---|---|
| **Ctrl+Shift+H** | Gallery |
| **Ctrl+N / O / S / E** | New, open, save, export |
| **Ctrl+Z / Y** | Undo, redo |
| **Ctrl+,** | Settings |
| **Ctrl+I** | Assistant |
| **F2** … **F9** | Console, Inspector, Timeline, Performance Mode, Presets, Node Editor, Scene Hierarchy, Effect Rack |
| **F11** | Output full screen |
| **Space** | Play or pause |
| **Ctrl+Space** | Add a node |
| **Ctrl+L** | Link the two selected nodes |
| **Ctrl+C / V / D / G** | Copy, paste, duplicate, group |
| **Ctrl+Shift+P** | Command palette |
| **Ctrl+Shift+L** | Learn Panel: link a knob, a button or a key to any setting |
| **Ctrl+Shift+O / S / M / N** | Output Manager, Surface Editor, Master View, Network |
| **Ctrl+Shift+D** | Lights: lamps, light desk, boxes |
| **Ctrl+Shift+B** | Blackout of the lamps |
| **Ctrl+Shift+1** | PANIC ALL |
| **Esc** | One thing at a time: closes the menu, cancels the gesture, leaves the mode, clears the selection. Never closes the Studio |

The full list is in **Help → Keyboard Shortcuts**.

---

## The console

**F2**. Enter runs the line, **Tab** completes a command or the name of a node, the arrows bring back earlier
lines, **Multi-line** writes a block that **Shift+Enter** runs. Start with `return` to see a value.

```lua
help()                            -- the basic commands
graph()                           -- nodes and links
ports("cube")                     -- inputs and outputs of the node "cube"
set("cube", "position.y", 10)     -- gives a value
return dbg.fps()
```

The `dbg` commands do everything the interface does. They answer in the terminal, not in the panel;
`dbg.help()` lists them there.

| Command | Effect |
|---|---|
| `dbg.create("LFONode", "wave")` | Creates a node |
| `dbg.link("wave", "out", "cube", "position.y")` | Links two nodes |
| `dbg.set("wave", "frequency", 0.5)` | Sets an input, which a link can drive |
| `dbg.set_param("cube", "mesh_file", "torus.mesh")` | Changes a setting, always given as text |
| `dbg.get("wave", "out")` | Reads a value |
| `dbg.list()`, `dbg.inspect("cube")` | All nodes, one node |
| `dbg.preset("feedback_organic")` | Opens an effect or a preset |
| `dbg.delete("cube")` | Deletes a node |
| `dbg.save(path)`, `dbg.load(path)`, `dbg.new()` | Projects |
| `dbg.screenshot("picture.png")` | Saves the picture |

`dbg.create` acts between two frames. `dbg.link`, `dbg.set` and `dbg.set_param` wait for a node that was just
created; `dbg.get` does not.

All the commands, more than 600: [dbg reference](docs/documentation/reference/dbg.md). The functions of the engine:
[bbfx reference](docs/documentation/reference/api-lua.md) (both in French).

---

## Write a scene in Lua

Save this file as `lua\demos\my_scene.lua`, then run `.\bbfx-studio --build lua\demos\my_scene.lua`: the
build copies `lua/` next to the program. A `.lua` file can also be dropped on the window.

```lua
dbg.create("SceneObjectNode", "ball")
dbg.set_param("ball", "mesh_file", "Geosphere8000.mesh")
dbg.create("PerlinFxNode", "noise")
dbg.link("ball", "entity", "noise", "entity")     -- the effect works on this object
dbg.create("LFONode", "wave")
dbg.set("wave", "frequency", 0.5)
dbg.set("wave", "amplitude", 0.1)
dbg.set("wave", "offset", 0.15)
dbg.link("wave", "out", "noise", "displacement")
```

Effects, scenes and shows that follow the music have their own short way of writing, `lua/show.lua`. Start from
`lua/presets/laser_fan.lua`, `lua/scenes/crystal_cave.lua` or `lua/shows/ignition.lua`, and read
[writing a preset](docs/documentation/developpeurs/ecrire-preset.md) (in French).

---

## Link things together

**An effect on an object.** The object gives `entity`, the effect receives it. Several effects can share an
object: the last picture or material linked is the one on top, and turning it off shows the one below.

**A picture on an object.** A node that makes a picture (`TheoraClipNode`, `TextureBlendNode`,
`NoiseTextureNode`, `SpectrogramTextureNode`…) is linked to `material_source`, on the object itself or on a
`MaterialBridgeNode`, which adds the choice of its lighting (`unlit`, `lit`, `emissive`):

```lua
dbg.create("TheoraClipNode", "clip")
dbg.create("SceneObjectNode", "ball")
dbg.link("clip", "material_ready", "ball", "material_source")
```

**A button that opens a gesture.** `JoystickRouterNode` lets an axis through only while a button is held
(`hold_gate`), or gives a pulse (`press_trigger`), or a switch (`toggle`).

**LEDs by Art-Net.** `ArtnetVideoMapperNode` turns a picture into pixels, on as many universes as needed. Nothing leaves
before **Send to the lamps**, in the [Lights panel](#stage-lighting):

```lua
dbg.create("ArtnetVideoMapperNode", "leds")
dbg.set_param("leds", "target_ip", "192.168.1.42")     -- empty: the universes of the project
dbg.set_param("leds", "pixel_count_x", "16")
dbg.set_param("leds", "pixel_count_y", "16")
dbg.set_param("leds", "pixel_layout", "serpentine_horizontal")
dbg.set_param("leds", "pixel_format", "RGBW")
```

In the Node Editor, the color of a pin says what it carries: green for an object or a source, orange for a
material, magenta for a picture, yellow for a pulse, white for a number.

Sharing pictures with other programs (Spout, NDI) is not included in the delivered version: their nodes exist,
and say so.

---

## Stage lighting

**Connect → Lights** (**Ctrl+Shift+D**) holds the light desk, the lamps, their addresses and the boxes of the network. The whole
chapter: [Stage lighting](docs/user_manual.md#28-stage-lighting).

Eight moving heads and a wave of light that runs along them:

```lua
dbg.create("FixtureNode", "beams")
dbg.set_param("beams", "profile", "bbfx/beam-head")
dbg.set_param("beams", "count", "8")
dbg.set("beams", "tilt", 30)
dbg.create("LightPatternNode", "run")
dbg.set_param("run", "pattern", "wave")
dbg.link("run", "light", "beams", "light")
```

The gestures of the desk, from the console or a script. The answer is `false` when a gesture is not understood:

```lua
bbfx.light("master:0.8")
bbfx.light("look:Chorus@8")     -- in eight beats
bbfx.light("blackout:on")
```

To drive the real lamps: in **Boxes**, say where each universe goes, then press **Send to the lamps**. BBFx asks the first
time, waits for your click each time the project opens, and flashes the whole light four times per second at most. What it sends was
checked on the network of one computer, not yet on a real lamp: try it calmly, well before the show.

---

## Drive BBFx from outside

| Way | How |
|---|---|
| **MIDI, gamepad, keyboard** | **View → Learn Panel**: **Learn**, then move the control |
| **OSC** | `OscInputNode`, or **View → OSC Browser**. [Addresses](docs/documentation/reference/osc.md) (in French) |
| **Light desk** | `/bbfx/light/master 0.8`, `/bbfx/light/blackout`, `/bbfx/light/look "Chorus"`… by OSC |
| **A lighting desk** | Art-Net or sACN, into a `DmxInputNode` or lamps whose **Source** is `network`. **Lights → Boxes → Listen to what arrives** shows what comes in |
| **This PC** | Each line sent to TCP port 33195 is Lua. **File → Settings...** closes it |
| **Another PC** | **Stage → Network**: a password opens the remote control, and lets up to four BBFx follow yours |
| **A web page** | `bbfx://install/<id>`, `bbfx://enable/<id>`, `bbfx://disable/<id>`, `bbfx://run/<id>/<node>` |

```powershell
python lua\shell\client.py                 # BBFx on this PC (on Linux, python3 lua/shell/client.py)
python lua\shell\client.py 192.168.1.20    # another PC: asks for the password
```

---

## Shared files

`bbfx.assets` knows pictures and videos by their SHA-256, so a project can travel without them. BBFx reads two lists
when it starts: `lua/assets/heritage_pack.lua` (712 free pictures) and `lua/assets/video_library.lua` (146 free videos),
each with its author, its license, its address and its SHA-256. The files themselves are not delivered, and BBFx fetches
nothing by itself. Those you download are kept in `.bbfx\cache`, in your user folder; at the next start, the Asset
Browser (**Ctrl+Shift+A**) shows the pictures under **Heritage Pack**. [tools/README.md](tools/README.md) explains how
these lists are made.

```lua
-- in the console, with Multi-line: fetch one picture of the list
local entry = dofile("lua/assets/heritage_pack.lua")["ambientcg_bark004"]
return bbfx.assets.download(entry.source_url, entry.hash_sha256)     -- its place, or an empty text and the error
```

```lua
return bbfx.assets.entry_count()                                     -- number of files known
return bbfx.assets.resolve("ambientcg_bark004")                      -- its file name
return bbfx.assets.compute_sha256("resources/video/bombe.ogg")
```

A download is accepted only in `https`, up to 500 MB, and if the SHA-256 is the one expected.

---

## Plugins

**Plugins → Manage...** turns them on and off. Drop a `.zip` on the window to install one: BBFx shows the permissions
it asks for, and waits. **File → Export Plugin** makes one from a scene, a selection of nodes or a set of outputs. To
write one: [plugin guide](docs/plugin-authoring-guide.md), [API](docs/plugin-api.md),
[security model](docs/sandbox-security.md).

---

## Tests

```powershell
.\bbfx-tests -Build                # the first time
.\bbfx-tests                       # everything, Debug and Release
.\bbfx-tests -Only presets,ui      # some stages
.\bbfx-tests -Config Release       # one version
```

On Linux: `bash bbfx-tests`, with `--build` and `--only presets,ui`. It tests Release; add `--config Both` for Debug as well.

The report is written in `build/tests`. The stages are described in the [README](README.md#tests).
