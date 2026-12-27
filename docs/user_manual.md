# BBFx Studio — User Manual

> **Manual version:** v3.6.0
> **Product:** `bbfx-studio.exe`
> **Audience:** end users (VJs, stage designers, creatives) — not developers
> **Language:** English

This manual describes **every visible and interactive feature** of BBFx Studio: interface, panels, menus, shortcuts, nodes, and workflows. It does not cover the internal C++ API, implementation choices or architecture — those belong to the CDC, Roadmap and Epics.

---

## What's new in v3.6.0 "Showtime"

- **Gallery** (**Ctrl+Shift+H**, [chapter 20](#20-the-gallery-the-shows-and-your-music)): eight shows, twenty scenes, forty-eight effects. It opens at startup.
- **Your music**: drop a track, BBFx finds its tempo and its parts and writes a show for it.
- **Score, scenes and camera shots** on the bars of the music ([chapter 21](#21-the-score-scenes-and-camera-shots)).
- **High dynamic range picture**, physical materials, surroundings, light rigs ([chapter 22](#22-the-picture-look-materials-and-light)).
- **Swarms, particles by the hundred thousand, 3D text, ribbons, sculpted shapes, deformations** ([chapter 23](#23-matter-swarms-particles-text-ribbons-and-shapes)).
- **Video on objects**, MP4 files, playback on the beat ([chapter 12](#12-video)).
- **Takes** that play again, and **MP4 export** with the music ([chapter 24](#24-takes-and-video-export)).
- **Several PCs, one show**, commands from another PC, MIDI clock ([chapter 25](#25-several-pcs-one-show)).
- **Performance Meter**, and a picture size that adapts to a heavy scene ([chapter 26](#26-speed)).

Projects from earlier versions open unchanged, with the same picture. The former demos are under **File → Technical Examples**, the former presets under **Classics**.

---

## What changed in v3.5.3

v3.5.3 only corrects. What you may notice:

- **Escape never closes the Studio.** Leaving a modified project asks **Save / Don't save / Cancel**.
- Your files are in `Documents\BBFx`, settings and log in `%APPDATA%\BBFx`. Nothing is written in the program folder.
- **Export** gives an exact image sequence, at any size and frame rate, from the play position.
- The scale tool is on **T** (it was on **R**, which also started a keyboard rotation).
- MIDI devices can be plugged in at any time, and are remembered by name.
- **PANIC** and **PANIC ALL** can be undone with **Ctrl+Z**.
- **Image effects** show everywhere (3D view, Performance Mode, outputs, screenshots, export), and all their settings can be automated.
- The **Set Editor** opens projects, plays its transitions and saves `.bbfx-set` files.

---

## What's new in v3.5.1 "Asset Library & Polish"

BBFx Studio v3.5.1 transforms the Studio from infrastructure-perfect to content-rich. Headlines:

- **Asset Browser panel** (`Ctrl+Shift+A`, **chapter 9bis**) — 9 categories sidebar (Meshes, Textures, Materials, Shaders, Particles, Effects, Cameras, Presets, Templates) with instant search, AND multi-select tags, persisted favorites, info tooltip, and **8 typed drag&drop payloads** (Mesh/Texture/Material/Shader/Particle/Preset/Compositor/Template) + double-click actions. Ships with the new default layout (tabbed with Timeline).
- **Effect Rack panel** (`F9`, **section 10.3**) — standalone panel (extracted from Preset Browser) with LED-style green/red feedback per node, undoable bypass via `SetEnabledCommand`, and **MIDI / Gamepad / Keyboard learn buttons per row** (M/G/K) with badges showing the binding. Bindings stay active even when the panel is closed.
- **Camera with 6 modes** — `orbit` / `fly_through` / `shake` / `dolly_zoom` / `track` / `crane`, with smooth transitions (`transitionTo` smoothstep + Slerp + lerp FOV). Inputs `shake_intensity`, `fly_speed`, `damping`, `crane_amplitude`; settings `look_at` and `transition_time`. 5 ready-to-use camera presets.
- **Colored particles** — ParticleNode now has 8 DAG ports (`color.r/g/b/a`, `particle_size`, `velocity`, `lifetime`, `emission_rate`). Defaults of `-1.0` preserve the template values; non-negative values override (multiplier mode for size/velocity).
- **10 new BBFx particle templates** — Fire, ElectricArc, Confetti, MagicDust, NeonTrail, Bubbles, LaserBeam, Galaxy, MatrixRain, and the **signature 2006 ParticleTunnel** (Ring emitter, gamepad-controllable `ring_radius`/`ring_speed`/`ring_density`).
- **PostProcess in Studio viewport** — 29 effects available via `PostProcessNode` (16 BBFx + 6 OGRE adapted single-pass + 7 new). Effects appear immediately in the Studio Viewport, not just in Performance Mode. Use the `compositor` parameter on a PostProcessNode to pick from: Vignette, FilmGrain, Invert, Posterize, EdgeDetect, Pixelate, Barrel, Kaleidoscope, ChromaticAberration, VHS, HeatDistort, ASCII, MotionTrail, EdgeBlend, QuadWarp, GridWarp, Bloom, DOF, BlackAndWhite, Embossed, OldTV, Glass, Halftone, CrossHatch, OilPaint, ColorLUT, RadialBlur, FeedbackZoom, MotionTrailFB.
- **TextureNode lighting modes** — new ENUM parameter `lighting_mode` with **unlit / lit / emissive** options. `unlit` shows raw texture colors, `lit` adds standard lighting, `emissive` makes the surface glow at full brightness. A global default is configurable in `File → Settings... → Default texture lighting`.
- **15 new shaders** — 5 vertex (`explode`, `inflate`, `spiral`, `audio_pulse`, `flatten`) + 8 fragment generators (`glitch_block`, `julia`, `fire`, `fbm_warp`, `cellular_automata`, `hexagonal`, `moire`, `waveform`) + 7 post-process (`halftone`, `cross_hatch`, `oil_paint`, `color_lut`, `radial_blur`, `feedback_zoom`, `pp_motion_trail`). ShaderFxNode now accepts vec2/vec3/vec4 uniforms (decomposed as `.x/.y/.z/.w` ports).
- **8 new VJ materials** — `BBFx/Chrome`, `BBFx/Neon`, `BBFx/GlassVJ`, `BBFx/Wireframe`, `BBFx/Hologram`, `BBFx/Emissive`, `BBFx/Gradient`, `BBFx/Reflective` — pick from the Asset Browser or via a MaterialNode.
- **5 new procedural meshes** — `mobius.mesh`, `lissajous.mesh`, `helix.mesh`, `diamond.mesh`, `star3d.mesh`. Plus the 7 canonical procedural meshes are now reliably available at startup (`torus.mesh`, `cylinder.mesh`, `cone.mesh`, `plane_1m.mesh`, `torusknot.mesh`, `cube_1m.mesh`, `bbfx_plane.mesh`).
- **5 functional skyboxes** — Stormy, Morning, Evening, EarlyMorning, CloudyNoon (with bundled cubemaps).
- **14 functional scene templates** — every template in `File → New from Template ▶` now creates a complete starting scene (mesh, FX, camera, light, etc.) instead of just setting the BPM. Genre-tuned templates: ambient (BPM 70), hiphop (90), house (124), techno (135), dubstep (140), dnb (172), beat_machine (128), particle_show (140), shader_lab (120), audio_reactive (0), full_performance (≥ 8 nodes), video_mix (120), bonneballe_basic.
- **93 curated presets** + 6 backward-compatibility aliases — preset library cleaned up (101 → 93 active), 26 composition presets corrected to the proper `CompositionNode` format, misleading names renamed, phantom parameters removed. Renamed presets keep working through aliases (color_shift, monochrome_fade, perlin_pulse, perlin_breath, geosphere_explode, vertex_noise).
- **Audio "fallback" without a microphone** — ShaderFxNode shaders that use `bass`/`mid`/`high` uniforms (e.g. `audio_pulse.vert`) now produce a tempo-pulsed envelope automatically when no AudioCaptureNode is connected (quarters/eighths/sixteenths). Plug an AudioCaptureNode and the synthetic values are bypassed.
- **Persistent docking layout** — your panel arrangement is saved on `Ctrl+S` and restored on next launch (no more reset to default).
- **Persistent viewport camera** — orbit position (yaw, pitch, distance, center) is saved with the project.
- **Master View output toggling** — show/hide each output window independently from `MasterViewPanel` (rendering and texture sharing are skipped for hidden outputs).
- **27-panel UI audit** — double status bar removed, complete auto-save (zone snapshots, outputs, surface map, network, effect rack, MIDI bindings now persisted), `SetEditorPanel` playback (cut/crossfade/fade transitions), `SurfaceEditorPanel` 8 resize handles, full `Ctrl+N` / `Ctrl+D` parity with menu actions, Console history (`Up`/`Down`), `MidiActivity` device filter, `MidiMapping` Clear All confirmation, shortcuts dialog corrected.

---

## Table of contents

1. [Getting started](#1-getting-started)
2. [Anatomy of the interface](#2-anatomy-of-the-interface)
3. [Main menu bar](#3-main-menu-bar)
4. [The 3D Viewport](#4-the-3d-viewport)
5. [The Node Editor](#5-the-node-editor)
6. [The Inspector](#6-the-inspector)
7. [The Timeline](#7-the-timeline)
8. [The Scene Hierarchy](#8-the-scene-hierarchy)
9. [The Preset Browser](#9-the-preset-browser)
9bis. [The Asset Browser (v3.5.1)](#9bis-the-asset-browser-v351)
10. [Set Editor & Performance Mode](#10-set-editor--performance-mode)
11. [Audio & MIDI](#11-audio--midi)
12. [Video](#12-video)
13. [Shader Gallery & Material Editor](#13-shader-gallery--material-editor)
14. [Compositor Stack](#14-compositor-stack)
15. [Console & Debugger](#15-console--debugger)
16. [Project management](#16-project-management)
17. [Workflow tutorials](#17-workflow-tutorials)
18. [Plugins & Community (v3.5)](#18-plugins--community-v35)
19. [Gamepad (v3.5)](#19-gamepad-v35)
20. [The gallery, the shows and your music](#20-the-gallery-the-shows-and-your-music)
21. [The score, scenes and camera shots](#21-the-score-scenes-and-camera-shots)
22. [The picture: look, materials and light](#22-the-picture-look-materials-and-light)
23. [Matter: swarms, particles, text, ribbons and shapes](#23-matter-swarms-particles-text-ribbons-and-shapes)
24. [Takes and video export](#24-takes-and-video-export)
25. [Several PCs, one show](#25-several-pcs-one-show)
26. [Speed](#26-speed)

**Appendices:**

- [A. Complete node reference](#appendix-a--complete-node-reference)
- [B. All keyboard shortcuts](#appendix-b--all-keyboard-shortcuts)
- [C. Preset catalog](#appendix-c--preset-catalog)
- [D. Template catalog](#appendix-d--template-catalog)
- [E. Glossary](#appendix-e--glossary)
- [F. Troubleshooting / FAQ](#appendix-f--troubleshooting--faq)

---

## 1. Getting started

### 1.1 First launch

Start `bbfx-studio.exe` from any folder: the **Gallery** opens (chapter 20). Click a show to watch it, drop a track to get a show of your own, or press **Escape** to reach the workspace, with your last panel layout. The first launch prepares the graphics programs and takes longer than the next ones.

**Where BBFx keeps your files:**

| Folder | Content |
|---|---|
| `Documents\BBFx\projects` | suggested for your projects |
| `Documents\BBFx\presets` | presets you saved |
| `Documents\BBFx\scenes` | scenes you saved |
| `Documents\BBFx\videos` | videos converted on import |
| `Documents\BBFx\mappings` | your MIDI mappings |
| `Documents\BBFx\exports` | exported videos and images, dated |
| `Documents\BBFx\recordings` | takes (**REC**), one dated file per take |
| `Documents\BBFx\screenshots` | screenshots |
| `Documents\BBFx\plugins` | plugins you installed or made |
| `Documents\BBFx\autosave` | autosave of a project never saved |
| `%APPDATA%\BBFx` | settings, panel layout, favourites and log (`bbfx.log`) |

### 1.2 Crash recovery (Autosave)

If the previous session ended abnormally with unsaved work, the **"Recover Autosave"** dialog appears on start-up with the project name:

- **Recover** — takes that work back. The project keeps its name and stays marked as modified: nothing is written to your file until you save.
- **Ignore** — goes on without it. The autosave stays on disk.

The interval is set in **File → Settings...** (30 to 600 s).

### 1.3 Two Studios at once

Each Studio follows its own session. A `.bbfx_lock` file left by an earlier version can be deleted.

### 1.4 Drag-and-drop a file

BBFx Studio accepts files dropped on the main window:

- `.bbfx-project` → opens the project (same as **File → Open...**)
- `.zip` of a plugin → installs it
- a track (WAV, FLAC, MP3, Ogg) → becomes the music of the project; on the gallery, BBFx writes a show for it
- a video (MP4, MOV, WebM, OGV) → converted if needed, then shown on the selected object
- `.bbfx-scene` → adds the scene to the project
- `.bbfx-session` → opens a take
- `.lua` → runs the script in the embedded Lua interpreter

### 1.5 Command-line arguments

A project or a Lua script can be passed as argument:

```
bbfx-studio.exe "C:\My shows\saturday.bbfx-project"
bbfx-studio.exe lua/demos/demo_studio.lua
bbfx-studio.exe lua/dbg_autotest.lua
```

| Option | Effect |
|---|---|
| `--show ignition` | Plays a delivered show, full screen |
| `--showcase` | Plays every show, one after the other, without end |
| `--render <project or show> film.mp4` | Writes a video and closes (chapter 24) |
| `--fullscreen` | Starts full screen |
| `--silent` | No sound at all, whatever the settings |
| `--default` | Starts with the original panel layout |
| `--clear` | Forgets every setting and the layout. Your projects are not touched |
| `--install`, `--uninstall`, `--validate-plugin`, `--list-plugins` | Plugins, without opening the window |

---

## 2. Anatomy of the interface

### 2.1 Overview

The Studio layout consists of three horizontal regions:

1. **Menu bar** (top): File, Edit, View, Connect, Stage, Help.
2. **Main workspace** (dockspace): holds every resizable panel (Viewport, Node Editor, Inspector, Timeline, etc.).
3. **Status bar** (bottom): real-time indicators (FPS, node count, audio, MIDI, output, active scene).

### 2.2 Docking and panel layout

The dockspace uses **Dear ImGui docking**. You can:

- **Move a panel**: click-drag its title bar. Anchor zones appear (top, bottom, left, right, center) — release to dock.
- **Create tabs**: drop a panel onto the center of another → they share a single tabbed container.
- **Detach**: drag a panel out of any anchor zone → floating window on the desktop.
- **Resize**: hover the separator between two panels, click-drag.
- **Close**: click the cross in the panel title bar. Re-open from **View** (or **Connect** / **Stage** depending on category).
- **Hide temporarily**: every **View** entry is a checkbox.

Layout is persisted across sessions (file `imgui.ini` in the settings folder).

### 2.3 Status bar (bottom of the window)

Left to right, separated by vertical bars:

| Indicator | Description |
|---|---|
| **FPS: N** | Interface frames per second |
| **Nodes: N** | Number of nodes currently in the graph |
| **Links: N** | Number of connections between nodes (refreshed every second) |
| **Audio: On / Off** | Green when an `AudioAnalyzerNode` is active; grey otherwise |
| **MIDI: N dev, N bind** | Green: detected MIDI device count + active binding count. Grey *Off* if no device. |
| **Output: On / Off** | Blue when at least one output window (projector) is open. Hover tooltip: *"Active output windows: N — Ctrl+Shift+O → Output Manager"*. |
| **[SCN]** | Blue: Performance Mode is replaying a scene (keyboard chord or trigger). Hover tooltip: *"Scene: chord 'X' (N zones)"*. Grey *"Scene: inactive"* otherwise. |
| **`*`** (yellow) | Appears when the project contains unsaved changes. |

### 2.4 Tooltips and contextual help

Many UI elements show a hover tooltip (parameters, buttons, status indicators). When a shortcut exists, it is shown inside the tooltip or to the right of the menu entry.

### 2.5 Theme

The Studio uses the default Dear ImGui dark theme. There is no theme selector in Settings — the only customisable appearance is **Font size** (**File → Settings... → Font size**, range 10–24).

---

## 3. Main menu bar

Six menus. All entries are listed below in their on-screen order. Shortcuts appear to the right of the entries that have one — the exhaustive list is in [Appendix B](#appendix-b--all-keyboard-shortcuts).

### 3.1 File

| Entry | Shortcut | Action |
|---|---|---|
| **Gallery...** | Ctrl+Shift+H | Shows, scenes and effects with their previews (chapter 20). |
| **New** | Ctrl+N | New empty project: clears non-singleton nodes and resets the project path. |
| **Open...** | Ctrl+O | Opens a native file picker to load a `.bbfx-project` file. |
| **Save** | Ctrl+S | Saves to the project path; a project never saved asks where. |
| **Save As...** | — | Forces a *Save As...* with file picker. |
| **New from Template ▶** | — | Starts from one of the 17 templates ([Appendix D](#appendix-d--template-catalog)). |
| **Open Show ▶** | — | Opens the project of a delivered show. |
| **Technical Examples ▶** | — | Small projects that each explain one part of BBFx (the demos of version 3.5). |
| **Recent Projects ▶** | — | Submenu listing recently opened projects — click to reload directly. |
| **Export...** | Ctrl+E | Writes the show as an MP4 video or as images (chapter 24). |
| **Export Plugin ▶** | — | Makes a plugin from a subgraph, the scene or an output template. |
| **Settings...** | Ctrl+, | Opens the settings dialog (see 3.7). |
| **Exit** | Ctrl+Q or Alt+F4 | Quits, after asking what to do with unsaved changes. |

### 3.2 Edit

| Entry | Shortcut | Action |
|---|---|---|
| **Undo** | Ctrl+Z | Undoes the last command (greyed out when nothing to undo). |
| **Redo** | Ctrl+Y | Redoes the last undone action (greyed out when nothing to redo). |

Every modification routed through the **Command Manager** is undoable: create/delete node, create/delete link, parameter change via Inspector, duplicate, position change in the Node Editor, etc. Full history is visible in **View → Undo History**.

### 3.3 View

This menu controls visibility of the "general" panels. Each entry is a checkbox:

| Entry | Shortcut | Opens |
|---|---|---|
| **Viewport** | — | The interactive 3D render (see chapter 4) |
| **Node Editor** | F7 | The DAG graph editor (see chapter 5) |
| **Inspector** | F3 | Properties panel for the selected node (see chapter 6) |
| **Timeline** | F4 | Timeline / keyframes / BPM (see chapter 7) |
| **Preset Browser** | F6 | Preset library (see chapter 9) |
| **Asset Browser** | Ctrl+Shift+A | Library navigation: meshes, textures, materials, shaders, particles, effects, presets, templates (v3.5.1) |
| **Learn Panel** | Ctrl+Shift+L | Every control bound by a *Learn*, in one list |
| **Console** | F2 | Lua REPL and logs (see chapter 15) |
| **Set Editor** | — | Set editor for live performance (see chapter 10) |
| **Scene Hierarchy** | F8 | Scene tree (see chapter 8) |
| **Compositor Stack** | — | Post-processing stack (see chapter 14) |
| **Shader Gallery** | — | Shader catalog (see chapter 13) |
| **Material Editor** | — | OGRE material editor (see chapter 13) |
| **Undo History** | — | Clickable undo/redo history |
| **Test Engine UI** | — | (Debug only) ImGui test engine automation UI |

Below a separator:

- **Use Editor Camera** — toggles between free editor camera (mouse) and DAG-driven camera (`CameraNode`).
- **Performance Mode** (F5) — fullscreen toggle for the live VJ performance view (trigger grid, faders, VU meters — see chapter 10).

### 3.4 Connect

What enters the show: the music, the picture settings and the devices.

| Entry | Shortcut | Action |
|---|---|---|
| **Music** | — | Track of the project, tempo, parts, microphone (chapter 20) |
| **Look** | — | Light, colors and finish of the picture (chapter 22) |
| **Performance Meter** | — | What each node, effect and panel costs (chapter 26) |
| **MIDI Activity** | — | Incoming MIDI messages (chapter 11) |
| **MIDI Mapping** | — | MIDI learn and bindings table |
| **Effect Rack** | F9 | Effects with MIDI, gamepad and keyboard learn (section 10.3) |
| **OSC Browser** | — | Incoming OSC addresses |
| **Load Mapping Preset ▶** | — | Loads a delivered MIDI mapping |
| **Save Mapping As...** | — | Keeps the current mapping |
| **Clear All Bindings** | — | Clears every MIDI and OSC binding |
| **Gamepad...** | Ctrl+Shift+G | Gamepad panel (chapter 19) |

### 3.5 Stage (v3.4)

Dedicated to multi-output / live / projection mapping:

| Entry | Shortcut | Action |
|---|---|---|
| **Output Manager** | Ctrl+Shift+O | Manages output windows (projectors): creation, resolution, monitor, warp, blend |
| **Surface Editor** | Ctrl+Shift+S | Edits zones (parts of the render sent to each output) |
| **Network** | Ctrl+Shift+N | One show on several PCs, commands from other PCs (chapter 25) |
| **Master View** | Ctrl+Shift+M | Unified dashboard (outputs + scene) |
| **PANIC ALL** | Ctrl+Shift+1 | Emergency: resets all warps, blends, DMX, Spout — no confirmation, undone with Ctrl+Z. |

> ⚠ **PANIC ALL** is an emergency live command. Use it if a calibration goes wrong during a show; it resets *all* warp/blend profiles in one click.

### 3.6 Plugins (v3.5)

Plugin ecosystem management:

| Entry | Shortcut | Action |
|---|---|---|
| **Manage...** | Ctrl+Shift+X | Opens the Plugin Manager panel (installed plugins, enable/disable, install) |
| **Errors** | Ctrl+Shift+E | Opens the Plugin Errors panel (sandbox violations, load failures) |
| **Community Browser...** | Ctrl+Shift+C | Opens the Community Browser (VS Code Marketplace-style, browse/install/rate plugins) |
| **Command Palette...** | Ctrl+Shift+P | Quick command search (type to filter all available commands) |

### 3.7 Help

| Entry | Shortcut | Action |
|---|---|---|
| **About BBFx Studio** | F1 | Shows the *About* dialog: version, subtitle, authors |
| **Keyboard Shortcuts** | — | Opens the full shortcut table (mirror of [Appendix B](#appendix-b--all-keyboard-shortcuts)) |
| **Guided Tour** | — | Your first show in six steps, from the track to the video file |

### 3.8 Settings dialog

Opened via **File → Settings...** or **Ctrl+,**. Global parameters:

**General**
- **Auto-save interval (sec)** — 30 to 600 s. Autosave writes a backup file regularly for crash recovery.
- **Font size** — 10 to 24 px.

**Rendering**
- **Render scale** — 0.25 to 2. Below 1: softer and faster. Above 1: sharper and slower.
- **Lower it when the graphics card falls behind** — keeps 60 images per second on a heavy scene. Off by default; an export always uses its full size.
- **Default texture lighting** *(v3.5.1)* — `unlit` / `lit` / `emissive`. Sets the default `lighting_mode` for newly created `TextureNode`s. Each TextureNode can override locally via the Inspector. `unlit` = raw texture colours, `lit` = standard lighting/ambient, `emissive` = self-illuminated (texture is never darker than its source).

**Tempo**
- **Default BPM** — 60 to 240. Tempo of a new project.

**Music**
- **Output** — sound card that plays the track.
- **Muted on this PC** — the show keeps following the track, without any sound.

**Remote control**
- **Local command port (33195)** — lets tools of this PC send commands to BBFx. Never open to the network; untick to close it. **Other PCs...** opens the Network window (chapter 25).

**Plugins and links**
- **Community list cache (min)** — how long the online plugin list is kept.
- **Open them with this BBFx** — associates `bbfx://` links and `.bbfx-project` files with this program.

**Save** applies and stores at once, **Cancel** leaves everything as it was.

---

## 4. The 3D Viewport

The Viewport is the interactive 3D render window. It displays the scene in *cover* mode (fills the panel without distortion, crops any overflow at the centre). Window title: **Viewport**.

### 4.1 Toolbar (top of the panel)

Left to right:

| Button | Role | Shortcut |
|---|---|---|
| **A:Move** | Translation tool — the object follows the translate gizmo | A |
| **E:Rot** | Rotation tool — 3-axis rotation gizmo | E |
| **T:Scl** | Scale tool | T |
| `\|` | *(visual separator)* | — |
| **World / Local** | Toggles transform space (global vs object-local) | — |
| **Snap** | Enables grid snapping (hold Ctrl for temporary snap); numeric field = snap step | Ctrl (held) |
| **Grid** | Shows/hides the ground grid | — |
| **Overlays** | Shows/hides overlays (gizmos, outlines, labels, axis indicator) | — |

Active buttons are coloured (green for Snap, blue for Grid, yellow for Overlays).

### 4.2 Rendering and overlays

- The rendered image fills the panel. If panel aspect ratio differs from the render target, the image is centered and cropped on the overflowing sides (no black bars).
- **Top-left overlay** (when *Overlays* is on): FPS, effective resolution (`WxH`), cyan **"Design Mode"** tag.
- **Bottom-left axis indicator**: three short red/green/blue lines (X/Y/Z) projected through the current camera orientation — a compass.

### 4.3 Mouse interactions

| Action | Effect |
|---|---|
| **Left-click** on an object | Selects the object, activates the gizmo, sets the orbit lock target |
| **Left-click** in empty space | Deselects |
| **Drag a gizmo handle** | Transforms the object with the active tool; holding **Ctrl** forces snap |
| **Alt + left-drag** | Orbits around the focal point |
| **Middle-drag** | Pan (camera lateral move) |
| **Mouse wheel** | Zoom |
| **Right-click held** + move | FPS camera: mouse look + ZQSD (WASD-like) movement; cursor captured and hidden |
| **Right-click held + Ctrl** | Lock-on: auto-targets the object at screen center, camera orbits around it (wheel = adjust distance) |
| **Wheel in FPS mode** | Adjusts move speed |
| **Right-click (no drag)** on object | Opens the **object context menu** |
| **Right-click (no drag)** in empty space | Opens the **Add Object** menu |
| **Double-click** | *(reserved for other panels — inactive in the viewport by default)* |

### 4.4 Object context menu

| Entry | Shortcut | Action |
|---|---|---|
| **Apply FX ▶** | — | Applies an effect: *PerlinFxNode*, *ShaderFxNode*, *WaveVertexShader* |
| **Duplicate** | Ctrl+D | Duplicates the object (creates a sibling node) |
| **Delete** | Del | Deletes the object |
| **Focus** | F | Centers the camera on the object |
| **Hide / Show** | H | Toggles visibility |
| **Lock / Unlock** | — | Locks/unlocks the object (prevents picker selection) |

### 4.5 Add Object menu (right-click on empty space)

**Add Object ▶** submenu listing every mesh available (enumerated by `ResourceEnumerator`). Click a mesh to create a `SceneObjectNode` at the right-click location (ray cast against the Y=0 plane, or 10 units in front of the camera as fallback).

### 4.6 Drag-and-drop into the Viewport

From other panels you can drop:

| Source | Payload | Result |
|---|---|---|
| **Shader Gallery → shader thumbnail** | `SHADER_NAME` | Applies the FX (same as *Apply FX* menu) to the hovered object |
| **Material Editor → material** | `MATERIAL_NAME` | Creates a `MaterialNode` bound to the hovered object |
| **Texture (anywhere)** | `TEXTURE_NAME` | Creates a `TextureNode` bound to the hovered object |
| **Particle (anywhere)** | `PARTICLE_NAME` | Creates a `ParticleNode` |
| **Asset Browser → Effects** | `COMPOSITOR_NAME` | Creates a `PostProcessNode` with this effect |

### 4.7 Keyboard transform (gizmo keyboard mode)

When an object is selected:

| Key | Action |
|---|---|
| **G** | Enters keyboard translation mode (mouse modifies position without click) |
| **R** | Enters keyboard rotation mode |
| **S** | Enters keyboard scale mode |
| **X / Y / Z** (during keyboard mode) | Constrains the transform to the X / Y / Z axis |
| **Left-click** (during keyboard mode) | Confirms the transform |
| **Ctrl** (during keyboard mode) | Enables snap during the transform |
| **Escape** | Cancels the current transform |

### 4.8 Other Viewport shortcuts

| Shortcut | Action |
|---|---|
| **F** | Camera focus on the selected object |
| **Home** | Reset camera to default position |
| **Numpad 1** | Front view; **Ctrl+Numpad 1** = back view |
| **Numpad 3** | Right view; **Ctrl+Numpad 3** = left view |
| **Numpad 7** | Top view; **Ctrl+Numpad 7** = bottom view |
| **F11** | Toggles output window fullscreen (if open) |
| **+ / -** | BPM +1 / -1 (**Ctrl+** for ±5) — works from anywhere in the Studio |
| **Space** | Play/Pause animation |
| **Escape** (outside keyboard mode) | Exits Performance Mode, otherwise clears the selection. Never closes the Studio |

---

## 5. The Node Editor

The Node Editor is the visual graph where the project's animation is built. Nodes are drawn as boxes with input pins (left) and output pins (right), connected by Bézier curves. Window title: **Node Editor**.

### 5.1 Canvas navigation

| Action | Effect |
|---|---|
| **Mouse wheel** | Zoom in/out |
| **Right-drag** (in empty space) | Pan the canvas |
| **Double-click** on empty space | Opens **Quick Add** popup (see 5.4) |
| **Initial frame** | Auto-fit: after 3 frames, the canvas fits all nodes |

### 5.2 Minimap

Bottom-right of the Node Editor: a **minimap** shows the entire graph at reduced scale with a red frame indicating the current view. Click / drag on the minimap to center the main view on that area.

### 5.3 Selection and node movement

| Action | Effect |
|---|---|
| **Left-click** on a node | Selects this node (single selection) |
| **Ctrl + left-click** | Adds / removes the node from multi-selection |
| **Left-drag** in empty space | Selection rectangle — captures overlapping nodes |
| **Left-drag** on a node | Moves the node (or the whole multi-selection) |
| **Delete** | Removes all selected nodes (and their links) |

### 5.4 Quick Add (fast creation)

Triggered by **double-click on empty space** or **Ctrl+Space**. A floating popup opens with:

- Auto-focused search field (type to filter live)
- **Up/Down arrows** — change the highlighted entry
- **Enter** — creates the selected node at cursor position
- **Escape** — closes the popup

### 5.5 Context menus (right-click)

**Right-click on empty space** → **Create Node** menu: submenus by category (Scene, FX, Math, Audio, Video, Primitive, etc.), each listing the available types. Click to create at the right-click position.

**Right-click on a link** → **Delete Link**.

**Right-click on a node** → full menu:

| Entry | Enabled when | Action |
|---|---|---|
| **Enable / Disable** | always | Disables the node (runs no longer but stays in the graph) |
| **MIDI Learn Port ▶** | always | Submenu of input ports — click starts MIDI listen; `[CC#N]` suffix when already bound |
| **Detach Particle** | ParticleNode with entity link | Detaches the particle from its host object |
| **Add / Edit / Remove Comment** | always | Free-form note attached to the node (visible in the graph) |
| **Group (Ctrl+G)** | ≥ 2 selected | Groups them in a coloured named frame |
| **Remove from "X"** | node is group member | Removes from the group |
| **Collapse / Expand** | always | Shrinks / expands the node box |
| **Align ▶** | ≥ 2 selected | Top / Bottom / Left / Right |
| **Distribute ▶** | ≥ 2 selected | Horizontally (row) / Vertically (column) |
| **Apply FX ▶** | ≥ 2 SceneObjectNodes | Applies the FX (PerlinFxNode / WaveVertexShader) to all at once |
| **Save as Preset** | always | Opens a modal to save the selection as a reusable preset (name + description) |

**Right-click on a group** (coloured frame):

| Entry | Action |
|---|---|
| Hue swatch `##hue` | Preview of group colour |
| **Select all members** | Selects every node in the group |
| **Add selection to group** | Adds the current selection to the group |
| **Ungroup (keep nodes)** | Removes the group, keeps the nodes |
| **Delete group + all nodes** | Removes the group AND all its members |

### 5.6 Creating links

Click-drag from an **output pin** (right of a node) to an **input pin** (left of another node) to create a link. The link appears as a Bézier curve coloured by signal type. An input pin accepts only one connection — a new link replaces any existing one.

**Smart wire (Ctrl+L)** — with exactly 2 nodes selected, tries to auto-link compatible ports (same name, `entity→entity`, `out→in`, etc.). If no match is found, a console message is printed.

### 5.7 Copy / paste / duplicate

| Shortcut | Action |
|---|---|
| **Ctrl+C** | Copies selected nodes to an internal clipboard |
| **Ctrl+V** | Pastes at cursor position (links internal to the selection are preserved) |
| **Ctrl+D** | Duplicates selected nodes (equivalent to Copy + Paste offset) |

### 5.8 View bookmarks

Lets you memorise up to 9 views (position + zoom) on the canvas:

| Shortcut | Action |
|---|---|
| **Ctrl+1 … Ctrl+9** | Saves current view to slot 1..9 |
| **1 … 9** | Restores the saved view (focus + zoom) |

Useful for quickly jumping between zones of a large graph.

### 5.9 Comments and groups

- **Comment**: text note attached to a node, displayed above the box. Editable from the context menu.
- **Group**: tinted frame enclosing several nodes with a customisable name. When you drag the group (its header), every member follows.

### 5.10 Collapse (node folding)

A *collapsed* node shows only its title (no ports, no contents) — useful to reduce visual clutter. Links remain functional.

### 5.11 Save as Preset (from context menu)

A **"Save as Preset"** modal opens:

- **Name** field (required)
- **Save** button — writes the preset to `Documents\BBFx\presets`; it appears at once in the Preset Browser, under *My presets*
- **Cancel** button — aborts

The preset saves the selected sub-topology (nodes + internal links + positions + parameter values).

---

## 6. The Inspector

The Inspector is the contextual properties panel: it shows the parameters of the currently selected node in the Node Editor or Viewport. Title: **Inspector**.

### 6.1 When nothing is selected

Shows a bullet list of every registered node (BulletText) — a handy overview.

### 6.2 Header of the selected node

At the top of the panel:

- **Node name** — editable via the *"Name"* field (press **Enter** to confirm).
- **Delete** button — opens a modal **"Delete node 'X'?"** (Yes / Cancel).

### 6.3 FX Stack (for scene objects)

When the selected node is a `SceneObjectNode`, an **FX Stack** section lists the effects applied to it:

- For each FX: **##en** checkbox (enable/disable), FX name, **X** button (remove)
- **+** button at the end of the list → **Quick Apply FX** popup to add a PerlinFxNode / ShaderFxNode / WaveVertexShader

### 6.4 Transform offsets (SceneObjectNode)

A dedicated block shows position, rotation, and scale **offsets** (applied on top of the DAG-driven transform):

- **DAG Priority** checkbox — when checked, the DAG transform overrides user offsets
- **Pos: x, y, z** + **X##resetPos** (reset position offset)
- **Rot: x, y, z** + **X##resetRot** (reset rotation offset)
- **Scale: x, y, z** + **X##resetScl** (reset scale offset)
- **Reset All** — resets every offset in one click

### 6.5 Parameter widgets

For each parameter (defined via `ParamSpec` in the node), the Inspector auto-generates the right widget:

| Parameter type | Widget | Details |
|---|---|---|
| **float** | Horizontal slider | Bounds `minVal` / `maxVal` from `ParamSpec` |
| **bool** | Checkbox | — |
| **string** (free text) | Text input | — |
| **texture** | *"Select texture..."* button → popup list | *Search...* field + thumbnail grid |
| **item picker** (mesh, material, particle) | *"Select..."* button → popup list | Text search, Selectable items |
| **enum / choices** | Combo box | `param.choices` defines the options |
| **color** | ColorEdit3 with hue wheel | Also shows harmony pills (complementary, 2 triads) as preview |
| **vec3** | DragFloat3 | Three drag-able numeric fields |
| **port input (float)** | Slider -10 .. +10 | For values arriving on an input port rather than a parameter |
| **port input (enum)** | Combo box | Same, port side |

**Right-click on a parameter** → **##paramCtx_\<name\>** popup with advanced options (reset, copy, MIDI Learn depending on type).

### 6.6 Node-type specific parameters

Some nodes add special widgets:

- **LuaAnimationNode** — multi-line Lua editor (**##luasrc**); **Apply** stays grey until the text changes.
- **ShaderFxNode** — one slider per uniform of the shader. The shaders themselves are chosen when the node is created (Shader Gallery, Asset Browser).
- **PostProcessNode** — the effect (**compositor**), its rank (**order**) and one slider per setting of the effect (see chapter 14).
- **ParticleNode** — the particle system (**template**); rate, lifetime, size, speed and colour are inputs.
- **TextureNode** — the texture, previewed while you choose.
- **LightNode** — type (**point** / **directional** / **spot**), colour and power.
- **CameraNode** — movement mode, field of view (**fov**) and the settings of each mode (orbit, flight, dolly, crane, shake).
- **TheoraClipNode** — the video file: type its path or choose it with **...**.

The full parameter list per node type is in [Appendix A](#appendix-a--complete-node-reference).

### 6.7 Port handling (advanced)

Ports can show their current value below the widget (read-only) when the port is connected. A connected port displays the received value (not directly editable — change the source instead).

### 6.8 Actions at the bottom of the panel

- **Name** (InputText with Enter → Return) — rename the node
- **Delete** — confirms then deletes via the Command Manager (undoable)

---

## 7. The Timeline

Time control panel for the project: playback, recording, BPM, automation lanes, and keyframe curves. Window title: **Timeline**.

### 7.1 Transport row (top)

| Button | Role |
|---|---|
| **\>** / **\|\|** | Play / Pause (glyph toggles). Shortcut **Space**. |
| **[ ]** | Stop — resets time to 0 and pauses |
| **REC** | Record: captures port modifications on *armed* lanes. Red when active. |
| **RPL / OVR** (visible while REC) | Toggles *Replace* (overwrite) / *Overdub* (superpose). Tooltip reminds the mode. |
| **Take: Play / Video / Tracks** (**Takes** button) | Plays a take again, makes a video of it, or turns it into lanes (chapter 24) |
| **Music** | Opens the Music panel: track, tempo, parts |
| **Own tempo** / **MIDI clock** | Who gives the tempo: BBFx, or a device that sends a MIDI clock |
| **LOOP** indicator | Green if automation loop region is active |
| **"N lanes, N kf"** indicator | Total lane + keyframe count (grey) |
| **BPM** (InputFloat) | Tempo between 20 and 1200 BPM — editable with mouse, with **+/-** keyboard (Ctrl+/- = ±5) |

After stopping a record, armed lanes are automatically *thinned* (redundant keyframes removed); a console message reports the removal count.

### 7.2 Beat ruler and markers (upper area)

A beat/bar ruler with numbered markers, the current position (vertical cursor), and the loop region (coloured rectangle when active). The **wheel** zooms around the mouse, out to the whole show. Above the ruler, the **score**: colored sections that call scenes, transitions and camera shots (chapter 21).

### 7.3 Chord track (band above lanes)

A horizontal track shows **chords** (musical blocks) with name and colour.

| Action | Effect |
|---|---|
| **+##addchord** | Adds a chord at the current position |
| **Drag a chord** | Moves the chord |
| **Drag an edge (InvisibleButton)** | Resizes the chord |
| **Right-click on a chord** | Opens **Chord Context Menu**: rename (InputText + Enter), Store Snapshot, Recall Snapshot, Delete |

*Store Snapshot* captures the current port state inside the chord; *Recall Snapshot* restores that state when the chord is played.

### 7.4 Automation lanes (central area)

A scrollable region (`##AutoLanes`) contains all automation lanes.

At the top:
- **+Lane** button — adds a new empty automation lane

For each lane, left to right:
- **M##mute** — mutes the lane (curve no longer applied)
- **A##arm** button (tooltip *Arm for recording*) — enables REC capture on this lane
- **±##col** — collapse / expand
- **Lane name** (Selectable) — click selects the lane (for grouped keyframe editing)

**Right-click on a lane** → menu:
- **Assign Port ▶** — tree submenu (per node → per port) to bind the lane to a DAG port
- **Generate LFO...** — generates a sine / triangle / square curve
- **Delete Lane** — removes the lane

### 7.5 Keyframes

Keyframes are drawn as diamonds along the curve.

| Action | Effect |
|---|---|
| **Left-click** on a keyframe | Selects this keyframe (clears previous selection) |
| **Shift + click** | Adds/removes from multi-selection |
| **Drag** on a selected keyframe | Moves it (time + value) |
| **Drag in empty lane** | Selection rectangle (captures overlapped keyframes) |
| **Double-click in empty lane** | Creates a keyframe at the click position |
| **Right-click on keyframe** | Opens **##kfCtx**: Interpolation (Step / Linear / Smooth / EaseIn / EaseOut / Bezier), Delete Keyframe |

Tangent handles (Bezier mode) are dragged separately.

### 7.6 Audio spectrogram

At the bottom of the Timeline, after a separator: the **audio spectrum band**. It shows the live frequency-band response (when an audio source is active via `AudioAnalyzerNode`). Visual reference for placing keyframes in sync with the music.

### 7.7 Recording (REC)

When **REC** is active:
- Every value written on ports *with an armed lane* is captured live → keyframes.
- Everything you play (keys, pads, faders, MIDI, gamepad) is kept in a dated file of `Documents\BBFx\recordings`: one take, one file. **Takes** plays it again (chapter 24).
- **RPL** mode: replaces existing keyframes in the traversed range.
- **OVR** mode: overlays, preserving previous keyframes elsewhere.

After stopping, redundant keyframes are auto-simplified.

---

## 8. The Scene Hierarchy

Shows the tree of scene objects (types `SceneObjectNode`, `LightNode`, `ParticleNode`, `CameraNode`, `SkyboxNode`, `FogNode`, `PostProcessNode`). Title: **Scene Hierarchy**. Shortcut: **F8**.

### 8.1 Display

Each scene node is shown on a row with, left to right:

| Element | Meaning |
|---|---|
| **O** / **o** | Visible / hidden (click toggles; tooltip *Hide* / *Show*) |
| **#** / **.** | Locked / unlocked (tooltip *Unlock* / *Lock*) |
| **Icon + name** (Selectable) | Click selects the node (synced with Node Editor / Viewport / Inspector) |

Icons: `[M]` Mesh, `[L]` Light, `[P]` Particle, `[C]` Camera, `[S]` Skybox, `[F]` Fog, `[X]` image effect, `[?]` unknown.

### 8.2 Reparenting via drag-and-drop

For `SceneObjectNode` only:

- **Drag** a node → payload `HIERARCHY_NODE` (tooltip *Move X*).
- **Drop on another SceneObjectNode** → reparents (becomes child of the target).
- **Drop on empty window area** → unparents (back to root level).

Children are indented 20 px under their parent.

### 8.3 Context menu (right-click on item)

| Entry | Action |
|---|---|
| **Focus** | Centers the camera on the object (same as **F** key) |
| **Hide** / **Show** | Toggles visibility |
| **Lock** / **Unlock** | Toggles lock |
| **Delete** | Deletes the node (via deferred delete — one tick later) |

When no scene object exists, the panel shows *"No scene objects"* in grey.

---

## 9. The Preset Browser

Panel to browse scenes, effects and presets, with the effect rack. Title: **Presets**. Shortcut: **F6**.

Four stacked sections, separated by horizontal lines.

### 9.1 The list

**Search presets...** filters by name, tag and description. Resting the mouse on a line shows its preview.

| Group | Content |
|---|---|
| **Effects** | The 48 effects of version 3.6.0, by family |
| **Scenes** | The 20 delivered scenes, and yours |
| **My Presets** | Those you saved (`Documents\BBFx\presets`) |
| **Plugins** | Those of the active plugins |
| **Classics** | The presets from before version 3.6.0 |

| Action | Effect |
|---|---|
| **Double-click**, or drag to the Node Editor or the Viewport | Adds it to the scene |
| **Right-click** | *Add to Scene*, *Add to Wheel* / *Remove from Wheel* |

Each effect comes with a **ControlsNode** that holds its few big settings, already wired to the music. The full list is in [Appendix C](#appendix-c--preset-catalog).

> **v3.5.1** — The previous *Assets* section and *Quick Access* bar have been **removed** from the Preset Browser. Asset navigation has moved to the dedicated **Asset Browser panel** (`Ctrl+Shift+A`, see chapter 9bis), and the effect rack has been **extracted** into its own panel with proper bypass and learn modes (`F9`, see section 10.3). The Preset Browser now focuses purely on preset listing.

---

## 9bis. The Asset Browser (v3.5.1)

Dedicated panel for browsing, searching and dragging every kind of asset registered in the Studio. Title: **Asset Browser**. Shortcut: **Ctrl+Shift+A**. Available from the **View** menu and from the *Open Asset Browser* entry of the Node Editor context menu.

### 9bis.1 Layout

The panel is split into two regions:

- **Sidebar** (left) — categories and tags
- **Main area** (right) — toolbar (search bar + Grid/List toggle) and grid/list of assets

### 9bis.2 Categories

The sidebar lists the categories, each with the number of items it holds:

| Category | What it shows |
|---|---|
| **All** | Every category together |
| **Meshes** | 3D models, including those built by a node |
| **Textures** | Images |
| **Materials** | Materials, including the `BBFx/*` ones |
| **Shaders** | `.frag` and `.vert` files of `resources/shaders/` |
| **Particles** | Particle templates (`BBFx/*`, `Examples/*`) |
| **Effects** | Full-screen effects |
| **Videos** | Your videos and those of the pack |
| **Presets** | Shipped, yours, and from plugins |
| **Templates** | `lua/templates/*.lua` |

Click a category to filter. **All** shows everything by default.

### 9bis.3 Search and tags

- **Search field** (top of the main area) — instant filter on **name + description + tags**, case-insensitive substring match. Refreshes within 16 ms even with 200+ assets.
- **Tags** in the sidebar (under categories) — each asset is tagged (`geometry`, `audio`, `beat`, `organic`, `glitch`, `retro`, `glow`, `abstract`, `composition`, `flagship`, `postprocess`, `camera`, `particle`, `shader`, etc.). Multi-select uses **AND** (intersection).
- The 3 filters (category + tags + search) **stack** — assets must match all simultaneously.

### 9bis.4 Grid view (default)

64×64 thumbnails arranged in a responsive grid. Default thumbnails are generic icons per type (mesh = cube, texture = image swatch, shader = code icon, etc.). The number of columns adapts to the panel width. Scroll is virtualized via `ImGuiClipper` for fluid 60 fps with hundreds of assets.

### 9bis.5 List view

Toggle the **Grid/List** button in the toolbar. Each row shows: name + type + description on a single line. Same data, easier to read for long lists.

### 9bis.6 Tooltip

Hovering an asset shows a tooltip with:

- Name + type
- Description
- For **meshes**: vertex / triangle count when available
- For **shaders**: list of uniforms parsed from the file
- For **presets**: number of nodes in the graph

### 9bis.7 Favorites

Right-click an asset → context menu **Add to Favorites** / **Remove from Favorites**. A **Favorites** section is pinned to the top of the grid, separated from the rest by a visual divider. Favorites are persisted in the user preferences (`settings.json`).

### 9bis.8 Drag and drop

Drag any asset out of the panel onto a compatible target. Eight typed payloads are emitted (aligned with `ViewportPanel` and `NodeEditorPanel`):

| Payload | Source asset type | Targets and effect |
|---|---|---|
| `MESH_NAME` | Mesh | **Viewport** → creates a `SceneObjectNode` at the drop position (raycast). **Node Editor** → creates a `SceneObjectNode` at the drop point with `mesh_file` pre-set. |
| `TEXTURE_NAME` | Texture | **SceneObjectNode** (Viewport or Node Editor) → creates a `TextureNode` linked to that scene object. |
| `MATERIAL_NAME` | Material | **SceneObjectNode** → creates a `MaterialNode` linked to that scene object. |
| `SHADER_NAME` | `.frag` / `.vert` | **SceneObjectNode** → creates a `ShaderFxNode` via `dbg.create_with_shader`. |
| `PARTICLE_NAME` | Particle template | **Viewport** / **Node Editor** → creates a `ParticleNode` with the `template` parameter pre-set (uses `dbg.create_with_param`). |
| `COMPOSITOR_NAME` | Post-process effect | **Node Editor** → creates a `PostProcessNode` with `compositor` pre-set. |
| `PRESET_NAME` | Preset | **Viewport** / **Node Editor** → instantiates the entire graph via `dbg.preset()`. |
| `TEMPLATE_NAME` | Template | **Node Editor** → loads the template via `dofile`. |

### 9bis.9 Double-click actions

Double-clicking an asset performs the same action as the typical drop target:

| Asset type | Action |
|---|---|
| Mesh | Creates a `SceneObjectNode` in the active scene |
| Preset | Instantiates the preset (same as drop on Viewport) |
| Particle | Creates a `ParticleNode` with the chosen template |
| Effect | Creates a `PostProcessNode` |
| Template | Loads the template |
| Texture / Material / Shader | Creates the corresponding node with the asset pre-filled |

### 9bis.10 Default layout

The Asset Browser is **enabled by default** and docked alongside the Timeline (tabbed in the bottom dock). The first launch sets the default layout; subsequent launches restore the user's customised layout (saved on every `Ctrl+S`).

---

## 10. Set Editor & Performance Mode

Two distinct but complementary tools for preparing and running a live set.

### 10.1 Set Editor

Builds a VJ set: a list of segments played one after the other. Title: **Set Editor**.

Header, *"VJ Set List"* (grey) and four buttons:

| Button | Action |
|---|---|
| **+ Add Segment** | Adds a segment named *Segment N* |
| **Play Set** | Starts at the segment shown in yellow; becomes **Stop** while playing |
| **Open...** | Opens a saved set (`.bbfx-set`) |
| **Save As...** | Saves the set to a file, in `Documents\BBFx\sets` by default |

While playing, a green line shows the current segment and a bar shows the measure (*Bar 3 / 16*).

Each segment unfolds and holds:

| Field | Type | Range |
|---|---|---|
| **Name** | text | — |
| **Project** | text and **...** button | Project to open. A bare name is looked up in `Documents\BBFx\projects`. Empty: the current scene goes on |
| **Duration (bars)** | slider | 1 to 128 bars of four beats |
| **BPM** | slider | 40 to 200, set when the segment starts |
| **Transition** | list | How the segment is left, see below |
| **Trans. beats** | slider | 1 to 16 beats |
| **Notes** | text | — |
| **Delete** button | — | Removes the segment |

The **transition** of a segment says how the next one comes in:

| Transition | Effect |
|---|---|
| `cut` | Immediate |
| `crossfade` | The last picture of the segment fades into the next one |
| `fade_in` | The next one comes up from black |
| `fade_out` | The segment goes to black during its last beats |

After the last segment the picture stays black until **Stop**.

**Reorder**: drag a segment up or down.

At the bottom, **<< Prev** and **Next >>**: while playing, they go to the neighbouring segment with the transition; when stopped, they choose the first segment to play.

The set follows the tempo and waits while playback is paused. **PANIC** ends a running transition at once without stopping the set. The set stays in place from one project to the next and from one launch to the next; **Save As...** keeps a copy.

### 10.2 Performance Mode (F5)

**Performance Mode** is the fullscreen view dedicated to live performance. Toggled with **F5** or **View → Performance Mode**. Pressing **F5** again or **Escape** exits.

**Layout** (decoration-less window, full screen):

```
┌──────────────────────────────┬────────────────┐
│                              │ Trigger Grid   │
│     OGRE Viewport            │ (16 per page)  │
│     (80% of width)           │ ─────────────  │
│                              │ Faders (8)     │
│  Preset Wheel (top-left)     │ ─────────────  │
│                              │ Crossfader     │
│                              │                │
│       [ PANIC ]              │                │
├──────────────────────────────┴────────────────┤
│   VU meters    BPM overlay                    │
└───────────────────────────────────────────────┘
```

#### 10.2.1 Trigger Grid (top-right)

- 4×4 grid = **16 triggers per page**, multiple pages possible.
- **+##addPage** button to add a page.
- **Tab** cycles pages in order.
- Each trigger is a 56×48 px button, coloured by its `hue` parameter. Active state is shown visually.

**Keyboard shortcuts**:
- **1 to 9**: toggle triggers 1 to 9 of the current page
- the row of letters below (**Q W E R T** or **A Z E R T Y**, by position): triggers 10 to 14
- **Left**, **Right**: choose a fader; **Up**, **Down**: move it
- **Space**: play or pause
- (triggers 15-16: mouse or MIDI only)

**Right-click a trigger** → context menu:

| Entry | Effect |
|---|---|
| **Enable Node ▶** | Submenu of DAG nodes — enables the selected node |
| **Disable Node ▶** | Same, disables |
| **Toggle Compositor ▶** | Turns an image effect of the scene on or off |
| **Set Param ▶** | For each node / port, **Assign** (bind current value) or **Reset** |
| **Load Preset ▶** | Loads a preset on trigger fire |
| **Go to Scene ▶** | Brings in a scene of the project, with its transition |
| **Go to Section ▶** | Jumps to a section of the score, at the end of the bar |
| **Edit Macro ▶** | Macro editor: action list (`##macroAction` InputText), **X##del** to delete an action, **+ Add Action** to add one |
| **Clear Snapshot** / **Capture Current as Snapshot** | Port snapshot attached to the trigger |
| **Clear Scene** / **Capture Scene** | Same for a full scene |
| **MIDI Learn** / **Cancel MIDI Learn** / **Clear MIDI** | Binds or unbinds a MIDI Note to the trigger |
| **Hue** (SliderFloat 0-1) | Button colour |
| **Momentary** (Checkbox) | Momentary mode (release = off) vs toggle |
| **Clear** | Wipes the trigger configuration |

#### 10.2.2 Faders (middle-right)

**8 vertical faders** (`VSliderFloat`, 44×100 px). Each:

- Float value bounded by `minVal`/`maxVal`
- **M##midi\<i\>** button for MIDI Learn (binds a CC)
- **Right-click a fader**:
  - **Quick Assign ▶** — pre-filled list of *commonly automated* ports
  - Per-node → per-port submenu for manual assignment
  - **Clear** — unbinds the fader

**Auto-assign** gives the free faders to the main settings of the scene: the eight commands of a scene of chapter 21 come first.

**Keyboard shortcut**: **M** triggers MIDI Learn on the hovered fader.

#### 10.2.3 Crossfader

A horizontal 0-100 % fader with:
- **##cfActive** checkbox — enables crossfade
- **##crossfade** slider (0-100 %)
- **Auto** button — launches an automatic fade over N beats

#### 10.2.4 Preset Wheel (top-left of the viewport)

Interactive circular wheel showing presets marked *"Add to Wheel"*. Each preset occupies a sector. Click a sector = instant activation.

Available popup menu:
- **Capture Current** — captures the current state as a wheel snapshot
- **Presets ▶** — submenu to add a preset manually

#### 10.2.5 VU Meters and BPM overlay (bottom)

- Horizontal **VU meters** show the live audio level (several bands depending on `AudioAnalyzerNode` config).
- The **BPM overlay** shows the current tempo (large digits) + a beat indicator that flashes on every detected kick.

#### 10.2.6 PANIC button (bottom center of viewport)

Red **PANIC** button (120×36 px) — click = emergency reset on Performance Mode effects / state (*different* from the global `PANIC ALL` in the Stage menu, which also resets warp/blend/DMX/Spout).

#### 10.2.7 MIDI in Performance Mode

When a MIDI device is connected:
- Incoming CCs update assigned faders and push the value to the bound DAG port.
- Note On/Off fire assigned triggers (respecting *Momentary* config).
- Timeline REC captures received values with their beat.

#### 10.2.8 MacroRunner

Macros (lists of actions on a trigger) run *beat-gated*: each action waits for the current beat to reach the target before executing. Syntax `wait:N` = wait N beats before the next action.

### 10.3 Effect Rack (v3.5.1)

Standalone panel that lists every node currently registered in the graph and lets you toggle each one on/off in real time, with optional MIDI / Gamepad / Keyboard bindings per row. Title: **Effect Rack**. Shortcut: **F9**. Available from the **Connect** menu.

The Effect Rack used to live inside the Preset Browser; in v3.5.1 it is a fully autonomous panel with proper bypass and learn modes. Bindings remain active **even when the panel is closed**.

#### 10.3.1 Per-row controls

Each node appears on its own row with the following controls (left to right):

| Control | Behaviour |
|---|---|
| **LED dot** | Round dot showing the node state — **green** when active, **red** when bypassed. Dimmed/grey text when bypassed. Pattern matches the role indicators in MasterView. |
| **Checkbox** | Toggles the node's `enabled` flag. The action is **undoable** via `SetEnabledCommand` (same command as the Node Editor right-click *Disable* — both stay in sync). |
| **Node name + type** | Display name of the node (instance name + type label). |
| **M (MIDI Learn)** | Click to enter MIDI learn mode for this row, then move a fader / press a pad. Once captured the button shows a badge such as `[CC42]` or `[N60]`. CC > 0.5 → enable, CC ≤ 0.5 → disable. Note Down → enable, Note Up → disable. Uses `MidiLearnManager` with target type `rack_toggle`. |
| **G (Gamepad Learn)** | Click then press a button on any connected gamepad. Badge shows the source token, e.g. `[buttonA]`. Application uses front-edge detection (one toggle per press). |
| **K (Keyboard Learn)** | Click then press any keyboard key. Badge shows the bound key, e.g. `[F]`. Front-edge detection. The handler runs **before** the global shortcut dispatcher, so any key can be bound — a yellow tooltip warns when binding a globally-used key (F1-F8, Space, Escape, etc.). The handler respects `WantCaptureKeyboard` (no toggle while typing in a text field). |

#### 10.3.2 Persistence

- **Keyboard and gamepad bindings** are saved with the project in `extraJson["effectRack"]` (key codes as integers, gamepad source tokens as strings).
- **MIDI bindings** are managed by `MidiLearnManager` and saved in the project's MIDI bindings section.

#### 10.3.3 Live performance use

Bindings continue to work whether the Effect Rack panel is visible, hidden, or used in Performance Mode. The bindings update tick is unconditional: enable/disable a node by hitting the bound MIDI CC, gamepad button, or keyboard key from anywhere in the application.

---

## 11. Audio & MIDI

External interaction is handled by four dedicated panels, all accessible from the **Connect** menu. Audio itself is driven via **nodes** in the DAG and visualised in the Timeline (spectrogram) and Performance Mode (VU meters).

### 11.1 Audio — flow and control

BBFx has no standalone audio panel. Audio enters the system via nodes:

| Node | Role |
|---|---|
| **AudioCaptureNode** | Captures an audio input (microphone, interface) as raw stream |
| **AudioAnalyzerNode** | Live FFT analysis — outputs a spectrum (frequency bins) + bass / mid / high levels |
| **BeatDetectorNode** | Detects kicks / pulses → outputs a *beat* boolean + estimated BPM |
| **BeatTriggerNode** | Beat-based trigger usable as a trigger inside the graph |

To enable audio:

1. Open the **Node Editor** (**F7**)
2. **Right-click → Create Node → Audio → AudioCaptureNode**
3. Link its output to an **AudioAnalyzerNode** then to a **BeatDetectorNode**
4. The status bar turns to **Audio: On** (green)
5. The **Timeline** shows the spectrogram at the bottom
6. **Performance Mode** (F5) displays the VU meters and BPM overlay

The **Default BPM** parameter in the Settings dialog (60-240) is used only when no `BeatDetector` is active.

### 11.2 MIDI Activity (Connect → MIDI Activity)

**MIDI Activity** window — live monitor of incoming MIDI messages.

Header:
- **Messages: N \| Rate: N.0/s** — total count + instant rate (per second)
- **Clear** button — wipes the log and resets the count

Filters:
- **Ch Filter** (InputInt, 0-16) — 0 = no filter; otherwise shows only the chosen channel

Scrollable log (truncated to `kMaxEntries`, several thousand):

| Colour | Type |
|---|---|
| **Green** | NoteOn / NoteOff (displayed `Ch\<N\> NoteOn C4 vel=127`) |
| **Blue** | Control Change (`Ch\<N\> CC CC#74=64`) |
| **Yellow** | Program Change |
| **Grey** | PitchBend, Aftertouch, etc. |

The log auto-scrolls as new messages arrive.

### 11.3 MIDI Mapping (Connect → MIDI Mapping)

**MIDI Mapping** window — centralised binding management.

Two states:

**1. Learning** — magenta banner *"LEARNING: waiting for MIDI input → \<target\>"* + **Cancel** button. The next MIDI message captures and creates the binding.

**2. Idle** — three quick-learn buttons:
- **Learn Fader** — prepares listening for a fader (type `fader`, default index 0)
- **Learn Trigger** — same for a trigger

For a node input, use the right-click menu of the **Node Editor**.

Below a separator: **"Bindings: N"** indicator and a sortable **bindings table**:

| Column | Contents |
|---|---|
| **Type** | `cc` (blue) or `note` (green) |
| **CC/Note** | Number (0-127) |
| **Ch** | MIDI channel (1-16) |
| **Target** | `Fader N`, `Trigger N`, or `<node>.<port>` |
| **Min** | Floor value (DragFloat 0-1, step 0.01) |
| **Max** | Ceiling value (DragFloat 0-1, step 0.01) |
| **X** | Remove-row button |

Bottom: **Clear All Bindings** button — removes all bindings at once (same as **Connect → Clear All Bindings**).

### 11.4 OSC Browser (Connect → OSC Browser)

**OSC Browser** window — tree explorer of received OSC addresses.

- **"Discovered addresses: N"** indicator + **Clear** button
- When empty: *"No OSC messages received yet"* in grey
- Otherwise: hierarchical tree built from `/a/b/c` style addresses
  - Internal nodes: collapsible **TreeNode**
  - Leaves: **Selectable**. Click = copies the full address to the clipboard. Hover tooltip.

Useful to discover addresses sent by a device (TouchOSC, Lemur, etc.) before binding them to ports via MIDI Learn equivalent or an `OscInputNode`.

### 11.5 MIDI Learn from the Node Editor

From the **Node Editor**, the **node context menu** exposes **MIDI Learn Port ▶**: a submenu listing every input port of the node with `[CC#N]` annotation when already bound. Click to enter Learn mode (display `>> portname <<`), the next received CC/Note creates the binding. Click again to cancel.

Same mechanism via **right-click on a fader** or **trigger** in Performance Mode (see chapter 10).

### 11.6 Load / save mappings

From the **Connect** menu:

- **Load Mapping Preset ▶** — submenu listing available MIDI preset files (*.json*)
- **Save Mapping As...** — saves the current mapping as a new file

The menu also offers **Clear All Bindings** to start from scratch.

---

## 12. Video

A video is played by a **TheoraClipNode** and shown on an object, an overlay or a mosaic. BBFx plays **Ogg Theora** (`.ogg`, `.ogv`); MP4, MOV and WebM files are converted once, on import, into `Documents\BBFx\videos`.

### 12.1 Inserting a video clip

1. Select an object, then drop the video file on the window. It is converted if needed, and appears on the object.
2. Without an object: **Right-click → Create Node → Video → TheoraClipNode**, then **filename** in the Inspector, and a link from **material_ready** to the **material_source** input of an object.

Converting needs `ffmpeg` on this PC (`winget install ffmpeg`). Without it, only `.ogg` and `.ogv` files open.

### 12.2 TheoraClip inputs

The video follows the show time: it stays exact when rendering slows down and during an export. It has no sound.

| Port | Default | Role |
|---|---|---|
| **play** | 1.0 | ≥ 0.5 plays, < 0.5 pauses |
| **loop** | 1.0 | ≥ 0.5 loops, < 0.5 plays once |
| **speed** | 1.0 | Playback speed |
| **reverse** | 0.0 | ≥ 0.5 plays the reversed file given by **reverse_filename** |
| **time_control** | 0.0 | When linked, sets the position in the video, in seconds |
| **beats** | 0.0 | Number of beats the video lasts: it then follows the tempo. 0 keeps its own speed |
| **jump**, **jump_to** | 0.0 | A rise of **jump** goes to **jump_to** (0 start, 1 end), at the beat chosen by the setting **quantize** |
| **repeat**, **repeat_beats** | 0.0 | ≥ 0.5 plays the last **repeat_beats** again and again |
| **key_color**, **key_reach**, **key_soft** | — | Color made transparent, and how widely (setting **key**: none, color, dark, light) |
| **screen_lines**, **screen_strength** | — | Lines of the old tube or of the diode wall (setting **screen**: none, tube, diodes) |

### 12.3 Outputs

| Port | Role |
|---|---|
| **playing** | 1.0 while the clip plays |
| **frame_ready** | 1.0 when a new image is shown |
| **material_ready** | 1.0 while the material is valid and the clip plays |
| **color.r/g/b**, **brightness** | Average color and brightness of the picture: link them to a light |
| **material_out** | Material showing the video, for a `MaterialBridgeNode` |

### 12.4 Video texture crossfade

A `VideoCrossfadeNode` mixes two videos: link two `TheoraClipNode`s to it and drive its mix input.

### 12.5 On an object

The setting **picture_place** of a `SceneObjectNode` says how the picture sits: `model` (the way the object was drawn), `wrapped` (around it) or `projected` (thrown by the light or the object linked to its **projector** input). **picture_size** and **picture_repeat** adjust it; **screen** above 0 makes the picture shine by itself.

Several objects can each show a part of the same video: see **picture_part**, and the presets *Video Mosaic*, *Video Planet* and *Projected Statue*.

### 12.6 Reversed playback

**reverse** plays a file backwards by itself. For long videos, a reversed file is lighter: render it first, from the original film (`ffmpeg -i clip.mp4 -vf reverse -c:v libtheora -q:v 7 -g 1 -an clip_reverse.ogv`), give it in **reverse_filename**, then drive **reverse**.

---

## 13. Shader Gallery & Material Editor

Two separate panels for **procedural shaders** (animated GLSL effects) and **OGRE materials** (surface properties).

### 13.1 Shader Gallery

**Shader Gallery** window — catalogue of the 8 procedural shaders in BBFx, with animated preview.

| Shader | Fragment file |
|---|---|
| **Plasma** | `plasma.frag` |
| **Voronoi** | `voronoi.frag` |
| **Mandelbrot** | `mandelbrot.frag` |
| **Truchet** | `truchet.frag` |
| **Flow Field** | `flowfield.frag` |
| **Tunnel** | `tunnel.frag` |
| **Reaction Diffusion** | `reaction_diffusion.frag` |
| **Sphere Trace** | `sphere_trace.frag` |

Grid display of 64×64 thumbnails (columns adapt to panel width). Each thumbnail shows a live animation.

| Action | Effect |
|---|---|
| **Left-click** | Selects the shader (blue border) |
| **Double-click** | Applies the shader to the selected scene object (via `mApplyCb` callback) |
| **Drag-and-drop** | Payload `SHADER_NAME` (frag file name) — droppable on the Viewport or a Node Editor object |
| **Hover** | Tooltip: full name + fragment file |

Panel header reminds: *"Double-click to apply shader to selected object"*.

### 13.2 Material Editor

**Material Editor** window — editor for an existing OGRE material.

**Empty state** (no material loaded): shows *"No material selected"* and *"Double-click a material in the browser to open it here."*

Once a material is loaded (name shown in cyan *"Material: \<name\>"*), the panel contains:

**1. Preview** — 128×128 px sphere rendered live with the current material (when `ShaderPreviewRenderer` is available).

A **physical** material shows instead **Surface** (color, metal, roughness, relief, glow), **Pattern** (a second color) and **Pictures** (one per map). See section 22.3.

**2. Colors** (section, classic materials) — 4 × ColorEdit3 + 2 sliders:

| Control | Range |
|---|---|
| **Diffuse** (ColorEdit3) | diffuse colour |
| **Specular** (ColorEdit3) | specular colour |
| **Ambient** (ColorEdit3) | ambient colour |
| **Emissive** (ColorEdit3) | self-illumination |
| **Shininess** (SliderFloat) | 0 to 128 |
| **Alpha** (SliderFloat) | 0 to 1 |

Every change is **applied immediately** to the in-memory OGRE material (no *Apply* button).

**3. Textures** (section) — lists the material's texture unit states:

- *"No texture slots"* when empty
- Otherwise per slot: 48×48 thumbnail (via thumbnail cache) + label `Slot N: \<name\>`

**4. New material**

Type a **Name**, choose what it starts from (**Physical**, **Classic** or **Copy of this one**), then **Create**. Your materials are kept in the project.

---

## 14. Compositor Stack

**Compositor Stack** window: the chain of image effects (bloom, blur, colours, kaleidoscope…) over the whole picture. The effects show everywhere: 3D view, Performance Mode, outputs, screenshots and export.

### 14.1 Display

Header: **"Effect Chain (N)"**, or **"No effect in the scene"**.

Effects are listed in the order they are applied, the first one at the top:

| Element | Role |
|---|---|
| **::** | Handle: drag it onto another line to change the order |
| **O** / **-** | On / off. **Shift + click**: only this effect stays on; a second Shift + click brings the previous state back |
| **Effect name** | Grey when off. Hover to see the name of the node |
| **X** (right side) | Removes the effect |
| **Sliders** | All the settings of the effect |

**Ctrl+Z** undoes each of these.

### 14.2 Adding an effect

- **Drag** an effect from **Asset Browser → Effects** onto the window, the 3D view or the Node Editor;
- or, in the **Node Editor**, **Right-click → Create Node → PostProcess → PostProcessNode**, then choose the effect (**compositor**) in the Inspector.

A new effect is applied after the others. The 29 effects are listed in **Asset Browser → Effects**.

### 14.3 Driving an effect

Each effect is a **PostProcessNode** of the graph. Its settings (for instance `threshold` and `intensity` for *Bloom*) are **inputs** of the node: link them to another node, animate them in the Timeline, give them to a fader or a MIDI knob. They change with the chosen effect; coming back to an effect brings its settings back.

The **enabled** input turns the effect on or off, and the **order** setting gives its rank.

Older projects holding a `CompositorNode` open and work the same way.

---

## 15. Console & Debugger

The Studio embeds a **Lua interpreter** accessible via the Console and a full **debug API** (`dbg.*`) runnable both from the console and from `.lua` scripts.

### 15.1 The Console

**Console** window. Shortcut: **F2**.

On open, the panel shows:

```
BBFx Studio Console v3.1
Type Lua expressions. Tab for autocompletion. help() for commands.
```

**Toolbar**:
- **Copy All** (SmallButton) — copies the whole output to the Windows clipboard
- **Clear** — wipes the output area

**Output area**: auto-scrolls on new lines.

- Lines containing *"error"* or *"Error"* are shown in **red**.
- Text is wrapped to the panel width.
- History bounded to `kMaxOutput` lines (several thousand).

**Input field** (bottom, always focused):

| Key | Effect |
|---|---|
| **Enter** | Executes the command, appends to history, clears the field |
| **Tab** | Autocompletion: proposes node names matching the typed prefix |
| **Escape** | Clears the current line |

Each executed command is prefixed with `bbfx> ` in the log. Non-nil results are prefixed with `--> `.

### 15.2 Built-in console commands

Added globally to the Lua runtime (callable without prefix):

| Command | Description |
|---|---|
| `help()` | Shows help in the console |
| `graph()` | Lists every node (with port values) and every link |
| `ports("nodeName")` | Details the inputs/outputs of a node |
| `set("node", "port", val)` | Sets the value of an input port |
| *any Lua expression* | Evaluated and its result is shown (`--> \<value\>`) |

### 15.3 The `dbg.*` API

Global module available from the console, Lua scripts (CLI arguments), and snippets. This is the reference API for scripting / automating the Studio.

Type `dbg.help()` in the console to show the complete list. Summary by category (full list in [Appendix B](#appendix-b--all-keyboard-shortcuts), dedicated section):

**Node and graph management:**

| Command | Role |
|---|---|
| `dbg.create(type, name)` | Creates a node |
| `dbg.create_with_param(type, name, param, val)` | Creates with an initial parameter |
| `dbg.create_with_shader(name, frag)` | Creates a ShaderFxNode with shader |
| `dbg.delete(name)` | Removes a node |
| `dbg.ui_delete(name)` | Removes via CommandManager (undoable) |
| `dbg.undo()` / `dbg.redo()` | Programmatic undo/redo |
| `dbg.set_enabled(name, bool)` / `dbg.is_enabled(name)` | Enable/disable |
| `dbg.preset(name)` | Instantiates a preset |
| `dbg.link(from, fport, to, tport)` / `dbg.unlink(...)` | Links |
| `dbg.set(node, port, val)` / `dbg.get(node, port)` | Port read/write |
| `dbg.list()` / `dbg.links()` / `dbg.types()` / `dbg.presets()` | Enumerations |
| `dbg.inspect(name)` | Node details |
| `dbg.clear()` | Empties the DAG |
| `dbg.screenshot("path.png")` | Viewport capture |
| `dbg.fps()` | Current FPS |
| `dbg.test()` | Internal test suite (34 assertions) |

**Editing and view:**

| Command | Role |
|---|---|
| `dbg.select(name)` / `dbg.select_nodes(...)` | Selection |
| `dbg.group(name)` / `dbg.ungroup(name)` / `dbg.list_groups()` | Groups |
| `dbg.comment(name, text)` / `dbg.get_comment(name)` | Comments |
| `dbg.collapse(name, bool)` / `dbg.is_collapsed(name)` | Collapse |
| `dbg.align(dir)` / `dbg.distribute(dir)` | Alignment / distribution |
| `dbg.camera_move(x,y,z)` / `dbg.camera_orbit(yaw,pitch)` | Camera |
| `dbg.transform(name, px,py,pz)` / `dbg.reparent(child, parent)` | Transforms |
| `dbg.material_edit(matName, prop, ...)` / `dbg.material_create(name)` | Materials |
| `dbg.shader_apply(frag, target)` | Shader on object |
| `dbg.mode("design")` / `dbg.mode("perf")` | Studio mode |
| `dbg.trace(name)` | Traces a node |

**MIDI (v3.3 / v3.4):**

`dbg.midi_devices`, `dbg.midi_open`, `dbg.midi_close`, `dbg.midi_inject`, `dbg.midi_monitor`, `dbg.midi_send`, `dbg.midi_poll`, `dbg.midi_clock_start/stop/status`, `dbg.midi_learn_fader/trigger/port`, `dbg.midi_learn_cancel`, `dbg.midi_bindings`, `dbg.midi_clear_bindings`.

**Performance Mode:**

`dbg.trigger_page`, `dbg.trigger_fire`, `dbg.trigger_set_macro`, `dbg.fader_assign`, `dbg.fader_get`, `dbg.crossfade_set`, `dbg.crossfade_auto`, `dbg.crossfade_capture`, `dbg.wheel_add`, `dbg.wheel_remove`, `dbg.wheel_fire`, `dbg.record_start`, `dbg.record_stop`.

**Outputs and projection (v3.4 Lots A-K):**

`dbg.output_open/close/fullscreen/resolution` (slot 0 compat), `dbg.output_add/remove/list` (multi), `dbg.output_warp(id, 8 points)`, `dbg.output_warp_reset`, `dbg.output_warp_panic`, `dbg.output_blend(id, L/R/T/B/gamma)`, `dbg.output_blend_reset`, `dbg.output_gridwarp(id, row, col, x, y)`, `dbg.output_gridwarp_reset`, `dbg.wizard_start/click/cancel/state`.

**Zones (Surface Editor):**

`dbg.zone_add(name, x, y, w, h)`, `dbg.zone_remove(id)`, `dbg.zone_assign(zoneId, outputId)`, `dbg.zone_list()`.

**Peripheral outputs:**

`dbg.spout_enable(id, name)` / `dbg.spout_disable(id)`, `dbg.ndi_status()`, `dbg.artnet_send(ip, uni, ...channels)`, `dbg.artnet_quick_assign(name)`.

**Scene Switcher and Master View:**

`dbg.scene_capture(name)`, `dbg.scene_apply(name)`, `dbg.scene_list()`, `dbg.master_view()`.

**PANIC:**

`dbg.panic_all()` — same as the **Stage → PANIC ALL** button (resets warp/blend/DMX/Spout/network).

**UI tests:**

`dbg.run_ui_tests()` — launches the ImGui Test Engine automated suite.

### 15.4 Undo History

**Undo History** window — shows the full undoable / redoable command history, clickable.

**Display**:
- Header: *"Undo stack: N \| Redo stack: N"*
- Upper zone: **Redo** entries (grey, oldest to newest)
- Coloured marker: **>>> Current <<<**
- Lower zone: **Undo** entries (most recent on top, highlighted blue)

**Interactions**:
- **Click a Redo entry**: redoes up to that position (chained redos)
- **Click an Undo entry**: undoes to that position (chained undos)

Each entry shows the command's `description()` — typically: *"Create node 'mynode'"*, *"Delete link …"*, *"Set param …"*, *"Reparent …"*, etc.

---

## 16. Project management

### 16.1 File format

A BBFx project uses the **`.bbfx-project`** extension. It is a JSON file serialising:

- The full graph (nodes + links + positions + parameters)
- Groups, comments, view bookmarks
- Animation data (lanes, keyframes, chords)
- Output configuration (slots, warp, blend, zones) for v3.4
- MIDI bindings
- Pads, faders and Preset Wheel of Performance Mode, setlist, effect stack

A project from an earlier version opens normally. If something is missing (absent plugin, moved file), a report lists it and nothing is removed from the file.

### 16.2 New / Open / Save

From the **File** menu or shortcuts:

| Action | Shortcut | Behaviour |
|---|---|---|
| **New** | Ctrl+N | New project |
| **Open...** | Ctrl+O | Native dialog with `*.bbfx-project` filter |
| **Save** | Ctrl+S | Writes to the project path; a project never saved asks where |
| **Save As...** | — | Forces file picker, updates current path after write |
| **Exit** | Ctrl+Q or Alt+F4 | Quits, after asking what to do with unsaved changes |

The window title mirrors the loaded project path. The `*` in the status bar indicates unsaved changes.

### 16.3 Recent Projects

**File → Recent Projects ▶** submenu lists recently opened projects (up to ~10 entries, persisted in settings). Click to reload directly.

### 16.4 Autosave and recovery

When the project has changes, the Studio regularly writes a copy beside your file, with the `.autosave` suffix (or in `Documents\BBFx\autosave` for a project never saved). Your file is never touched. After a crash, the next launch offers to recover it (see 1.2).

### 16.5 Video export (File → Export..., Ctrl+E)

Writes an MP4 video with the music, or images. See chapter 24.

### 16.6 Takes (`.bbfx-session`)

Made by **REC** (chapter 7): one take, one dated file in `Documents\BBFx\recordings`. See chapter 24.

### 16.7 VJ Sets (JSON format)

The set of the **Set Editor** (chapter 10) is kept from one launch to the next in `%APPDATA%\BBFx\set.json`. **Save As...** writes a `.bbfx-set` copy in the same format:

```json
{
  "version": 1,
  "segments": [
    { "name": "Intro", "source": "intro.bbfx-project", "duration_bars": 32,
      "bpm": 120.0, "transition": "crossfade", "transition_beats": 4,
      "notes": "..." },
    ...
  ]
}
```

`source` is the project to open: a full path, or a name looked up in `Documents\BBFx\projects`. Empty, the current scene goes on.

### 16.8 Presets and templates

- **Presets** — shipped ones in `lua/presets/`, yours in `Documents\BBFx\presets` (Node Editor → *Save as Preset*). All are in the Preset Browser. Full list in [Appendix C](#appendix-c--preset-catalog).
- **Templates** — starter projects in `lua/templates/`. Opened by **File → New from Template ▶**. List in [Appendix D](#appendix-d--template-catalog).

### 16.9 Settings

Settings (**Ctrl+,**), recent projects and open panels are kept in `%APPDATA%\BBFx\settings.json`, the panel layout in `imgui.ini` in the same folder. They apply as soon as you **Save**. The GitHub token is encrypted for your Windows account.

---

## 17. Workflow tutorials

Five step-by-step tutorials covering the most common use cases. Each starts from an **empty project** (File → New).

### 17.1 Tutorial 1 — Rotate a 3D object on an animated curve

**Goal**: place a cube in the scene and turn it once over 4 beats, with a smooth curve.

1. **Open the Viewport** (menu **View → Viewport** if hidden).
2. **Right-click in the Viewport void** → **Add Object ▶ → cube.mesh**. A cube appears.
3. The cube is selected; check the **Scene Hierarchy** (**F8**) for entry `[M] cube`.
4. Open the **Node Editor** (**F7**). Node `cube` (SceneObjectNode) is visible.
5. Open the **Timeline** (**F4**). Set **BPM** to 120.
6. In the Timeline, click **+Lane** to create an automation lane.
7. **Right-click** the lane → **Assign Port ▶ → cube → rotation.y**. The lane now drives the Y rotation of the cube, in degrees, from -360 to 360.
8. **Double-click** the lane at beat 0, halfway up, to create the first keyframe (value 0).
9. **Double-click** at beat 4 to create a second keyframe; **drag** it to the very top of the lane: `360`, a full turn.
10. **Right-click** the first keyframe → **Interpolation ▶ → Smooth**: it sets the curve up to the next one.
11. Press **Space** to start playback. The cube makes its turn in four beats, easing in and out.
12. **File → Save** (Ctrl+S), name the project `cube_tour.bbfx-project`.

### 17.2 Tutorial 2 — Audio-reactive scene (sphere pulsing with the bass)

**Goal**: make the scale of a sphere follow the bass of the incoming sound.

1. Plug in a system or microphone audio source. BBFx listens to the default audio input of Windows.
2. **Right-click in the Viewport void → Add Object → sphere.mesh**.
3. Open the **Node Editor** (**F7**). Create the needed nodes:
   - **Right-click** → **Audio → AudioCaptureNode**
   - **Right-click** → **Audio → AudioAnalyzerNode**
4. **Link** the `AudioCaptureNode` **audio** output → `AudioAnalyzerNode` **audio** input.
5. Check the status bar: **Audio** must be green. If not, check that input in the Windows settings.
6. Create a **Math → MapperNode**: it remaps one range to another.
7. **Link** the `AudioAnalyzerNode` `band_0` output → `MapperNode` **in** input.
8. In the `MapperNode` **Inspector**: set `in_min=0`, `in_max=1`, `out_min=0.5`, `out_max=3.0`. The output goes from 0.5× to 3× with the bass.
9. **Link** the `MapperNode` **out** output → `sphere` **scale.x**, **scale.y** and **scale.z** inputs.
10. Play loud music: the sphere pulses with the bass. The Timeline **spectrogram** shows the sound live.

### 17.3 Tutorial 3 — Apply a procedural shader, modulate via MIDI

**Goal**: cover a plane with a *Plasma* shader, and control its `speed` with a MIDI knob.

1. Create a plane: **Right-click in the Viewport → Add Object → bbfx_plane.mesh**.
2. Open the **Shader Gallery** (**View → Shader Gallery**).
3. **Drag** the *Plasma* thumbnail onto the plane in the Viewport. A `ShaderFxNode` is created and linked to the plane, which now shows the moving plasma.
4. Open the **Inspector** — the `ShaderFxNode` appears in the FX Stack of the plane. Click it to see its settings: `scale`, `speed` and `complexity`.
5. Plug in a MIDI controller (USB). Open **Connect → MIDI Activity** to check that messages come in.
6. In the **Node Editor**, **right-click the ShaderFxNode → MIDI Learn Port ▶ → speed**. The menu shows `>> speed <<`.
7. Turn a knob on the MIDI controller. The binding is created at once and the menu shows `[CC#XX]`.
8. Set the range in **Connect → MIDI Mapping**: **Min** and **Max** of the binding (e.g. 0 → 2.5) are the values at both ends of the knob.
9. **Connect → Save Mapping As...** to save the MIDI mapping.

### 17.4 Tutorial 4 — Video clip as texture on an object

**Goal**: loop an `.ogv` video clip on a sphere.

1. Prepare an Ogg Theora file, for example `clip.ogv` (see 12.1).
2. **Right-click in the Viewport → Add Object → sphere.mesh**.
3. In the **Node Editor**: **Right-click → Video → TheoraClipNode**.
4. In the `TheoraClipNode` **Inspector**:
   - **Video file**: **...** button, then pick `clip.ogv`
   - Leave the **loop** and **play** inputs at 1: the clip starts and loops by itself. The **speed** input sets the speed.
5. Create a **MaterialBridgeNode**: **Right-click → Scene → MaterialBridgeNode**.
6. **Link** the `TheoraClipNode` **material_ready** output → `MaterialBridgeNode` **material_source** input.
7. **Link** the `sphere` **entity** output → `MaterialBridgeNode` **entity** input: the bridge puts the video on the sphere.
8. The sphere now shows the looping video across its surface.
9. To drive playback: link the **envelope** output of a `BeatTriggerNode` → `TheoraClipNode` **play** input (≥ 0.5 plays, < 0.5 pauses).

### 17.5 Tutorial 5 — Prepare a live performance (triggers, faders and set)

**Goal**: prepare three presets, a set of three projects, a trigger and a MIDI fader, then switch into Performance Mode.

**Preparation (Design mode):**

1. Start from a template: **File → New from Template ▶ → techno**.
2. Add 3 presets to the **Preset Wheel**:
   - In the **Preset Browser**, **right-click** on `fire` → **Add to Wheel**
   - Same for `galaxy` and `tunnel_infinite`.
3. Build a **Set List** in the **Set Editor**:
   - Click **+ Add Segment** three times, rename to *Intro*, *Drop*, *Outro*
   - For each, choose the project to open with the **...** button of *Project* (save it first), then set *Duration* and *Transition* (crossfade over 4 beats, for instance).
4. In the console, give a macro to a trigger. This one turns the `scene_drop` node on, waits four beats, then turns `scene_intro` off (use the names of your own nodes):
   ```lua
   dbg.trigger_set_macro(0, 0, {"enable:scene_drop", "wait:4", "disable:scene_intro"})
   ```
   This is the first trigger of the first page. Its menu does the same: **right-click → Edit Macro ▶**.
5. Assign MIDI as needed: **Connect → MIDI Mapping → Learn Fader**, move a physical fader.

**During performance:**

1. Press **F5** to enter **Performance Mode**: viewport on the left, triggers, faders and crossfader on the right.
2. **Tab** cycles trigger pages if you have several.
3. **Keys 1-9** and **Q-W-E-R-T** fire triggers; **M** (over a hovered fader) starts MIDI Learn.
4. The **Preset Wheel** (top-left corner) lets you play a preset directly by click.
5. **Escape** or **F5** again to exit Performance Mode.

**Emergency:** if an output goes wrong (broken warp, frozen DMX), **Ctrl+Shift+1** or **Stage → PANIC ALL** resets everything at once; **Ctrl+Z** brings it back.

---

## 18. Plugins & Community (v3.5)

### 18.1 Plugin Manager (Ctrl+Shift+X)

The Plugin Manager is the central hub for all installed plugins.

**Installed tab:**
- Lists all discovered plugins with **state badges**: Enabled (green), Disabled (grey), Failed (red), Validated (blue)
- **Search bar** with sort options (name, author, state, date)
- **Context menu** (right-click a plugin): Enable, Disable, Uninstall, Show in folder, View errors
- **Bulk actions**: "Enable All" / "Disable All" buttons
- **Status bar** badge shows the count of active plugins (click opens the panel)

**Installing plugins:**
- **Drag & drop** a `.zip` file onto the Studio window
- **Community Browser** → click "Install" on any plugin
- **CLI**: `bbfx-studio.exe --install path/to/plugin.zip`
- **Deep link**: navigate to `bbfx://install/author.plugin-name` in a browser

A **Permission Prompt** (Chrome-style dialog) appears before installation, listing the permissions the plugin requests (network, filesystem, UI, MIDI, etc.). You must explicitly accept.

### 18.2 Community Browser

A VS Code Marketplace-style panel for discovering and installing community plugins.

**Layout (3 columns):**
1. **Sidebar** — Filter by: category, tags, author, license, rating, sort order
2. **Grid** — Plugin cards (256x256) with animated thumbnail on hover, name, author, rating stars, Install button
3. **Detail panel** — Full plugin information with tabs: README (rendered markdown), Screenshots, Changelog, Reviews

**Features:**
- **Featured section** at the top highlights curated plugins
- **Search** with real-time filtering
- **Install** button downloads, extracts, validates, and enables the plugin in one click
- **Rating** from GitHub Reactions API (live overlay on cards)
- **Author profiles** — click an author name to see all their published plugins

### 18.3 Plugin Authoring

**Export mode** (right-click a preset or output template → "Export as Plugin"):
- Auto-detects resources (shaders, textures, materials, particles)
- Auto-detects required permissions
- Generates manifest.json and plugin structure
- Creates a ready-to-publish ZIP

**New Plugin Wizard** (Plugins menu → "Create Plugin"):
1. Choose template (node generator, node FX, preset, shader, panel, output template)
2. Fill metadata (name, author, description, category, tags, license)
3. Select permissions
4. Studio generates the plugin skeleton and auto-enables it for development

**Hot reload**: changes to plugin Lua files are detected every 500ms and auto-reloaded (no restart needed during development).

### 18.4 Publishing to Community

1. **Plugins → Publish**
2. Studio authenticates with GitHub via **device flow** (displays a code + URL to enter)
3. Forks the community repository, creates a branch, commits plugin files, opens a PR
4. A GitHub Action CI validates the plugin automatically
5. Once merged, the plugin appears in the Community Browser for all users

### 18.5 Command Palette (Ctrl+Shift+P)

Type-ahead search for all available commands (like VS Code). Includes:
- All menu actions
- Plugin-registered commands
- Debugger commands
- Node creation shortcuts

### 18.6 Deep Links

BBFx supports `bbfx://` URL scheme (registered in Windows):
- `bbfx://install/author.plugin-name` — download and install
- `bbfx://enable/author.plugin-name` — enable an installed plugin
- `bbfx://disable/author.plugin-name` — disable a plugin
- `bbfx://run/author.plugin-name` — enable and run a plugin

If BBFx Studio is already running, deep links are forwarded via IPC.

### 18.7 Plugin Errors (Ctrl+Shift+E)

Shows a ring-buffer log of plugin errors:
- Sandbox violations (attempted access to restricted APIs)
- Load failures (missing resources, syntax errors)
- Runtime errors (Lua exceptions in plugin code)

Each error entry has actions: "Show Plugin", "Retry Load", "Disable Plugin".

---

## 19. Gamepad (v3.5)

### 19.1 Gamepad Panel

Real-time visualization of the connected gamepad. Accessible from **View** or **Plugins** menu.

**Display elements:**
- **Sticks** — 2D pads showing left/right stick position
- **Triggers** — vertical bars for L2/R2
- **Buttons** — lit indicators for all face buttons, bumpers, D-pad
- **Gyroscope** — 3D rotating cube showing real-time orientation (PS5/Switch)
- **Touchpad** — 2D pad showing up to 2 finger positions (PS5)
- **LED** — color picker to set the controller LED color (PS5)
- **Battery** — level bar with charging state indicator

**Test buttons:**
- "Rumble" — test low/high frequency haptic feedback
- "Trigger Rumble" — test adaptive trigger haptic (PS5)
- "LED Test" — cycle through LED colors
- "Calibrate" — start gyroscope calibration (hold controller still)

### 19.2 GamepadNode

A DAG node with 33 output ports covering all gamepad data:
- Sticks (4), triggers (2), buttons (16), gyroscope (3), accelerometer (3), touchpad (4), battery (1)

Wire outputs to any parameter: gyro → camera rotation, triggers → effect intensity, touchpad → XY position, etc.

### 19.3 Gamepad Profiles

Three shipped mapping profiles:
- **PS5 VJ Mode** — sticks control camera, triggers control FX intensity, touchpad controls pan/zoom
- **Xbox DJ Mode** — bumpers for beat skip, triggers for crossfader, sticks for parameter sweep
- **SwitchPro Performance** — optimized for live performance with gyro camera control

Custom profiles can be saved/loaded via `bbfx.gamepadMapping.save/load`.

### 19.4 Learn Mode

Press "Learn" in the Gamepad Panel, then move any gamepad control, then click a parameter in the Inspector or a fader in Performance Mode — the binding is created automatically.

---

## 20. The gallery, the shows and your music

### 20.1 The gallery

**File → Gallery...** (**Ctrl+Shift+H**). It opens at startup; untick **Open at startup** at the bottom to go straight to the workspace.

| Page | Content |
|---|---|
| **Shows** | Eight complete shows, written to the beat of their own music |
| **Scenes** | Twenty worlds to play on any music |
| **Effects** | Forty-eight effects, by family, to drop into a project |
| **Technical examples** | Small projects that each explain one part of BBFx |
| **Your music** | A show written for your track |

A preview moves while the mouse is on it. **Search** looks in every page.

| Button | Effect |
|---|---|
| **Play** | The show goes full screen. **Esc** comes back, **Space** pauses, **F5** shows the controls |
| **How it's made** | Opens the real project of the show, with a guide that explains it part by part |
| **Open** | Opens the project |
| **Add to my project** | Adds the scene or the effect to the current project |

**Showcase** plays every show, one after the other, without end: a screen in a hall, a booth, a waiting room. **Left** and **Right** change show.

### 20.2 The eight shows

| Show | What it shows |
|---|---|
| **Ignition** | Ten thousand steel columns play the spectrum, then forge a name |
| **Cathédrale** | Marble, dust and light: a bust crumbles into a hundred thousand grains and comes back as a lion |
| **Néon 2084** | A night city made of video: every tower and every television is a screen |
| **X-Ray Day** | The 2006 film comes back, cut, scratched and reversed on every hit |
| **Nuée** | Half a million grains swim like a shoal, take a shape, burst and start again |
| **Organique** | Liquid metal melts together, a fractal opens, ink takes over the water |
| **Régie** | Eight scenes on the pads, eight controls on the faders: yours to play, on any music |
| **Façade** | A building as a screen: its edges light up, its wall crumbles, every window plays a film |

### 20.3 Your music

Open the page **Your music**, drop a track (WAV, FLAC, MP3, Ogg) or **Choose a track...**. BBFx listens to it, finds its tempo, its drums and its parts, then writes a show: the quiet parts get slow, deep scenes, the drops get the strongest ones. Nothing leaves the PC.

The result is an ordinary project: the sections, the scenes and the shots can all be changed. **Save** keeps it.

**Play live, with the microphone** opens a set that follows what the microphone hears.

### 20.4 The Music panel (Connect → Music)

| Control | Effect |
|---|---|
| Choose a file, **Remove** | Track of the project |
| **Volume** | Of the track only |
| **Delay (ms)** | Positive: the picture waits for the sound (large hall). Negative: the picture comes first (slow projector) |
| **x2**, **/2** | Doubles or halves the tempo found |
| **Tap** | Tap along, starting on the first beat of a bar: the grid follows from the fourth tap |
| **The first bar starts here** | Puts bar 1 where the track is now |
| **Make the sections of the show with them** | Turns the parts found in the track into sections of the score |
| **Listen to the microphone** | For a live show. A track that plays comes first |

The sound card gives the time: picture and music never drift apart. The **MusicNode** gives the drums and the level of the music to the other nodes (Appendix A, *Audio*).

### 20.5 The guided tour

**Help → Guided Tour**: six steps, about five minutes. Choose a track, bring a scene in, wire the kick, put a video on an object, write two sections, make a video of it. **Show me** does the step for you.

---

## 21. The score, scenes and camera shots

### 21.1 Scenes

A **SceneNode** groups objects, lights, effects and a camera into a world of its own. Only the scenes on screen are computed: a sleeping scene costs nothing.

- In the Node Editor, a scene shows as a frame. A node dropped in the frame belongs to the scene.
- A 3D object belongs to one scene; numbers can travel between scenes.
- **Right-click selected nodes → Make a scene of the selection**; **Move to ▶** puts them in another scene, **Take out of the scene** brings them out.
- **Right-click a scene**: **Show now**, **Show on the next bar**, **Save as a scene file...** (in `Documents\BBFx\scenes`; it then appears in the Preset Browser), **Dissolve (keep its nodes)**.

**The eight commands.** Every delivered scene answers to the same settings, held by its **ControlsNode**: **Energy**, **Speed**, **Density**, **Color**, **Camera**, **Light**, **Deform** and **Surprise**. In Performance Mode, the eight faders drive them, whatever the scene.

**Transitions**: `cut`, `crossfade`, `fade_black`, `flash`, `wipe`, `zoom`, `glitch`, `mask`. Each scene has its own transition and its length in beats (`mask` uses a picture or the node linked to **mask_source**).

### 21.2 The score

The colored band at the top of the Timeline. It says what happens, bar after bar.

| Action | Effect |
|---|---|
| **+** | Adds a section after the last one |
| **Drag** a section or its edge | Moves it or changes its length, on whole bars |
| **Double-click** | Goes there at the end of the bar |
| **Right-click** | Opens its settings |

Settings of a section:

| Field | Effect |
|---|---|
| **Name**, **Color** | Shown on the band and on the pads |
| **Scene** | Scene it brings in; empty, the one before goes on |
| **Transition**, **Beats** | How it comes in, when it differs from the one of the scene |
| **Shots and animations** | Camera shots and animations to launch, each at its bar |
| **Patterns** | Pattern that each step sequencer plays during the section |
| **Go there at the end of the bar**, **Loop this section**, **Duplicate**, **Delete** | — |

The score, the lanes and the chords can be used together. Without a score, a show is played by hand, from the pads.

### 21.3 Camera shots

A **ShotNode** is a camera move with a beginning and an end.

| Kind | Move |
|---|---|
| `fixed` | Does not move |
| `orbit` | Turns around the point it looks at (**radius**, **angle**, **turn**, **height**) |
| `travel` | Goes from one place to another (**from**, **to**) |
| `crane` | Rises or comes down (**height**, **height_end**) |
| `shoulder` | A travel held by hand |
| `top` | Looks straight down |
| `path` | Follows the points given in **points** |

- **beats**: length of the shot. **ease**: how it starts and stops. **after**: what follows (`stay`, `again`, `back and forth`, `go on`).
- **blend**: beats to glide from the previous shot; 0 cuts.
- **lens** is a focal length in millimetres: 18 is wide, 85 is tight. **lens_end** zooms.
- **punch** and **shake**: link them to a drum. Their **size** and **fall** set the strength and the length.
- **aperture** and **focus** blur what is far from the point looked at; **shutter** blurs what moves.
- **activate** launches the shot; the score does it for you.

### 21.4 Step sequencer

A **StepSequencerNode** holds eight tracks of 16 or 32 steps and eight patterns, **A** to **H**. Click the steps in the Inspector. Each track gives a pulse on its output, with its own attack and release. The score chooses the pattern of each section.

---

## 22. The picture: look, materials and light

### 22.1 The Look panel (Connect → Look)

**Image** chooses between **High dynamic range** (new projects) and **Classic (3.5)** (older projects keep it until you change it). High dynamic range brings glow, film curve, moods, soft shadows and haze.

| Group | Settings |
|---|---|
| **Light** | Exposure, auto exposure, glow, glow threshold, glow size |
| **Colors** | Mood and its amount, color table and its amount, temperature, tint, contrast, saturation |
| **Finish** | Smooth edges, grain, vignette, aberration, contact shade and its size |

**Moods**: Cold night, Dawn, Black gold, Neon, Cathedral, Steel, Ember, Deep sea, Old film, Black and white, Acid, Powder pink.

**Color table** reads a `.cube` file or a strip picture placed in the folders of the project. A **right-click** on a setting gives it back its first value. To animate the look, use the image effect **Look** of a `PostProcessNode`: a scene that has its own uses that one instead of the panel.

### 22.2 Surroundings

An **EnvironmentNode** lights the scene with a place: studio, burning sky, night city, desert, church… It also gives the reflections, the background (**background**, **background_blur**) and a floor (**floor**, **floor_mirror** for a mirror, **floor_gloss**, **floor_relief**).

A physical material without surroundings or lights stays dark.

### 22.3 Physical materials

The materials named `Matter/...` (Asset Browser, *Materials*) are made of metal, stone, glass, lacquer, fabric… and take their light from the scene. The **Material Editor** (section 13.2) changes them: color, metal, roughness, relief, varnish, glow, a second color laid as a pattern, and one picture per map.

### 22.4 Lights

- A **LightNode** has an **angle**, a **softness**, a **reach**, shadows, a visible **beam** and a **pattern** cut in the light. Linked to **target**, it aims at an object.
- A **LightRigNode** is a set of 1 to 16 lamps in a line, a circle or a grid. **fan**, **sweep**, **spread** and **speed** move them; **chase** makes the light run from lamp to lamp.
- A **FogNode** makes beams visible in the whole scene.

### 22.5 Colors that go together

A **PaletteNode** gives three colors (**main**, **accent**, **deep**) taken from four sets of your choice. **place** goes from one set to the next: every object linked to it changes together.

---

## 23. Matter: swarms, particles, text, ribbons and shapes

| Node | What it makes |
|---|---|
| **SwarmNode** | 1 to 20,000 copies of an object, laid out in a grid, a wall, a sphere, a helix, a tunnel, a ring, a cloud, or in the shape of a model, a text or a picture |
| **GpuParticleNode** | 100 to 500,000 grains of light, dust or beads, computed by the graphics card |
| **TextNode** | Solid letters, from any `.ttf` or `.otf` font |
| **RibbonNode** | Ribbons that drift, knot, spiral, orbit or wave |
| **SculptNode** | Twelve shapes with no model: drops, spikes, maze, knot, tower, rings, lattice, coral, bulb, sponge, tunnel, gem |
| **DeformNode** | Twists, sways, melts, slices, shatters, breathes or ripples the object linked to it |

**From one shape to another.** Swarms and particles have two shapes; **passage** goes from the first (0) to the second (1). Link it to a lane, a fader or an envelope.

**With the music.** Every one of these nodes has a **sound** input: at 1, each copy, letter or ribbon follows its own note of the spectrum, without any link. **burst** (swarms, text), **blow** (particles) and **hits** (shapes, deformations) are made for the drums.

**Dressing them.** **material** gives a material, **material_source** a picture or a video: a swarm then spreads the picture over its copies.

**Animating a model.** The models delivered with a skeleton are played by an **AnimationStateNode**.

---

## 24. Takes and video export

### 24.1 Takes

Press **REC** in the Timeline, play (pads, faders, keys, MIDI, gamepad), press **REC** again. The **Takes** button lists what you recorded:

| Button | Effect |
|---|---|
| **Play** | Plays it again, exactly as it was. **Stop take** stops it |
| **Video** | Makes a video of it, with the music |
| **Tracks** | Turns it into lanes of the Timeline, to correct them |
| **Open folder** | Shows the files |

A take holds what you did, not the project: keep both.

### 24.2 Export (File → Export..., Ctrl+E)

| Field | Role |
|---|---|
| **MP4 video** / **PNG images** | With PNG, the music is written beside, in `sound.wav` |
| **Which part** | The take, from the playhead for a number of seconds, the whole show, one section, or some bars |
| **Seamless loop** | The end joins the start: the clip repeats without a visible cut |
| **Picture** | 720p, 1080p, 1440p, 4K, or any width and height; images per second |
| **Where** | A dated name in `Documents\BBFx\exports` is suggested |

BBFx computes every image with an exact time step: the video is smooth and at the right speed on any PC. The bars before the chosen part are played first, without being written, so that trails and particles are already there. **Stop Export** ends it. An existing file is never replaced.

MP4 needs `ffmpeg` on this PC (`winget install ffmpeg`). Without it, BBFx writes the images and the sound.

### 24.3 From the command line

```
bbfx-studio.exe --render "C:\My shows\saturday.bbfx-project" saturday.mp4 --size 1920x1080 --fps 60
bbfx-studio.exe --render ignition ignition.mp4 --bars 17-32 --loop
```

`--section <name>`, `--bars 1-8` or `--seconds 10` choose a part; without them, the whole show. The program closes at the end.

---

## 25. Several PCs, one show

**Stage → Network** (**Ctrl+Shift+N**).

### 25.1 One show on several PCs

1. Open the same project on each PC.
2. On the first one, give a **Name of this PC**, then **Lead the show**. A code appears.
3. On the others, choose it under **follow another PC**, type the code and press **Follow**. If the list stays empty, type its address.

The other PCs follow the tempo, the position, the section, the scene, the chords and **PANIC**. The leader can also share some faders. Up to four PCs follow one leader.

A PC that has already paired joins without a code; **Forget them** cancels that. When the network drops, each PC goes on by itself, and joins again as soon as the network is back.

The picture is computed by each PC: no video travels, so any resolution works. The first time, Windows may ask to allow BBFx on private networks.

### 25.2 Commands from other PCs

**Let other PCs send commands (port 33195)** is off by default. It needs a password, which never travels in clear. Other PCs can then play and adjust the show, but cannot open files or start programs.

**Full access** removes that limit: whoever has the password can then read, change and delete files on this PC. Keep it for a network you control.

### 25.3 MIDI clock

In the Timeline, choose **MIDI clock** instead of **Own tempo**: tempo, start and stop come from a drum machine, a mixer or another program. BBFx shows *waiting* until it receives a clock.

---

## 26. Speed

**Connect → Performance Meter** lists what each node, image effect, drawing step and panel costs, in milliseconds, for the processor and for the graphics card. The heaviest comes first; **Freeze the order** keeps the list still.

At 60 images per second, a picture has 16.7 ms. When it takes longer:

1. In **Settings**, tick **Lower it when the graphics card falls behind**, or lower **Render scale**.
2. Reduce **quality** on a `SculptNode`, **count** on a swarm or a particle node, and the shadows of the lights.
3. Close the panels you do not use, or go to **Performance Mode** (**F5**).

Models, materials, pictures and videos load in the background: what was on screen stays until the new one is ready.

---

# Appendix A — Complete node reference

This appendix lists the **78 node types** of the Node Editor (**Right-click → Create Node → \<category\> → \<type\>**), by category. I = inputs, O = outputs.

Every node also has an `enabled` input: at 0 the node stops and its effect goes away.


## Core

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **RootTimeNode** | *Singleton* — global clock (beat, bpm, elapsed time) | O: `beat`, `beatFrac`, `bpm`, `total`, `dt` |

## Logic

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **LuaAnimationNode** | Lua-scripted node (its code is edited in the Inspector) | I: `entity`, `in` — O: `out` |
| **AccumulatorNode** | Adds up a value over time | I: `delta`, `max`, `min`, `reset`, `wrap` — O: `sum` |
| **SubgraphNode** | Named pass-through of a group: outputs what it receives | I: `entity`, `in` — O: `out` |

## Math

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **MathNode** | Math operation (add, sub, mul, div, pow, sin, cos…) | I: `a`, `b`, `operation`, `t` — O: `out` — settings: `operation` |
| **MixerNode** | Weighted mix of four inputs | I: `in_1` to `in_4`, `mode`, `w_1` to `w_4` — O: `out` — settings: `mode` |
| **MapperNode** | Remaps `[in_min, in_max]` to `[out_min, out_max]` | I: `curve`, `in`, `in_max`, `in_min`, `out_max`, `out_min` — O: `out` — settings: `curve`, `clamp` |

## Signal

Continuous or event signals.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **LFONode** | Low-frequency oscillator (sine, triangle, square, saw) | I: `amplitude`, `beatFrac`, `beat_sync`, `dt`, `entity`, `frequency`, `offset`, `phase`, `waveform` — O: `out` |
| **RampNode** | Moves to `target` at a constant speed (`rate` per second, or per beat with `beat_sync`) | I: `beat_sync`, `dt`, `entity`, `rate`, `target` — O: `out` |
| **DelayNode** | Delays a signal | I: `delay_time`, `dt`, `entity`, `in` — O: `out` |
| **EnvelopeFollowerNode** | Envelope follower (attack, release) | I: `attack`, `dt`, `entity`, `in`, `release` — O: `out` |
| **BeatTriggerNode** | Fires on every beat or subdivision, with an attack/decay envelope | I: `beat`, `beatFrac`, `dt` — O: `envelope`, `phase`, `trigger` — settings: `subdivision`, `attack`, `decay`, `intensity` |
| **TriggerNode** | Fires when a value crosses a threshold, with a hold time | I: `dt`, `in`, `mode`, `threshold` — O: `gate`, `trigger` — settings: `mode`, `hold_time` |
| **SplitterNode** | Copies a signal to several outputs | I: `in` — O: `out_1` to `out_4` — settings: `outputs` |
| **StepSequencerNode** | Eight tracks of 16 or 32 steps, eight patterns (section 21.4) | I: `beat` — O: `step`, `track_1` to `track_8` — settings: `pattern`, `steps`, `swing`, `attack_1` to `attack_8`, `release_1` to `release_8` |
| **ControlsNode** | The few big settings of an effect or a scene; its inputs and outputs carry the names you give | I and O: one per name — settings: `knobs` |

## Audio

Capture, analysis and beat detection.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **AudioCaptureNode** | Captures the default audio input of Windows | O: `audio`, `samples_ready` |
| **AudioAnalyzerNode** | Splits the sound into eight frequency bands, with level and peak | I: `audio` — O: `audio`, `band_0` to `band_7`, `peak`, `rms` |
| **BeatDetectorNode** | Finds the beats and the tempo | I: `audio`, `dt`, `sensitivity` — O: `beat`, `bpm` |
| **BandSplitNode** | Groups the eight bands into low, mid and high | I: `band_0` to `band_7`, `entity`, `smoothing` — O: `high`, `low`, `mid` |
| **MusicNode** | Drums, level and place in the track of the project | I: `loop`, `play`, `seek`, `volume` — O: `energy`, `hat`, `high`, `kick`, `low`, `mid`, `playing`, `position`, `section`, `section_progress`, `snare` — settings: `track`, `kick_fall`, `snare_fall`, `hat_fall` |

## FX

Effects on scene objects, and texture generators.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **PerlinFxNode** | Perlin deformation (animated vertex noise) | I: `density`, `displacement`, `dt`, `entity`, `timeDensity` — O: `mesh_dirty` |
| **ShaderFxNode** | GLSL shader applied to an object; its uniforms are inputs | I: `amplitude`, `bass`, `dt`, `entity`, `frequency`, `high`, `mid`, `thickness`, `time` — settings: `vert_shader`, `frag_shader` |
| **WaveVertexShader** | Sine wave deformation (keeps texture coordinates) | I: `amplitude`, `axis`, `dt`, `entity`, `frequency`, `speed` — O: `mesh_dirty` |
| **DeformNode** | Twist, sway, melt, slices, shatter, breathe or ripple (chapter 23) | I: `amount`, `detail`, `entity`, `hits`, `sound`, `speed` — settings: `kind`, `target_entity` |
| **ColorShiftNode** | Shifts hue, saturation and brightness of a material | I: `brightness`, `entity`, `hue_shift`, `saturation` |
| **GrayscaleNode** | Turns a texture into shades of grey | I: `mix` — O: `texture_ready` — settings: `source_texture`, `mix`, `intensity`, `texture_out` |
| **NoiseTextureNode** | Procedural noise texture (perlin, simplex, worley) | I: `displacement_x`, `displacement_y`, `time_offset` — O: `texture_ready` — settings: `noise_type`, `resolution`, `scale`, `octaves`, `seed`, `lacunarity`, `persistence`, `texture_out` |
| **SpectrogramTextureNode** | Scrolling spectrogram of the sound | I: `audio`, `time_offset` — O: `texture_ready` — settings: `width`, `height`, `frequency_scale`, `intensity_scale`, `colormap`, `texture_out` |
| **TextureBlendNode** | Three-layer blend: A, mask, B (the 2006 *TextureFader*) | I: `dt`, `factor`, `mask_offset_u`, `mask_offset_u_speed`, `mask_offset_v`, `mask_offset_v_speed`, `rotate_a`, `rotate_a_speed`, `rotate_b`, `rotate_b_speed`, `scroll_u_a`, `scroll_u_a_speed`, `scroll_u_b`, `scroll_u_b_speed`, `scroll_v_a`, `scroll_v_a_speed`, `scroll_v_b`, `scroll_v_b_speed`, `tex_a_source`, `tex_b_source`, `tex_scale_u_a`, `tex_scale_u_b`, `tex_scale_v_a`, `tex_scale_v_b`, `u_amp`, `v_amp` — O: `material_ready` — settings: `tex_a`, `tex_b`, `mask`, `blend_mode`, `mask_invert`, `material_out` |
| **TextureBlitterNode** | Fills a texture with a colour or a pattern | I: `a`, `b`, `g`, `pattern`, `r` — O: `texture_dirty` |
| **TextureFeedbackNode** | Feedback loop (visual echoes) | I: `clear`, `displacement.x/y`, `rotate`, `source_texture` — O: `material_ready` — settings: `decay`, `zoom`, `blend_mode`, `material_out` |

## Color

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **PaletteNode** | Three matching colors from four sets | I: `place` — O: `main.r/g/b`, `accent.r/g/b`, `deep.r/g/b` — settings: `first_set` to `fourth_set` |

## Environment

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **SkyboxNode** | Background: cube sky, plain colour or gradient | I: `rotation` — settings: `sky_type`, `bg_color`, `material` |
| **FogNode** | Linear or exponential fog (`exp`, `exp2`) | I: `density`, `end`, `start` — settings: `fog_type`, `color`, `density`, `start`, `end` |
| **EnvironmentNode** | Place that lights and reflects, background and floor (section 22.2) | I: `ambient.r/g/b`, `background`, `background_blur`, `floor_gloss`, `floor_height`, `floor_mirror`, `floor_relief`, `floor_size`, `rotation`, `strength` — settings: `surroundings`, `floor` |

## Scene

Objects of the 3D scene, their textures and materials.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **SceneObjectNode** | 3D object | I: `material_source`, `mesh_source`, `picture_repeat`, `picture_size`, `position.x/y/z`, `projector`, `rotation.x/y/z`, `scale.x/y/z`, `screen`, `visible` — O: `entity` — settings: `mesh_file`, `material`, `parent_node`, `picture_part`, `picture_place` |
| **LightNode** | Light (point, directional, spot), with shadow, beam and pattern | I: `angle`, `beam`, `diffuse.r/g/b`, `direction.x/y/z`, `position.x/y/z`, `power`, `reach`, `softness`, `target` — O: `entity` — settings: `light_type`, `shadow`, `pattern` |
| **LightRigNode** | One to sixteen lamps that move together (section 22.4) | I: `angle`, `beam`, `chase`, `color.r/g/b`, `fan`, `pan`, `power`, `reach`, `second.r/g/b`, `size`, `speed`, `spread`, `sweep`, `target`, `tilt`… — settings: `layout`, `count`, `pattern`, `shadow` |
| **CameraNode** | Show camera: orbit, flight, tracking, crane, shake | I: `crane_amplitude`, `crane_speed`, `damping`, `dolly_speed`, `dt`, `fly_speed`, `fov`, `orbit_height`, `orbit_radius`, `orbit_speed`, `shake_intensity` — settings: `mode`, `fov`, `orbit_radius`, `orbit_speed`, `orbit_height`, `fly_speed`, `fly_axis`, `shake_intensity`, `dolly_speed`, `target_distance`, `damping`, `crane_amplitude`, `crane_speed`, `transition_time` |
| **ShotNode** | Camera shot with a beginning and an end (section 21.3) | I: `activate`, `angle`, `aperture`, `beats`, `blend`, `focus`, `from.x/y/z`, `height`, `height_end`, `lens`, `lens_end`, `look.x/y/z`, `punch`, `radius`, `roll`, `shake`, `shutter`, `target`, `to.x/y/z`, `turn`, `wobble` — O: `live`, `position.x/y/z` — settings: `kind`, `ease`, `after`, `avoid`, `points` |
| **SceneNode** | World of its own, with its transition (section 21.1) | I: `activate`, `mask_source` — O: `active`, `beat`, `entered`, `presence` — settings: `transition`, `beats`, `mask`, `background`, `view` |
| **ParticleNode** | OGRE particle system | I: `color.r/g/b/a`, `emission_rate`, `entity`, `lifetime`, `particle_size`, `position.x/y/z`, `speed`, `velocity` — settings: `template` |
| **GpuParticleNode** | Up to 500,000 particles that take shapes (chapter 23) | I: `blow`, `flow`, `glow`, `gravity`, `life`, `opacity`, `passage`, `pull`, `sound`, `source`, `speed`, `swirl`, `trail`… — O: `entity` — settings: `count`, `birth`, `shape`, `second_shape`, `model`, `words`, `look`, `color_by` |
| **SwarmNode** | Up to 20,000 copies of an object (chapter 23) | I: `appeared`, `burst`, `glow`, `material_source`, `noise`, `passage`, `size`, `sound`, `spin`, `variety`, `wave`… — O: `entity` — settings: `mesh`, `count`, `layout`, `second_layout`, `order`, `moves`, `material` |
| **TextNode** | Solid text (chapter 23) | I: `appeared`, `burst`, `depth`, `glow`, `material_source`, `size`, `sound`, `spacing`, `sway`, `wave`… — O: `entity` — settings: `text`, `font`, `entrance`, `material` |
| **RibbonNode** | Ribbons of light (chapter 23) | I: `color.r/g/b`, `follow`, `glow`, `length`, `opacity`, `pulse`, `size`, `sound`, `speed`, `spread`, `taper`, `width`… — O: `entity` — settings: `path`, `count` |
| **SculptNode** | Twelve shapes with no model (chapter 23) | I: `detail`, `form`, `glow`, `hits`, `material_source`, `melting`, `quality`, `size`, `sound`, `speed`… — O: `entity` — settings: `shape`, `material` |
| **TextureNode** | Puts a texture on an object (the last one linked wins) | I: `entity` — settings: `texture`, `lighting_mode` |
| **MaterialNode** | Puts an OGRE material on an object (the last one linked wins) | I: `entity` — settings: `material` |
| **MaterialAnimNode** | Animates the settings of a material | I: `alpha`, `dt`, `rotate_speed`, `scroll_u_speed`, `scroll_v_speed`, `tex_scale_u`, `tex_scale_v` — settings: `target_material`, `layer_index` |
| **MaterialBridgeNode** | Carries the material or texture of a node to an object or an overlay | I: `entity`, `material_source` — settings: `material_in`, `lighting_mode` |
| **TextureCycleNode** | Steps through a list of textures (beat, BPM or sound) | I: `beat`, `dt`, `goto_index`, `index`, `next`, `prev` — O: `current_index`, `next_index`, `texture_ready`, `transition_progress` — settings: `textures`, `mode`, `transition_time`, `auto_advance_bpm`, `random_seed`, `current_texture`, `next_texture` |
| **TextureSetNode** | Set of synchronised textures (the 2006 *Fanions*) | I: `dt`, `goto_index`, `next`, `prev` — O: `current_index`, `factor`, `texture_a_ready`, `texture_b_ready`, `transition_progress` — settings: `presets`, `transition_time`, `current_index_param`, `current_texture_a`, `current_texture_b`, `current_factor` |
| **MultiTextureBankNode** | Bank of textures addressed by slot | I: `dt`, `goto_index`, `next_preset`, `preset_index`, `prev_preset` — O: `current_preset_index` — settings: `presets`, `slot_count`, `mode`, `slot_0_texture` to `slot_3_texture` |
| **BillboardLayerNode** | Flat panel facing the camera, with a material or a video | I: `alpha`, `material_source`, `position.x/y/z`, `rotation.x/y/z`, `scale.x/y/z`, `visible` — O: `entity` — settings: `material`, `width`, `height`, `face_camera` |
| **FullscreenOverlayNode** | Full-screen picture, in front of or behind the scene | I: `alpha`, `camera_target`, `material_source`, `visible`, `z_offset` — O: `entity` — settings: `material`, `mode`, `z_offset` |

## Animation

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **AnimationStateNode** | Plays an animation of a rigged mesh (ninja, robot, fish…); the `time` input, when linked, sets the position | I: `dt`, `entity`, `play`, `speed`, `time` — settings: `animation_name`, `loop`, `available_animations` |

## PostProcess

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **PostProcessNode** | Image effect over the whole scene, one of 29 (see ch. 14) | I: the settings of the chosen effect — settings: `compositor`, `order` |
| **CompositorNode** | Former name of PostProcessNode, kept for existing projects | same as PostProcessNode |

## Input

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **MidiInputNode** | Receives the MIDI messages of a device | I: `dt` — O: `aftertouch`, `bank_lsb`, `bank_msb`, `cc1` to `cc8`, `cc_number`, `cc_value`, `clock_beat`, `clock_bpm`, `clock_pulse`, `gate`, `note`, `pitch_bend`, `program`, `transport`, `trig1` to `trig4`, `velocity` — settings: `channel`, `cc1_number` to `cc8_number`, `cc_mode`, `trig1_note` to `trig4_note` |
| **OscInputNode** | Receives OSC messages on an address | I: `dt` — O: `trigger`, `value1` to `value8` — settings: `port`, `address` |
| **ArtnetInputNode** | Receives DMX data over Art-Net (UDP 6454) | O: `ch1` to `ch8` — settings: `universe`, `channel_count` |
| **GamepadNode** | SDL3 gamepad (sticks, buttons, gyro, touchpad, rumble, LED) | O: `accelX`, `accelY`, `accelZ`, `back`, `batteryPercent`, `buttonA`, `buttonB`, `buttonX`, `buttonY`, `dpadDown`, `dpadLeft`, `dpadRight`, `dpadUp`, `gyroX`, `gyroY`, `gyroZ`, `leftBumper`, `leftStickBtn`, `leftStickX`, `leftStickY`, `leftTrigger`, `rightBumper`, `rightStickBtn`, `rightStickX`, `rightStickY`, `rightTrigger`, `start`, `touchpad0Down`, `touchpad0X`, `touchpad0Y`, `touchpad1Down`, `touchpad1X`, `touchpad1Y` — settings: `gamepad_index` |
| **JoystickRouterNode** | Turns a gamepad button into a toggle, a gate or a trigger | I: `axis`, `button`, `gamepad` — O: `gated_value`, `toggled`, `trigger` — settings: `button_index`, `axis_index`, `mode` |

## Output

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **OscOutputNode** | Sends OSC messages | I: `dt`, `send`, `value1` to `value8` — settings: `target_ip`, `target_port`, `address`, `max_rate` |
| **MidiOutputNode** | Sends MIDI messages (CC, Note, Clock) | I: `bpm`, `cc_number`, `cc_value`, `dt`, `led_note`, `led_velocity`, `note`, `send_cc`, `send_note`, `velocity` — settings: `channel`, `mode`, `output_device` |
| **NdiOutputNode** | NDI network stream of the picture | settings: `source_name`, `width`, `height`, `fps` |
| **SpoutOutputNode** | Former name of TextureShareOutputNode | settings: `source_name`, `width`, `height` |
| **TextureShareOutputNode** | Texture sharing with another program — not available in this version | settings: `source_name`, `width`, `height` — *off by default* |
| **ArtnetOutputNode** | Sends DMX over Art-Net | I: `ch1` to `ch3` — settings: `dest_ip`, `universe`, `channel_count` |
| **ArtnetVideoMapperNode** | Turns a texture into Art-Net pixels (LED mapping) | I: `source_texture` — O: `packet_count` — settings: `target_ip`, `start_universe`, `pixel_layout`, `pixel_count_x`, `pixel_count_y`, `pixel_format`, `gamma`, `readback_rate_hz` |

## Video

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **TheoraClipNode** | Plays a video, on the beat or at its own speed (chapter 12) | I: `beats`, `dt`, `jump`, `jump_to`, `key_color.r/g/b`, `key_reach`, `key_soft`, `loop`, `play`, `repeat`, `repeat_beats`, `reverse`, `screen_lines`, `screen_strength`, `speed`, `time_control` — O: `brightness`, `color.r/g/b`, `frame_ready`, `material_ready`, `playing` — settings: `filename`, `quantize`, `key`, `screen`, `reverse_filename`, `material_out` |
| **VideoCrossfadeNode** | Crossfade between two videos | I: `auto_crossfade_bpm`, `beta`, `clip_a`, `clip_b`, `dt` — O: `material_ready` — settings: `material_out` |
| **VideoLibraryNode** | Video playlist (loop, ping-pong, BPM sync) | I: `dt`, `goto_index`, `index`, `next`, `pause`, `play`, `prev`, `seek`, `stop` — O: `current_index`, `duration`, `is_playing`, `material_ready`, `progress`, `time` — settings: `clips`, `play_mode`, `bpm_sync`, `current_name`, `material_out` |
| **VideoSlicerNode** | Plays a section of a video, with scrubbing | I: `clip`, `dt`, `playhead` — O: `material_ready`, `playhead_normalized` — settings: `in_point`, `out_point`, `auto_play`, `playback_speed`, `material_out` |

## Stage

Multi-projector output (warping, blending).

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **WarpNode** | Quad or grid warp, can be animated | I: `bl_x`, `bl_y`, `br_x`, `br_y`, `output_id`, `tl_x`, `tl_y`, `tr_x`, `tr_y` — settings: `output_id` |
| **BlendNode** | Edge blending for several projectors | I: `bottom`, `gamma`, `left`, `output_id`, `right`, `top` — settings: `output_id` |

Nodes contributed by plugins appear in the category their plugin gives.

## Port conventions

- An **input** (left) accepts a single link; a new one replaces the previous one.
- An **output** (right) can feed several inputs.
- **`entity`** links carry an object, not a value. The object goes in: `SceneObjectNode.entity` → `ShaderFxNode.entity`.
- **`material_source`** receives the picture of a node (video, texture, blend) and puts it on the target.

---

# Appendix B — All keyboard shortcuts

Exhaustive list of keyboard shortcuts, grouped by context. A live copy is available through **Help → Keyboard Shortcuts**.

## Global (works from anywhere)

| Shortcut | Action |
|---|---|
| **Ctrl+N** | New project |
| **Ctrl+O** | Open project |
| **Ctrl+S** | Save project |
| **Ctrl+E** | Export a video or images |
| **Ctrl+Shift+H** | Gallery |
| **Ctrl+,** | Settings |
| **Ctrl+Z** | Undo |
| **Ctrl+Y** | Redo |
| **Ctrl+D** | Duplicate selection |
| **Ctrl+Q** / **Alt+F4** | Exit |
| **Space** | Timeline Play / Pause |
| **+ / -** | BPM ±1 (**Ctrl + / -** = ±5) |
| **Escape** | Close a window / leave the current mode / clear the selection. Never closes the Studio |
| **F1** | *About* dialog |
| **F11** | Toggle output window fullscreen |

## Panel toggles (F keys)

| Shortcut | Toggles |
|---|---|
| **F2** | Console |
| **F3** | Inspector |
| **F4** | Timeline |
| **F5** | Performance Mode |
| **F6** | Preset Browser |
| **F7** | Node Editor |
| **F8** | Scene Hierarchy |
| **F9** | Effect Rack |
| **Ctrl+Shift+A** | Asset Browser |
| **Ctrl+Shift+L** | Learn Panel |
| **Ctrl+Shift+G** | Gamepad panel |

## Stage (v3.4)

| Shortcut | Action |
|---|---|
| **Ctrl+Shift+O** | Output Manager |
| **Ctrl+Shift+S** | Surface Editor |
| **Ctrl+Shift+N** | Network |
| **Ctrl+Shift+M** | Master View |
| **Ctrl+Shift+1** | **PANIC ALL** — reset warp, blend, DMX, Spout |

## Plugins (v3.5)

| Shortcut | Action |
|---|---|
| **Ctrl+Shift+X** | Plugin Manager |
| **Ctrl+Shift+E** | Plugin Errors |
| **Ctrl+Shift+C** | Community Browser |
| **Ctrl+Shift+P** | Command Palette |

## 3D Viewport

**Tools (Design Mode):**

| Shortcut | Tool |
|---|---|
| **A** | Translate |
| **E** | Rotate |
| **T** | Scale |

**Keyboard transform (gizmo keyboard mode):**

| Shortcut | Action |
|---|---|
| **G** | Starts a keyboard translation |
| **R** | Starts a keyboard rotation (when Ctrl is not held) |
| **S** | Starts a keyboard scale (when Ctrl is not held) |
| **X / Y / Z** | Constrains the axis during keyboard transform |
| **Left-click** | Confirms the keyboard transform |
| **Ctrl** (held) | Snap during the transform |
| **Escape** | Cancels the transform |

**Camera:**

| Shortcut | Action |
|---|---|
| **F** | Focus on the selected object |
| **Home** | Reset camera |
| **Numpad 1** / **Ctrl+Numpad 1** | Front / back view |
| **Numpad 3** / **Ctrl+Numpad 3** | Right / left view |
| **Numpad 7** / **Ctrl+Numpad 7** | Top / bottom view |

**On selected object:**

| Shortcut | Action |
|---|---|
| **Ctrl+D** | Duplicate |
| **Delete** | Remove |
| **H** | Toggle visibility |

## Node Editor

| Shortcut | Action |
|---|---|
| **Delete** | Removes selected nodes |
| **Ctrl+D** | Duplicate |
| **Ctrl+C** / **Ctrl+V** | Copy / paste |
| **Ctrl+G** | Group the selection (≥ 2 nodes) |
| **Ctrl+L** | Smart wire between 2 selected nodes |
| **Ctrl+Space** | Opens the **Quick Add** popup |
| **Double-click in empty space** | Opens **Quick Add** |
| **Ctrl+1 … Ctrl+9** | Saves current view to bookmark 1-9 |
| **1 … 9** | Restores view bookmark |
| **Right-click in empty space** | **Create Node** menu |
| **Right-click on node / link / group** | Corresponding context menu |

Inside **Quick Add**: up/down arrows to navigate, **Enter** to confirm, **Escape** to close.

## Timeline

| Shortcut | Action |
|---|---|
| **Space** | Play / Pause |
| **+** / **-** | BPM ±1 (Ctrl: ±5) |
| **Double-click in lane** | Creates a keyframe |
| **Shift+click on keyframe** | Adds/removes from multi-selection |
| **Drag in lane** | Selection rectangle |
| **Wheel** | Zooms around the mouse |
| **Ctrl+Left** / **Ctrl+Right** | Previous / next cue |
| **Ctrl+Q** | Quantize the selected keyframes |

## Performance Mode (F5)

| Shortcut | Action |
|---|---|
| **Tab** | Cycles trigger pages |
| **1 … 9** | Fires triggers 1 to 9 of the current page |
| **Q W E R T** (by position) | Fires triggers 10 to 14 |
| **Left** / **Right**, **Up** / **Down** | Chooses a fader, moves it |
| **Space** | Play / Pause |
| **M** (over hovered fader) | MIDI Learn for this fader |
| **Escape** / **F5** | Exit Performance Mode |

## MIDI Learn (global)

| Shortcut | Action |
|---|---|
| **Right-click on a fader** in Performance Mode | Quick Assign / Clear |
| **Right-click on a trigger** in Performance Mode | Context menu (incl. *MIDI Learn*) |
| **Right-click on the title of a node** in the Node Editor | Menu with *MIDI Learn Port ▶* |

## Console

| Shortcut | Action |
|---|---|
| **Tab** | Autocompletion of node names |
| **Enter** | Runs the command |
| **Escape** | Clears the current line |

## Scene Hierarchy

| Shortcut | Action |
|---|---|
| **Click** on item | Selects the node (synced with Node Editor / Viewport / Inspector) |
| **Drag-and-drop** onto a SceneObjectNode | Reparents |
| **Drag-and-drop** in empty area | Unparents |
| **Right-click on item** | Menu: Focus / Hide / Show / Lock / Unlock / Delete |

## File drag-and-drop on the main window

| Extension | Effect |
|---|---|
| **.bbfx-project** | Loads the project |
| **.lua** | Runs the script in the Lua interpreter |
| **.wav .flac .mp3 .ogg** | Becomes the music of the project |
| **.mp4 .mov .webm .ogv** | Video, on the selected object |
| **.bbfx-scene** | Adds the scene |
| **.bbfx-session** | Opens a take |
| **.zip** | Installs a plugin |

---

# Appendix C — Preset catalog

The effects shipped with BBFx live in `lua/presets/`, the scenes in `lua/scenes/`. To add one:

- **From the Preset Browser** (F6): double-click or drag-and-drop to the Node Editor
- **From the console**: `dbg.preset("<name>")`
- **From a Lua script**: `dbg.preset("<name>")`
- **From the Preset Wheel** of Performance Mode (chapter 10)

Format: v2 with `ParamSpec`. Each preset adds a sub-topology (nodes + links + positions + parameters).

## New in 3.6.0

The **20 scenes** and the **48 effects** of the gallery. They follow the music at once.

### Scenes (20)

| Name | File | Description |
|---|---|---|
| **Aurora Field** | `aurora_field` | Curtains of light wave over a black lake |
| **Black Sun** | `black_sun` | A dark star that spikes with the drums, wrapped in ribbons of light |
| **Clockwork** | `clockwork` | Copper wheels mesh and turn exactly on the beat |
| **Crystal Cave** | `crystal_cave` | A corridor of glowing crystals that never ends |
| **Deep Shoal** | `deep_shoal` | Three hundred thousand lights swim like a shoal |
| **Fire Bull** | `fire_bull` | A bull's head forged in a storm of embers |
| **Fractal Garden** | `fractal_garden` | A three-dimensional fractal opens like a flower among its pollen |
| **Galaxy Moon** | `galaxy_moon` | A galaxy turns behind a moon of embers |
| **Glass Knot** | `glass_knot` | A knot of glass turns in the light, bubbles all around |
| **Gold Rain** | `gold_rain` | A golden lion under a rain of cut stones and sparks |
| **Laser Nave** | `laser_nave` | Thin beams sweep a nave of stone arches |
| **Liquid Chrome** | `liquid_chrome` | Drops of chrome melt into each other over a mirror |
| **Mandala Machine** | `mandala_machine` | A spinning jewel folded into a mandala |
| **Marble Hall** | `marble_hall` | A stone queen among the pillars, wrung by the music |
| **Night City** | `night_city` | A city at night; every tower plays its own note |
| **Steel Ocean** | `steel_ocean` | Ten thousand steel columns roll like a sea and play the spectrum |
| **Television Wall** | `television_wall` | A curved wall of screens shares one video; a small set plays it too |
| **Video Temple** | `video_temple` | A rose window made of video lights a nave |
| **Windy Flags** | `windy_flags` | Rows of flags share one picture and turn over with the music |
| **Wormhole** | `wormhole` | An endless fall through a living tunnel |

### Swarms (6)

| Name | File | Description |
|---|---|---|
| **Crystal Storm** | `crystal_storm` | Ice crystals hang in the air; the kick throws them outwards |
| **Double Helix** | `double_helix` | Two strands of glossy beads wound around each other, swelling with the music |
| **Golden Swarm** | `golden_statue` | A statue made of golden beads that dissolves into a cloud and comes back |
| **Neon Corridor** | `neon_corridor` | A tunnel of light bars with a wave racing through it on the beat |
| **Sea Urchin** | `sea_urchin` | A ball of needles that bristles with every note |
| **Spectrum Field** | `spectrum_field` | Thousands of steel columns, each one playing its own note |

### Particles (6)

| Name | File | Description |
|---|---|---|
| **Kick Burst** | `kick_burst` | A ball of sparks that blows up on every kick drum |
| **Living Smoke** | `living_smoke` | Thick smoke that curls, rises and catches color |
| **Rain of Light** | `rain_of_light` | Streaks of light fall from the sky, heavier with the music |
| **Spiral Galaxy** | `spiral_galaxy` | Two hundred thousand stars turning around a bright heart |
| **Two Faces** | `two_faces` | A bust made of dust turns into another sculpture, grain by grain |
| **Word of Sparks** | `word_of_sparks` | A word written in sparks. Change 'words' to write your own |

### Video (6)

| Name | File | Description |
|---|---|---|
| **Beat Scratch** | `beat_scratch` | The snare makes the video jump, the hi-hat chops it. A curved screen shows it |
| **Hologram** | `hologram` | The dark parts of the video vanish; the rest floats in the air |
| **Old Television** | `old_television` | A fifties television set. The video plays on its tube only |
| **Video Mosaic** | `video_mosaic` | The video lies on a wall of cubes; each cube follows its own note |
| **Video Planet** | `video_sphere` | The video wraps a globe whose surface swells with the sound |
| **Projected Statue** | `video_statue` | A projector throws the video onto a sculpture |

### Light (6)

| Name | File | Description |
|---|---|---|
| **Rose Light** | `cathedral_light` | One wide beam cut by a stained-glass pattern, full of dust |
| **Concert Rig** | `concert_rig` | A line of moving heads that swing on the beat and flash with the kick |
| **Halo Ring** | `halo_ring` | A crown of lamps over the scene; the light runs around it |
| **Laser Fan** | `laser_fan` | Thin beams that open and close like a fan, one lamp after the other |
| **Searchlights** | `searchlights` | Strong beams rise from the ground, sweep the night and cross |
| **Strobe Wall** | `strobe_wall` | A wall of lamps facing the audience: the snare lights it, the hi-hat runs along it |

### Sculpted Shapes (6)

| Name | File | Description |
|---|---|---|
| **Black Star** | `black_star` | A dark star whose spikes shoot out with the drums |
| **Breathing Coral** | `breathing_coral` | A coral that opens and closes slowly, lit from its depths |
| **Living Gem** | `floating_gems` | A cut stone that keeps being cut again, facet after facet |
| **Fractal Bulb** | `fractal_bulb` | A three-dimensional fractal that keeps unfolding |
| **Golden Maze** | `golden_maze` | An endless folded surface, thin as gold leaf |
| **Mercury Drops** | `mercury_drops` | Drops of liquid metal that melt into each other with the bass |

### Ribbons and Text (6)

| Name | File | Description |
|---|---|---|
| **Comet Orbits** | `comet_orbits` | Comets race around each other and leave long tails |
| **Light Ribbons** | `light_ribbons` | Ribbons of light drift through the air, each widening with its own note |
| **Rising Title** | `rising_title` | A solid title; the letters rise one by one. Type yours in 'text' |
| **Silk Knot** | `silk_knot` | A knot of silk with grains of light running along it |
| **Singing Letters** | `singing_letters` | Every letter grows with its own note, like an equalizer you can read |
| **Video Word** | `video_word` | A giant word used as a window on a video |

### Deformations (6)

| Name | File | Description |
|---|---|---|
| **Breathing Lion** | `breathing_lion` | A golden lion head that swells and breathes with the bass |
| **Melting Bust** | `melting_bust` | A marble bust melts like a candle, and comes back |
| **Rippling Mask** | `rippling_mask` | Rings of sound travel over a mask as if it were water |
| **Shattered Idol** | `shattered_idol` | A sculpture breaks into pieces on the kick and pulls itself together |
| **Sliced Head** | `sliced_head` | A sculpture cut into slices that slide to a new place on every beat |
| **Twisted Statue** | `twisted_statue` | A stone statue wrung by the music, height by height |

### Picture (6)

| Name | File | Description |
|---|---|---|
| **Analog Tape** | `analog_tape` | An old video tape: bleeding colors, noise and tracking errors on the kick |
| **Comic Print** | `comic_print` | The picture is printed like a comic book: flat colors, dots and ink |
| **Endless Echo** | `endless_echo` | The picture falls into its own echo, wider with the bass |
| **Glitch Snare** | `glitch_kick` | The picture breaks on the snare and mends itself |
| **Kaleidoscope Drop** | `kaleidoscope_drop` | The whole picture folds into a mandala that breathes with the kick |
| **Zoom Hit** | `zoom_hit` | Every kick pulls the picture towards the audience |

## Classics

The presets from before version 3.6.0, grouped in the Preset Browser under **Classics**. Names that are also in the list above now open the new effect.

## Geometry (5)

Geometric deformations applied to meshes.

| Name | Description |
|---|---|
| **elastic_bounce** | An object squashes and stretches on every beat |
| **perlin_explosion** | High displacement Perlin explosion with fast centrifugal deformation |
| **perlin_glitch** | Nervous high-frequency Perlin noise with fast animation |
| **perlin_organic** | Smooth organic Perlin breathing on high-detail geosphere |
| **wave_morph** | Sinusoidal wave deformation on geosphere |

## Color (6)

Chromatic transformations.

| Name | Description |
|---|---|
| **desaturate** | Takes the color out of the whole picture: 0 keeps it, 1 is black and white |
| **flash_strobe** | White flash on every beat, by a lamp in front of the scene |
| **gradient_pulse** | Animated gradient along axis |
| **hue_cycle** | Runs an object through every color of the rainbow, over and over |
| **material_cycle** | Fast run through very saturated colors |
| **monochrome_fade** | The whole picture fades to black and white, then back to color |

## Particle (18)

Particle systems.

| Name | Description |
|---|---|
| **aureola** | Luminous halo |
| **bubbles** | Gentle translucent bubbles rising and growing |
| **confetti** | Colorful confetti falling with gravity and rotation |
| **electric_arc** | Fast cyan-white electric arcs shooting upward |
| **fire** | Realistic fire with rising flames and color fading |
| **fireflies** | Luminous firefly swarm |
| **galaxy** | Swirling galaxy of multicolored rotating particles |
| **jet_exhaust** | Jet engine flame |
| **laser_beam** | Tight green laser beam particles shooting forward |
| **magic_dust** | Gentle pastel magical dust floating in space |
| **matrix_rain** | Green digital rain falling from above like The Matrix |
| **neon_trail** | Bright neon green oriented trails shooting forward |
| **particle_tunnel** | BBFx 2006 signature effect — ring of particles forming a traversable tunnel |
| **rain_drops** | Gentle rain |
| **smoke_rise** | Rising atmospheric smoke |
| **snowfall** | Gentle snowfall with wind |
| **spark_burst** | A burst of sparks on every beat |
| **star_field** | Star field traversal |

## Camera (5)

Scripted camera moves.

| Name | Description |
|---|---|
| **auto_track** | Camera that tracks and follows the first scene entity |
| **dolly_zoom** | Hitchcock Vertigo effect — dolly zoom with inverse FOV |
| **fly_through** | Linear fly-through camera along Z axis with ping-pong |
| **orbit_slow** | Slow contemplative orbital camera around the subject |
| **shake_beat** | Orbit camera shaken by every beat |

## PostProcess (14)

Image effects over the whole picture.

| Name | Description |
|---|---|
| **bloom_dream** | Overexposed bloom for dreamy ethereal look |
| **bw_high_contrast** | High contrast BW |
| **color_grade_cinematic** | Cinematic warm color grading with increased contrast |
| **color_lut_cinematic** | Cold cinema look: blue cast, deep contrast, muted colors |
| **depth_of_field** | Cinematic DOF blur |
| **feedback_tunnel** | Feedback zoom tunnel with rotation trails |
| **halftone_comic** | CMYK-style halftone dot pattern for comic book look |
| **heat_distort** | Thermal distortion |
| **mirror_kaleidoscope** | Kaleidoscopic mirror symmetry post-process effect |
| **oil_painting** | Kuwahara filter for oil painting artistic effect |
| **old_film** | Vintage film grain look |
| **radial_zoom** | Radial zoom blur from center point |
| **sketch_mode** | Pencil cross-hatch drawing effect |
| **split_tone_warm** | Warm look: golden light, soft contrast, rich colors |

## Shader (20)

Shaders on an object or on a screen.

| Name | Description |
|---|---|
| **audio_pulse_deform** | An object swells with the bass, the mids and the highs, or with the tempo when nothing is linked to them |
| **cellular_life** | Procedural Game of Life approximation |
| **datamosh** | Datamosh glitch effect with pixel displacement |
| **explode_mesh** | The surface of an object bursts into spikes that never stop moving |
| **fbm_clouds** | FBM noise with domain warping creating fluid cloud patterns |
| **flatten_squash** | Squashes an object toward a disc: 0 is its own shape, 1 is flat |
| **fluid_fire** | Procedural fire flames with gradient noise and fire palette |
| **glitch_fx** | Digital corruption: RGB offset, block displacement, scanlines, noise bursts |
| **hexagonal_grid** | Colorful hexagonal tiling pattern |
| **inflate_breath** | An object breathes: it swells, then shrinks back |
| **julia_explorer** | Interactive Julia set fractal with animable c parameters |
| **mandelbrot_explorer** | Interactive Mandelbrot fractal with zoom and color animation |
| **moire_pattern** | Moire interference pattern from overlapping grids |
| **motion_trail** | Temporal echo trails with directional blur and decay |
| **perlin_gpu_deform** | Moving noise swells and digs the surface of an object |
| **pixel_sort** | Pixel sorting glitch effect |
| **spiral_twist** | Helical twist deformation around Y axis |
| **texture_sweep** | Sphere tracing shader with morphing geometry |
| **wave_gpu_morph** | Waves run through the shape of an object |
| **waveform_display** | Glowing wave whose height follows the sound of the microphone |

## Composition (20)

Full ready-made scenes.

| Name | Description |
|---|---|
| **barrel_roll** | Barrel mesh with inflate vertex deformation |
| **bonneballe_classic** | Flagship: Geosphere + Perlin + ColorShift + Bloom + orbit camera |
| **cube_transform** | Cube that bursts on every beat, then comes back together |
| **fish_swim** | Fish mesh with wave vertex shader and slow orbit |
| **fluid_dreams** | Organic fluid deformation with FBM warp shader |
| **fractal_explorer** | Mandelbrot fractal on a screen, zooming in and out |
| **frequency_landscape** | Hills raised by the bass, the mids and the highs of the microphone |
| **glitch_art** | Stacked glitch post-process effects |
| **glitch_corruption** | Stacked digital corruption: VHS distortion over feedback zoom trails |
| **knot_dance** | Knot mesh with spiral vertex shader and neon glow |
| **landscape_deform** | Hills that rise with the tempo and slowly change color |
| **neon_geometry** | Multi-mesh neon wireframe geometry with trails |
| **particle_symphony** | 4 particle systems: fire, electric arc, sparks, magic dust |
| **perlin_sphere** | Iconic BonneBalle with Perlin displacement on geosphere |
| **retro_arcade** | Retro pixelated look with ASCII and posterize effects |
| **starwars_tribute** | BBFx 2006 StarWars tribute — multiple particle systems under an orbiting camera |
| **texture_vjing** | An object changes its texture on every beat |
| **tunnel_infinite** | Infinite tunnel with pulsation |
| **tunnel_party** | Particle tunnel that rushes and flares on every beat |
| **waveform_ring** | A ring that swells with the tempo, or with the sound once an AudioAnalyzerNode is linked to its shader |

## VJ (7)

Bigger setups that show how nodes work together.

| Name | Description |
|---|---|
| **fanions_dans_la_plaine** | Fanions dans la plaine — reproduction stricte set 2006 : 10 paires gray/color + sweep masque + joystick gating fidele |
| **feedback_organic** | Organic feedback: procedural noise + frame N-1 echo trail |
| **multibank_chamber** | Multi-bank texture chamber: 5 paired presets switchable via gamepad |
| **spectrogram_displacement** | The spectrum of the microphone paints a sphere that swells with the sound |
| **theora_on_geosphere** | A video wrapped around a sphere |
| **video_scrub_loop** | Video played back and forth; hold A and move the left stick to scrub it |
| **vj_complete_show** | Complete VJ show: video crossfade + texture set + feedback + spectrogram + audio-react |

## Former names (5)

These names still work and open another preset.

| Name | Opens |
|---|---|
| **color_shift** | `hue_cycle` |
| **geosphere_explode** | `perlin_explosion` |
| **perlin_breath** | `perlin_organic` |
| **perlin_pulse** | `perlin_explosion` |
| **vertex_noise** | `perlin_glitch` |

## Creating your own preset

From the Node Editor:
1. Select the nodes to save (Ctrl+click for multi-selection)
2. Right-click → **Save as Preset**
3. Preset name → **Save**

The file is written to `Documents\BBFx\presets` and appears at once in the Preset Browser.

To edit manually, open the Lua file in an external editor. Format:

```lua
return {
    name = "my_preset", version = 2, category = "Custom",
    description = "My description",
    nodes = { ... },
    links = { ... },
}
```

---

# Appendix D — Template catalog

The **17 templates** shipped with BBFx are complete starter projects stored in `lua/templates/*.lua`. Each one pre-configures a scene and a BPM suited to a musical style or a use case.

To open one: **File → New from Template ▶**. The template replaces the current scene; BBFx asks first when there is unsaved work.

## General-purpose templates

| File | Display name | BPM | Description |
|---|---|---|---|
| `empty.lua` | **Empty Project** | 120 | Start from scratch |
| `bonneballe_basic.lua` | **BonneBalle Basic** | 120 | Geosphere + Perlin + orbit camera (historical scene) |
| `full_performance.lua` | **Full Performance** | 128 | Complete VJ set pre-configured with triggers, faders, Preset Wheel |

## By musical style

| File | Name | BPM | Description |
|---|---|---|---|
| `ambient.lua` | **Ambient** | 70 | Slow organic visuals for ambient music |
| `hiphop.lua` | **Hip-Hop** | 90 | Cool flowing visuals for hip-hop |
| `house.lua` | **House** | 124 | Warm pulsing visuals for house music |
| `beat_machine.lua` | **Beat Machine** | 128 | 4 presets on chord triggers |
| `techno.lua` | **Techno** | 135 | Hard geometric visuals for techno |
| `dubstep.lua` | **Dubstep** | 140 | Heavy bass drop visuals for dubstep |
| `dnb.lua` | **Drum & Bass** | 172 | Fast nervous visuals for D&B |

## By use case

| File | Name | BPM | Description |
|---|---|---|---|
| `audio_reactive.lua` | **Audio Reactive** | 0 | Microphone input drives visuals (free BPM) |
| `shader_lab.lua` | **Shader Lab** | 120 | Explore GPU shaders |
| `particle_show.lua` | **Particle Show** | 140 | 4 particle systems on triggers |
| `video_mix.lua` | **Video Mix** | 120 | 2 video sources with crossfade |
| `vj_dual_video_crossfade.lua` | **VJ Dual Video Crossfade** | 120 | Two video layers and their crossfade |
| `vj_hybrid_3d_overlay.lua` | **VJ Hybrid 3D Overlay** | 128 | 3D scene under a full-screen layer |
| `vj_texture_set_classic.lua` | **VJ Texture Set Classic** | 144 | Synchronised texture sets, 2006 style |

## Creating a template

A template is a simple Lua file returning a table with:

```lua
return {
    name = "Display name",
    bpm = 120,
    description = "...",
    setup = function()
        -- Code executed on load
        dbg.create("SceneObjectNode", "mesh_1")
        dbg.preset("bonneballe_classic")
        -- ...
    end,
}
```

Drop the file in `lua/templates/`, it will be detected on the next launch.

---

# Appendix E — Glossary

Terms used in the interface and this manual.

## DAG concepts

**Node** — A functional unit of the graph (SceneObjectNode, ShaderFxNode, etc.). Has input/output ports and parameters.

**Port** — A node's connection point. **Input** (left, one connection) or **output** (right, many connections).

**Link** — Connection between an output port and an input port. Drawn as a coloured Bézier curve.

**DAG** (*Directed Acyclic Graph*) — Directed, acyclic graph. The BBFx graph forbids cycles (feedback loops).

**Singleton** — Unique node (`RootTimeNode`) that cannot be duplicated or deleted. *File → New* preserves it.

**Preset** — Predefined sub-graph that can be instantiated (e.g. `perlin_pulse`). See Appendix C.

**Template** — Complete starter project (a scene and its tempo) tuned for a style. Stored in `lua/templates/*.lua`. See Appendix D.

**ParamSpec** — Parameter metadata (type, bounds, label, widget). Used by the Inspector to auto-generate widgets.

## Animation and time

**Beat** — Musical time unit. The Timeline indexes keyframes in beats (not seconds).

**BPM** (*Beats Per Minute*) — Project tempo. Adjustable in the Timeline (20-1200), via **+/-** keyboard, or through default settings.

**Keyframe** — Animation point on a lane (beat + value). Connected to its neighbour by an interpolation curve (linear, ease, bezier, etc.).

**Lane** — Automation curve for a specific port (`node.port`). Can be *muted*, *armed* (for recording), *collapsed*.

**Chord** — Time block in the chord track, able to hold a port *snapshot* (instant recall).

**Snapshot** — Capture of every port's value at a given time, recallable at will.

## Live performance

**Trigger** — Trigger button in Performance Mode (4×4 grid, 16 per page). Mappable to keyboard key (1-9, Q-W-E-R-T), MIDI note, or beat-gated macro.

**Fader** — Vertical slider driving a continuous value (assignable to a DAG port or a MIDI CC).

**Crossfader** — Horizontal 0-100 % fader mixing two sources (A/B), with *Auto* for an automatic fade.

**Preset Wheel** — Circular wheel in Performance Mode showing presets marked *Add to Wheel*.

**Macro** — Action list on a trigger, run sequentially *beat-gated* (with `wait:N` between actions).

**PANIC** — Emergency reset of in-flight effects. *PANIC* local (Performance Mode button) ≠ *PANIC ALL* (Ctrl+Shift+1: resets warp, blend, DMX, Spout, network).

## Rendering and outputs (v3.4)

**Output slot** — A projector or secondary display output window. Managed in *Output Manager* (Ctrl+Shift+O).

**Warp** — Geometric deformation of the output (4-corner quad or N×M grid) to correct projection on non-flat or oblique surfaces.

**Blend** (*edge blending*) — Progressive edge attenuation to blend two adjacent projectors seamlessly.

**Zone** — Sub-rectangle of the global render, assignable to an output slot (multi-zone mapping). Edited in *Surface Editor* (Ctrl+Shift+S).

**Gizmo** — 3D manipulation handle in the Viewport (translation arrows, rotation rings, scale cubes).

**Image effect** (*compositor*) — Processing over the whole picture (bloom, blur, colours…). Effects are chained in the *Compositor Stack*.

**Render target** (RT) — OGRE texture used as render destination, sized to the main window (*cover* mode for display).

## External

**MIDI Learn** — Listening mode for creating a MIDI binding. The next received message (CC or Note) is bound to the target.

**Binding** — Persisted MIDI assignment (type, CC/Note number, channel, DAG target or fader/trigger, min/max).

**OSC** (*Open Sound Control*) — Network control protocol (addresses like `/my/path/42`).

**Art-Net** — DMX-over-IP protocol (stage lighting).

**Spout** / **NDI** — Sharing the picture with other applications: Spout on the same Windows PC, NDI over the network. The delivered program includes neither library, so these outputs send nothing.

## Interface (ImGui)

**Dockspace** — Dock grid accepting panels. Drag-and-drop to rearrange.

**Modal popup** — Blocking dialog (About, Settings, Recover Autosave, Save as Preset, Edit Comment, etc.).

**Selectable** — Clickable list item (presets, nodes in hierarchy, assets).

**DragDropPayload** — Dragged content: texture name (`TEXTURE_NAME`), material name (`MATERIAL_NAME`), etc.

**Tooltip** — Hover info. Some include the matching keyboard shortcut.

---

# Appendix F — Troubleshooting / FAQ

Common issues and resolution hints observable from the interface (no recompilation needed).

## Start-up

### The Studio does not launch

- The program folder must be complete: `lua/`, `resources/`, `data/` and `resources.cfg` beside `bbfx-studio.exe`.
- BBFx needs OpenGL 3.3 and an up-to-date graphics driver.
- The log `%APPDATA%\BBFx\bbfx.log` tells what happened at the last launch.

### The "Recover Autosave" dialog appears

The previous session stopped abruptly with unsaved work. **Recover** takes it back without writing to your file. **Ignore** goes on without it.

## Viewport and rendering

### The Viewport shows *"(OGRE RenderTexture not ready)"*

The render target is not yet initialised. Typically happens 1-2 frames after launch or a resize. Should disappear immediately. If persistent:
- Resize the main window
- Restart the Studio
- Check the console for OGRE error messages

### The render is black

- Check the **camera** position (menu **View → Use Editor Camera** if lost)
- Press **Home** to reset the camera
- If an active `CameraNode` is in use, check its `near` / `far` / `fov` in the Inspector
- If you just exited Performance Mode and the viewport is black: move the window to force a resize

### Objects gradually disappear / 3D render degrades

Typically a GL state conflict between outputs and the main viewport. Try:
- Close every output window (**Stage → Output Manager → Remove All**)
- Restart the Studio
- This scenario is fixed since I-FIX-3; report it if still reproducible.

## Audio

### Status bar shows *"Audio: Off"*

- No `AudioCaptureNode` in the graph. Create one and link it to an `AudioAnalyzerNode`.
- BBFx listens to the default audio input of Windows: check it in the sound settings.
- Verify the system grants access to the device (Windows → Privacy → Microphone).

### The beat does not flash in Performance Mode

- Check a `BeatDetectorNode` is linked to the `AudioAnalyzerNode`
- Adjust `sensitivity` in the Inspector
- Without a detector, the tempo is the one of the timeline

## MIDI

### Status bar shows *"MIDI: Off"*

- No MIDI device detected. Plug the device in before launching the Studio.
- In the console: `dbg.midi_devices()` lists devices; `dbg.midi_open(0)` opens the first one.

### I move a MIDI knob, nothing happens

- Check in **Connect → MIDI Activity** that messages arrive (they should appear in the log).
- If yes but no effect: no active binding. Open **Connect → MIDI Mapping**, inspect the bindings table, or run **MIDI Learn** on the desired target.
- Check the channel: if the CC arrives on a filtered channel, no effect.
- Bindings have **Min/Max** — if both are 0, the value does not move.

### MIDI bindings are lost at the next launch

- Save via **Connect → Save Mapping As...** to a preset file
- Reload via **Connect → Load Mapping Preset ▶**
- Bindings are also saved inside the `.bbfx-project` when it is explicitly saved

## Node Editor

### *"Smart wire: no compatible ports found"* in the console

Ctrl+L tried to auto-link two selected nodes, but no compatible port pair was found. Create the link manually (drag from one pin to the other).

### *"Pasted 0 nodes"* after Ctrl+V

The internal clipboard is empty (no previous Ctrl+C) or the last copied selection was empty.

### The selection rectangle does not appear

The rectangle is triggered by click-drag in an **empty** area (no node or link under the cursor). Dragging over a node moves it instead of selecting.

## Outputs (v3.4)

### No render on the open output window

- Check that the output is **active** in **Output Manager** (checkbox)
- From the console: `dbg.output_list()` to list slots
- Try a warp reset: `dbg.output_warp_reset(0)`
- Press **F11** to toggle fullscreen / windowed

### Output image upside down or distorted

- *Fixed since I-FIX-4* for vertical flip. If still present, **Ctrl+Shift+1** (PANIC ALL) to reset all warps.
- In **Output Manager → Warp tab**, click **Reset** on the relevant output.

### Crash when adding a 2nd or 3rd output

- Check GPU compatibility (requires OpenGL 3.3 core + shared FBO)
- On AMD: some drivers have issues with cross-DC `wglMakeCurrent` — make sure drivers are up to date.

## Performance and FPS

### Very low FPS (< 30)

- **Settings → Render scale**: lower to 0.5 or 0.25
- High node count: temporarily bypass non-essential nodes via the **Effect Rack** (**F9**)
- Heavy shaders: in the `ShaderFxNode` Inspector, reduce `complexity`, `octaves` or `iterations` when the shader has one
- Too many image effects: turn them off one by one in the **Compositor Stack** (**O** button)

## Projects and files

### A project does not open, or opens incomplete

- An unreadable file is refused and the current project stays in place.
- An incomplete project opens with a list of what is missing. The nodes concerned are kept and come back with the plugin or the file.

### I cannot find my presets

They are in `Documents\BBFx\presets`, and under *My presets* in the Preset Browser.

### Video export produces frames but no .mp4 file

Expected: the export writes a **PNG sequence**. Use `ffmpeg` to assemble, e.g.:
```
ffmpeg -framerate 30 -i frame_%06d.png -c:v libx264 -pix_fmt yuv420p out.mp4
```

## Misc

### A panel disappeared, I cannot find it

Every panel can be re-opened from **View**, **Connect** or **Stage**. Use the F2-F8 shortcuts for the main ones.

### The theme / some colours look wrong

The theme is not user-configurable. If some elements are miscoloured, it is likely a bug — a corrupt `imgui.ini` may be the cause (deleting `%APPDATA%\BBFx\imgui.ini` restores the default layout).

### The manual mentions a feature I cannot find

- Check you are in version **3.5.3** (**Help → About**)
- Some features are only available in specific modes (e.g. **Performance Mode** → triggers / faders)
- Report through the project's channels

## Plugins (v3.5)

### A plugin fails to load with "sandbox violation"

The plugin attempted to use a restricted API (io, debug, os.execute, require("ffi"), etc.). Check the **Plugin Errors** panel (Ctrl+Shift+E) for details. The plugin is automatically disabled — contact the plugin author.

### Installed plugin nodes do not appear in the menu

- Ensure the plugin state is **Enabled** (green badge in Plugin Manager)
- Plugin nodes appear under the **Community** category in the node creation menu
- Try **Plugins → Manage... → right-click → Reload**

### Community Browser shows "Failed to fetch index"

- Check your internet connection
- The Community Browser fetches from GitHub — verify access to `api.github.com`
- A local cache is used when offline (from `~/Documents/BBFx/.community-cache/`)

---

**Quick diagnostics** (to type in the console, **F2**):

| Command | Information |
|---|---|
| `dbg.fps()` | Current FPS |
| `dbg.list()` | Node list |
| `dbg.links()` | Link list |
| `dbg.inspect("node_name")` | Node details |
| `graph()` | Full graph view |
| `dbg.output_list()` | Active outputs |
| `dbg.midi_devices()` | MIDI devices |
| `dbg.midi_bindings()` | MIDI binding count |
| `dbg.plugin_list()` | Installed plugins |
| `dbg.plugin_info("id")` | Plugin details |
| `dbg.plugin_scan()` | Re-scan plugin directories |
| `dbg.gamepad_count()` | Number of connected gamepads |
| `dbg.community_search("query")` | Search community index |
| `dbg.test()` | Internal test suite (673 assertions) |
