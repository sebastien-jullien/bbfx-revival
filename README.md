# BBFx — v3.6.0 "Showtime"

**A real-time 3D engine and studio for VJs**: music-driven shows, live scenes, video on 3D objects, projection on several screens. Written in modern C++20 on OGRE 14, scriptable in Lua. It is the revival of the 2006 BBFx (BonneBalle Effects).

```powershell
.\bbfx-studio            # from the root of the repository
.\bbfx-studio --showcase # every show, one after the other, full screen
```

The Gallery opens first. Click a show to play it full screen with its music, **How it's made** to open it in the editor, **Put your music** to get a show cut on your own track.

| What | In 3.6.0 |
|---|---|
| **Shows** | 8 complete shows with their original music: Ignition, Cathédrale, Néon 2084, X-Ray Day, Nuée, Organique, Régie, Façade |
| **Scenes** | 20 scenes that play on any music or on the microphone, all with the same eight controls and four color sets |
| **Effects** | 48 effects in 8 families: drop one, turn its 3 to 6 knobs |
| **Music** | WAV, FLAC, MP3, Ogg. Tempo, first beat, sections, kicks, snares and hats found by themselves |
| **Score** | Sections, scenes, transitions, camera shots, a step sequencer and actions, written on the bars of the track |
| **Picture** | High dynamic range, physical materials, shadows, mirrored floors, mist and beams, 12 moods, camera with real lens settings |
| **Many** | 20,000 copies of a model, 500,000 particles, 3D text, ribbons, sculpted living shapes |
| **Video** | Any file ffmpeg reads, on any object, cut on the beat; several 1080p clips at once |
| **Output** | MP4 with its sound, up to 4K; up to 8 screens with warp and edge blending |
| **Control** | MIDI, MIDI clock, gamepads, OSC, Art-Net; two or more BBFx played together over the network |

Start with [`docs/premier_show.md`](../docs/premier_show.md) (your first show in fifteen minutes) and the illustrated [catalogue](../docs/catalogue/index.html).

Under the hood, everything is an **animation graph**: nodes with inputs and outputs, wired in the editor or in Lua, each computed once per frame.

---

## Features

### Core
- **Animation DAG** — each node computed once per frame, in dependency order
- **Lua scripting** — Lua 5.4+ via sol2 (type-safe, no code generation)
- **OGRE 14.5** — GL3Plus default, D3D11 for the engine alone (`bbfx.exe --d3d11`, Windows), Vulkan (Linux), full resource pipeline
- **SDL3** — Window, keyboard, mouse, gamepad with hotplug support
- **ogre-lua** — Standalone library exposing 50+ OGRE types to Lua (SceneManager, Entities, Particles, Compositors…)
- **Cross-platform** — Windows 10+ and Linux

### Animation Nodes
- **Temporal nodes** — LFONode, RampNode, DelayNode, EnvelopeFollowerNode
- **Catmull-Rom spline** — IM\_SPLINE / IM\_LINEAR modes, looping, play/stop/seek
- **SubgraphNode** — sub-DAG encapsulation with external port interface
- **Preset system** — define, instantiate, save, load
- **Declarative graph builder** — `build({nodes, links})` syntax

### FX Nodes
- **PerlinVertexShader** — CPU 3D Perlin noise mesh deformation
- **PerlinGPU** — GLSL vertex shader, 10–100× faster than CPU version
- **ShaderFxNode** — loads any GLSL shader, auto-parses `uniform float` as input ports
- **TextureBlitter** — manual RGBA texture creation and pixel-level update
- **WaveVertexShader** — sinusoidal vertex displacement
- **ColorShiftNode** — per-frame colour modulation
- **SoftwareVertexShader** — CPU mesh cloning with dynamic vertex buffers

### Audio Reactive
- **AudioCapture** — SDL3 microphone capture, lock-free ring buffer
- **AudioAnalyzer** — Radix-2 Cooley-Tukey FFT, 8 frequency bands
- **BeatDetector** — energy-based onset detection, BPM estimation, 200ms anti-bounce
- **HUD overlay** — real-time BPM + low/mid/high level display

### Video
- **Theora playback** — OggReader → TheoraReader → TheoraBlitter (YUV→RGBA)
- **TheoraClip** — threaded playback via `std::jthread`
- **ReversableClip** — forward/reverse at runtime
- **TextureCrossfader** — manual blend between two texture layers

### Live Scripting
- **REPL console** — non-blocking stdin reader, Lua expression evaluation (`graph`, `ports`, `set`, `reload`, `watch`, `help`, `quit`)
- **TCP remote shell** — WinSock2/POSIX server (port 33195, max 2 clients) + Python client
- **Hot reload** — file watcher, auto-reloads modified Lua files on next frame
- **Logger** — structured logging (info/warn/error), stdout + optional file
- **ErrorHandler** — `pcall` wrapper with `debug.traceback` stack traces

### Production Pipeline
- **InputRecorder** — records keyboard/joystick/audio-beat events to `.bbfx-session` JSON Lines
- **InputPlayer** — replays `.bbfx-session` at correct timestamps
- **Offline mode** — fixed dt (1/fps), renders at max speed without vsync
- **VideoExporter** — captures sequential PNG frames (`frame_000001.png`, …) via `RenderTarget::writeContentsToFile()`
- **End-to-end pipeline** — record → replay offline → export PNG → FFmpeg

### BBFx Studio (v3.0)
- **StudioEngine** — OGRE renders to RenderTexture, shared SDL3/OpenGL context with ImGui
- **Viewport Panel** — live OGRE render with FPS/resolution/mode overlay, dynamic resize
- **Node Editor Panel** — interactive DAG visualization (imgui-node-editor), link create/delete by drag & drop, right-click context menus, color by type, real-time port values
- **Inspector Panel** — float sliders, enum dropdowns, Lua source editor, ShaderFx uniforms, rename/delete
- **Timeline Panel** — beat/bar markers, animated playhead, draggable chord blocks (snap-to-beat), transport controls, BPM, 8-band audio spectrum
- **Preset Browser** — filesystem scan, drag-to-graph instantiation, effect rack with bypass, 8-slot quick access bar
- **Performance Mode (F5)** — fullscreen viewport 80%, 4x4 trigger grid, 8 configurable faders, VU meters, BPM overlay, PANIC button
- **Project Save/Load** — `.bbfx-project` JSON format, auto-save, recent projects
- **Export Dialog** — PNG image sequence at any size and frame rate, computed with an exact time step
- **Package** — self-contained folder and ZIP (`cmake --build … --target package`); Windows installer when NSIS is available, with shortcuts and file associations

### BBFx Studio++ (v3.1)
- **Studio++ completion** — all stubs wired, full feature parity
- **BPM to DAG sync** — beat/beatFrac ports driven by BeatDetector
- **Scene/project separation** — independent scene and project lifecycles
- **Lua source serialization** — full graph state saved in `.bbfx-project`
- **CLI arguments** — `--default`, `--reset`, `--clear`, `--fullscreen`
- **Native Windows file dialogs** — open/save via OS dialogs
- **Console REPL** — `graph`, `ports`, `set`, `help` commands
- **Full keyboard shortcuts** — F1-F8, Space, Ctrl+E/N/O
- **Undo/redo** — Command pattern, Ctrl+Z / Ctrl+Y
- **Node duplication** — Ctrl+D
- **Bookmarks** — Ctrl+1-9
- **Flow animation on links** — animated particles along DAG edges

### BBFx Studio Content (v3.2)
- **ParamSpec system** — 14 typed parameters (FLOAT, INT, BOOL, STRING, ENUM, COLOR, VEC3, MESH, TEXTURE, MATERIAL, SHADER, PARTICLE, COMPOSITOR) with auto-generated Inspector widgets
- **13 new node types** — SceneObjectNode, LightNode, ParticleNode, CameraNode, CompositorNode, SkyboxNode, FogNode, MathNode, MapperNode, MixerNode, SplitterNode, TriggerNode, BeatTriggerNode
- **41 presets** — 6 categories (Geometry, Color, PostProcess, Particle, Camera, Composition), preset format v2 with ParamSpec + `build()` function
- **8 procedural fragment shaders** — plasma, voronoi, mandelbrot, truchet, flowfield, tunnel, reaction_diffusion, sphere_trace
- **13 BBFx compositors** — wrapping existing GLSL shaders for post-processing via CompositorNode
- **MeshGenerator** — runtime procedural meshes (plane, sphere, cube, cylinder, torus, cone)
- **Enable/Disable nodes** — `mEnabled` flag with Animator skip, visual [OFF] feedback, OGRE setVisible() overrides
- **Preset browser** — organized by category in collapsible accordions
- **Demo scene as DAG nodes** — SceneObjectNode + LightNode, fully deletable and disableable
- **LightNode** — dynamic type (point/directional/spot) with color from Inspector color picker
- **Camera restore on delete** — own SceneNode, detach/reattach pattern
- **Particle rendering in Studio** — manual `_update()` call for RenderTexture pipeline
- **GL State Guard** — RAII save/restore of GL buffer bindings for OGRE/ImGui coexistence
- **Deferred clone** — PerlinFxNode/WaveVertexShader create mesh clones at first `frameStarted()` instead of constructor
- **Studio Debugger** — `dbg.*` commands for automated testing and node inspection from Console panel

### BBFx Studio Interactive Viewport (v3.2.1)
- **ViewportCameraController** — orbit (Alt+LMB), pan (Alt+MMB), zoom (scroll wheel), editor/DAG-driven modes, camera reset (F key)
- **ViewportPicker** — OGRE ray query picking, bidirectional selection with NodeEditor, orange wireframe highlight (GLSL clone entity overlay)
- **ViewportGizmo** — translation gizmo (XYZ arrows + center sphere), axis-constrained drag, screen-space interaction via OGRE ManualObject
- **ViewportGrid** — procedural infinite grid (fade-out by distance), axis-colored lines (X=red, Z=blue), Y=0 reference plane
- **ViewportToolbar** — ImGui toolbar strip (Select / Translate mode toggle), keyboard shortcuts (Q/W)
- **Safe deletion** — confirmation dialog, full OGRE cleanup (Entity, SceneNode, Light, ParticleSystem), Animator unlink, undo support via DeleteNodeCommand
- **Mesh→FX linking** — automatic SceneObjectNode↔PerlinFxNode/WaveVertexShader connection, entity name resolution, LinkMeshFxCommand with undo
- **TransformCommands** — undo/redo for gizmo transforms (MoveNodeCommand stores before/after positions)
- **"Use Editor Camera" menu** — toggle between editor orbit camera and DAG-driven CameraNode
- **LMB confirm in keyboard mode** — left mouse button confirms node placement in keyboard navigation mode

