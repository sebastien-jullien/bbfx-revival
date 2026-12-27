# BBFx Demos

## BBFx Studio v3.6.0 (GUI Application)

Launch the graphical studio interface, from any folder. The Gallery opens: the demos below are its **Technical Examples** page, also under **File → Open Demo**:
```
bbfx-studio.exe
```

**CLI arguments:**
- `--default` — Load default project
- `--reset` — Reset settings to defaults
- `--clear` — Start with empty graph
- `--fullscreen` — Start in fullscreen
- `--d3d11` — `bbfx.exe` only: Direct3D 11 instead of OpenGL 3+
- `--show <name>` — Play a show: ignition, cathedrale, neon, xray, nuee, organique, regie, facade
- `--showcase` — Every show, one after the other, until **Esc**
- `--render <show or project> <file.mp4>` — Write a video without opening the interface; `--size 1920x1080`, `--fps 60`, `--section Drop`, `--bars 9-16`, `--loop`
- `--silent` — No sound

**Panels:**
- **Viewport** — Live OGRE render, resizable, FPS/resolution/mode overlay
- **Node Editor** — Interactive DAG: drag pins to create links, Delete to remove, color by type, real-time port values, flow animation on links
- **Inspector** — Auto-generated widgets from ParamSpec: float sliders, int spinners, bool checkboxes, enum dropdowns, color pickers, vec3 editors, mesh/texture/material/shader/particle/compositor selectors. Rename/delete nodes.
- **Timeline** — Beat/bar markers, chord state blocks, BPM, transport, 8-band audio spectrum
- **Gallery** — Shows, scenes, effects and technical examples with their moving previews; plays, explains or adds them
- **Music**, **Look**, **Performance Meter** — The track and its analysis, the final image, what each node costs
- **Preset Browser** — 48 effects in 8 families, 20 scenes, your own presets, and the 99 earlier presets under **Classics**; search bar, drag-drop to viewport/node editor. (Assets — Meshes, Textures, Particles, Compositors, Shaders, Materials — live in the separate **Asset Browser**, Ctrl+Shift+A.)
- **Console** — Lua REPL + debugger commands (`dbg.help()`, `dbg.list()`, `dbg.inspect()`, etc.)
- **Set Editor** — Setlist of the show (View menu)
- **Compositor Stack** — List of active CompositorNodes, drag-reorder, inline params, solo/bypass
- **Performance Mode** — F5 toggle, fullscreen viewport with compositors active, 4x4 trigger grid (7 action types, pages, colors, momentary/toggle), 8 faders (learn mode, range, labels), VU meters, BPM overlay, beat flash, PANIC button

There are ~30 dockable panels/windows in all. In addition to the above: **Asset Browser** (Ctrl+Shift+A), **Scene Hierarchy**, **Material Editor**, **Effect Rack**, **Shader Gallery**, **Output Manager** (Ctrl+Shift+O, multi-output/zone routing), **Master View**, **Surface Editor** (Ctrl+Shift+S, projection mapping/warp), **MIDI Mapping** & **MIDI Activity**, **OSC Browser**, **Gamepad** (Ctrl+Shift+G), **Learn Panel** (Ctrl+Shift+L), **Plugin Manager** (Ctrl+Shift+X), **Plugin Errors** (Ctrl+Shift+E), **Community Browser** (Ctrl+Shift+C), **Author Profile**, **Undo History**, and the **Command Palette** (Ctrl+Shift+P).

**Keyboard shortcuts:**
- **F2** Console, **F3** Inspector, **F4** Timeline, **F6** Preset Browser, **F7** Node Editor, **F8** Scene Hierarchy, **F9** Effect Rack
- **F5** — Toggle Design ↔ Performance Mode
- **Space** — Play / Pause
- **Delete** — Delete selected nodes and links
- **Ctrl+N / O / S / E** — New, open, save, export
- **Ctrl+Z / Ctrl+Y** — Undo, redo
- **Ctrl+C / V / D** — Copy, paste, duplicate
- **Ctrl+1-9** / **1-9** — Store / recall a view of the graph
- **Ctrl+Q** — Quit
- **ESC** — Leave the current mode or selection. Never closes the Studio

