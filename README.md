# BBFx — v3.9.0

**A real-time 3D engine and studio for VJs**: music-driven shows, live scenes, video on 3D objects, stage lighting, projection on several screens. Written in modern C++20 on OGRE 14, scriptable in Lua. It is the revival of the 2006 BBFx (BonneBalle Effects).

https://github.com/user-attachments/assets/37d7a251-2c6d-448b-9837-f8ae88202abe

*The end of the trailer. Turn the sound on: the player starts muted. Everything you see is made with BBFx.*

```powershell
.\bbfx-studio --build               # the first time: compiles, then opens the Studio
.\bbfx-studio -Release --showcase   # the fast version: every show, one after the other, full screen
```

On Linux, the same with `bash bbfx-studio --build` and `bash bbfx-studio --release --showcase`, once [the tools are installed](#on-linux).

The Gallery opens first. Click a show to play it full screen with its music, **How it's made** to open it in the editor, **Put your music** to get a show cut on your own track.

| What | In BBFx |
|---|---|
| **Shows** | 11 complete shows with their original music: Ignition, Cathédrale, Néon 2084, X-Ray Day, Nuée, Organique, Régie, Façade, Vertige, Encre, Lumière |
| **Scenes** | 50 scenes that play on any music or on the microphone, all with the same eight controls and four color sets |
| **Effects** | 83 effects in 14 families: drop one, turn its 3 to 6 knobs |
| **Music** | WAV, FLAC, MP3, Ogg. Tempo, first beat, sections, kicks, snares and hats found by themselves |
| **Score** | Sections, scenes, transitions, camera shots, a step sequencer and actions, written on the bars of the track |
| **Picture** | High dynamic range, physical materials, shadows, mirrored floors, mist and beams, 12 moods, camera with real lens settings |
| **Many** | 20,000 copies of a model, 500,000 particles, 3D text, ribbons, sculpted living shapes |
| **Stage lighting** | Moving heads, washes, LED panels, tubes, bars and blinders on their trusses, with their beams in the haze. A library of about 2,000 models. The same show can drive the real lamps, by Art-Net or sACN, once you agree |
| **New worlds** | Endless tunnels that carry your films and divide, six endless places to fly through, real fluids (ink, smoke, paint, oil), point clouds, flat graphics with exact colors |
| **Live camera** | A camera of the PC anywhere a video goes, with your agreement: person cut out, outline, gestures that drive the picture |
| **Volumes** | A picture on each face of a cube, a building or a stage, with ready-made projection mapping projects |
| **Video** | Any file ffmpeg reads, on any object, cut on the beat; several 1080p clips at once |
| **Output** | MP4 with its sound, up to 4K; up to 8 screens with warp and edge blending |
| **Assistant** | Ask in your own words: it builds, sets, searches and explains, inside BBFx, with your Claude Code or Codex subscription, or an API key. Optional |
| **Control** | MIDI, MIDI clock, gamepads, OSC; a lighting desk by Art-Net or sACN; two or more BBFx played together over the network |

![Festival Night, the ELIDY Wall template and Backlit Diamonds](docs/pourquoi_images/stage_lighting.jpg)

*Stage lighting, new in 3.9: the scene Festival Night, the template ELIDY Wall, the scene Backlit Diamonds.*

Version 3.9 is a tribute to EREIMUL, a lighting maker in Rennes, France, and to its ELIDY and PIXELIDY panels. BBFx is not one of its products. What BBFx sends to the lamps was checked on the network of one computer, not yet on a real lamp: [try it calmly before a show](docs/user_manual.md#288-sending-to-the-real-lamps).

The interface is in **French and in English**: it takes the language of your computer, and changes in the settings.

Start with [your first show in twenty minutes](docs/documentation/demarrer/premier-show.md) (in French). Why BBFx exists, and for whom: [Why BBFx](docs/pourquoi_bbfx.md#why-bbfx). The illustrated catalogue of everything delivered is `docs/catalogue/index.html`, to open in a browser.

Under the hood, everything is an **animation graph**: nodes with inputs and outputs, wired in the editor or in Lua, each computed once per frame.

---

**Just want to use it?** Download the package of the latest version from the [Releases](../../releases) page of this repository, unpack it, start `bbfx-studio.exe` (`bbfx-studio` on Linux). Nothing to compile.

## Quick Start

### What you need

- **Windows 10 or 11**, or a recent 64-bit **Linux**: Debian 13 and Ubuntu 24.04 are the ones BBFx is built and tested on. What follows is for Windows; for the other one, see [on Linux](#on-linux).
- **Visual Studio 2019 or 2022** with its C++ tools. The most recent one of the PC is used.
- **[vcpkg](https://vcpkg.io)**, with `VCPKG_ROOT` set to its folder (`C:/vcpkg` when it is not set).
- **Git** and an Internet connection for the first configuration, which downloads and compiles the libraries. It takes a long while, once.
- **[CMake](https://cmake.org)** 3.26 or later. The one of Visual Studio 2019 is too old. `tools\find-cmake.ps1` finds the right one.
- **[ffmpeg](https://ffmpeg.org)**, only to write MP4 files and to read videos other than Theora.

### Build and run

From the root of the repository, in PowerShell:

```powershell
.\bbfx-studio --build                        # Debug: configures if needed, compiles, opens the Studio
.\bbfx-studio -Release --build               # Release: the version to play with
.\bbfx-studio "D:\shows\my show.bbfx-project" # a project
.\bbfx-studio --show ignition                # a delivered show, full screen
.\bbfx-studio --render ignition D:\ignition.mp4 --section Drop
```

In Git Bash, `bash bbfx-studio` takes the same words, and `bash bbfx` starts the engine alone. By hand:

```powershell
$env:VCPKG_ROOT = "C:/vcpkg"
$cmake = .\tools\find-cmake.ps1
& $cmake --preset windows-release                                               # once
& $cmake --build build/windows-release --config Release                         # engine, Studio and tests
& $cmake --build build/windows-release --config Release --target package        # folder and ZIP to give away
```

The programs arrive in `build/windows-release/Release`. They find their files by themselves, from any folder. All options: [USAGE.md](USAGE.md).

### On Linux

From the root of the repository:

```sh
sudo apt install $(sed -e 's/#.*//' tools/linux-packages.txt)                         # tools and headers, once
git clone https://github.com/microsoft/vcpkg ~/vcpkg && ~/vcpkg/bootstrap-vcpkg.sh   # once
export CC=gcc-14 CXX=g++-14                                                           # on Ubuntu 24.04, whose default is GCC 13
bash bbfx-studio --release --build                                                    # compiles, then opens the Studio
cmake --build build/linux-release --target package                                    # the archive to give away
```

The first build compiles the libraries, like on Windows. `ffmpeg` comes from the packages of the system. What differs from Windows is on [one page](docs/documentation/demarrer/linux.md) (in French).

### Where your files are

Projects, takes, exports and plugins are in `Documents\BBFx`; settings and the log in `%APPDATA%\BBFx`. On Linux: `~/Documents/BBFx` and `~/.config/BBFx`. Nothing is written in the folder of the program. `BBFX_USER_DIR` moves both elsewhere, for a try.

---

## What is inside

- **The Studio** — node editor, inspector, timeline, 3D view with gizmos, scene hierarchy, preset and asset browsers, material editor, shader gallery, console, and a **Performance Mode** (F5) with pads, faders and crossfader. Everything can be undone.
- **93 types of nodes** — objects, lights, stage fixtures and trusses, cameras, particles, swarms, text, sculpted shapes, video, textures, shaders, sound, MIDI, OSC, DMX, math and triggers.
- **Ready-made contents** — besides the shows, scenes and effects: 32 picture effects, 98 3D objects, 31 physical materials, 100 presets from earlier versions, 23 project templates and 10 technical examples (**File → Technical Examples**).
- **Playing live** — sets, takes that record your gestures and play them again, a remote control from another PC with a password, and up to four BBFx that follow yours.
- **Stage lighting** — a **Lights** panel with a desk (master, blackout, freeze, looks), the rig and its addresses, the 512 channels of each universe, the boxes of the network, and a recorder for what a lighting desk sends. It reads GDTF, MVR, QLC+ and Open Fixture Library files. Nothing goes to a real lamp until you say yes.
- **Projection** — zones, corners, grid and soft edges for each output, a test card, and a calibration step by step.
- **Plugins** — Lua and GLSL, in a closed space: each one gets only what its permissions name, and you see them before installing.
- **An assistant** — it sees the project and the picture, and works with the same commands as you: 52 tools, one answer undone in one step, and a card to accept before anything that cannot be undone. `bbfx-mcp` gives the same tools to any AI program on this computer that speaks MCP. Both are off until you turn them on.
- **Lua everywhere** — a live console, more than 600 `dbg` commands that drive the Studio like a hand, and a short way to write effects, scenes and shows (`lua/show.lua`).

---

## Architecture

```
Lua: shows, scenes, effects, presets, templates, plugins, demos, tests
    |
sol2 bindings (src/bindings)
    |
C++
  ├── core        Engine (window and frame loop), Animator (graph), nodes, automation, Transport, Score, Stage, Preload, UserPaths
  ├── audio       capture, analysis, beat; Music and TrackMap (the track is the clock)
  ├── video       Theora decoding, on its own thread; ClipOpening, seeking, reverse playback
  ├── fx          deformations, shaders on objects, computed textures, picture effects (PostProcessStack)
  ├── input, midi, osc
  ├── light       models of lamps and their files, universes, Art-Net and sACN, both ways, recordings, desk
  ├── network     local command port, remote access with a password (Door, Secret), show between PCs (ShowLink, LinkClock), HTTP
  ├── media, procedural, record, timing
  ├── mcp         bbfx-mcp, the small program between BBFx and an AI program
  ├── plugin      manifest, permissions, closed space, hot reload, community
  └── studio      the interface: panels, commands (undo), projects, outputs and mapping, gallery
        ├── assistant the tools, the programs that answer, the cards, the conversations
        └── render    HdrChain (image), StageLight (lights and shadows), StageField (beams and panels in the haze), Matter (materials), fonts, shapes
    |
OGRE 14.5 · SDL3 · Dear ImGui · ogre-lua
```

| Folder | Content |
|--------|-------------|
| `src/core/` | `Engine`, `Animator`, `AnimationNode`, `AnimationPort`, `ParamSpec` (13 kinds of settings), `PrimitiveNodes` (clock, Lua node, skeleton animation, accumulator), `AutomationEngine`, `Transport`, `Score`, `Stage` (scenes), `Preload` (nothing that arrives stops the picture), `LiveMaterial`, `ShaderCache`, `KnownCode`, `Meter`, `CrashDump`, `UserPaths` |
| `src/audio/` | `AudioCapture`, `AudioAnalyzer`, `BeatDetector`, `Music`, `MusicPlayer`, `TrackMap`, `MusicNode`, `Sound` (microphone or track) |
| `src/video/` | `TheoraClip`, `TheoraClipNode`, `ClipOpening`, `ReversableClip`, `TextureCrossfader`, `TheoraWriter` |
| `src/fx/` | `MeshFxNode` and the deformations, `ShaderFxNode`, `PostProcessStack`, textures (`TextureBlendNode`, `TextureFeedbackNode`, `NoiseTextureNode`, `SpectrogramTextureNode`…), `Look`, `Atmosphere` |
| `src/input/`, `src/midi/`, `src/osc/` | Keyboard, mouse, gamepads and their profiles; MIDI devices, learning, clock; OSC |
| `src/light/` | `FixtureProfile`, `FixtureLibrary`, `GdtfImport`, `QlcImport` (models of lamps), `LampLayout`, `LightLayer`, `FixtureSignal` (from a light to its channels), `DmxUniverses`, `DmxSender`, `DmxReceiver`, `DmxTape`, `DmxRecorder`, `ArtnetWire`, `SacnWire`, `Desk` |
| `src/network/` | `TcpServer`, `Door`, `Secret`, `ShowLink`, `LinkClock`, `UdpServer`, `ArtnetInput`, `HttpClient`, `WebSocketClient`, `ZipExtractor` |
| `src/media/`, `src/procedural/` | ffmpeg in its own process, images, sequences, 3D models; noise, geometry, signed distance fields, L-systems |
| `src/record/` | `VideoEncoder`, `VideoImport`, `Take`, `InputRecorder`, `InputPlayer`, `VideoExporter` |
| `src/plugin/` | `PluginManager`, `PluginManifest`, `PluginValidator`, `PluginSandbox`, `PluginSandboxApi` (the written list of what a plugin gets), `PluginNode`, `PluginHotReloader`, `CommunityIndex`, `GitHubPublisher` |
| `src/studio/` | `StudioApp`, `StudioEngine`, `NodeTypeRegistry`, `Debugger`, `CommandPort`, `OutputManager`, `SurfaceMap`, warp and blend profiles, `ScoreRunner`, `SharedShow`, `Takes`, `LightRig`, `LightPatch`, `LightLooks`, `LightConsent` |
| `src/studio/nodes/`, `panels/`, `viewport/`, `commands/`, `dialogs/`, `gallery/` | The nodes of the Studio, its panels, the 3D view, undo, dialogs, the gallery and its guide |
| `src/studio/render/` | `HdrChain`, `StageLight`, `StageField`, `FixtureBodies`, `Matter`, `Surroundings`, `Shapes`, `Fonts`, `AdaptiveScale`, `FirstStart` |
| `src/studio/project/` | `ProjectSerializer`, `ShowExporter`, `ExportDialog` |
| `src/studio/assistant/` | `Tools` and `Catalogue` (the 52 tools), `Channel` (local loop), `Provider`, `Programs`, `Service`, `Assistant`, `Conversations`, `Cards`, `Photographer` |
| `src/mcp/` | `Bridge`: MCP on standard input and output |
| `resources/fixtures/`, `tools/fixtures/` | The models of lamps: those written for BBFx, and the catalogue; what makes it |
| `resources/lang/`, `tools/lang/` | The translations; the glossary and the checks |

| In Lua | Content |
|--------|-------------|
| `lua/show.lua` | The short way to write effects, scenes and shows |
| `lua/shows/`, `lua/scenes/`, `lua/presets/`, `lua/templates/` | The contents, all readable and reusable |
| `lua/studio_nodes.lua`, `lua/gallery.lua` | Studio nodes written in Lua; what the gallery opens |
| `lua/plugins/`, `lua/plugin/` | The three example plugins; the six models of the plugin wizard |
| `lua/shell/` | The command port, and what another PC may do |
| `lua/object.lua`, `audio.lua`, `shader.lua`, `video.lua`, `camera.lua`, `animation.lua`, `declarative.lua`, `subgraph.lua`, `sequencer.lua`… | The library of the engine alone, used by the script demos |
| `lua/tests/` | The test suites and their tools (`harness.lua`) |

The whole story, version by version, with the reasons: [docs/architecture.md](docs/architecture.md).

---

## Demos

In the Studio, ten projects show how things work: **File → Technical Examples**, or the page of the same name in the Gallery.

The 22 scripts of `lua/demos` each show one part. Those of the engine alone start with `.\run-demo.ps1 <file>` (add `-Build` the first time, `-Release` for the fast version), those of the Studio with `.\bbfx-studio lua/demos/<file>`. On Linux: `bash run-demo.sh <file> --build` and `bash bbfx-studio lua/demos/<file>`.

| Script | Starts with | Shows |
|------|--------|-------------|
| `demo_audio.lua` | engine | A deformed object that follows the microphone, with levels on screen |
| `demo_compositor_test.lua` | engine | An ogre head without, then with the Bloom effect; keeps three pictures |
| `demo_declarative.lua` | engine | A graph written in a few lines with `build({…})` |
| `demo_dual_output.lua` | Studio | A second window for a projector |
| `demo_gamepad.lua` | Studio | A gamepad turns, deforms and lights a head |
| `demo_geosphere.lua` | engine | An ogre head deformed by Perlin noise, the signature effect of 2006 |
| `demo_gpu.lua` | engine | Perlin on the graphics card, sound and measures on screen |
| `demo_live_protocols.lua` | Studio | MIDI, OSC, Art-Net and texture sharing together |
| `demo_media.lua` | engine | Video, picture, picture sequence, GIF and 3D model read by a script |
| `demo_midi_live.lua` | Studio | A MIDI device drives the graph |
| `demo_multi_output.lua` | Studio | Three outputs with three different warps |
| `demo_network_sync.lua` | Studio | A scene only; to link two PCs, use **Stage → Network** |
| `demo_osc_control.lua` | Studio | OSC messages received on port 9000 |
| `demo_particles.lua` | engine | Several particle systems |
| `demo_procedural.lua` | engine | Noise, shapes, fractals and trees, all computed |
| `demo_production.lua` | engine | Records a session, plays it again and writes its pictures |
| `demo_projection_mapping.lua` | Studio | Two zones, two outputs, warp and soft edge |
| `demo_rtt.lua` | engine | The scene filmed, then shown on a screen in the scene |
| `demo_shell.lua` | engine | Lua console in the terminal, local command port, reloading of scripts |
| `demo_studio.lua` | Studio | The smallest scene, the one the Studio starts from |
| `demo_v25.lua` | engine | Animation, textures and preset written in Lua |
| `demo_video.lua` | engine | A video on a panel |

Two more scripts start with the engine: `bbfx lua/bbfx_minimal.lua`, a single turning object, and `bbfx lua/demo.lua`, which takes a mode (`minimal`, `perlin`, `wave`, `colorshift`, `combined`).

The keys of each one, and the rest: [lua/demos/USAGE.md](lua/demos/USAGE.md).

### Commands from another program

BBFx listens on port 33195 of this PC (**File → Settings...**, **Local command port**). Each line received is Lua:

```bash
python lua/shell/client.py                 # BBFx on this PC (python3 on Linux)
python lua/shell/client.py 192.168.1.20    # on another PC: asks for the password chosen in Stage > Network
```

---

## Lua Example

```lua
-- Minimal rotating scene node. Global names: `object`, `audio` and `shader` below need them.
engine   = bbfx.Engine.instance()
scene    = engine:getSceneManager()
animator = bbfx.Animator.instance()

local node = scene:getRootSceneNode():createChildSceneNode("Spinner")

local timer = bbfx.RootTimeNode()
animator:addNode(timer)

local spinner = bbfx.LuaAnimationNode("spin", function(self)
    node:yaw(Ogre.Radian(0.02))
end)
animator:addNode(spinner)
```

```lua
-- Audio-reactive GPU shader, after the lines above
require("object")
require("audio")
require("shader")

local mic  = Audio:start()
local head = Object:fromMesh("ogrehead.mesh")
local s = Shader:load("perlin_deform.glsl", { mesh = head.movable, displacement = 4, frequency = 0.04, speed = 1 })

local modulate = bbfx.LuaAnimationNode("modulate", function()
    s:setUniform("displacement", 4 + mic:getRMS() * 20)
end)
animator:addNode(modulate)
```

---

## Dependencies

Installed by vcpkg:

| Library | Version | Used for |
|------------|---------|---------|
| OGRE | 14.5.2 | 3D rendering |
| SDL3 | 3.4.2 | Window, keyboard, mouse, gamepads, sound |
| Lua | 5.5.0 | Scripts |
| sol2 | 3.5.0 | Lua and C++ together |
| nlohmann-json | 3.12.0 | Projects and settings |
| libtheora, libogg | 1.2.0, 1.3.6 | Video |
| dr_libs | dr_wav 0.14.5 | WAV, FLAC and MP3 |
| stb | 2024-07-29 | Pictures, Ogg Vorbis, fonts |
| rtmidi | 6.0.0 | MIDI |
| assimp | 6.0.4 | 3D models |
| libcurl | 8.19.0 | HTTPS: community, downloads, plugins |
| minizip-ng | 4.1.0 | Plugin archives, lamp files |
| pugixml | 1.15 | Lamp files (GDTF, MVR, QLC+) |

Fetched by CMake: Dear ImGui 1.92.7 (docking), imgui-node-editor, imgui_test_engine and [ogre-lua](https://github.com/sebastien-jullien/ogre-lua) v0.1.0-alpha. Detail and history: [docs/dependencies.md](docs/dependencies.md).

---

## Tests

The whole campaign runs with one command. It uses its own settings folder, makes no sound, and ends with a verdict and a report in `build/tests`. It needs [Python 3](https://www.python.org):

```powershell
.\bbfx-tests -Build                # the first time: compiles what the tests need
.\bbfx-tests                       # Debug and Release
.\bbfx-tests -Only presets,ui      # some stages
```

On Linux: `bash bbfx-tests`, with `--build` and `--only presets,ui`. It tests Release; add `--config Both` for Debug as well.

| Stage | What it checks |
|------|-------------|
| `regression`, `engine`, `demos` | The engine alone: bindings, graph, both examples of this page, and the 22 script demos |
| `autotest` | `dbg.test()`, the internal suite |
| `audio`, `video`, `types`, `presets`, `projects`, `contents`, `tempo`, `graph`, `studio`, `effects`, `plugins`, `performance`, `shortcuts`, `controllers`, `outputs`, `reported`, `delivery`, `show`, `nomic` | `lua/tests/v353_*.lua`: one suite per area |
| `music`, `score`, `scene`, `export`, `light`, `many`, `clips`, `pack`, `matrix`, `gallery`, `remote`, `clock`, `take`, `loading`, `speed` | `lua/tests/v360_*.lua`: what 3.6.0 added, and the license of every delivered file (`pack`) |
| `safety`, `files`, `projection`, `arrivals`, `rate`, `repaired` | `lua/tests/v361_*.lua`: Lua code and plugins, saved files, projected picture, nothing stops the picture, frame rate with outputs, defects repaired |
| `picture`, `keyboard` | `lua/tests/v362_*.lua`: size of the projected picture, Ctrl+Z everywhere |
| `tunnel`, `fluid`, `camera`, `points`, `worlds`, `graphic`, `volumes` | `lua/tests/v380_*.lua`: the new worlds, and the live camera with a stand-in |
| `field`, `bodies`, `library`, `dmx`, `fixture`, `layers`, `desk`, `tools`, `tape` | `lua/tests/v390_*.lua`: stage lighting, from the beam in the picture to the packets, with a stand-in box on this PC |
| `language`, `texts` | Both languages on screen; no text left out, no word outside the glossary; the documentation: links, pictures, names |
| `assistant`, `answers`, `bridge` | The 52 tools; the answers, with a stand-in program and a stand-in service; `bbfx-mcp` |
| `ui-fr`, `studio-fr`, `shortcuts-fr`, `answers-fr`, `camera-fr`, `desk-fr` | The same stages as their namesakes, in French |
| `link` | Two BBFx playing the same show |
| `ui` | Real clicks and keys, through the ImGui Test Engine |
| `startup`, `secondstart`, `port`, `package`, `intact` | Crash and recovery, speed of the second start, local command port, delivered folder on its own, user files untouched |

At each push, the [continuous integration](.github/workflows/ci.yml) compiles the Release version on Windows and on Linux, runs the `regression` stage on both (`ctest --preset windows-release`, `linux-release`), checks the texts and this documentation, then builds the package and starts the Studio and the bridge from it. The other stages need a real graphics card. `tests/benchmark.lua` measures frame time and node cost, `tests/test_longrun.lua` looks for leaks over a long run.

---

## Documentation

| Document | Language | For |
|---|---|---|
| [Complete documentation](docs/documentation/index.md) | French | Everyone: illustrated steps, reference of every node, preset, command and setting, developer guide |
| [User manual](docs/user_manual.md) | English | Playing and building with the Studio, panel by panel |
| [USAGE.md](USAGE.md) | English | Options, variables, folders and everyday commands on one page |
| [Your first show](docs/documentation/demarrer/premier-show.md) | French | A first show in twenty minutes |
| [Why BBFx](docs/pourquoi_bbfx.md) | French, English | What it is for, and what it does not do |
| `docs/catalogue/index.html` | French | Every show, scene, effect, model and material in pictures |
| [Architecture](docs/architecture.md) | French | How it is built, and why |
| [Dependencies](docs/dependencies.md) | French | The libraries, from 2006 to now |
| [Plugin guide](docs/plugin-authoring-guide.md), [plugin API](docs/plugin-api.md), [security model](docs/sandbox-security.md) | English | Writing a plugin |
| [Gamepad guide](docs/gamepad-mapping-guide.md) | English | Gamepads, profiles, vibration, gyroscope |
| [Demos](lua/demos/USAGE.md), [tools](tools/README.md) | English, French | The script demos; what makes the contents |
| [CHANGELOG](CHANGELOG.md), [history](docs/history.md) | English | What changed; each version as it was described when it came out |

---

## History

BBFx was written in 2006 by Sébastien JULLIEN and Thomas LEFORT as a real-time 3D animation engine for demoscene productions: OGRE 1.2, OIS, SWIG, Lua 5.1, SCons on Linux. The revival rewrites it in modern C++20 around the same idea, the animation graph.

| Version | What it brought |
|---|---|
| 2.x | The engine again: graph, sound, GPU shaders, Theora video, live scripting, recording and export |
| 3.0 to 3.2 | The Studio: node editor, inspector, timeline, 3D view, scenes with many objects, performance mode |
| 3.3 "Connect" | MIDI, OSC, projector window |
| 3.4 "Stage" | Up to eight outputs, warp, soft edges, projection mapping, Art-Net |
| 3.5 "Community" | Plugins, gamepads, procedural contents; then the asset library and the VJ tools of 2006 |
| 3.5.3 | Stabilization: everything that was there works |
| 3.6 "Showtime" | Music, score, scenes, a new picture, and eight complete shows |
| 3.6.1 | Corrections |
| 3.6.2 | Corrections, and BBFx on Linux |
| 3.7 "Internationalization & AI Assistant" | French and English, and an assistant that works inside BBFx |
| 3.8 "New Worlds" | Endless tunnels and worlds, fluids, point clouds, flat graphics, volumes, and a live camera |
| 3.9 "Limelight" | Stage lighting: fixtures, beams in the haze, and the real lamps |

---

## License

MIT: see [LICENSE](LICENSE). The contents of `resources/` have their own licenses, all listed in [resources/LICENSES.md](resources/LICENSES.md). The released program also carries the licenses of the libraries it uses, in its `licenses` folder.