### BBFx Studio Multi-Object Scene (v3.2.2)
- **SceneHierarchyPanel** — dockable panel (F8) listing all scene objects with type prefixes ([M]esh, [L]ight, [P]article, [C]amera), visibility eye toggle, lock padlock toggle, context menu (Rename, Delete, Focus, Hide, Lock), drag-drop reparenting
- **SceneObjectNamer** — intelligent Blender-style naming from mesh files (ogrehead→Ogre, geosphere4500→Geosphere), auto-increment (.001, .002)
- **Viewport context menus** — right-click in void: "Add Object" with mesh list; right-click on object: Apply FX, Duplicate, Delete, Focus, Hide, Lock, Rename
- **Drag-drop mesh/FX** — drag mesh from browser to viewport creates SceneObjectNode at raycast position; drag FX preset onto selected object auto-creates and auto-connects
- **Object duplication** — Ctrl+D duplicates selected SceneObjectNode with all parameters and +2 position offset
- **Per-object visibility/lock** — `mUserVisible` and `mLocked` flags on AnimationNode; visibility = AND of mEnabled, mUserVisible, port visible; lock prevents picking and gizmo
- **Parent-child hierarchy** — ParamSpec `parent_node`, OGRE reparenting with world→local transform conversion, ReparentNodeCommand with undo
- **FX badge** — SceneObjectNode shows "FX: N" in node editor with tooltip listing connected FX names
- **Entity link unifie** — auto-creation of entity→entity links on data port connections (CreateLinkCommand, Debugger, ProjectSerializer with Lua source introspection); `getTargetSceneNode()` Lua API for dynamic target resolution; moving entity link instantly changes animation target
- **Cascade FX** — multiple FX nodes can target the same SceneObjectNode simultaneously
- **dbg.test() 11/11 PASS** — fix timing deferred creates, all tests green

### BBFx Studio Timeline Automation (v3.2.3)
- **Fix pause/resume** — `RootTimeNode::resume()` resets `mLastTime` without touching `mTotalTime`, `seekTo()` for repositioning, dt clamp 0.1s
- **AutomationData** — Keyframe, AutomationLane, CueMarker, TriggerEvent, LoopRegion structures; multi-mode interpolation (Step, Linear, Smooth, EaseIn, EaseOut, Bezier); `evaluate()` with binary search
- **AutomationEngine** — per-frame evaluation of all active lanes, port value injection between `time->update()` and `renderOneFrame()`
- **Automation lanes UI** — virtualized rendering under chord blocks, keyframe diamonds (8x8px), interpolation curves, lane header (mute/collapse/arm), assignation lane-to-port via dropdown
- **Keyframe editing** — double-click create, drag move, Delete remove, popup editor (beat/value/mode), right-click interpolation mode, Ctrl+Q quantize, rubber band multi-selection, grouped operations
- **Cue markers** — M to add at playhead, Ctrl+Left/Right navigation, rename, delete; yellow dashed vertical lines
- **Loop region** — Shift+drag on time bar, L toggle, `seekTo()` wrap at endBeat
- **Trigger events** — programmable actions at precise beats (chord_jump, preset, enable, disable); fire on beat crossing
- **Recording** — arm lanes (R button), real-time capture from faders and Inspector, `thinRedundantKeyframes()` post-record cleanup, overdub/replace modes
- **Bezier tangents** — editable handles (drag circles), `SetTangentCommand` with undo, cubic bezier evaluation via De Casteljau
- **Copy-paste** — Ctrl+C/V keyframes with relative beat offset, `PasteKeyframesCommand`
- **LFO generation** — sine/square/triangle/sawtooth waveforms, configurable frequency/amplitude/offset/cycles, `GenerateLFOCommand`
- **Zoom vertical** — Ctrl+scroll on lanes area, 24px-200px range
- **Chord snapshots** — Store/Recall parameter snapshots on chord blocks, crossfade transitions on playhead entry
- **Automation serialization** — `AutomationData::toJson()/fromJson()`, `ProjectSerializer` section "automation", retrocompatible with v3.2.2 files
- **AutomationCommands** — 17 undoable commands (AddKeyframe, MoveKeyframe, DeleteKeyframe, SetInterpolationMode, SetTangent, AddLane, DeleteLane, AssignLanePort, AddCueMarker, DeleteCueMarker, RenameCueMarker, AddTriggerEvent, DeleteTriggerEvent, SetLoopRegion, QuantizeKeyframes, PasteKeyframes, GenerateLFO)
- **Native multi-target DAG** — `AnimationPort::multiLink` flag, `Animator::getSourceNodes()` helper, FX nodes `resolveTargets()` multi-clone from graph, `target_entity` ParamSpec removed, serialization migration

### BBFx Studio Asset Pipeline (v3.2.4)
- **Asset Browser unified** — 7 sections (Meshes, Textures, Particles, Compositors, Shaders, Materials, Presets), unified search bar, texture thumbnail grid (64x64 via TextureThumbnailCache), preview tooltips, 7 drag-drop payloads (MESH/TEXTURE/PARTICLE/COMPOSITOR/SHADER/MATERIAL/PRESET)
- **Visual pickers** — TEXTURE popup grid with thumbnails and live preview (hover=temporary change, leave=restore), MATERIAL/COMPOSITOR/PARTICLE searchable popups in Inspector
- **TextureNode** — new DAG node for texture application via entity-link, creates material clones (TexNode_ prefix), per-sub-entity save/restore, cascade detection, setEnabled detach/re-attach
- **MaterialNode** — same entity-link pattern for OGRE material application with per-sub-entity save/restore
- **CompositorStackPanel** — dockable panel scanning DAG for CompositorNodes, drag-reorder, inline float params, solo/bypass (Shift+click), drop from browser, syncStackOrder() independent of render
- **Compositor Performance Mode** — `setClearEveryFrame(false)` fix enables OGRE compositor chain on F5 viewport, mCompositorsPending for deferred application after resize, proper cleanup on F5 exit
- **ParticleNode entity port** — multiLink input port, resolveTarget(), onLinkChanged(), detach via context menu
- **Triggers Pro** — TriggerSlot replaces triggerChords[16]: 7 polymorphic actions (chord/enable/disable/compositor/chord_jump/preset/reset), right-click assignment UI with categories, momentary/toggle mode, per-trigger hue color, multiple pages (Tab navigation)
- **Faders Pro** — learn mode (click param in Inspector → auto-assign), intelligent labels (nodeName.portName), numeric value display, min/max range from ParamSpec, persistent in save/load
- **Visual feedback** — node activity indicators (green/gray/orange), beat flash border in Performance Mode
- **Auto-detect drop** — viewport drop uses raycast at release point (no pre-selection needed), node editor drop uses cached canvas transform (mCachedNodeRects + screenToCanvasCached)
- **Anti-stacking** — iterative while-loop positioning (50x80px tolerance), horizontal alignment with target SceneObjectNode, checks both existing nodes and pending positions
- **Renderer selection** — GL3Plus default, `bbfx.exe --d3d11` runtime argument (the Studio draws with OpenGL only), `BBFX_USE_D3D11` CMake option, dynamic plugin loading, only GL3Plus loaded by default (no D3D11/GL legacy overhead)
- **Debugger extensions** — `dbg.create_with_shader()`, `dbg.create_with_param()`, `dbg.set_param()`, `dbg.trace()`, `dbg.mode()`, PendingOp with preParam injection
- **ShaderFxNode tex0** — auto-binding for post-process shaders using `sampler2D tex0`
- **ShaderFxNode onLinkChanged** — uniform entity-link pattern across all 5 FX node types
- **Resource filter** — `isBBFxShader()` filters ~25 OGRE internal shader prefixes from browser
- **API mutable** — `getParams()` non-const on ParamSpec, `getInputs()`/`getOutputs()` non-const on AnimationNode (0 const_cast)
- **Bridge save/load** — StudioApp copies faders (8 + minVal/maxVal), triggerPages (N x 16 slots), compositorStack between panels and ProjectState
- **Camera default** — orbit distance 150 units, pitch 15 degrees for comfortable viewing

### BBFx Connect (v3.3)
- **MidiDeviceManager** — rtmidi wrapper, auto-detect + auto-open all devices at startup, hot-plug detection, proper deviceId via CallbackData, thread-safe (callback→mutex queue→poll)
- **MidiInputNode** — DAG node with 8 configurable CC outputs, 4 note triggers, pitch bend, aftertouch, MIDI clock sync (24ppq→BPM), transport start/stop/continue, relative CC encoder mode
- **MidiOutputNode** — DAG node sending note-on/off, CC, and LED feedback (led_note/led_velocity ports for Launchpad/APC)
- **MidiLearnManager** — singleton, learn mode (fader/trigger/port), conflict detection (auto-replace), toJson/fromJson serialization
- **MidiMappingPanel** — real-time binding table from MidiLearnManager, Learn buttons, edit min/max, delete
- **MidiActivityPanel** — live MIDI monitor, color-coded by type (green=notes, blue=CC, yellow=PC), channel filter
- **OscInputNode** — UDP listener with glob pattern matching, 8 value outputs, trigger bang
- **OscOutputNode** — UDP sender, rate-limited (max_rate configurable), delta detection
- **OscBrowserPanel** — hierarchical tree of auto-discovered OSC addresses, click-to-copy
- **OutputPanel** — second SDL3 window for projector, resolution presets (720p/1080p/4K), fullscreen (F11), multi-monitor selection via SDL_GetDisplays, preview 16:9
- **NdiOutputNode** — skeleton with #ifdef BBFX_HAS_NDI, ParamSpec (source_name, width, height, fps), graceful no-op without SDK
- **MIDI mappings** — save/load `.bbfx-mapping` files, 3 controller presets (APC Mini, nanoKONTROL2, Launchpad)
- **Menu Connect** — MIDI Activity, MIDI Mapping, OSC Browser, Load/Save Mapping Preset, Clear All
- **Status bar** — MIDI (devices/bindings) and Output (On/Off) indicators
- **Performance Mode overhaul** — trigger activate/deactivate with proper node cleanup (synchronous deletion), rest snapshot + PANIC restore (not all-to-zero), ChordSystem→DagSnapshot (capture/apply/remove), trigger menus (Load Preset, Toggle Compositor, Set Param), auto-descriptive labels + tooltips, Quick Assign faders, crossfader lerp fix + repositioned in right column
- **Autosave recovery** — crash detection via lock file, popup dialog (Recover/Ignore/Delete Autosave)
- **Serialization hardened** — macroActions, chord snapshots, MIDI mappings, autosave complete, link deduplication
- **FX node fixes** — instance naming (not type-hardcoded), proper OGRE cleanup (destroy clones, not just hide), ColorShiftNode factory uses existing SceneObjectNode entity