The full list is in **Help → Keyboard Shortcuts**.

**Node types:**

The full, authoritative list is the registry in `src/studio/StudioApp.cpp::initNodeTypeRegistry()`. Grouped highlights:

- **Shows (v3.6.0):** SceneNode, ShotNode, MusicNode, StepSequencerNode, ControlsNode, PaletteNode, EnvironmentNode, LightRigNode, SwarmNode, GpuParticleNode, TextNode, RibbonNode, SculptNode, DeformNode
- **Core:** RootTimeNode, LuaAnimationNode, AccumulatorNode, SubgraphNode
- **Animation:** AnimationStateNode (plays a skeletal or vertex animation of an upstream rigged mesh — ninja/robot/fish)
- **Temporal:** LFONode, RampNode, DelayNode, EnvelopeFollowerNode
- **FX:** PerlinFxNode, ShaderFxNode, WaveVertexShader, ColorShiftNode, TextureBlitterNode, PostProcessNode
- **Scene/Studio:** SceneObjectNode, LightNode, ParticleNode, CameraNode, CompositorNode, SkyboxNode, FogNode, MathNode, MapperNode, MixerNode, SplitterNode, BandSplitNode, TriggerNode, BeatTriggerNode
- **Audio:** AudioCaptureNode, AudioAnalyzerNode, BeatDetectorNode
- **Texture/Material:** TextureNode, MaterialNode, TextureSetNode
- **I/O & Control (v3.3+):** MidiInputNode, MidiOutputNode, OscInputNode, OscOutputNode, ArtnetOutputNode, ArtnetInputNode, NdiOutputNode, SpoutOutputNode, TextureShareOutputNode, GamepadNode, JoystickRouterNode, WarpNode, BlendNode
- **VJ / Video / Texture compositing (v3.5.2):** FullscreenOverlayNode, TextureCycleNode, TextureBlendNode, VideoCrossfadeNode, VideoLibraryNode, TheoraClipNode, BillboardLayerNode, MaterialAnimNode, TextureFeedbackNode, VideoSlicerNode, MultiTextureBankNode, NoiseTextureNode, SpectrogramTextureNode, ArtnetVideoMapperNode, MaterialBridgeNode, GrayscaleNode

**Debugger commands (Console panel):**
```
dbg.help()                              -- Show all commands
dbg.create("PerlinFxNode", "mynode")    -- Create node
dbg.delete("mynode")                    -- Delete node
dbg.preset("perlin_pulse")             -- Instantiate preset
dbg.link("a", "out", "b", "in")       -- Create link
dbg.set("node", "port", 1.5)          -- Set port value
dbg.get("node", "port")               -- Get port value
dbg.list()                             -- List all nodes
dbg.inspect("node")                    -- Detail a node
dbg.test()                             -- Run automated test suite
dbg.screenshot("path.png")            -- Capture viewport
```

---

## Headless Demos (CLI)

```
bbfx.exe lua/demos/demo_xxx.lua
```

`demo_midi_live`, `demo_osc_control`, `demo_dual_output`, `demo_multi_output`, `demo_projection_mapping` and `demo_network_sync` need the Studio (`bbfx-studio.exe lua/demos/…`): launched with `bbfx.exe`, they say so and stop.

Press **ESC** to quit any demo.

---

## demo_geosphere.lua (v2.3)

**The signature BBFx effect.** An ogre head with Perlin noise vertex deformation, rotating in 3D with orbital camera.

- **What you see:** An ogre head deforming organically via Perlin noise, rotating slowly
- **Controls:** Up/Down = adjust displacement, Left/Right = rotation speed, Joystick axis 1 = Perlin displacement
- **Note:** The "geosphere" name is historical — the mesh used is ogrehead.mesh. In 2006, this was applied to a geosphere mesh

---

## demo_particles.lua (v2.3)

**Particle systems demo.** An ogre head surrounded by OGRE particle effects.