### BBFx Stage (v3.4)
- **OutputManager** — multi-slot architecture (up to 8 independent outputs), uber-shader GL3.3 fullscreen quad, blit-based pipeline, Win32 native windows (CreateWindowEx/wglCreateContext) bypassing AMD driver RenderTexture bug
- **QuadWarp** — 4-corner perspective distortion per output, bilinear interpolation, GLSL distortion shader, keyboard precision mode (arrow keys), draggable corner handles, reset-to-default
- **EdgeBlend** — soft-edge overlap blending per output, linear/gamma curves, RGB per-channel control, independent left/right/top/bottom zones, real-time preview
- **GridWarp** — subdivided mesh distortion with NxM control points, mesh-based GLSL shader, drag-to-deform, grid density configuration
- **WarpWizard** — step-by-step calibration workflow (output selection → warp type → preview → apply), live feedback, undo/redo integration
- **SurfaceMap** — multi-zone manager (add/remove/rename/select zones), zone-to-output assignment, WarpProfile + BlendProfile + GridWarpProfile per zone, SurfaceEditorPanel
- **SyncManager** — UDP clock protocol (master/slave auto-detect), beat/bar/phase synchronization, network latency compensation, BPM broadcast, transport lock. Replaced in 3.6.0 by `ShowLink`
- **TextureShareSender** — prepared for texture sharing between applications (Spout, DmaBuf), per-output setting. **Sends nothing yet**: the delivered program has no Spout library
- **NdiOutputNode** — NDI output, with its resolution and frame rate. **Needs the NDI SDK at build time**: the delivered program does not have it
- **ArtnetOutputNode** — Art-Net DMX output, universe/channel addressing, 8 DAG-driven channels for lighting control
- **MIDI clock** — sent by `MidiOutputNode` (24 ticks per beat), Start/Stop/Continue, on the tempo of the project
- **MasterViewPanel** — mosaic of all active outputs with live thumbnails, per-output status overlay (resolution, warp, blend), click-to-select, fullscreen preview
- **SceneSwitcher** — ZoneSnapshot capture/apply (warp + blend per zone), chord integration for scene presets, crossfade transitions between scenes, PANIC restore
- **Blit-based architecture** — uber-shader GL3.3 fullscreen quad replaces glBlitFramebuffer, Win32 native windows via CreateWindowEx/wglCreateContext, contournement bug AMD driver on RenderTexture

### BBFx Asset Library & Polish (v3.5.1)
- **MeshGenerator::registerDefaults()** — 7 canonical procedural meshes registered at startup (torus.mesh, cylinder.mesh, cone.mesh, plane_1m.mesh, torusknot.mesh, cube_1m.mesh, bbfx_plane.mesh) + 5 new (mobius, lissajous, helix, diamond, star3d) — 32 accessible meshes total
- **PostProcessStack** (`src/fx/PostProcessStack.h/.cpp`) — ping-pong RTT pipeline independent of OGRE Compositor, Rectangle2D + `_render()` direct (bypasses CompositorManager FBO corruption), 3rd `prevFrame` RTT for feedback effects, auto-detection `uniform sampler2D prevFrame`
- **PostProcessEffect + PostProcessNode** — DAG node "PostProcess" category violet, ParamSpec compositor/enabled/order, `getAvailableEffects()` catalogue 29 effects (16 BBFx migrated + 6 OGRE adapted single-pass + 7 new)
- **CameraNode 6 modes** — orbit/fly_through/shake/dolly_zoom/track/crane dispatch, smoothstep+Slerp+lerp transitions, inputs shake_intensity, fly_speed, damping, crane_amplitude, crane_speed; settings look_at, transition_time, fly_axis
- **ParticleNode 8 DAG ports** — color.r/g/b/a + particle_size + velocity + lifetime + emission_rate, defaults -1.0 preserve template, multiplier mode via mOrigWidth/Height/VelMin/Max, dynamic color affector removal + TVC_DIFFUSE for color override
- **10 BBFx particle templates** — Fire/ElectricArc/Confetti/MagicDust/NeonTrail/Bubbles/LaserBeam/Galaxy/MatrixRain/**ParticleTunnel signature 2006** (Ring emitter r=30, vel 80-120 Z- toward camera, ports ring_radius/ring_speed/ring_density)
- **15 GPU shaders** — 5 vertex (explode, inflate, spiral, audio_pulse, flatten) + 8 fragment generators (glitch_block, julia, fire, fbm_warp, cellular_automata, hexagonal, moire, waveform) + 7 post-process (halftone, cross_hatch, oil_paint, color_lut, radial_blur, feedback_zoom, pp_motion_trail) — 58 active shaders total
- **ShaderFxNode vec support** — extended regex `uniform (vec[234]) (\w+)` decomposes vec2/3/4 into `.x/.y/.z/.w` ports, setNamedConstant Vector2/3/4
- **ShaderFxNode BPM fallback** — auto-detection bass/mid/high audio uniforms, tempo-pulsed exp envelope when port not connected (quarters/eighths/sixteenths), disabled when AudioCaptureNode connected
- **8 VJ materials** — BBFx/Chrome (env_map spherical), BBFx/Neon (emissive), BBFx/GlassVJ (alpha_blend), BBFx/Wireframe (polygon_mode), BBFx/Hologram (scene_blend add scanlines), BBFx/Emissive, BBFx/Gradient (vertex_colour), BBFx/Reflective + 5 skybox materials (Stormy, Morning, Evening, EarlyMorning, CloudyNoon)
- **AssetBrowserPanel** (`src/studio/panels/AssetBrowserPanel.h/.cpp`) — 9 categories sidebar, 64x64 grid + list view toggle, instant search, AND multi-select tags, persisted favorites, info tooltip, drag&drop with 8 typed payloads (MESH_NAME/TEXTURE_NAME/SHADER_NAME/PARTICLE_NAME/MATERIAL_NAME/PRESET_NAME/COMPOSITOR_NAME/TEMPLATE_NAME) + double-click actions, Ctrl+Shift+A
- **ResourceEnumerator extended** — listMeshes (incl. procedural via MeshManager iterator), listTextures, listMaterials, listShaders, listParticleTemplates, listPostProcessEffects, listPresets (scan lua/presets/), listTemplates (scan lua/templates/)
- **EffectRackPanel** (`src/studio/panels/EffectRackPanel.h/.cpp`) — standalone panel (~420 lines) extracted from PresetBrowserPanel, undoable bypass via SetEnabledCommand, LED-style feedback (green/red), MIDI/Gamepad/Keyboard learn per row with badges, F9 shortcut, serialization extraJson["effectRack"]
- **TextureNode lighting modes** — `mLightingMode` ENUM {unlit, lit, emissive}, material name includes mode for proper recreation, global setting `defaultLightingMode` in SettingsManager (Settings dialog combo), ambient 0.3 → 1.0 (BaseWhite-aligned)
- **TextureNode priority by sequence** — `sApplySeqCounter` monotonic + `mApplySeq` per-target map, last connected wins on re-enable
- **SceneObjectNode mEntityVersion** — monotonic counter incremented on entity (re)creation, FX nodes (ColorShiftNode, ShaderFxNode) compare by version instead of raw pointer (avoids dangling pointer false negatives on memory address reuse)
- **SceneObjectNode mFxHidden** — flag separate from mUserVisible, `setVisible(vis && mEnabled && mUserVisible && !mFxHidden)`, prevents FX hide being overwritten each frame, isNodeVisible() ignores mFxHidden
- **SceneObjectNode mCurrentMaterial** — tracks applied material without overwriting per-submesh embedded materials (e.g. ogrehead.mesh Skin/Eyes/Tusks)
- **SoftwareVertexShader::addTexCoordsIfMissing()** — detects missing VES_TEXTURE_COORDINATES (e.g. geosphere4500), creates expanded buffer (vertexSize + 8 bytes), generates spherical UVs `u = 0.5 + atan2(z,x)/(2π)`, `v = 0.5 - asin(y)/π` — fixes Perlin clone black render with textures
- **PerlinVertexShader UV-preserving** — HBL_DISCARD → HBL_NORMAL on interleaved buffer (POS+NORMAL+UV), preserves UVs and tangents during write-back
- **ViewportPicker bbfx_target_dag tag** — UserObjectBindings on Perlin clones, fast-path lookup in findDAGNodeForEntity()
- **ColorShiftNode dynamic target resolution** — port `entity` added (multiLink, standard FX pattern), resolveTarget() via Animator::getSourceNodes(), applyToEntity()/detachFromEntity() capture-restore originals, factory simplified
- **ViewportCameraController OrbitState** — getOrbitState/setOrbitState, serialized in extraJson["camera"] (yaw, pitch, distance, centerX/Y/Z), backward-compatible
- **OutputManager visible flag** — per-output visible toggle (Win32 ShowWindow / Unix SDL_ShowWindow), skip render/blit/swap/texture sharing when !visible, lazy creation
- **MasterViewPanel toggle** — Show/Hide button per output, dimmed thumbnail (alpha 0.35), black background when hidden
- **Persistent docking layout** — DockBuilder only executes if no saved layout (DockBuilderGetNode == nullptr), SaveIniSettingsToDisk on saveProject, Asset Browser added to default layout (tabbed with Timeline)
- **27 panels UI audit (Lot N)** — double status bar removed, auto-save complete (6 sections added: zone snapshots, outputs, surface map, network, effect rack, MIDI bindings), SetEditor playback (cut/crossfade/fade transitions, beat accumulation), SurfaceEditor 8 resize handles, shortcuts dialog corrected, MIDI bindings serialized in project, Ctrl+N/Ctrl+D aligned, Console history Up/Down, MidiActivity device filter, MidiMapping Clear All confirmation, dead code removed
- **14 scene templates** — empty (preserved), bonneballe_basic, ambient (BPM 70), hiphop (90), house (124), techno (135), dubstep (140), dnb (172), beat_machine (128), particle_show (140), shader_lab (120), audio_reactive (0), full_performance (128 ≥ 8 nodes), video_mix (120) — using `dbg.create_with_param()` for deferred mesh injection
- **93 active presets** + 6 backward-compat aliases (color_shift, monochrome_fade, perlin_pulse, perlin_breath, geosphere_explode, vertex_noise) — 14 enriched compositions, several linked nodes each (bonneballe_classic flagship, tunnel_party, fractal_explorer, neon_geometry, fluid_dreams, glitch_art, retro_arcade, frequency_landscape, audio-reactive)
- **resources/LICENSES.md** — attribution for OGRE MIT assets, BBFx originals, shader references

### BBFx Community (v3.5)
- **Plugin system** — PluginManager (scan user/bundled dirs, lifecycle load/enable/disable/unload), PluginManifest (JSON parsing, semver constraints), PluginValidator (schema + resources + entry file), PluginSandbox (sol::environment with stdlib whitelist, canonical path enforcement, 17 penetration tests PASS), PluginRegistry (track node types, presets, widgets, panels per plugin)
- **Community Browser** — VS Code Marketplace-style (CommunityBrowserPanel with sidebar filters, grid cards 256x256, animated thumbnails on hover, markdown detail panel with README/screenshots/changelog/reviews), CommunityIndex (GitHub JSON fetcher + local cache), CommandPalette (Ctrl+Shift+P with dynamic commands)
- **Plugin Manager Panel** — PluginManagerPanel (Installed/Community tabs, search+sort+regex, badge states, context menu actions, bulk enable/disable), PluginErrorsPanel (severity filter, ring-buffer log), drag&drop ZIP install, permission prompt Chrome-style, status bar badge
- **Install pipeline** — HttpClient (libcurl, async thread worker, progress, SHA256), ZipExtractor (minizip-ng, anti-traversal, anti-zipbomb), installFromZip/installFromUrl with toast
- **Deep links** — bbfx://install/enable/disable/run (Windows HKCU registry, DeepLinkHandler, argv IPC)
- **Ratings** — GitHub Reactions API live overlay in grid + details
- **Author profiles** — AuthorProfilePanel with plugins-by-author list
- **GamepadManager** — SDL3 gamepad API (rename JoystickManager), haptic rumble (low/high + triggers), gyroscope + accelerometer with Kalman filter, calibration offset, touchpad 2 fingers, LED RGB, battery level+state
- **GamepadNode** — DAG node with 33 outputs (sticks, triggers, buttons, gyro, accel, touchpad, battery)
- **GamepadMappingProfile** — JSON save/load, 3 shipped profiles (PS5 VJ, Xbox DJ, SwitchPro Performance)
- **GamepadPanel** — sticks/triggers/buttons visualization, 3D gyro cube, touchpad pad, LED picker, rumble/trigger-rumble/LED tests, calibration flow, learn mode
- **Plugin API Lua** — 27+ namespaces: bbfx.plugin, midi, osc, artnet, textureShare, gamepad, gamepadMapping, joystick, noise, easing, tempo, timeline, http, websocket, fs, json, ui, media, images, sequences, models, geometry, sdf, fractals, lsystem, renderTexture, frameBuffer, compositor
- **Noise & Easing** — NoiseGenerator (FastNoiseLite + GPU fragment shaders), easing.lua (30 functions: linear/quad/cubic/sine/expo/circ/back/elastic/bounce, in/out/inOut variants + helpers lerp/lerpColor/lerpVec3/bezier)
- **Tempo & Timeline** — TempoManager (unified BPM + callbacks), LuaTimeline (scripted timeline with interpolation + event firing)
- **Media pipeline** — FFmpegBridge (subprocess frame pipe, play/pause/seek/speed/loop), ImageLoader (TextureManager wrapper), SequencePlayer (GIF decode + PNG sequences), MeshImporter (Assimp wrapper)
- **Procedural generation** — GeometryGenerator (createMesh/updateVertices/primitives), SDFPrimitives + Marching Cubes, fractal shaders (Mandelbrot/Julia), L-system (parser + turtle + mesh)
- **RTT + Compositor + FrameBuffer** — bbfx.renderTexture.create/setCamera/readPixels, bbfx.compositor, bbfx.frameBuffer Lua APIs
- **Preset authoring** — PluginAuthoringDialog (Create wizard with 6 templates + Export mode), right-click Export as Plugin, scene preset + output template export
- **GitHub publish** — OAuth device flow, token storage, fork + branch + commit + PR automation
- **Hot reload + CLI** — HotReloader plugin directory watching, CLI flags (--install/--uninstall/--validate-plugin/--list-plugins/--export-plugin)
- **Example plugins** — example-plasma-wave, example-sdf-raymarch, example-lsystem-tree
- **Documentation** — plugin-api.md (27 namespaces), sandbox-security.md, gamepad-mapping-guide.md, plugin-authoring-guide.md

### BBFx VJ Reference Edition (v3.5.2)
- **Fanions parity** — 4 nodes reproducing the 2006 TextureSet : **FullscreenOverlayNode** (a picture that fills the screen, or one that follows the camera with a real depth: mode `camera_locked`), **TextureCycleNode** (gray/color pair cycle with transitions), **TextureBlendNode** (3 TUS: tex_a + tex_b + vertical mask sweep), **VideoCrossfadeNode**. Preset `fanions_dans_la_plaine.lua`
- **14 new DAG nodes** — above 4 + VideoLibrary, BillboardLayer, JoystickRouter (button-held/press-trigger/toggle/gate router), MaterialAnim, TextureFeedback, VideoSlicer, MultiTextureBank, NoiseTexture (perlin/simplex/worley/voronoi), SpectrogramTexture (real FFT), ArtnetVideoMapper, MaterialBridge, Grayscale. **64 registered node types** total
- **LearnPanel** — unified MIDI/Gamepad/Keyboard learn (LearnBindingManager) + live poller pushing onto DAG ports; MIDI learn works outside Performance Mode
- **AssetManifest** — SHA-256-indexed asset/video resolution from CDN cache (`bbfx.assets.*`), Heritage Pack gray/color textures + VJ video loops
- **Live Lua REPL** — multi-line console, persistent history, Tab completion
- **Lot AW (post-release functional audit)** — 59/59 dead controls/stubs wired (Mixer weighted, Splitter dynamic outputs, Accumulator wrap/clamp/reset, real simplex noise + lacunarity/persistence, BeatTrigger subdivision/attack, Math noise op, real Skybox modes, Camera transitions, TextureBlitter patterns, LFO/Ramp beat_sync, **real CPU feedback loop** in TextureFeedback, **real RTT readback** in ArtnetVideoMapper + readback_rate_hz, EditParamCommand undoable ParamSpec edits, Art-Net POSIX path). Removed non-functional controls: FullscreenOverlay `camera_locked`, VideoLibrary `volume`. **+68 anti-regression tests** → 446 PASS / 0 FAIL
- **100 presets + 17 scene templates**, **DebugLog** (`BBFX_DLOG` gated by `BBFX_DEBUG_LOG`)

---

### BBFx Showtime (v3.6.0)
- **Music and score** — `Music`, `TrackMap` (tempo and drum analysis), `Transport`, `Score`, `ScoreRunner`: the track is the clock, sections and actions fall on its bars. In Lua: `bbfx.music`, `bbfx.score`
- **Scenes** — `SceneNode` owns its own OGRE scene; a sleeping scene costs nothing. Eight transitions
- **Rendering** — `HdrChain` (bloom, moods, grain, vignette, contact shade, mist), `StageLight` (24 lights, shadows, image-based lighting), `Matter` (31 physical materials, 14 patterns)
- **New nodes** — Swarm, GpuParticle, Text, Ribbon, Sculpt, LightRig, Environment, Shot, Deform, StepSequencer, Music, Controls, Palette, Scene
- **Camera** — `ShotNode`: fixed, orbit, travel, crane, shoulder, top and path shots in beats, with lens, focus, shake and punch
- **Show export** — `ShowExporter`: exact frames and sound to MP4, from the interface or with `--render`
- **Shared show** — `ShowLink`: one BBFx leads, up to four follow with a code. Remote commands with a password, never sent in clear
- **Takes** — a performance is recorded as gestures, played back, exported, or turned into timeline lanes
- **Performance** — frame meter, shader cache, video conversion on the graphics card, adaptive resolution
- **Writing content** — `lua/show.lua` is the short way to write effects, scenes and shows; see `lua/shows/`, `lua/scenes/`, `lua/presets/`

---

## Architecture

```
Lua scripts (lua/*.lua, lua/demos/*.lua)
    |
sol2 bindings (src/bindings/bbfx_bindings.cpp)
    |
C++ core
  ├── Engine          -- SDL3 window + OGRE render loop
  ├── Animator        -- DAG, one computation per node and per frame in dependency order, multiLink ports
  ├── PrimitiveNodes  -- RootTimeNode (resume/seekTo), LuaAnimationNode, AnimationStateNode
  ├── Automation      -- AutomationData, AutomationEngine (per-frame DAG injection)
  ├── FX              -- Perlin (CPU+GPU), TextureBlitter, WaveVertex, Shader, ColorShift
  ├── Input           -- KeyboardManager, MouseManager, GamepadManager (SDL3, v3.5)
  ├── Audio           -- AudioCapture, AudioAnalyzer, BeatDetector
  ├── Video           -- OggReader, TheoraReader, TheoraBlitter, TheoraClip, Crossfader
  ├── MIDI            -- MidiDeviceManager, MidiLearnManager, MappingProfile, MidiMessage (v3.3)
  ├── OSC             -- OscMessage (v3.3)
  ├── Network         -- TcpServer (remote REPL), UdpServer (OSC, v3.3), SyncManager (v3.4)
  ├── Output          -- OutputManager, WarpProfile, BlendProfile, GridWarpProfile, WarpWizard (v3.4)
  ├── Surface         -- SurfaceMap, ZoneSnapshot (v3.4)
  ├── Share           -- TextureShareSender (no library delivered) (v3.4)
  ├── Plugin          -- PluginManager, PluginManifest, PluginValidator, PluginSandbox, PluginRegistry, InspectorWidgetRegistry, PluginSandboxApi (v3.5)
  ├── Record          -- InputRecorder, InputPlayer, VideoExporter
  └── Studio          -- StudioApp, StudioEngine, NodeTypeRegistry, Debugger
       ├── Nodes      -- SceneObject, Light, Particle, Camera, Compositor, Skybox, Fog, Math, Texture, Material, MidiInput, MidiOutput, OscInput, OscOutput, NdiOutput, ArtnetOutput, MidiClock, Gamepad, ...
       ├── Panels     -- Viewport, NodeEditor, Inspector, Timeline, Presets, Console, Perf, SetEditor, SceneHierarchy, CompositorStack, MidiActivity, MidiMapping, OscBrowser, OutputManager, MasterView, Network, SurfaceEditor, PluginManager, PluginErrors, CommunityBrowser, AuthorProfile, Gamepad, ShaderGallery, MaterialEditor, UndoHistory, AssetBrowser, EffectRack, LearnPanel (v3.5.2 — 30 panels)
       ├── Viewport   -- CameraController, Picker, Gizmo, Grid, Toolbar (v3.2.1)
       ├── Hierarchy  -- SceneHierarchyPanel (v3.2.2)
       ├── Commands   -- CommandManager, Undo/Redo (Node/Link/Edit/Transform/Scene/Reparent commands)
       ├── Generators -- MeshGenerator (procedural meshes)
       ├── Dialogs    -- PluginAuthoringDialog, PermissionPromptDialog (v3.5)
       └── Project    -- ProjectSerializer, ExportDialog
    |
OGRE 14.5 + SDL3  (via vcpkg)
    |
ogre-lua  (standalone: SceneManager, Particles, Compositors, MeshManager…)
```

### C++ Modules

| Module | Description |
|--------|-------------|
| `src/core/Engine` | SDL3 window + OGRE render loop singleton |
| `src/core/Animator` | Animation DAG: nodes, links, each node computed once per frame in dependency order |
| `src/core/PrimitiveNodes` | RootTimeNode (clock + resume/seekTo), LuaAnimationNode, AnimationStateNode, AccumulatorNode |
| `src/core/AutomationData` | Keyframe, AutomationLane, CueMarker, TriggerEvent, LoopRegion; multi-mode interpolation evaluate() |
| `src/core/AutomationEngine` | Per-frame automation evaluation, DAG port injection |
| `src/fx/PerlinVertexShader` | 3D Perlin noise CPU vertex deformation |
| `src/fx/ShaderFxNode` | GLSL shader loader with auto-parsed float uniforms as ports |
| `src/fx/TextureBlitter` | Manual RGBA texture, pixel-level write |
| `src/fx/WaveVertexShader` | Sinusoidal vertex displacement |
| `src/studio/dialogs/` | PermissionPromptDialog, PluginAuthoringDialog, DeepLinkHandler |
| `src/audio/` | AudioCapture, AudioAnalyzer, BeatDetector |
| `src/video/` | TheoraClip, ReversableClip, TheoraBlitter, TextureCrossfader |
| `src/midi/` | MidiDeviceManager, MidiLearnManager, MappingProfile, MidiMessage |
| `src/osc/` | OscMessage parser |
| `src/network/TcpServer` | TCP REPL server, WinSock2/POSIX |
| `src/network/UdpServer` | UDP listener for OSC, thread-safe queue |
| `src/network/ShowLink` | Two BBFx or more on the same show: `LinkClock` keeps the clocks together, `Secret` and `Door` check the password |
| `src/studio/OutputManager` | Up to 8 independent outputs, each with its warp and blend |
| `src/studio/WarpProfile`, `GridWarpProfile` | 4-corner and 4x4 grid warp |
| `src/studio/BlendProfile` | Soft edges between projectors, with gamma |
| `src/studio/WarpWizard` | Step-by-step calibration with live preview |
| `src/studio/SurfaceMap` | Zones, the output of each, and its own warp and blend |
| `src/studio/ZoneSnapshot` | Warp and blend of every zone, kept for a scene |
| `src/studio/TextureShareSender` | Prepared for texture sharing; sends nothing without a Spout library |
| `src/record/` | InputRecorder, InputPlayer, VideoExporter |
| `src/studio/` | StudioApp, StudioEngine, NodeTypeRegistry, Debugger, SettingsManager, ResourceEnumerator |
| `src/studio/nodes/` | SceneObjectNode, LightNode, ParticleNode, CameraNode, CompositorNode, SkyboxNode, FogNode, MathNode, MapperNode, MixerNode, SplitterNode, TriggerNode, BeatTriggerNode, TextureNode, MaterialNode, MidiInputNode, MidiOutputNode, OscInputNode, OscOutputNode, NdiOutputNode, ArtnetOutputNode, ArtnetInputNode, GamepadNode… |
| `src/studio/panels/` | ViewportPanel, NodeEditorPanel, InspectorPanel, TimelinePanel, PresetBrowserPanel, ConsolePanel, PerformanceModePanel, SetEditorPanel, SceneHierarchyPanel, CompositorStackPanel, MidiActivityPanel, MidiMappingPanel, OscBrowserPanel, OutputManagerPanel, MasterViewPanel, NetworkPanel, SurfaceEditorPanel, PluginManagerPanel, PluginErrorsPanel, CommunityBrowserPanel, AuthorProfilePanel, GamepadPanel, LookPanel, MusicPanel, MaterialEditorPanel, MeterPanel, LearnPanel, ScoreTrack… |
| `src/plugin/` | PluginManager, PluginManifest, PluginValidator, PluginSandbox, PluginSandboxApi, PluginRegistry, PluginCommands, InspectorWidgetRegistry, PluginErrorLog, PluginAuthoringBackend |
| `src/network/HttpClient`, `ZipExtractor` | Downloads (libcurl) and plugin archives (minizip-ng) |
| `src/media/` | FFmpegBridge (`ffmpeg` in its own process), ImageLoader, SequencePlayer (GIF/PNG), MeshImporter (Assimp) |
| `src/procedural/` | NoiseGenerator (FastNoiseLite), GeometryGenerator, SDFPrimitives (marching cubes), LSystem |
| `src/input/` | KeyboardManager, MouseManager, GamepadManager (ex-JoystickManager), InputManager |
| `src/studio/TextureThumbnailCache` | Lazy-load OGRE textures as ImGui GL texture IDs (64x64), single-thread only |
| `src/studio/viewport/` | ViewportCameraController, ViewportPicker, ViewportGizmo, ViewportGrid, ViewportToolbar |
| `src/studio/commands/` | CommandManager, NodeCommands, LinkCommands, EditCommands, ChordCommands, TransformCommands, SceneCommands, AutomationCommands |
| `src/studio/generators/` | MeshGenerator (plane, sphere, cube, cylinder, torus, cone) |
| `src/studio/project/` | ProjectSerializer, ExportDialog |
| `src/bindings/` | sol2 bindings for all BBFx types |

### Lua Modules

| Module | Description |
|--------|-------------|
| `animation.lua` | Catmull-Rom spline: play/stop/seek, IM\_SPLINE/IM\_LINEAR |
| `audio.lua` | Capture → FFT → BeatDetector + 8-band split |
| `camera.lua` | Camera setup + SphereTrack orbital camera |
| `chord.lua` | Composition state machine (named states + timed notes) |
| `compositors.lua` | Bloom, DOF, Glass, OldTV, B&W, Embossed |
| `console.lua` | REPL console: StdinReader → eval() |
| `declarative.lua` | Graph builder: `build({nodes, links})` |
| `exporter.lua` | PNG frame export: `export_start()`, `stopexport()` |
| `hotreload.lua` | File watcher, auto-reload via `dofile()` |
| `hud.lua` | Audio HUD overlay: BPM, RMS, frequency levels |
| `logger.lua` | Structured logging: info/warn/error |
| `object.lua` | Scene builder: fromMesh, fromBillboard, fromLight, fromPsys |
| `player.lua` | `.bbfx-session` replay: `replay()`, `stopreplay()` |
| `profiler.lua` | Frame-time overlay, `perf()` REPL toggle |
| `recorder.lua` | Input recording: `record()`, `stoprecord()` |
| `sequencer.lua` | Beat-based scheduler: note on/off at BPM-driven beats |
| `shader.lua` | GPU shader: `Shader:load()`, `setUniform()` |
| `subgraph.lua` | SubgraphNode + Preset system |
| `sync.lua` | BPM → beat/bar/cycle, auto-mode from audio |
| `temporal_nodes.lua` | LFONode, RampNode, DelayNode, EnvelopeFollowerNode |
| `threads.lua` | Coroutine scheduler integrated with frame loop |
| `paramspec.lua` | ParamSpec builder: float/int/bool/enum/color/vec3/mesh/texture/material/shader/particle/compositor typed parameters |
| `video.lua` | createClip, overlay, crossfade |
| `easing.lua` | 30 easing functions (linear/quad/cubic/sine/expo/circ/back/elastic/bounce) + lerp/lerpColor/lerpVec3/bezier helpers |
| `plugin_templates/` | 6 plugin templates: node_generator, node_fx, preset, shader, panel, output_template |

---

## Quick Start

### Prerequisites

- C++20 compiler (MSVC 2022+ or GCC 11+)
- CMake 3.20+
- vcpkg

### Build

```bash
# From the bbfx-revival/ folder
cmake --preset windows-release                         # once
cmake --build build/windows-release --config Release
```

### Run

```bash
# From any folder
bbfx-studio                               # the Studio
bbfx-studio "my show.bbfx-project"        # a project
bbfx lua/bbfx_minimal.lua                 # the engine alone, with a script
```

---

## Demos

Studio demos are in **File → Open Demo**. The scripts below run from any folder:

| Demo | Launch | Description |
|------|--------|-------------|
| **Studio** | `./bbfx-studio lua/demos/demo_studio.lua` | Full GUI: node editor, inspector, 100 presets, performance mode |
| **Minimal** | `./bbfx lua/bbfx_minimal.lua` | Rotating mesh with a single LuaAnimationNode |
| **Interactive** | `./bbfx lua/demo.lua` | 5 modes: minimal / Perlin / wave / colorshift / combined |
| **Geosphere** | `./bbfx lua/demos/demo_geosphere.lua` | Perlin-deformed head, orbital camera, keyboard+joystick |
| **Particles** | `./bbfx lua/demos/demo_particles.lua` | Aureola, PurpleFountain, Rain particle systems |
| **Video** | `./bbfx lua/demos/demo_video.lua` | Theora video on billboard (P=play/pause, R=rewind, B=reverse) |
| **v2.5 Full** | `./bbfx lua/demos/demo_v25.lua` | LFO + spline + SubgraphNode + presets + declarative |
| **Declarative** | `./bbfx lua/demos/demo_declarative.lua` | Graph defined in <15 lines via `build({…})` |
| **Shell** | `./bbfx lua/demos/demo_shell.lua` | REPL console + TCP remote shell + hot reload |
| **Audio** | `./bbfx lua/demos/demo_audio.lua` | Audio-reactive Perlin + HUD (H=toggle, [/]=frequency) |
| **GPU** | `./bbfx lua/demos/demo_gpu.lua` | PerlinGPU GLSL + audio RMS + profiler (H/P=toggles) |
| **Production** | `./bbfx lua/demos/demo_production.lua` | R=record, P=replay offline, E=export PNG frames |
| **MIDI Live** | `./bbfx-studio lua/demos/demo_midi_live.lua` | MIDI controller live performance |
| **OSC Control** | `./bbfx-studio lua/demos/demo_osc_control.lua` | OSC remote control from tablet/phone |
| **Dual Output** | `./bbfx-studio lua/demos/demo_dual_output.lua` | Second window for projector output |
| **Multi Output** | `./bbfx-studio lua/demos/demo_multi_output.lua` | Multi-projector setup with warp/blend calibration |
| **Procedural** | `./bbfx lua/demos/demo_procedural.lua` | Meshes, SDF, L-system and fractal textures, all computed |
| **Render to Texture** | `./bbfx lua/demos/demo_rtt.lua` | A second camera filmed onto a screen in the scene |
| **Media** | `./bbfx lua/demos/demo_media.lua` | Video, image, image sequence, GIF and OBJ model |
| **Projection Mapping** | `./bbfx-studio lua/demos/demo_projection_mapping.lua` | Surface mapping with QuadWarp, EdgeBlend, GridWarp |

### Production pipeline

```bash
# 1. Record a session interactively
./bbfx lua/demos/demo_production.lua   # press R to start, R again to stop

# 2. Replay offline and export PNG frames
./bbfx lua/demos/demo_production.lua   # press P → E (exports to Documents/BBFx/exports)

# 3. Encode to video
ffmpeg -framerate 60 -i frame_%06d.png -c:v libx264 -pix_fmt yuv420p out.mp4
```

### TCP remote shell

```bash
# Server starts automatically with demo_shell.lua
./bbfx lua/demos/demo_shell.lua

# Connect from another terminal
python lua/shell/client.py            # default: localhost:33195
> graph         -- print DAG node list
> ports spin    -- list ports of node "spin"
> set rms 0.8   -- set a port value
> reload        -- reload all watched Lua files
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

## Dependencies (via vcpkg)

| Dependency | Version | Purpose |
|------------|---------|---------|
| OGRE | 14.5.2 | 3D rendering + overlays + compositors |
| SDL3 | 3.x | Window, input, audio capture |
| sol2 | 3.x | Lua/C++ bindings |
| Lua | 5.4+ | Scripting runtime |
| Dear ImGui | 1.92.7 | Studio GUI (panels, inspector, menus) — docking branch |
| imgui-node-editor | — | Visual node graph editor |
| libtheora | 1.2.0 | Theora video decoding |
| libogg | 1.3.6 | Ogg container parsing |
| rtmidi | latest | MIDI device I/O |
| libcurl | latest | HTTP client for community browser + plugin install |
| minizip-ng | latest | ZIP extraction for plugin install pipeline |
| asio | latest | Async I/O for WebSocket/HTTP |
| assimp | latest | 3D model import (MeshImporter) |
| stb | latest | stb_image for GIF/PNG sequence decoding |

---

## Tests

The whole test campaign runs with one command, from the root of the repository. It uses its own settings folder and makes no sound:

```powershell
.\bbfx-tests.ps1                      # Debug and Release
.\bbfx-tests.ps1 -Only presets,ui     # some stages
```

| Stage | What it checks |
|------|-------------|
| `regression`, `engine`, `demos` | The engine alone: bindings, graph, and the 22 script demos |
| `autotest` | `dbg.test()`, the internal suite |
| `graph`, `types`, `projects`, `plugins`… | `lua/tests/v353_*.lua`: one suite per area |
| `music`, `score`, `scene`, `export`, `light`, `many`, `clips`, `pack`, `matrix`, `gallery`, `remote`, `clock`, `take`, `speed` | `lua/tests/v360_*.lua`: what 3.6.0 adds |
| `link` | Two BBFx playing the same show |
| `ui` | Real clicks and keys, through the ImGui Test Engine |
| `startup`, `port`, `package`, `intact` | Crash and recovery, local command port, delivered folder on its own, user files untouched |

`tests/benchmark.lua` measures frame time and node cost, `tests/test_longrun.lua` looks for leaks over a long run.

---

## Documentation

- [`docs/architecture.md`](docs/architecture.md) — Full architecture reference (v2.0–v3.6.0), all modules, Lua API, design decisions
- [`docs/user_manual.md`](docs/user_manual.md) — Complete Studio user manual (panels, nodes, shortcuts, workflows)
- [`docs/dependencies.md`](docs/dependencies.md) — Dependency inventory and version tracking
- [`docs/plugin-api.md`](../docs/plugin-api.md) — Plugin API reference (27 Lua namespaces)
- [`docs/plugin-authoring-guide.md`](../docs/plugin-authoring-guide.md) — Plugin creation and publishing guide
- [`docs/sandbox-security.md`](../docs/sandbox-security.md) — Sandbox security model and penetration tests
- [`docs/gamepad-mapping-guide.md`](../docs/gamepad-mapping-guide.md) — Gamepad mapping and profile guide
- [`lua/demos/USAGE.md`](lua/demos/USAGE.md) — Demo and Studio usage reference

---

## Versions

The detail is in [CHANGELOG.md](CHANGELOG.md).

**v3.0 "BBFx Studio"** adds a full GUI application with Dear ImGui: interactive node editor, inspector, timeline, performance mode (F5), and video export — no code required for artists and VJs.

**v3.1 "BBFx Studio++"** completes and stabilizes the Studio: all stubs wired, BPM-to-DAG sync (beat/beatFrac ports), scene/project separation, Lua source serialization in `.bbfx-project`, CLI arguments (`--default`, `--reset`, `--fullscreen`), native Windows file dialogs, console REPL, full keyboard shortcuts, undo/redo (Command pattern), node duplication, bookmarks, and flow animation on links.

**v3.2 "BBFx Studio Content"** makes all presets functional and the Studio usable as a creative tool: 41 presets across 6 categories, 8 procedural fragment shaders, 13 BBFx compositors, ParamSpec system with auto-generated Inspector widgets, enable/disable nodes with visual [OFF] feedback, preset browser organized by category, and 13 new node types (SceneObject, Light, Particle, Camera, Compositor, Skybox, Fog, Math, Mapper, Mixer, Splitter, Trigger, BeatTrigger).

**v3.2.1 "Interactive Viewport"** adds direct manipulation in the 3D viewport: orbit/pan/zoom camera controller (Alt+LMB/MMB/scroll), ray-query object picking with bidirectional selection sync, translation gizmo with axis constraints and undo, procedural infinite grid, viewport toolbar (Select/Translate modes via Q/W), safe deletion with full OGRE cleanup, mesh-to-FX auto-linking, and "Use Editor Camera" toggle.

**v3.2.2 "Multi-Object Scene"** transforms the Studio from a single-object editor into a multi-object composition engine: Scene Hierarchy panel (F8) with visibility/lock toggles, Blender-style intelligent naming (ogrehead→Ogre with auto-increment), right-click context menus for object creation and FX application, drag-drop mesh/FX from browser to viewport, object duplication (Ctrl+D), parent-child hierarchy with relative transforms, cascade FX (multiple FX on one object), unified entity linking for all node types, and dynamic target resolution.

**v3.2.3 "Timeline Automation"** transforms the decorative timeline into a full automation sequencer: AutomationData structures with multi-mode interpolation (Step, Linear, Smooth, EaseIn, EaseOut, Bezier), AutomationEngine per-frame evaluation and DAG injection, automation lanes UI with virtualized rendering, keyframe editing (create/drag/delete, popup, multi-selection, quantize), cue markers with keyboard navigation, loop region, trigger events (chord_jump, preset, enable/disable), real-time recording from faders and Inspector (overdub/replace modes), bezier tangent editing, copy-paste keyframes, LFO generation (sine/square/triangle/sawtooth), chord snapshots with crossfade transitions, and native multi-target DAG (port multiLink, FX multi-clone from graph, target_entity migration). 58 iterations across 9 lots (A-I).

**v3.2.4 "Asset Pipeline & Visual Application"** replaces text-based asset manipulation with visual direct interaction: unified Asset Browser with 6 asset types (Meshes, Textures, Particles, Compositors, Shaders, Materials), 64x64 texture thumbnails via TextureThumbnailCache, universal drag-drop with payloads, TextureNode and MaterialNode as DAG nodes with entity-link and per-sub-entity save/restore, CompositorStackPanel with drag-reorder/inline params/solo/bypass, visual texture picker with grid/search/live preview, ParticleNode entity-link, configurable triggers (chord/enable/disable/preset/reset/compositor) with pages/color/momentary, fader learn mode with intelligent labels and ParamSpec range, auto-detect drop on viewport via raycast, iterative anti-stacking positioning. 75 iterations across 11 lots (A-K).

**v3.2.5 "Performance Pro & Final Polish"** completes the Studio Perfect branch with professional-grade tools: multi-selection (box select, Shift+click, CompoundCommand delete/copy-paste/align/distribute), Shader Gallery (animated 64x64 thumbnails, double-click apply), Material Editor (sphere preview, color/texture editing), Crossfader A/B (DagSnapshot interpolation, auto-crossfade sync BPM, Bounce/Hold), macro triggers (MacroRunner beat-gated, set_param/wait actions), FX Stack in Inspector (Applied Effects with enable/disable/unlink/reorder), quick-add popup (type-ahead, Ctrl+Space), drag-link auto-create, smart wire (Ctrl+L), node comments/groups/collapsed, interactive minimap, ToastSystem, UndoHistoryPanel, preset wheel, auto-assign faders. Infrastructure: Dear ImGui v1.92.7-docking, imgui_test_engine integrated, 95 automated tests (0 FAIL, 0 SKIP), 25 ImGui UI tests, multi-frame Lua coroutine test runner, 20+ dbg automation commands. 89 iterations across 8 lots (B-H).

**v3.3 "BBFx Connect"** transforms the isolated Studio into a connected live performance hub: MIDI controller integration (rtmidi — MidiDeviceManager with auto-detect, hot-plug, multi-device with proper deviceId via CallbackData, MidiInputNode with 8 CC outputs + 4 note triggers + MIDI clock sync + relative CC encoder mode + aftertouch, MidiOutputNode with note/CC send + LED feedback), MIDI Learn system (MidiLearnManager singleton with conflict detection, learn from faders/triggers/Inspector/NodeEditor, MidiMappingPanel with real-time binding display), OSC control (UdpServer thread-safe, OscInputNode with glob pattern matching + command dispatch /bbfx/set|node|preset|bpm, OscOutputNode rate-limited with delta detection, OscBrowserPanel hierarchical tree), Dual Output window (second SDL3 window for projector, resolution presets 720p/1080p/4K, fullscreen F11, multi-monitor selection, OutputPanel with preview), NDI output skeleton (#ifdef BBFX_HAS_NDI), MappingProfile class (MIDI+OSC bindings, save/load .bbfx-mapping, 3 controller presets), Performance Mode overhaul (trigger activate/deactivate with proper node cleanup, rest snapshot + PANIC restore, ChordSystem connected to DagSnapshot, trigger menus Load Preset/Toggle Compositor/Set Param, auto-descriptive labels, Quick Assign faders, crossfader lerp fix + repositioned in right column), autosave recovery dialog (crash detection via lock file, popup Recover/Ignore/Delete), serialization hardened (macroActions, chord snapshots, MIDI mappings, autosave complete, link deduplication), Menu Connect with Load/Save Mapping Preset, status bar MIDI/Output indicators, Help shortcuts. FX node naming fix (ColorShiftNode/PerlinFxNode/WaveVertexShader/TextureBlitterNode use instance names), FX cleanup fix (PerlinFxNode/WaveVertexShader destroy OGRE clones on delete), ColorShiftNode factory fix (uses existing SceneObjectNode entity). 224 iterations (I-714→I-937), 14 lots (A-N) + fixes, 101+ automated tests.

**v3.4 "BBFx Stage"** transforms the Studio into a professional multi-projector mapping and synchronization platform: OutputManager multi-slot architecture (up to 8 independent outputs, uber-shader GL3.3, Win32 native windows bypassing AMD driver RenderTexture bug, blit-based pipeline), QuadWarp per-output (4-corner perspective with bilinear interpolation, GLSL distortion shader, keyboard precision mode, drag handles), EdgeBlend per-output (soft-edge overlap zones, linear/gamma curves, RGB per-channel control, independent left/right/top/bottom), GridWarp (subdivided mesh distortion with NxM control points, mesh-based GLSL shader), WarpWizard (step-by-step calibration: output selection → warp type → preview → apply, with live feedback), SurfaceMap multi-zone manager (add/remove/rename/select zones, zone-to-output assignment, WarpProfile+BlendProfile+GridWarpProfile per zone), SyncManager (UDP clock protocol, master/slave auto-detect, beat/bar/phase sync, network latency compensation, BPM broadcast, transport lock), NetworkPanel (master/slave status, connected peers, latency display, manual BPM override, Start/Stop sync), Spout output integration (TextureShareSender cross-platform abstraction — Spout2 on Windows, DmaBuf stub on Linux, Null fallback, per-output enable/config), NDI output (full NdiOutputNode implementation with libndi, resolution/fps config), Art-Net DMX output (ArtnetOutputNode with universe/channel addressing, 8 DAG-driven channels), MIDI Clock output (MidiClockNode — 24ppq tick generation, Start/Stop/Continue, tempo-synced to BeatDetector), MasterViewPanel (mosaic of all active outputs with live thumbnails, per-output status overlay, click-to-select, fullscreen preview), SceneSwitcher (ZoneSnapshot capture/apply warp+blend per zone, chord integration for scene presets, crossfade transitions, PANIC restore), and full integration across OutputPanel/MasterView/SceneSwitcher. Architecture: blit-based rendering pipeline (uber-shader GL3.3 fullscreen quad, Win32 native windows via CreateWindowEx/wglCreateContext, contournement bug AMD driver glBlitFramebuffer sur RenderTexture). Dear ImGui v1.92.7-docking. 352 iterations (I-938→I-1280 + I-FIX-1→I-FIX-11), 17 lots (A-Q) + 62 fix iterations, 34+ automated tests.

**v3.5 "BBFx Community"** transforms the Studio into an open ecosystem with a sandboxed plugin system, community marketplace, and comprehensive Lua API: Plugin system (PluginManager/Manifest/Validator/Sandbox with sol::environment isolation, Lua stdlib whitelist, canonical path enforcement, 17 penetration tests PASS), Community Browser VS Code Marketplace-style (CommunityBrowserPanel with sidebar filters categories/tags/author/license/rating/sort, grid cards with animated thumbnails, detail panel with markdown renderer for README/screenshots/changelog/reviews, CommandPalette Ctrl+Shift+P), PluginManagerPanel (Installed/Community tabs, search+sort+regex, badge states, context menu, bulk enable/disable, drag&drop ZIP install, permission prompt Chrome-style, status bar badge), GitHub publish flow (OAuth device flow, token storage, fork+branch+commit+PR automation, community repo bootstrap with CI), GamepadManager next-gen (SDL3 gamepad API — haptic rumble low/high+triggers, gyroscope+accelerometer with Kalman filter, calibration offset, touchpad 2 fingers, LED RGB, battery level+state, GamepadNode with 33 DAG outputs, GamepadMappingProfile save/load with 3 shipped profiles PS5/Xbox/SwitchPro, GamepadPanel with sticks/triggers/buttons visualization, 3D gyro cube, touchpad pad, LED picker, rumble/trigger-rumble/LED test buttons, calibration flow, learn mode), Plugin API Lua 27+ namespaces (plugin, midi, osc, artnet, textureShare, gamepad, gamepadMapping, joystick, noise, easing, tempo, timeline, http, websocket, fs, json, ui, media, images, sequences, models, geometry, sdf, fractals, lsystem, renderTexture, frameBuffer, compositor, authoring, hotreload, github, community, deeplink, ratings), HttpClient (libcurl async with thread worker, progress callbacks, SHA256 verification, proxy support), WebSocketClient (stub — websocketpp not in vcpkg baseline), ZipExtractor (minizip-ng with path traversal and zip bomb protection), install pipeline (installFromZip/installFromUrl with permission prompt and toast), deep links (bbfx://install/enable/disable/run, Windows HKCU registry, DeepLinkHandler, argv IPC), ratings (GitHub Reactions API live overlay), AuthorProfilePanel, PluginAuthoringDialog (Create wizard with 6 templates + Export mode for scene presets and output templates), FFmpegBridge (subprocess with frame pipe, play/pause/seek/speed/loop controls), ImageLoader + SequencePlayer (GIF decode + PNG sequences), MeshImporter (Assimp wrapper), NoiseGenerator (FastNoiseLite wrapper + GPU fragment shader generation), GeometryGenerator (createMesh/updateVertices/primitives), SDFPrimitives + Marching Cubes, fractal shaders (Mandelbrot/Julia), L-system (parser + turtle interpreter + mesh generation), easing library (30 functions: linear/quad/cubic/sine/expo/circ/back/elastic/bounce + lerp/lerpColor/lerpVec3/bezier helpers), TempoManager (unified BPM with callbacks), LuaTimeline (scripted timeline with interpolation + event firing), bbfx.renderTexture/compositor/frameBuffer Lua APIs, HotReloader plugin directory watching, CLI flags (--install/--uninstall/--validate-plugin/--list-plugins/--export-plugin), 3 example plugins (example-plasma-wave, example-sdf-raymarch, example-lsystem-tree), documentation (plugin-api.md with 27 namespaces, sandbox-security.md, gamepad-mapping-guide.md, plugin-authoring-guide.md). 250 iterations (I-1290→I-1539), 23 lots (A-W), 673 automated tests, 0 FAIL.

**v3.5.1 "Asset Library & Polish"** transforms the Studio from infrastructure-perfect to content-rich, with a full professional asset library, fully functional post-process pipeline in Studio, complete camera, dynamic colored particles, signature 2006 particle tunnel, scene templates that actually create scenes, dedicated Asset Browser with drag & drop, and exhaustive UI audit. After v3.5.1, a novice user starts a complete VJ set in 30 seconds without manually creating a single node.
  - **Critical foundations (Lots A-C)**: `MeshGenerator::registerDefaults()` registers 7 canonical procedural meshes at startup (torus/cylinder/cone/plane_1m/torusknot/cube_1m/bbfx_plane), dragon textures extracted (BODY/HEAD4/LEGS), `Examples/Robot` material created (r2skin.jpg), 5 functional skybox materials (Stormy/Morning/Evening/EarlyMorning/CloudyNoon with extracted cubemaps). **PostProcessStack**: new ping-pong RTT pipeline architecture independent of OGRE Compositor — full bypass of CompositorManager via Rectangle2D + `_render()` direct (avoids ImGui FBO corruption). PostProcessNode DAG (violet category), CompositorNode preserved as placeholder for v3.5 backward compat. Migration of 16 BBFx + 6 OGRE effects (Bloom/DOF single-pass, Embossed/OldTV/Glass standalone). 22 effects in catalogue.
  - **Enhanced nodes (Lots D-F)**: **CameraNode** refactored with 6-mode dispatch (orbit/fly_through/shake/dolly_zoom/track/crane), smoothstep+Slerp transitions, inputs `shake_intensity`/`fly_speed`/`damping`. **ParticleNode** extended with 8 DAG ports (color.r/g/b/a + particle_size + velocity + lifetime + emission_rate), multiplier mode preserving template via `mOrigWidth/Height/VelMin/Max`. 10 BBFx templates (Fire/ElectricArc/Confetti/MagicDust/NeonTrail/Bubbles/LaserBeam/Galaxy/MatrixRain/**ParticleTunnel signature 2006**) + camera 50u recalibration (sizes x3-5). Preset deduplication (Geometry 6→3, Color 4→2+2 GPU), backward-compat aliases, fixes for particle_symphony/material_cycle/starwars_tribute.
  - **GPU shaders (Lots G-H)**: 5 vertex shaders (explode, inflate, spiral, audio_pulse, flatten), 8 fragment generators (glitch_block, julia, fire, fbm_warp, cellular_automata, hexagonal, moire, waveform), activation of 4 orphan shaders (wave_gpu/perlin_gpu vert + datamosh/pixel_sort frag). 7 post-process fragments (halftone, cross_hatch, oil_paint, color_lut, radial_blur, feedback_zoom, pp_motion_trail). **Feedback prevFrame RTT** added to PostProcessStack (3rd pre-allocated RTT, auto-detection `uniform sampler2D prevFrame`). **ShaderFxNode vec2/3/4 support** (extended regex, decomposition into `.x/.y/.z/.w` ports, `setNamedConstant Vector2/3/4`). Catalogue 22 → **29 effects**.
  - **Complete content (Lots I-K)**: 14 functional scene templates (empty preserved, bonneballe_basic, ambient/hiphop/house/techno/dubstep/dnb by music genre, beat_machine, particle_show, shader_lab, audio_reactive, full_performance ≥ 8 nodes, video_mix). 14 enriched presets (CompositionNode `build()` format with nodes/links) — bonneballe_classic flagship, tunnel_party, fractal_explorer, neon_geometry, fluid_dreams, glitch_art, retro_arcade, frequency_landscape + 6 audio-reactive. 5 new procedural meshes (mobius, lissajous, helix, diamond, star3d), 8 VJ materials (BBFx/Chrome, Neon, GlassVJ, Wireframe, Hologram, Emissive, Gradient, Reflective).
  - **Asset Browser + Polish (Lots L-M)**: new `AssetBrowserPanel` (~450 lines) with 9 sidebar categories (Meshes/Textures/Materials/Shaders/Particles/Effects/Cameras/Presets/Templates), 64x64 grid + list view, instant search, AND multi-select tags, persisted favorites, info tooltip, **drag&drop with 8 typed payloads** (MESH_NAME/TEXTURE_NAME/SHADER_NAME/PARTICLE_NAME/MATERIAL_NAME/PRESET_NAME/COMPOSITOR_NAME/TEMPLATE_NAME) + double-click, ResourceEnumerator extended (listPresets/listTemplates/listPostProcessEffects), Ctrl+Shift+A. Exhaustive tests, version bump v3.5.1, USAGE.md updated. **190 PASS / 0 FAIL** at initial release.
  - **Phase 6 stabilization (37 hotfixes I-1670→I-1706)**: complete Asset Browser drag&drop audit (4 bugs + root cause "isolated nodes don't receive update()" → explicit post-create call), particle template recalibration (camera 50u), **root cause fix ParticleNode overwrites template** (defaults -1.0, multiplier mode), Aureola_tweak fix, Perlin clone material transfer (sub-entity by sub-entity), HBL_DISCARD→HBL_NORMAL preserves UVs, ViewportPicker `bbfx_target_dag` tag maps clones to DAG, **mFxHidden flag** separate from mUserVisible, **`addTexCoordsIfMissing()` spherical UVs** (fix Perlin clone black render with texture on geosphere without TEXCOORD), **TextureNode lighting modes** (unlit/lit/emissive) + global setting `defaultLightingMode`, **fix ParticleNode color override** (dynamic color affector removal + TVC_DIFFUSE + restore on disable), TextureNode multi-textures (priority by connection sequence), **viewport camera persistence** (OrbitState in extraJson["camera"]), MasterView output toggle (visible flag + ShowWindow + skip render), PresetBrowser Assets/Quick Access removed (redundant), **standalone EffectRackPanel** (~420 lines) with MIDI/Gamepad/Keyboard learn per row + LED feedback + undoable bypass + serialization `extraJson["effectRack"]` + F9 shortcut.
  - **27-panel UI audit (Lot N, 24 iter)**: double status bar removed, complete auto-save (6 sections added), SetEditor playback (cut/crossfade/fade transitions), SurfaceEditor resize handles, shortcuts dialog corrected, Ctrl+N/Ctrl+D fixed, Console Up/Down history, MidiActivity device filter, MidiMapping Clear All confirmation, dead code removed. **ColorShiftNode dynamic resolution**: `entity` port added (standard FX pattern), Inspector hides linkage ports (entity/dt/beat/beatFrac), **mEntityVersion counter** for FX nodes (avoids false negatives on pointer reuse), **persistent docking layout** (DockBuilder only if no layout + SaveIniSettingsToDisk).
  - **Preset audit + cleanup (Lot O, 5 iter)**: 2 FAIL fixes (glitch_art compositor, tunnel_party param key), 26 composition presets type CompositionNode, renames (color_lut_cinematic→posterize_stylized, split_tone_warm→vignette_warm, mirror_kaleidoscope rewrite Kaleidoscope), 6 misleading audio descriptions corrected, **5 presets removed** (empty/duplicates), 3 misleading aliases removed, 3 renames (audio_reactive_sphere→perlin_sphere, audio_mesh→audio_pulse_deform, audio_landscape→landscape_deform), phantom params removed. Total **101 → 93 active presets** + 6 backward-compat aliases. **ShaderFxNode BPM fallback**: auto-detection of audio uniforms (bass/mid/high) → tempo-pulsed exp envelope (quarters/eighths/sixteenths), auto-disabled when AudioCaptureNode connected (4 beneficiary presets).
  - **Final statistics**: 32 meshes (≥ 25 required), 58 shaders (≥ 30), 29 PostProcess effects (≥ 22), 23 particle templates, 8 VJ materials + 5 skybox, 93 presets + 6 aliases, 14 scene templates, 6 camera modes + transitions, ~232 cumulative tests PASS / 0 FAIL, build exit 0 / 0 warnings. 195 iterations (I-1540→I-1735, I-1723 skip), 15 lots (A-O) + hotfixes, 6 phases.

**v3.5.2 "VJ Reference Edition"** turns the asset-rich Studio into the open-source reference for DAG-driven VJing, reproducing the historical 2006 TextureSet mechanism and adding a hash-indexed asset/video library. **14 new DAG nodes** (FullscreenOverlay, TextureCycle, TextureBlend, VideoCrossfade, VideoLibrary, BillboardLayer, JoystickRouter, MaterialAnim, TextureFeedback, VideoSlicer, MultiTextureBank, NoiseTexture, SpectrogramTexture, ArtnetVideoMapper, MaterialBridge, Grayscale — Syphon SKIP, Apple IOSurface only), **64 registered node types** total. Fanions parity preset (`fanions_dans_la_plaine.lua`) reproducing `setFanions.textures.lua` (screen-aligned overlay + gray/color texture cycle + vertical mask sweep + Theora crossfade, joystick-routed). Unified **LearnPanel** (MIDI/Gamepad/Keyboard learn via LearnBindingManager + live poller), **AssetManifest** (SHA-256 asset/video resolution from CDN cache, Heritage Pack gray/color textures + VJ video loops), live Lua REPL. 250 iterations, 36 lots (A-AJ), 8 sprints, RELEASED FINAL 2026-05-11.
  - **Lot AW (post-release functional audit, 2026-05-30)**: exhaustive Studio audit — **59/59 dead controls/stubs wired** : Mixer `weighted` + weight ports, Splitter dynamic outputs, Accumulator min/max/wrap/reset, NoiseTexture real Gustavson simplex + lacunarity/persistence, BeatTrigger subdivision + attack ramp, Math `noise` op, Skybox real skybox/color/gradient, Camera transitions armed, TextureBlitter RGBA + 6 patterns, LFO/Ramp `beat_sync`, **TextureFeedback real CPU feedback loop** (256² accumulator with decay/zoom/rotation trails), **ArtnetVideoMapper real RTT readback** + `readback_rate_hz`, LearnPanel live MIDI/gamepad/keyboard poller, MIDI learn outside Performance Mode, CompositorStack real delete, NodeEditor "Save as Preset" serializes real params, undoable ParamSpec edits (EditParamCommand), Art-Net POSIX send path. Honest removals: FullscreenOverlay `camera_locked` mode (didn't render — circular billboard↔camera reference), VideoLibrary `volume` param (TheoraClip decodes video only, no audio). **+68 anti-regression tests** (`dbg.test()` 378 → **446 PASS / 0 FAIL**), studio + headless build 0 warnings. 13 rounds.
  - **Lot AZ (post-release, 2026-06-01)**: reactivated **AnimationStateNode** (animated-mesh pipeline) — disabled since the 2006 port (it crashed via `SceneManager::getAnimation` on the ninja skeleton), now reimplemented cleanly using `entity->getAnimationState` and re-registered under a new **"Animation"** menu category → the **64th creatable node type is now real** (was 63 registered + 1 commented). Connects to an upstream rigged `SceneObjectNode` (ninja/robot/fish) via an entity-link, picks a clip (`animation_name`), and drives it by the `time` port (absolute scrub) or `dt`×`speed` auto-advance; read-only `available_animations`/`target_entity` mirrors. Ships with a **10th demo `demo_anim_joystick`** (rigged ninja whose Walk playback direction+speed are driven by the left stick). **+14 tests** (8 ANIM-001..008 + 4 DEMO + 2 ANIM-009/010, `dbg.test()` 446 → **460 PASS / 0 FAIL**).
  - **Final statistics**: 14 new DAG nodes + reactivated AnimationStateNode (**64 creatable types**), 100 presets + 17 scene templates, LearnPanel + AssetManifest + live Lua REPL, **462 tests PASS / 0 FAIL**, build studio + headless exit 0 / 0 warnings.

**v3.5.3 "Stabilization"** adds no feature: it makes what is there work. Every node is computed exactly once per frame, projects save and reopen everything (outputs, zones, triggers, bindings, automation, groups) and never lose work, all 100 presets, 17 templates and 10 demos have been fixed and checked on screen, audio, video, MIDI, OSC and multi-output have been reworked, plugins actually create their nodes, the export produces an exact image sequence at any frame rate, and nothing is written in the program folder any more. See [CHANGELOG.md](CHANGELOG.md).

**v3.6.0 "Showtime"** makes BBFx a tool to build and play shows: music, score, scenes, a new renderer, a pack of effects and eight complete shows.

---

## History

BBFx was written in 2006 by Sébastien JULLIEN and Thomas LEFORT as a real-time 3D animation engine for demoscene productions: OGRE 1.2, OIS, SWIG, Lua 5.1, SCons on Linux. The v2.x revival (2025–2026) rewrites it from scratch in modern C++20 — same animation DAG architecture, entirely updated stack — and extends it with audio reactivity, GPU shaders, Theora video, live scripting, and a production recording/export pipeline. v3.0 introduces the visual Studio (ImGui + OGRE 14), v3.1 stabilizes it with undo/redo and project serialization, v3.2 delivers 41 presets and 13 new node types, v3.2.1 adds interactive viewport manipulation (picking, gizmos, grid), v3.2.2 completes the multi-object workflow with scene hierarchy, drag-drop, and cascade FX, v3.2.3 transforms the timeline into a full automation sequencer with keyframes, cue markers, loop region, real-time recording, bezier curves, LFO generation, chord snapshots, and native multi-target DAG, v3.2.4 delivers the asset pipeline with unified browser, visual pickers, TextureNode/MaterialNode DAG entity-link, compositor stack with Performance Mode rendering, triggers/faders pro with 7 action types and learn mode, auto-detect drop, and runtime renderer selection, v3.2.5 completes the Studio Perfect branch with multi-selection, Shader Gallery, Material Editor, Crossfader A/B, macro triggers, FX Stack, quick-add, smart wire, collapsed nodes, groups, minimap, 95 tests, v3.3 "Connect" transforms the Studio into a live performance hub with MIDI controller integration (rtmidi, MidiLearnManager, conflict detection, LED feedback), OSC control (UdpServer, command dispatch), dual output window (projector, F11 fullscreen, multi-monitor), NDI skeleton, MappingProfile save/load, Performance Mode overhaul (trigger activate/deactivate, rest snapshot PANIC, ChordSystem→DagSnapshot), autosave recovery dialog, and 224 iterations, v3.4 "Stage" transforms the Studio into a professional multi-projector mapping platform with OutputManager multi-slot (up to 8 outputs, uber-shader GL3.3, blit-based pipeline, Win32 native windows), QuadWarp/EdgeBlend/GridWarp per-output calibration, WarpWizard step-by-step, SurfaceMap multi-zone manager, SyncManager UDP clock (master/slave beat/bar sync), TextureShareSender cross-platform (Spout2/DmaBuf/Null), full NDI/Art-Net/MIDI Clock output nodes, MasterViewPanel mosaic, SceneSwitcher with ZoneSnapshot, and 352 iterations across 17 lots, v3.5 "Community" transforms the Studio into an open ecosystem with a sandboxed plugin system (PluginManager/Manifest/Validator/Sandbox with sol::environment isolation, 17 pen-tests PASS), Community Browser VS Code-style marketplace (CommunityBrowserPanel with filters/cards/detail tabs/markdown renderer/CommandPalette), GitHub publish flow (OAuth device flow, fork+PR automation), GamepadManager next-gen (haptic rumble, gyroscope/accelerometer with Kalman filter, touchpad, LED RGB, battery, GamepadNode 33 outputs, 3 shipped profiles), 27+ Lua API namespaces (plugin/midi/osc/artnet/textureShare/gamepad/noise/easing/tempo/timeline/http/fs/json/ui/media/images/sequences/models/geometry/sdf/fractals/lsystem/renderTexture/frameBuffer/compositor/authoring), procedural content generation (NoiseGenerator, GeometryGenerator, SDFPrimitives+MarchingCubes, fractal shaders, L-system), media pipeline (FFmpegBridge, ImageLoader, SequencePlayer, MeshImporter), plugin authoring tools (wizard, templates, hot reload, CLI), deep links (bbfx://), 3 example plugins, and 250 iterations across 23 lots with 673 automated tests, and v3.5.1 "Asset Library & Polish" transforms the Studio from infrastructure-perfect to content-rich with `MeshGenerator::registerDefaults()` (7 canonical procedural meshes at startup), PostProcessStack independent of OGRE Compositor (ping-pong RTT pipeline via Rectangle2D + `_render()` direct, prevFrame feedback RTT, 29 effects in catalogue), 6-mode CameraNode (orbit/fly_through/shake/dolly_zoom/track/crane with smoothstep+Slerp transitions), ParticleNode with 8 DAG ports preserving template via multiplier mode (color override via dynamic affector removal + TVC_DIFFUSE), 10 BBFx particle templates including signature 2006 ParticleTunnel, 5 vertex + 8 fragment generators + 7 post-process shaders, ShaderFxNode vec2/3/4 support and BPM fallback for audio uniforms, AssetBrowserPanel with 8 typed payloads drag&drop + Ctrl+Shift+A, standalone EffectRackPanel with MIDI/Gamepad/Keyboard learn + LED feedback + undoable bypass + F9, TextureNode lighting modes (unlit/lit/emissive) + global default setting, SceneObjectNode mFxHidden/mEntityVersion/mCurrentMaterial, SoftwareVertexShader spherical UV generation, ViewportCameraController OrbitState persistence, persistent docking layout, ColorShiftNode standard FX pattern with entity port, 14 functional scene templates (Format CompositionNode), 93 curated presets + 6 backward-compat aliases (101→93 after Lot O cleanup), 8 VJ materials (Chrome/Neon/GlassVJ/Wireframe/Hologram/Emissive/Gradient/Reflective) + 5 skybox materials, exhaustive 27-panel UI audit (Lot N: double status bar fix, auto-save complete, SetEditor playback, SurfaceEditor handles, shortcuts dialog, dead code cleanup), 195 iterations (I-1540→I-1735, I-1723 skip), 15 lots (A-O) + 37 hotfixes across 6 phases, ~232 cumulative tests PASS / 0 FAIL.

---

## License

See [LICENSE](LICENSE).