- **What you see:** An ogre head with particle effects (if particle templates are available in resources)
- **Controls:** ESC to quit

---

## demo_video.lua (v2.4/v2.8)

**Theora video playback.** A video plays on a billboard in front of the camera.

- **What you see:** The `bombe.ogg` video playing as a dynamic texture on a billboard
- **Controls:** P = play/pause, R = rewind, B = toggle reverse direction
- **Requires:** `resources/video/bombe.ogg` and `resources/video/bombe_reverse.ogg`

---

## demo_v25.lua (v2.5)

**Animator Avance demo.** Demonstrates the full v2.5 feature set: temporal nodes, spline animation, presets, declarative graph.

- **What you see:** An ogre head with Perlin deformation driven by LFO + RampNode (pulsing effect), with a secondary object animated on a spline path
- **Controls:** `[`/`]` = LFO frequency, P = play/pause spline animation, R = reset, N = next texture preset
- **Features shown:** LFONode, RampNode, Animation spline, PerlinPulse preset, declarative `build()` style

---

## demo_declarative.lua (v2.5)

**Declarative graph style.** Shows how to build an animation graph in < 15 lines of Lua.

- **What you see:** An ogre head with LFO-driven Perlin displacement (same visual as demo_v25 but with minimal code)
- **Controls:** `[`/`]` = LFO frequency
- **Purpose:** Demonstrates the `build({nodes, links})` declarative API

---

## demo_shell.lua (v2.6)

**Interactive shell demo.** REPL console + TCP shell server + hot reload.

- **What you see:** An ogre head with LFO-driven Perlin, plus an interactive console prompt (`bbfx>`)
- **Controls:** Type Lua expressions at the `bbfx>` prompt
- **Commands:** `graph()`, `ports("name")`, `set("name","port",val)`, `help()`, `quit()`
- **TCP:** Connect from another terminal: `python lua/shell/client.py`
- **Hot reload:** `watch("lua/myfile.lua")` to auto-reload on edit

---

## demo_audio.lua (v2.7)

**Audio reactive demo.** Visuals respond to microphone input in real-time.

- **What you see:** An ogre head with Perlin deformation that pulses with the audio level. HUD shows BPM and frequency bands
- **Controls:** H = toggle HUD, `[`/`]` = LFO frequency
- **Requires:** A microphone connected to the system. Play music near the mic to see the effect
- **Note:** If no microphone is detected, the demo runs silently with no audio modulation

---

## demo_gpu.lua (v2.8)

**GPU shader demo.** Perlin noise on GPU via GLSL vertex shader.

- **What you see:** An ogre head with GPU-accelerated Perlin deformation + audio reactive modulation + profiler overlay
- **Controls:** H = toggle HUD, P = toggle profiler, `[`/`]` = displacement
- **Requires:** OpenGL 3.3+ GPU, microphone (optional)

---

## demo_production.lua (v2.9)

**Production pipeline demo.** Record a session, replay it offline, export PNG frames.

- **What you see:** An ogre head with Perlin deformation + audio. Console shows pipeline commands
- **Controls:**
  - R = start/stop recording inputs (dated file in `Documents\BBFx\recordings`)
  - P = replay the last take in offline mode (60fps fixed)
  - E = toggle PNG export on/off during replay
- **Pipeline:** Perform live (R) -> Stop recording (R) -> Replay offline (P) -> Toggle export with E -> Press E again to stop -> Quit with ESC
- **Output:** PNG frames in a dated folder of `Documents\BBFx\exports`
- **Files:** Exported frames are named `frame_000001.png`, `frame_000002.png`, etc.
- **Video conversion:** `ffmpeg -framerate 60 -i frame_%06d.png -c:v libx264 output.mp4`

---

## demo_procedural.lua, demo_rtt.lua, demo_media.lua

- **Procedural** — five computed shapes (plane, sphere, torus, cylinder, SDF blob) and an L-system tree, with noise and fractal textures
- **Render to texture** — a second camera films the head onto a screen of the same scene
- **Media** — a video read by ffmpeg (if installed), an image, an image sequence, a GIF and an OBJ model
