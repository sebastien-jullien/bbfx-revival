
# BBFx Studio — User Manual

> **Manual version:** v3.9.0
> **Product:** `bbfx-studio.exe`, or `bbfx-studio` on Linux
> **Audience:** end users (VJs, stage designers, creatives) — not developers
> **Language:** English. The names are those of the English interface; the [complete documentation](documentation/index.md) has those of the French one

This manual describes **every visible and interactive feature** of BBFx Studio: interface, panels, menus, shortcuts, nodes, and workflows. It does not cover the code: see [architecture.md](architecture.md), and [plugin-authoring-guide.md](plugin-authoring-guide.md) to write plugins.

---

## BBFx on Linux

BBFx runs on Debian 13, Ubuntu 24.04 and later. Everything in this manual applies there too, with these differences:

| On Windows | On Linux |
|---|---|
| `bbfx-studio.exe` | `bbfx-studio`, in the folder of the archive |
| `Documents\BBFx` | `BBFx`, in your documents folder |
| `%APPDATA%\BBFx` | `~/.config/BBFx` |
| `winget install ffmpeg` | `sudo apt install ffmpeg` |
| The GitHub account and the paired PCs are encrypted by Windows | They are encrypted with a key kept by the keyring of your desktop. Without a keyring they are not kept |
| Default audio input: sound settings of Windows | Sound settings of your desktop |
| **Performance Meter** shows the memory of the graphics card | It does not |

On a Wayland desktop BBFx goes through XWayland, which lets it place an output on the right projector.

---

## What's new in v3.9.0 "Limelight"

- **Stage lighting** ([chapter 28](#28-stage-lighting)): moving heads, washes, LED panels, tubes, bars, blinders and trusses, with their beams in the haze.
- **The Lights panel** (**Connect → Lights**, **Ctrl+Shift+D**): a desk with looks, the rig and its addresses, the channels of each universe, the boxes of the network. **Ctrl+Shift+B** puts everything in blackout.
- **The real lamps**, by Art-Net and sACN. Nothing goes to them until you say yes. A lighting desk can also drive BBFx, and what it sends can be recorded.
- **A library of about 2,000 lamps**, and the files GDTF, MVR, QLC+ and Open Fixture Library.
- One show, **Lumière**, fifteen scenes, fifteen effects and three templates.
- `ArtnetOutputNode` and `ArtnetVideoMapperNode` no longer send by themselves: they wait for the same yes. In a new project they use the universes of the project; projects from before keep their address.
- Nothing goes out by MIDI, OSC or Art-Net while a video is being exported.

This version is a tribute to EREIMUL, a lighting maker in Rennes, and to its ELIDY and PIXELIDY panels.

---

## What's new in v3.8.0 "New Worlds"

- **Tunnels, endless worlds, fluids, point clouds, flat graphics, volumes**: six new directions for the picture ([chapter 23](#23-matter-swarms-particles-text-ribbons-and-shapes)).
- **A live camera** goes anywhere a video goes, and a person can be cut out of its picture ([section 12.7](#127-a-live-camera)). It never turns on without your agreement.
- **Exact colors** and **Overall light**, in the **Look** panel: colors shown exactly as they were chosen, and one setting that lowers the whole picture.
- Two shows, **Vertige** and **Encre**, fifteen scenes, twenty effects and three project templates.
- A lamp that casts a shadow no longer darkens the surface it lights. Projects with such a lamp are a little brighter.

---

## What's new in v3.7.0 "Internationalization & AI Assistant"

- **The interface is in French and in English.** BBFx starts in the language of the computer; **Language**, in the settings, changes it at once. Projects and scripts keep the technical names, the same in both languages. The searches understand both.
- **Assistant** (**Ctrl+I**, [chapter 27](#27-the-assistant)): ask in your own words, it answers and works inside BBFx, with your Claude Code or Codex subscription, or with an API key. Off until you turn it on.
- **Other AI programs** of this computer can get the same tools, through `bbfx-mcp`.
- **Help → Documentation** opens the complete documentation (in French) inside BBFx, with a search.
- The settings of image effects have readable names.

---

## What changed in v3.6.2

- **Picture size**, in the **Output Manager**: the picture sent to the projectors no longer depends on the size of the BBFx window. **Automatic** takes the size of the largest output, up to 1080p. A line tells when an output receives a smaller picture than its own size.
- **Ctrl+Z** and **Ctrl+Y** act on the project as soon as nothing has been typed in the field that holds the keyboard. While you are typing, they act on your text.
- BBFx exists **for Linux**.

---

## What changed in v3.6.1

v3.6.1 only corrects. What you may notice:

- A project that holds **Lua code never allowed on this PC** opens with this code stopped, and asks (section 16.10).
- A **plugin** reaches only what its permissions name, and every installation shows them first (chapter 18).
- An **output** always shows the same part of the picture as the 3D view, without distortion; a **zone** at the top of the plan now shows the top of the picture. Zones placed with an earlier version keep the picture they projected.
- After an abrupt stop, the state of the program is kept in `%APPDATA%\BBFx\crashes`.
- Saving a project never leaves a half-written file, even when the power goes out. It keeps the parent of each object, the wheel and the crossfader of the Performance Mode, and the date the project was created.
- **Several effects on one object** add up: a deformation, a texture and a material linked to the same object show together, and the last one linked wins where two of them do the same thing.
- **WaveVertexShader** bends the object linked to it; in a project made before 3.6.1 it keeps showing an ogre head in its place, and **Model** gives the choice. In such a project, a **ParticleNode** whose rate falls to 0 keeps going too (**Rate 0**).
- A **shader** stays over its object when the material, the picture or the model below it changes. **MotionTrail** leaves a real trail, **ASCII** writes characters, **DOF** blurs by distance: a project that uses them looks different.
- **TextureBlendNode**: `add`, `multiply` and `screen` now go through the mask, and `mask_invert` inverts it.
- **LFONode** on the beat, the `gate` of **TriggerNode**, the `phase` of **BeatTriggerNode** and the `time` of **ShaderFxNode** do what their settings say: an older project that uses them may move differently.
- A plugin is never removed without a question, and starting a set asks whether to save the project in place.
- The first launch shows a bar while the graphics card gets ready, a few seconds, once. Then adding anything during a show no longer stops the picture.

---

## What's new in v3.6.0 "Showtime"

- **Gallery** (**Ctrl+Shift+H**, [chapter 20](#20-the-gallery-the-shows-and-your-music)): shows, scenes and effects ready to play. It opens at startup.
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

BBFx Studio v3.5.1 filled the Studio with content. Counts and names below are those of that version; the current ones are in the chapters and the appendices.

- **Asset Browser panel** (`Ctrl+Shift+A`, **chapter 9bis**) — 9 categories sidebar (Meshes, Textures, Materials, Shaders, Particles, Effects, Cameras, Presets, Templates) with instant search, AND multi-select tags, persisted favorites, info tooltip, drag and drop of every kind of item, and double-click actions. Ships with the new default layout (tabbed with Timeline).
- **Effect Rack panel** (`F9`, **section 10.3**) — standalone panel (extracted from Preset Browser) with LED-style green/red feedback per node, undoable on/off, and **MIDI / Gamepad / Keyboard learn buttons per row** (M/G/K). Bindings stay active even when the panel is closed.
- **Camera with 6 modes** — `orbit` / `fly_through` / `shake` / `dolly_zoom` / `track` / `crane`, with smooth transitions. Inputs `shake_intensity`, `fly_speed`, `damping`, `crane_amplitude`; settings `look_at` and `transition_time`. 5 ready-to-use camera presets.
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
- **Master View output toggling** — show/hide each output window independently from the Master View (rendering and texture sharing are skipped for hidden outputs).
- **27-panel UI audit** — double status bar removed, complete auto-save (zone snapshots, outputs, surface map, network, effect rack, MIDI bindings now persisted), playback in the Set Editor (cut/crossfade/fade transitions), 8 resize handles in the Surface Editor, full `Ctrl+N` / `Ctrl+D` parity with menu actions, Console history (`Up`/`Down`), a device filter in MIDI Activity, a confirmation for **Clear All Bindings** in MIDI Mapping, shortcuts dialog corrected.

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
27. [The assistant](#27-the-assistant)
28. [Stage lighting](#28-stage-lighting)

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

Start `bbfx-studio.exe` from any folder: the **Gallery** opens (chapter 20). Click a show to watch it, drop a track to get a show of your own, or press **Escape** to reach the workspace, with your last panel layout. The first launch prepares the graphics card and shows a bar for a few seconds. It happens once, and again only after a new version of BBFx or of the graphics driver.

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
| `Documents\BBFx\sets` | sets of the Set Editor |
| `Documents\BBFx\plugins` | plugins you installed or made |
| `Documents\BBFx\autosave` | autosave of a project never saved |
| `%APPDATA%\BBFx` | settings, panel layout, favourites, log (`bbfx.log`), Lua code you allowed (`known_code.txt`) and `crashes` |

### 1.2 Crash recovery (Autosave)

When the program stops abruptly, its state is kept in `%APPDATA%\BBFx\crashes` (the five latest ones, a few MB each): join this file to a report. It holds what the program was doing, not your projects.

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
| `--demo demo_mesh_morph` | Opens a technical example |
| `--default` | Starts with the original panel layout, without opening the last project |
| `--clear` | Forgets every setting: panel layout, recent projects, GitHub account, plugins turned on. Your projects are not touched |
| `--size 1920x1080`, `--fps 60`, `--section <name>`, `--bars 1-8`, `--seconds 10`, `--loop` | After `--render`: size, images per second and part to write |
| `--install <folder or zip>`, `--uninstall <id>`, `--validate-plugin <folder>`, `--list-plugins` | Plugins, without opening the window. An installed plugin starts with the next Studio; no question is asked about what it needs |
| `bbfx://...` or `--deep-link bbfx://...` | Address opened from a web page (section 18.6) |

---

## 2. Anatomy of the interface

### 2.1 Overview

The Studio layout consists of three horizontal regions:

1. **Menu bar** (top): File, Edit, View, Connect, Stage, Plugins, Help. **Assistant**, at the end, opens the assistant. When the project has lamps, **Lamps on**, **Lamps off** or **Blackout** shows after it: a click opens the light desk.
2. **Main workspace** (dockspace): holds every resizable panel (Viewport, Node Editor, Inspector, Timeline, etc.).
3. **Status bar** (bottom): real-time indicators (images per second, size of the graph, sound, outputs, network, plugins, MIDI).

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

Left to right:

| Text | Meaning |
|---|---|
| `60 FPS` | Images per second |
| `12 nodes \| 11 links` | Size of the graph |
| `Sound input: ON` / `OFF` | The graph holds an `AudioCaptureNode`, or none. `ON` does not prove that sound comes in |
| `Out: 2` | Number of open outputs. Click: **Output Manager** |
| `Studio` | This PC works alone. `Leads 2 PC`, `Follows <name>` or `Joining...` when several PCs share the show (chapter 25). Click: **Network** |
| `[SPT]` `[NDI]` | Picture sharing. They stay off: these outputs are not included in the delivered BBFx |
| `[CLK]` | MIDI clock. Lights up with its tempo when a `MidiOutputNode` sends it |
| `Plugins: 1/3` | Active plugins out of the installed ones; red, with `(1 failed)`, when one is in error. Click: **Plugin Manager** |
| `MIDI: 1 dev, 4 bind` | Devices connected and bindings. `MIDI: Off`: no device |
| `[SCN]` | Blue when a chord has recalled a scene of projection zones |
| `*` (yellow) | The project has unsaved changes |
| `v3.9.0` | Version of BBFx |

### 2.4 Tooltips and contextual help

Many UI elements show a hover tooltip (parameters, buttons, status indicators). When a shortcut exists, it is shown inside the tooltip or to the right of the menu entry.

### 2.5 Theme

The Studio uses the default Dear ImGui dark theme. There is no theme selector in Settings — the only customisable appearance is **Font size** (**File → Settings... → Font size**, range 10–24).

---

## 3. Main menu bar

Seven menus. All entries are listed below in their on-screen order. Shortcuts appear to the right of the entries that have one — the exhaustive list is in [Appendix B](#appendix-b--all-keyboard-shortcuts).

### 3.1 File

| Entry | Shortcut | Action |
|---|---|---|
| **Gallery...** | Ctrl+Shift+H | Shows, scenes and effects with their previews (chapter 20) |
| **New** | Ctrl+N | New empty project. The clock `time` stays |
| **Open...** | Ctrl+O | Chooses a `.bbfx-project` file |
| **New from Template ▶** | — | Starts from one of the 23 templates ([Appendix D](#appendix-d--template-catalog)) |
| **Open Show ▶** | — | Opens the project of a delivered show |
| **Technical Examples ▶** | — | Ten small projects that each explain one part of BBFx |
| **Save** | Ctrl+S | Saves the project; one never saved asks where |
| **Save As...** | — | Saves under another name |
| **Recent Projects ▶** | — | The ten latest projects |
| **Export...** | Ctrl+E | Writes the show as an MP4 video or as images (chapter 24) |
| **Export Plugin ▶** | — | Makes a plugin: **Subgraph as Plugin...**, **Scene Preset Plugin...** or **Output Template Plugin...** (section 18.3) |
| **Settings...** | Ctrl+, | Opens the settings (section 3.8) |
| **Exit** | Ctrl+Q or Alt+F4 | Quits, after asking what to do with unsaved changes |

### 3.2 Edit

| Entry | Shortcut | Action |
|---|---|---|
| **Undo** | Ctrl+Z | Undoes the last command (greyed out when nothing to undo). |
| **Redo** | Ctrl+Y | Redoes the last undone action (greyed out when nothing to redo). |

Almost every change can be undone: create/delete node, create/delete link, parameter change via Inspector, duplicate, position change in the Node Editor, etc. The 100 latest actions are kept, and listed in **View → Undo History**.

### 3.3 View

Each entry is a checkbox that shows or hides a panel:

| Entry | Shortcut | Opens |
|---|---|---|
| **Viewport** | — | The 3D view (chapter 4) |
| **Node Editor** | F7 | The graph (chapter 5) |
| **Inspector** | F3 | Settings of the selected node (chapter 6) |
| **Timeline** | F4 | Score, chords, lanes, tempo (chapter 7) |
| **Preset Browser** | F6 | Effects, scenes and presets (chapter 9) |
| **Console** | F2 | Lua commands (chapter 15) |
| **Set Editor** | — | Several projects, one after the other (section 10.1) |
| **Scene Hierarchy** | F8 | List of the objects (chapter 8) |
| **Compositor Stack** | — | Image effects (chapter 14) |
| **Shader Gallery** | — | Eight shaders to put on an object (section 13.1) |
| **Material Editor** | — | Materials (section 13.2) |
| **Undo History** | — | What was done, to go back to (section 15.4) |
| **Asset Browser** | Ctrl+Shift+A | Models, pictures, materials, shaders, particles, effects, videos, presets, templates (chapter 9bis) |
| **Learn Panel** | Ctrl+Shift+L | Links every input to a MIDI or gamepad control (section 11.7) |

Below a separator:

- **Use Editor Camera** — ticked, the 3D view shows the working camera, moved with the mouse. Unticked, it shows the `CameraNode`. It is ticked at every launch.
- **Performance Mode** (F5) — the interface for playing live (section 10.2).

### 3.4 Connect

What enters the show: the music, the picture settings and the devices.

| Entry | Shortcut | Action |
|---|---|---|
| **Music** | — | Track of the project, tempo, parts, microphone (chapter 20) |
| **Look** | — | Light, colors and finish of the picture (chapter 22) |
| **Performance Meter** | — | What each node, effect and panel costs (chapter 26) |
| **MIDI Activity** | — | Incoming MIDI messages (section 11.2) |
| **MIDI Mapping** | — | Table of the MIDI bindings (section 11.3) |
| **Effect Rack** | F9 | Turns the nodes on and off by MIDI, gamepad or keyboard (section 10.3) |
| **Lights** | Ctrl+Shift+D | Lamps, light desk, addresses and boxes (chapter 28) |
| **OSC Browser** | — | Incoming OSC addresses (section 11.4) |
| **Load Mapping Preset ▶** | — | Loads a mapping. It replaces every MIDI binding; **Ctrl+Z** brings them back |
| **Save Mapping As...** | — | Keeps the current bindings in a file |
| **Clear All Bindings** | — | Removes every MIDI binding; **Ctrl+Z** brings them back. Those of the Learn Panel stay |
| **Gamepad...** | Ctrl+Shift+G | Gamepad panel (chapter 19) |

### 3.5 Stage (v3.4)

Dedicated to multi-output / live / projection mapping:

| Entry | Shortcut | Action |
|---|---|---|
| **Output Manager** | Ctrl+Shift+O | Manages output windows (projectors): creation, resolution, monitor, size of the picture, warp, blend |
| **Surface Editor** | Ctrl+Shift+S | Edits zones (parts of the render sent to each output) |
| **Network** | Ctrl+Shift+N | One show on several PCs, commands from other PCs (chapter 25) |
| **Master View** | Ctrl+Shift+M | Unified dashboard (outputs + scene) |
| **PANIC ALL** | Ctrl+Shift+1 | Emergency: resets all warps, blends, Spout, and puts the lamps in blackout — no confirmation, undone with Ctrl+Z. |

> ⚠ **PANIC ALL** is an emergency live command. Use it if a calibration goes wrong during a show; it resets *all* warp/blend profiles in one click.

### 3.6 Plugins (v3.5)

| Entry | Shortcut | Action |
|---|---|---|
| **Manage...** | Ctrl+Shift+X | Installed plugins (section 18.1) |
| **Community Browser...** | Ctrl+Shift+C | Online list of plugins (section 18.2) |
| **Command Palette...** | Ctrl+Shift+P | Quick search (section 18.5) |
| **Errors** | Ctrl+Shift+E | Errors of the plugins (section 18.7). The entry shows how many are new |

The last line is a reminder: drop a `.zip` on the window to install a plugin.

### 3.7 Help

| Entry | Shortcut | Action |
|---|---|---|
| **About BBFx Studio** | — | Shows the *About* dialog: version, subtitle, authors |
| **Keyboard Shortcuts** | — | Opens the table of shortcuts, detailed in [Appendix B](#appendix-b--all-keyboard-shortcuts) |
| **Guided Tour** | — | Your first show in six steps, from the track to the video file |
| **Documentation** | F1 | The complete documentation, in French, inside BBFx, with a search |

### 3.8 Settings dialog

Opened via **File → Settings...** or **Ctrl+,**. Two tabs: **General**, below, and **Assistant** ([chapter 27](#27-the-assistant)).

**General**
- **Language** — **Same as this PC**, English or Français. Changes at once, without a restart.
- **Auto-save interval (sec)** — 30 to 600 s. Autosave writes a backup file regularly for crash recovery.
- **Font size** — 10 to 24 px.

**Rendering**
- **Render scale** — 0.25 to 2. Below 1: softer and faster. Above 1: sharper and slower. It has no effect on a size chosen with **Picture size** (**Stage → Output Manager**).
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
| **Overlays** | Shows/hides the images per second, the size of the panel, the axes and the grid | — |

Active buttons are coloured (green for Snap, blue for Grid, yellow for Overlays).

### 4.2 Rendering and overlays

- The picture fills the panel. When the panel and the picture have different shapes, the edges that overflow are cut: no black bars, no distortion.
- **Top left** (when **Overlays** is on): images per second, size of the panel and **Design Mode**.
- **Bottom left**: three short red, green and blue lines show where X, Y and Z are.
- When the scene holds camera shots, a button at the top says who holds the camera: **Shot:** and its name, or **Free camera** when it is you. Click it to change.

### 4.3 Mouse interactions

| Action | Effect |
|---|---|
| **Click** on an object | Selects it: it is covered with orange lines, and its handles appear |
| **Click** in empty space | Selects nothing |
| **Drag a handle** | Moves, turns or resizes with the active tool; holding **Ctrl** goes by regular steps |
| **Mouse wheel** | Moves closer or away |
| **Alt + drag** | Turns around the center |
| **Alt + drag with the middle button** | Slides the view |
| **Right button held** | Flies in the scene: the mouse looks around, the keys **W A S D** (by position: **Z Q S D** on a French keyboard) move, **E** goes up, **C** down. The wheel changes the speed |
| **Right button held + Ctrl** | Turns around the object at the center of the picture |
| **Short right-click** on an object | Menu of the object |
| **Short right-click** in empty space | **Add Object** |

### 4.4 Object context menu

| Entry | Shortcut | Action |
|---|---|---|
| **Apply FX ▶** | — | Puts an effect on it: *PerlinFxNode*, *ShaderFxNode*, *WaveVertexShader* |
| **Duplicate** | Ctrl+D | Duplicates the object (creates a sibling node) |
| **Delete** | Del | Deletes the object |
| **Focus** | F | Centers the camera on the object |
| **Hide / Show** | H | Toggles visibility |
| **Lock / Unlock** | — | A locked object can no longer be selected in the 3D view: free it in the Scene Hierarchy |

### 4.5 Add Object menu (right-click on empty space)

**Add Object ▶** lists every model. The object is placed on the ground, where you clicked. Above the horizon there is no ground: it is placed in the air, in front of the camera.

### 4.6 Drag-and-drop into the Viewport

| Dropped | Result |
|---|---|
| **Model** | Creates the object at that place |
| **Picture**, **material**, **shader**, **video** | Goes on the object under the mouse |
| **Particles** | Creates a `ParticleNode` |
| **Effect** | Creates a `PostProcessNode` with this effect |
| **Preset** | Adds it to the scene |

They come from the **Asset Browser**, the **Preset Browser** or the **Shader Gallery**.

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
| **F11** | Full screen: the output, or BBFx when no output is open |
| **+ / -** | BPM +1 / -1 (**Ctrl+** for ±5) — works from anywhere in the Studio |
| **Space** | Play/Pause animation |
| **Escape** (outside keyboard mode) | Exits Performance Mode, otherwise clears the selection. Never closes the Studio |

---

## 5. The Node Editor

The Node Editor is the visual graph where the project's animation is built. Nodes are drawn as boxes with input pins (left) and output pins (right), connected by Bézier curves. Window title: **Node Editor**.

### 5.1 Canvas navigation

| Action | Effect |
|---|---|
| **Mouse wheel** | Zooms |
| **Middle button held** | Slides the graph |
| **Double-click** in empty space | Opens **Quick Add** (section 5.4) |

When a project opens, the view frames the whole graph.

### 5.2 Minimap

When the graph is larger than the view, a small map shows all of it at the bottom right. The white frame is the visible part. Click or drag in the map to go there.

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

**Right-click in empty space** → **Create Node**: one submenu per category (*Scene*, *Fx*, *Math*, *Audio*, *Video*…), and **Community** for the nodes of the active plugins. The node is created where you clicked.

**Right-click on a link** → **Delete Link**.

**Right-click on the title of a node**:

| Entry | When | Action |
|---|---|---|
| **Enable / Disable** | always | Turns the node on or off. Off, it is no longer computed and its effect goes away. With several nodes selected, all of them change |
| **MIDI Learn Port ▶** | always | Links an input to a MIDI control; `[CC#N]` marks one already linked |
| **Detach Particle** | particles carried by an object | Detaches them |
| **Add / Edit / Remove Comment** | always | A note above the node |
| **Group (Ctrl+G)** | 2 nodes or more | Puts them in a colored frame |
| **Remove from "…"** | node of a group | Takes it out of the group |
| **Scene ▶** | always | **Make a scene of the selection**, **Move to ▶**, **Take out of the scene** (section 21.1) |
| **Collapse / Expand** | always | Folds the node to its title |
| **Align ▶**, **Distribute ▶** | 2 nodes or more | Lines them up, or spaces them |
| **Apply FX... ▶** | 2 objects or more | Puts a `PerlinFxNode` or a `WaveVertexShader` on each of them |
| **Save as Preset** | always | Keeps this node and its settings (section 5.11) |

**Right-click in the empty part of a scene frame** → **Scene: …** ▶ : **Show now**, **Show on the next bar**, **Select the scene and its nodes**, **Save as a scene file...**, **Dissolve (keep its nodes)**.

**Right-click in the empty part of a group**:

| Entry | Action |
|---|---|
| **Name**, **Color** | Name of the group (confirm with **Enter**) and its color |
| **Select all members** | Selects its nodes |
| **Add selection to group** | Adds the selected nodes to it |
| **Ungroup (keep nodes)** | Removes the frame, keeps the nodes |
| **Delete group + all nodes** | Removes the group and its nodes, except the clock `time` |

### 5.6 Creating links

Drag from an **output** (right side of a node) to an **input** (left side of another). An input accepts a single link: a new one replaces it. Dropped in empty space, the thread opens **Quick Add**: the node you choose is linked at once.

**Smart wire (Ctrl+L)** — with exactly two nodes selected, links the ports that go together. If none does, a message says so.

### 5.7 Copy / paste / duplicate

| Shortcut | Action |
|---|---|
| **Ctrl+C** | Copies the selected nodes |
| **Ctrl+V** | Pastes them, with the links between them |
| **Ctrl+D** | Duplicates the selected nodes, without their links |

### 5.8 View bookmarks

| Shortcut | Action |
|---|---|
| **Ctrl+1 … Ctrl+9** | Keeps the place and the zoom |
| **1 … 9** | Goes back there |

The project does not save these views.

### 5.9 Comments and groups

- **Comment**: a note above a node, edited from its menu.
- **Group**: a colored frame around several nodes, with a name. Dragging the frame moves every node of the group.

### 5.10 Collapse (node folding)

A *collapsed* node shows only its title (no ports, no contents) — useful to reduce visual clutter. Links remain functional.

### 5.11 Save as Preset (from context menu)

**Save as Preset** keeps **one node** with its settings, without its links. Give it a **name**, then **Save**: it appears at once in the Preset Browser, under **My Presets**, and its file is in `Documents\BBFx\presets`. One of your presets with the same name is replaced; the name of a delivered preset is refused.

To keep several linked nodes, make a **scene** of them (section 21.1) and save it as a scene file.

---

## 6. The Inspector

The Inspector is the contextual properties panel: it shows the parameters of the currently selected node in the Node Editor or Viewport. Title: **Inspector**.

### 6.1 When nothing is selected

The panel shows *"Click an object in the 3D view, or a node in the graph: its settings appear here."*

With several nodes selected, it lists them. When they all have the same type, common sliders change all of them at once.

### 6.2 Header of the selected node

The type of the node, then its name. A **red** message below says what is missing, for instance `Mesh not found or unreadable` or `Material not found`.

### 6.3 Applied Effects (for scene objects)

For a `SceneObjectNode`, **Applied Effects** lists the nodes linked to its `entity` output:

- **::** — drag it to change the order of the list;
- the checkbox turns the effect on or off;
- **X** unlinks it, without deleting its node;
- **+** adds a `PerlinFxNode`, a `WaveVertexShader`, a `TextureNode` or a `MaterialNode`, already linked.

To put a shader on the object, use the **Shader Gallery** or **Apply FX** in the 3D view.

### 6.4 Transform offsets (SceneObjectNode)

What you do with the handles of the 3D view is an **offset** added to the inputs of the object:

- **DAG Priority** — ticked, a link decides alone of the axis it drives. Unticked, both add up.
- **Transform Offsets** — shown when there is one: **Pos**, **Rot** and **Scale**, each with an **X** that clears it; **Reset All** clears the three.

### 6.5 Parameter widgets

Settings come first, under **Parameters**, then the inputs, under **Input Ports**.

| Kind | How to change it |
|---|---|
| **Number** | Slider. **Ctrl + click** or a double-click types the exact value. An input also has a field on its right |
| **Yes or no** | Checkbox |
| **Text** | Text field |
| **File** | Text field and **...** button |
| **Picture** | Button that opens a list with a search and thumbnails: resting the mouse on one tries it on the object, a click keeps it |
| **Model, material, particles, effect** | Button that opens a list with a search |
| **Choice** | List |
| **Color** | Three values and a color wheel. **Comp** and **Triadic** offer matching colors: a click takes one |
| **Three axes** | Three fields to drag |
| **Read only** | Grey text: what the node gives to others, such as `material_out` |

A greyed input receives its value from a link: resting the mouse on its name says which node.

**Right-click on a slider or a checkbox**:

| Entry | Effect |
|---|---|
| **Add to Timeline** | Creates its lane (section 7.4) |
| **MIDI Learn** / **Cancel MIDI Learn** | Links it to the next MIDI control that moves |
| **Clear MIDI Binding** | Removes this link |

When nothing opens, the setting cannot be animated, or a link already drives it. Every change is undone with **Ctrl+Z**.

### 6.6 Node-type specific parameters

- **LuaAnimationNode** — its code, under **Lua Source**. **Apply** runs what you wrote. Code that was never allowed on this PC does not run: **Allow this code** starts it (section 16.10).
- **ShaderFxNode** — one slider per setting of the shader. The shader itself is chosen when the node is created; for another one, delete the node and drop another shader.
- **PostProcessNode** — the effect, its rank and one slider per setting of the effect (chapter 14).
- **ParticleNode** — the particles (**Template**); rate, lifetime, size, speed and color are inputs.
- **TextureNode** — the picture, tried on the object while you choose, and its lighting.
- **LightNode** — kind (`point`, `directional`, `spot`), color and power.
- **CameraNode** — movement, field of view and the settings of each movement.
- **ShotNode** — **Take this view**, **End here**, **Play**, and **Add this view** for a path (section 21.3).
- **StepSequencerNode** — the steps to click (section 21.4).
- **TheoraClipNode** — the video file: type its path or choose it with **...**.

Every node is described in [Appendix A](#appendix-a--complete-node-reference).

### 6.7 Port handling (advanced)

A linked input shows the value it receives and cannot be moved by hand: change its source, or remove the link in the Node Editor. A setting under **Parameters** is never greyed; when its input is linked, the link decides all the same.

### 6.8 Actions at the bottom of the panel

- **Name** — renames the node: type the name, then **Enter**.
- **Delete** — asks *"Delete node 'X'?"*, then removes it. **Ctrl+Z** brings it back.

---

## 7. The Timeline

Time control panel for the project: playback, recording, BPM, automation lanes, and keyframe curves. Window title: **Timeline**.

### 7.1 Transport row (top)

| Button | Role |
|---|---|
| **>** / **\|\|** | Play or pause. Shortcut **Space** |
| **[]** | Stop: back to the start |
| **REC** | Records what you play (section 7.7). Red while it runs |
| **OVR** / **RPL** (while recording) | What to do with the keyframes already there: add to them, or replace them |
| **Takes** | Plays a take again, makes a video of it, or turns it into lanes (chapter 24) |
| **Music** | Opens the Music panel: track, tempo, parts |
| **LOOP** | Shown in green while the loop is on. **L** turns it on or off |
| **"N lanes, N kf"** | Number of lanes and keyframes |
| **Own tempo** / **MIDI clock** | Who gives the tempo: BBFx, or a device that sends a MIDI clock |
| **BPM** | Tempo, from 20 to 1200. **+** and **-** change it by 1, with Ctrl by 5 |

The spectrum of the sound shows on the right when the graph holds an `AudioAnalyzerNode`.

### 7.2 Beat ruler and markers (upper area)

The ruler counts the bars (four beats each) and shows the playhead.

| Action | Effect |
|---|---|
| **Click** | Places the playhead |
| **Wheel** on the ruler or the chords | Zooms around the mouse, out to the whole show |
| **Middle button**, or **Ctrl + drag** | Slides the time |
| **Shift + drag** | Draws the loop. Its edges can then be dragged |
| **M** | Adds a cue at the playhead. A right-click on its triangle renames or deletes it |
| **Ctrl+Left**, **Ctrl+Right** | Previous, next cue |

Above the ruler, the **score**: colored sections that call scenes, transitions and camera shots (chapter 21).

### 7.3 Chord track (band above lanes)

A chord is a part of the track: Intro, Verse, Chorus…

| Action | Effect |
|---|---|
| **+**, left of the tempo | Adds a chord of one bar after the last one |
| **Drag** a chord or its edge | Moves it, or changes its length |
| **Right-click** on a chord | Name (confirm with **Enter**), **Color**, **Store Snapshot**, **Recall Snapshot**, **Transition**, **Delete** |

**Store Snapshot** keeps the current values of the inputs that have a lane, even an empty one. They come back when the playhead enters the chord, in **Transition** beats; **Recall Snapshot** brings them back at once. A lane that holds keyframes keeps control of its input.

A chord that holds values bears an **S**. A **Z** marks a scene of projection zones: its pad recalls it, not the playback.

### 7.4 Automation lanes (central area)

A lane gives a value to an input over time. To create one: right-click the input in the Inspector, **Add to Timeline**. Or **+Lane**, then right-click its name, **Assign Port ▶**.

On the left of each lane:

- **M** — mutes it: the input no longer follows;
- **R** — arms it for recording; red when armed;
- **v** — folds it;
- its **name** — a click selects the lane.

**Right-click on the name**:

- **Assign Port ▶** — the node and the input it drives;
- **Generate LFO...** — draws a regular wave from the playhead: shape, length in beats, number of cycles, middle value and size;
- **Delete Lane** — removes it.

The wheel scrolls the lanes; **Ctrl + wheel** changes their height.

### 7.5 Keyframes

| Action | Effect |
|---|---|
| **Double-click** on the lane | Creates a keyframe |
| **Drag** a keyframe | Changes its beat and its value |
| **Double-click** a keyframe | Opens **Edit Keyframe**: exact **Beat**, **Value** and **Mode** |
| **Click**, **Shift + click** | Selects one, adds another |
| **Drag** in the empty part of the lane | Selects those inside the rectangle |
| **Right-click** a keyframe | **Interpolation ▶** (Step, Linear, Smooth, EaseIn, EaseOut, Bezier) and **Delete Keyframe** |
| **Ctrl+C**, **Ctrl+V** | Copies, pastes at the playhead on the selected lane |
| **Delete** | Removes the selected ones |
| **Ctrl+Q**, with the Timeline active | Aligns them on the beat: 1, 1/2, 1/4 beat or 1 bar |

In `Bezier`, click the keyframe to see its handles, then move them up or down.

### 7.6 Audio spectrum

With an `AudioAnalyzerNode` in the graph, eight bars show the level of each frequency band, right of **BPM**: from the deep bass to the air. Resting the mouse on a bar gives its value.

### 7.7 Recording (REC)

Two kinds of moves become keyframes: a **fader** of the Performance Mode, by mouse or MIDI, and an **input** moved in the Inspector.

1. Create the lane of the input and arm it (**R**).
2. Press **REC** while playing.
3. Move the fader or the input.
4. Press **REC** again. **Ctrl+Z** removes the take in one go.

With **OVR**, the take is added to what the lane holds. With **RPL**, it replaces it, from your first move to the stop.

**REC** also keeps everything you play (keys, pads, faders, MIDI, gamepad) in a dated file of `Documents\BBFx\recordings`: one take, one file. **Takes** plays it again (chapter 24).

---

## 8. The Scene Hierarchy

Shows the tree of scene objects (types `SceneObjectNode`, `LightNode`, `ParticleNode`, `CameraNode`, `SkyboxNode`, `FogNode`, `PostProcessNode`). Title: **Scene Hierarchy**. Shortcut: **F8**.

### 8.1 Display

Each object has a line with, from left to right:

| Sign | Meaning |
|---|---|
| **O** / **o** | Visible, hidden. A click changes it |
| **#** / **.** | Locked, free. A locked object can no longer be selected in the 3D view |
| **Letter and name** | A click selects the node everywhere |

`[M]` 3D object, `[T]` text, `[L]` lamp, `[E]` surroundings, `[P]` particles, `[C]` camera, `[S]` sky, `[F]` fog, `[X]` image effect.

### 8.2 Reparenting via drag-and-drop

- **Drop an object on another**: it follows it in its moves, its rotations and its size. It does not move on screen.
- **Drop it in the empty part of the panel**: it is free again, and stays where it is.

Only 3D objects can be attached. An object that is carried can carry others: the list shows every level. The setting **Parent** of the Inspector does the same thing, and **Ctrl+Z** undoes it.

### 8.3 Context menu (right-click on item)

| Entry | Action |
|---|---|
| **Focus** | Frames the object in the 3D view (key **F**) |
| **Hide** / **Show** | Hides or shows it |
| **Lock** / **Unlock** | Locks or frees it |
| **Delete** | Deletes the node |

When the scene holds no object, the panel says *"No scene objects"*.

---

## 9. The Preset Browser

Panel to browse effects, scenes and presets. Title: **Presets**. Shortcut: **F6**.

### 9.1 The list

**Search presets...** filters by name, tag and description. Resting the mouse on a line shows its preview.

| Group | Content |
|---|---|
| **Effects** | The 83 effects, by family |
| **Scenes** | The 20 delivered scenes, and yours |
| **My Presets** | Those you saved (`Documents\BBFx\presets`) |
| **Plugins** | Those of the active plugins |
| **Classics** | The presets from before version 3.6.0 |

| Action | Effect |
|---|---|
| **Double-click**, or drag to the Node Editor or the Viewport | Adds it to the scene |
| **Right-click** | *Add to Scene*, *Add to Wheel* / *Remove from Wheel* |

Each effect comes with a **ControlsNode** that holds its few big settings, already wired to the music. The full list is in [Appendix C](#appendix-c--preset-catalog).

Models, pictures, materials and shaders are in the **Asset Browser** (chapter 9bis); turning nodes on and off, in the **Effect Rack** (section 10.3).

---

## 9bis. The Asset Browser (v3.5.1)

Dedicated panel for browsing, searching and dragging every kind of asset registered in the Studio. Title: **Asset Browser**. Shortcut: **Ctrl+Shift+A**. Available from the **View** menu and from the *Open Asset Browser* entry of the Node Editor context menu.

### 9bis.1 Layout

- **Left** — the categories, the tags, then **Heritage Pack** when files of the 2006 pack are present in the program
- **Right** — the search, **List** or **Grid**, **Refresh**, and the items

### 9bis.2 Categories

| Category | What it shows |
|---|---|
| **All** | Every category together |
| **Meshes** | 3D models, including those built by a node |
| **Textures** | Pictures |
| **Materials** | Materials: `Matter/...` are the physical ones |
| **Shaders** | Shaders to put on an object |
| **Particles** | Particle systems |
| **Effects** | Image effects |
| **Videos** | Your videos and those of the pack |
| **Presets** | Delivered, yours, and those of the plugins |
| **Templates** | Starting projects |

### 9bis.3 Search and tags

- **Search assets...** looks in the names, the descriptions and the tags, without regard to capitals.
- **Tags** (`geometry`, `audio`, `beat`, `organic`, `glitch`…) keeps only the items that bear every tag you choose. **Clear Tags** removes them all.
- Category, tags and search add up.

### 9bis.4 Grid view (default)

Tiles in columns that follow the width of the panel. Pictures show themselves; the other items show the name of their kind on a color of its own.

### 9bis.5 List view

**List** shows one item per line: kind, name and description. **Grid** brings the tiles back.

### 9bis.6 Tooltip

Resting the mouse on an item shows its name, its kind, its description and its tags. A model adds its number of points and triangles, a preset its number of nodes.

### 9bis.7 Favorites

**Right-click** an item: **Add to Scene**, **Add to Favorites** or **Remove from Favorites**, and **Edit Material** for a material. Favorites come first in the list and are kept from one launch to the next.

### 9bis.8 Drag and drop

| Item | In the 3D view | In the Node Editor |
|---|---|---|
| **Mesh** | Creates the object at that place | Creates its `SceneObjectNode` |
| **Texture**, **Material**, **Shader**, **Video** | Goes on the object under the mouse | Creates its node, linked to the object under the mouse or to the selected one |
| **Particle** | Creates a `ParticleNode` | The same |
| **Effect** | Creates a `PostProcessNode` | The same. The **Compositor Stack** takes it too |
| **Preset** | Adds it to the scene | The same |
| **Template** | — | Opens it, after asking about unsaved work |

### 9bis.9 Double-click actions

A double-click adds the item to the scene. A picture, a material, a shader or a video goes on the selected object. When the **Material Editor** is open, a double-click on a material opens it there instead.

### 9bis.10 Default layout

At the first launch, the Asset Browser is a tab beside the Timeline. Your own layout is kept from one launch to the next.

---

## 10. Set Editor & Performance Mode

Two distinct but complementary tools for preparing and running a live set.

### 10.1 Set Editor

Builds a VJ set: a list of segments played one after the other. Title: **Set Editor**.

Header, *"VJ Set List"* (grey) and four buttons:

| Button | Action |
|---|---|
| **+ Add Segment** | Adds a segment named *Segment N* |
| **Play Set** | Starts at the segment shown in yellow; becomes **Stop** while playing. If the set opens projects, it first asks whether to save the one in place. What you change while the set plays is not saved |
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
| **Delete** button | — | Removes the segment, at once. **Ctrl+Z** does not bring it back |

The **transition** of a segment says how the next one comes in:

| Transition | Effect |
|---|---|
| `cut` | Immediate |
| `crossfade` | The last picture of the segment fades into the next one |
| `fade_in` | The next one comes up from black |
| `fade_out` | The segment goes to black during its last beats |

After the last segment the set stops and its scene stays on screen. When that segment ends with `fade_out`, the picture stays black until **Stop**.

**Reorder**: drag a segment up or down.

At the bottom, **<< Prev** and **Next >>**: while playing, they go to the neighbouring segment with the transition; when stopped, they choose the first segment to play.

The set follows the tempo and waits while playback is paused. **PANIC** ends a running transition at once without stopping the set. The set stays in place from one project to the next and from one launch to the next; **Save As...** keeps a copy.

### 10.2 Performance Mode (F5)

**F5** replaces the working interface with one made for playing live: the picture, pads, faders and a crossfader. **F5** or **Escape** leaves it.

```
┌──────────────────────────────┬────────────────┐
│ Preset Wheel                 │ Pads           │
│                              │ (16 per page)  │
│          3D view             │ ─────────────  │
│                              │ Faders (8)     │
│                              │ ─────────────  │
│ Levels   Tempo   [ PANIC ]   │ Crossfader     │
└──────────────────────────────┴────────────────┘
```

#### 10.2.1 Trigger Grid (top-right)

A pad starts an action; a second press takes it back. **1** to **9** play pads 1 to 9, the row of letters below (**Q W E R T**, or **A Z E R T** on a French keyboard) pads 10 to 14. **Tab** goes to the next page; **+** adds one, empty.

At first the 16 pads are chords: Intro, Verse, Chorus… A new chord lights up but changes nothing. Give it a state: **right-click → Capture Current as Snapshot**.

**Right-click a pad**:

| Entry | Effect |
|---|---|
| **Enable Node ▶**, **Disable Node ▶** | Turns a node on or off |
| **Toggle Compositor ▶** | Turns an image effect on or off |
| **Set Param ▶** | Gives a value to an input: choose it, write the value, **Assign** |
| **Chord ▶** | Makes the pad a chord: from the list, or a new name then **Enter** |
| **Load Preset ▶** | Adds a preset, and gives its main settings to the free faders |
| **Go to Scene ▶** | Brings in a scene of the project, with its transition |
| **Go to Section ▶** | Jumps to a section of the score, at the end of the bar |
| **Lights ▶** | Calls a look back, or plays **Blackout**, **Freeze** or **Flash** (28.5) |
| **Edit Macro ▶** | Chains several actions (10.2.8) |
| **Capture Current as Snapshot** / **Clear Snapshot** | Keeps every value of the graph, or forgets it. Chord pads only |
| **Capture Scene** / **Clear Scene** | Keeps the warp, the edges and the camera of each projection zone. Chord pads only |
| **MIDI Learn** / **Cancel MIDI Learn** / **Clear MIDI** | Links the pad to a button of the controller |
| **Hue** | Color of the pad |
| **Momentary** | The action lasts as long as you hold the pad |
| **Clear** | Empties the pad |

When the project has scenes, the list above the pads says when they come in: **now**, **on the beat**, **on the bar** or **every 4 bars**.

#### 10.2.2 Faders (middle-right)

**8 vertical faders**. **Left** and **Right** choose one, **Up** and **Down** move it.

- **Right-click**: **Quick Assign ▶**, or the list of nodes and inputs; **Clear** frees the fader.
- **M** below the fader, or the key **M** with the mouse on it: links it to a MIDI control.
- **Auto-assign** gives the main settings of the nodes to the free faders, four per click.

When a scene is on screen, its eight commands (section 21.1) take the free faders by themselves and give them back to the next scene.

#### 10.2.3 Crossfader

It goes from a state **A** to a state **B**.

1. Tick the box.
2. **Right-click A**: **Capture Current**, or **Presets ▶**.
3. Change the scene, then do the same on **B**.
4. Drag the cursor, or click **Auto** to go across in four beats.

#### 10.2.4 Preset Wheel (top-left of the viewport)

It shows the presets added in the Preset Browser with **right-click → Add to Wheel**. The mouse wheel chooses one, a click plays it: each click adds a copy, and **Ctrl+Z** takes the last one back. The wheel and the crossfader are kept in the project.

#### 10.2.5 VU Meters and BPM overlay (bottom)

- Five bars show the level of the sound, from the bass (**Sub**) to the treble (**Air**). **No Audio** shows when the graph holds no `AudioAnalyzerNode`.
- The tempo is beside them. The frame of the view pulses on each beat.

#### 10.2.6 PANIC button (bottom center of viewport)

**PANIC** puts the scene back as it was before your moves: pads, faders, crossfader and presets played by the wheel. **PANIC ALL** (**Ctrl+Shift+1**) also resets the outputs and puts the lamps in blackout. **Ctrl+Z** undoes both.

#### 10.2.7 MIDI in Performance Mode

A control linked to a fader or a pad answers only in Performance Mode. A fader is taken over smoothly as soon as its control moves. **REC** records the moves of the faders that have an armed lane (section 7.7).

#### 10.2.8 Macros

A macro is a list of actions, played in order. **Right-click** an empty pad, **Edit Macro ▶**, then **+ Add Action** for each line:

| Action | Effect |
|---|---|
| `scene:nave` | Shows a scene |
| `section:Final` | Goes to a section, at the end of the bar |
| `chord:Chorus` | Turns a chord on, or off when it is on |
| `enable:fire`, `disable:fire` | Turns the node `fire` on or off |
| `preset:galaxy` | Adds a preset |
| `set_param:cube.scale.x=2` | Gives a value |
| `reset:cube.position.y` | Puts back the value from before your moves |
| `compositor:Bloom` | Turns the image effect of the node `Bloom` on or off |
| `look:Chorus`, `look:Chorus@8` | Calls a look of the light desk, in the usual fade time or in eight beats |
| `blackout`, `freeze`, `flash:2`, `master:0.8` | Gestures of the light desk (28.5). `blackout:on` and `blackout:off` say which one |
| `wait:4` | Waits four beats. Playback must be running |

A single macro runs at a time.

### 10.3 Effect Rack (v3.5.1)

**Connect → Effect Rack** (**F9**) lists the nodes and turns each of them on or off, by mouse, MIDI, gamepad or keyboard. Its links work even when the panel is closed.

#### 10.3.1 Per-row controls

| Control | Effect |
|---|---|
| **Dot** | Green when the node is on, red when it is off |
| **Checkbox** | Turns the node on or off. **Ctrl+Z** undoes it |
| **Name** and type | The node |
| **M** | Then press a button or a pad of the MIDI controller |
| **G** | Then press a button of the gamepad. Sticks and triggers do not suit |
| **K** | Then press a key. Avoid Space, F1 to F9, F11, + and -: they keep their role. Another key loses its own |

A press turns the node on, the next one turns it off. Once linked, the letter becomes **...**: resting the mouse on it names the control, a click learns another one.

#### 10.3.2 Persistence

The links to keys, buttons and MIDI controls are saved in the project.

#### 10.3.3 Live performance use

The links work whether the panel is open or closed, in Performance Mode too: press the linked MIDI control, gamepad button or key from anywhere in the program. A key does nothing while you are typing text.

---

## 11. Audio & MIDI

The panels of this chapter are in the **Connect** menu, except the Learn Panel (**View**). The sound goes through **nodes** of the graph; its level shows in the Timeline and in Performance Mode.

### 11.1 Audio — flow and control

To play a track and follow it, use the **Music** panel (section 20.4): it is simpler and more exact. The nodes below listen to a microphone or a mixer, band by band.

| Node | Role |
|---|---|
| **AudioCaptureNode** | Listens to the default audio input of Windows, or to the track of the project (**Listen to**) |
| **AudioAnalyzerNode** | Splits the sound into eight bands, with its level (`rms`) and its peak |
| **BeatDetectorNode** | Finds the tempo of the sound and gives it to the whole program |
| **BandSplitNode** | Sums the bands up in three: bass, mids, treble |
| **BeatTriggerNode** | Gives a pulse on every beat of the tempo, without listening |

1. In the **Node Editor** (**F7**), create an **AudioAnalyzerNode**. The capture is created and linked by itself.
2. Link a band to what must move, through a **MapperNode** (tutorial 17.2).
3. The status bar shows `Sound input: ON`, and the **Timeline** shows the eight bands beside **BPM**.

While a **BeatDetectorNode** hears beats, it replaces the tempo you set: turn it off to keep yours. **Default BPM**, in the settings, is the tempo of a new project.

### 11.2 MIDI Activity (Connect → MIDI Activity)

Every MIDI message that comes in, as it comes: look here first when nothing happens.

- **Messages** and **Rate** count them; **Clear** empties the list.
- **Ch Filter** shows a single channel, 1 to 16; 0 shows them all. **Dev Filter** shows a single device; -1 shows them all.
- **Auto-scroll** follows the latest message.

Notes are green, controls (CC) blue, program changes yellow, the rest grey. The list keeps the last 200 messages. The clock is not listed: only **Rate** rises.

### 11.3 MIDI Mapping (Connect → MIDI Mapping)

The table of the MIDI bindings.

- **Learn Fader**, **Learn Trigger** — choose a number (1 to 8 for a fader, 1 to 16 for a pad), click, then move the control.
- While it waits, a magenta line says what for; **Cancel** or **Escape** gives up.
- For the input of a node, right-click it in the **Inspector** or in the **Node Editor**.

| Column | Contents |
|---|---|
| **Type** | `cc` or `note` |
| **CC/Note** | Its number |
| **Ch** | Its channel |
| **Target** | `Fader N`, `Trigger N`, `<node>.<input>`, or `<node> on/off` |
| **Min**, **Max** | Values at both ends of the control, for an input |
| **X** | Removes the binding |

**Clear All Bindings** removes them all; **Ctrl+Z** brings them back.

### 11.4 OSC Browser (Connect → OSC Browser)

The addresses received, as a tree. Unfold a branch and click an address: it is copied, ready to paste in **Address Filter** of an `OscInputNode`. **Clear** empties the tree.

BBFx listens as soon as the graph holds an `OscInputNode` (port 9000 at first). Some addresses then act without any link: `/bbfx/play`, `/bbfx/stop`, `/bbfx/scene "nave"`, `/bbfx/section "Final"`, `/bbfx/bpm 128`, `/bbfx/set/<node>/<input> 12`, `/bbfx/preset/load/<name>`, `/bbfx/node/enable/<node>` and `/bbfx/node/disable/<node>`. Those of the light desk start with `/bbfx/light/` (28.5).

### 11.5 MIDI Learn from the Node Editor

**Right-click the title of a node → MIDI Learn Port ▶** lists its inputs; `[CC#N]` marks those already linked. Click one, then move a control: the binding is made. Click it again to give up.

The same gesture works on an input of the **Inspector**, on a fader and on a pad of the Performance Mode. A control drives a single target: a new binding replaces the previous one.

### 11.6 Load / save mappings

Bindings are kept in the project. To use them elsewhere: **Connect → Save Mapping As...**, keeping the suggested folder, then **Connect → Load Mapping Preset ▶**. Loading a mapping replaces every binding of the table.

Three mappings are delivered: `apc_mini`, `launchpad` and `nanokontrol2`. Each links this controller to the faders and the pads.

---

### 11.7 Learn Panel (View → Learn Panel, Ctrl+Shift+L)

One table of every input of the graph, to link each of them to a MIDI control, a gamepad control or a key.

- **Learn**, on the line of the input, then move the control. **Clear** removes the link.
- **Scale**, **Offset**, **Invert**: the value of the control is multiplied, then shifted; inverted, it gives 1 minus the result. A knob, a trigger or a button gives 0 to 1, a stick -1 to 1.
- **Search ports...** and the boxes **Float**, **Int**, **Bool** and **Trigger** choose the lines shown. The 8 faders and the 16 pads of the Performance Mode are in the table too.
- **Auto-map all** goes through the lines shown, one control for each. **Cancel learn** or **Escape** stops.
- **Clear All** removes every link of this panel, after asking.

These links are separate from those of **MIDI Mapping**, and are saved in the project too.

---

## 12. Video

A video is played by a **TheoraClipNode** and shown on an object, an overlay or a mosaic. BBFx plays **Ogg Theora** (`.ogg`, `.ogv`); MP4, MOV and WebM files are converted once, on import, into `Documents\BBFx\videos`.

### 12.1 Inserting a video clip

1. Select an object, then drop the video file on the window. It is converted if needed, and appears on the object.
2. Or link it yourself: create a **TheoraClipNode** (category *Video*), choose the file with the **...** button of **Video file**, then link **material_ready** to the **material_source** input of the object.
3. To fill the screen, link it to the **material_source** input of a **FullscreenOverlayNode** instead.

Converting needs `ffmpeg` on this PC (`winget install ffmpeg`, then start BBFx again). Without it, only `.ogg` and `.ogv` files open.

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

### 12.7 A live camera

A **LiveCameraNode** (category *Video*) gives the picture of a camera of this PC. It links like a video: **texture_ready** to the **material_source** input of an object, a panel, a tunnel, a fluid...

**It never turns on by itself.** The first time a project wants a camera, BBFx asks, and a film plays in the meantime. The answer is kept for this project only. A project that comes from somewhere else asks first. During a show, a message replaces the window.

| The light at the top says | Meaning |
|---|---|
| **Camera on**, with a red dot | It films |
| **Camera off** | A film plays in its place |
| **No camera answers** | You said yes, but no camera works: check that it is plugged in, and that no other program uses it |

One click on it turns the camera on or off, even during a show. BBFx records nothing of what the camera films, and sends it nowhere by itself. During an export, the film takes the place of the camera. If the camera is unplugged, its last picture stays; plug it in again and it starts again by itself.

**mirror**, **zoom**, **x**, **y**, **rotation**, **light**, **contrast**, **colors** adjust the picture; **freeze** holds it; **delay** shows the past, up to two seconds.

**Cutting a person out.** Link the camera to a **SilhouetteNode**. Leave the picture, raise **learn** to 1: after **wait** seconds, BBFx keeps the empty stage. Come back: only you remain. **show** gives the person, a full silhouette or an outline. The camera must not move and the light must stay the same. In front of a plain background, or for a film that is already cut out, use another **method**. The outputs give the gestures: **motion**, how much moves, **motion.x** and **motion.y**, where, and **presence**, the part of the picture the person covers.

---

## 13. Shader Gallery & Material Editor

Two separate panels for **procedural shaders** (animated GLSL effects) and **OGRE materials** (surface properties).

### 13.1 Shader Gallery

**View → Shader Gallery** shows eight animated shaders: **Plasma**, **Voronoi**, **Mandelbrot**, **Truchet**, **Flow Field**, **Tunnel**, **Reaction Diffusion** and **Sphere Trace**.

| Action | Effect |
|---|---|
| **Double-click** | Puts the shader on the selected object |
| **Drag** onto an object | Puts it on this object |

Every other shader is in the **Asset Browser**, category **Shaders**, with the same gestures.

### 13.2 Material Editor

**View → Material Editor** changes a delivered material, or a new one. Choose it in the list at the top, or by **right-click → Edit Material** in the Asset Browser. A preview shows the result, and the objects that wear the material follow at once.

A **physical** material (`Matter/...`) has three parts:

- **Surface** — its color and its look: metal, roughness, relief, varnish, glass, glow…
- **Pattern** — veins, plates or stripes, and their second color;
- **Pictures** — four at most: color, relief, shiny parts and glow.

A **classic** material has **Diffuse**, **Specular**, **Ambient**, **Emissive**, **Shininess** and **Alpha**. **Textures** shows its pictures, without changing them.

**New material** — type a **Name**, choose what it starts from (**Physical**, **Classic** or **Copy of this one**), then **Create**.

Materials you create or change are kept in the project. Another project finds the original ones.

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

- In the **Asset Browser**, category **Effects**, double-click an effect, or drag it onto the Compositor Stack, the 3D view or the Node Editor;
- or, in the **Preset Browser**, **Effects → Picture**: those are already linked to the music.

A new effect is applied after the others. There are 32; the setting **Effect** of its node changes it for another.

Three of them deserve a word:

- **MotionTrail**: what moves leaves a trail. **intensity** is the part of the picture that remains after a sixtieth of a second: 0.85 gives a short trail, 0.97 a long one.
- **DOF**: blurs what is not at the chosen distance. **focus** goes from the lens (0) to the horizon (1); 0.5 is 200 units away, where most scenes stand. **range** is the depth that stays sharp, **blur_amount** the size of the blur.
- **ASCII**: writes the picture with characters. **char_size** is their height in pixels.

### 14.3 Driving an effect

Each effect is a **PostProcessNode** of the graph. Its settings (for instance `threshold` and `intensity` for *Bloom*) are **inputs** of the node: link them to another node, animate them in the Timeline, give them to a fader or a MIDI knob. They change with the chosen effect; coming back to an effect brings its settings back.

The **enabled** input turns the effect on or off, and the **order** setting gives its rank.

Older projects holding a `CompositorNode` open and work the same way.

---

## 15. Console & Debugger

The Studio embeds a **Lua interpreter** accessible via the Console and a full **debug API** (`dbg.*`) runnable both from the console and from `.lua` scripts.

### 15.1 The Console

**View → Console** (**F2**).

| Gesture | Effect |
|---|---|
| **Enter** | Runs the line. To see a value, start with `return`: `return dbg.fps()` |
| **Tab** | Completes a command or, between quotes, the name of a node, a type or a preset. When several fit, lists them |
| **Up**, **Down** | Brings back the previous lines, from one launch to the next |
| **Escape** | Clears the line |
| **Multi-line** | Writes several lines: **Shift+Enter** or **Execute** runs them |
| **Copy All**, **Clear** | Copies or empties the text |

Commands show after `bbfx>`, results after `-->`, errors in red.

### 15.2 Built-in console commands

| Command | Description |
|---|---|
| `help()` | Basic commands |
| `graph()` | Nodes and links |
| `ports("nodeName")` | Inputs and outputs of a node |
| `set("node", "port", val)` | Gives a value to an input |

### 15.3 The `dbg.*` API

These commands drive the Studio from the console or from a Lua script. `dbg.help()` prints them in the terminal from which BBFx was started. The most useful ones are below; the 518 commands are described, in French, in [documentation/reference/dbg.md](documentation/reference/dbg.md).

A node created by a command appears between two images: wait a moment before reading it.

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
| `dbg.test()` | Internal test suite |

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

`dbg.panic_all()` — same as **Stage → PANIC ALL**: puts the scene back, resets the outputs, puts the lamps in blackout.

**UI tests:**

`dbg.run_ui_tests()` — launches the ImGui Test Engine automated suite.

### 15.4 Undo History

**View → Undo History** lists what was done, the latest at the top, up to 100 actions.

- **Click an action**: goes back just after it; what came later is undone.
- **Click a grey line**, at the very top: redoes everything up to it, included.
- **>>> Current <<<** marks where you are.

---

## 16. Project management

### 16.1 File format

A BBFx project uses the **`.bbfx-project`** extension. It is a JSON file serialising:

- The full graph (nodes + links + positions + parameters)
- Groups and comments
- The music, the score, the lanes, the keyframes and the chords
- The outputs, their correction and their zones
- The MIDI, gamepad and keyboard links
- The pads, the faders, the crossfader and the Preset Wheel of the Performance Mode

The file also says when the project was created (`created`), when it was last saved (`modified`), and which videos and shaders its nodes show (`media`).

A project from an earlier version opens normally; the first time you save it, the original is kept beside it as `.bak`. If something is missing (absent plugin, moved file), a report lists it and nothing is removed from the file.

### 16.2 New / Open / Save

| Action | Shortcut | Behaviour |
|---|---|---|
| **New** | Ctrl+N | New project |
| **Open...** | Ctrl+O | Chooses a `.bbfx-project` file |
| **Save** | Ctrl+S | Saves; a project never saved asks where |
| **Save As...** | — | Saves under another name, which becomes the one of the project |
| **Exit** | Ctrl+Q or Alt+F4 | Quits |

BBFx asks what to do with unsaved changes before it closes or changes project. A `*` in the title and in the status bar shows them. Moving the 3D view does not count: save to keep a framing.

### 16.3 Recent Projects

**File → Recent Projects ▶** keeps the ten latest ones, with their folder.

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

### 16.10 Lua code in a project

A project can hold Lua code, in its **LuaAnimationNode**s. This code can act on this PC like any program: a project received from someone else must not run it before you agree.

BBFx remembers the code that comes with it, the code you write and the code you allow. When a project holds other code, the window **Lua Code in This Project** lists it:

| Button | Effect |
|---|---|
| **Keep it off** | The project opens, these nodes stay stopped. The rest works |
| **Allow this code** | The nodes start. BBFx will not ask again for the same code |

Allow only what comes from someone you trust. Later, the Inspector of a stopped node shows its code and its own **Allow this code** button. In Performance Mode, a message replaces the window: a show is never interrupted.

---

## 17. Workflow tutorials

Five step-by-step tutorials covering the most common use cases. Each starts from an **empty project** (File → New).

### 17.1 Tutorial 1 — Rotate a 3D object on an animated curve

**Goal**: turn a cube once over 4 beats.

1. In the **Asset Browser**, category **Meshes**, double-click `cube_1m.mesh`. The cube arrives at the center of the scene.
2. Add a lamp: in the **Node Editor** (**F7**), **right-click → Scene → LightNode**. It arrives at the upper right, in front of the object, and lights the center of the scene.
3. Open the **Timeline** (**F4**) and click **+Lane**.
4. **Right-click the name** of the lane → **Assign Port ▶**, the cube, then `rotation.y`. A rotation counts in degrees.
5. **Double-click** the lane at the start of bar 1, then at the start of bar 2: two keyframes appear.
6. **Double-click** each of them for its exact values: beat 0 and value 0 for the first, beat 4 and value 360 for the second. **Value** is a slider: **Ctrl + click** types the number. Confirm with **OK**.
7. **Right-click** the first keyframe → **Interpolation ▶ → Smooth**: the turn starts and ends gently.
8. Click **[]** to go back to the start, then press **Space**. The cube turns once in four beats.
9. **File → Save** (**Ctrl+S**).

### 17.2 Tutorial 2 — Audio-reactive scene (sphere pulsing with the bass)

**Goal**: a sphere that grows with the kick drum heard by the microphone.

1. BBFx listens to the default audio input of Windows: check it in the sound settings.
2. Add `sphere.mesh` from the **Asset Browser**, and a lamp (tutorial 1, step 2).
3. In the **Node Editor**, create an **Audio → AudioAnalyzerNode**. The capture of the sound is created and linked by itself.
4. Create a **Math → MapperNode**: it turns the level of the sound into a size.
5. In its **Inspector**, set `in_max` to 0.4. Copy the value of `scale.x` of the sphere in `out_min`, and write twice as much in `out_max`.
6. **Link** `band_1` of the analyzer (the kick drum) to `in` of the `MapperNode`.
7. **Link** `out` of the `MapperNode` to `scale.x`, `scale.y` and `scale.z` of the sphere.
8. Play music: the sphere pulses. Too weak? Lower `in_max`.

### 17.3 Tutorial 3 — Apply a procedural shader, modulate via MIDI

**Goal**: cover a plane with *Plasma*, and drive its speed with a MIDI knob.

1. Add `bbfx_plane.mesh` from the **Asset Browser**, and select it.
2. Open **View → Shader Gallery** and double-click **Plasma**. A `ShaderFxNode` is created and linked.
3. Click this node in the **Node Editor**: the Inspector shows `scale`, `speed` and `complexity`.
4. Plug in the MIDI controller. **Connect → MIDI Activity** shows its messages.
5. In the Inspector, **right-click the slider of `speed` → MIDI Learn**, then turn a knob. The binding is made.
6. In **Connect → MIDI Mapping**, **Min** and **Max** are the values at both ends of the knob, for instance 0 and 2.5.
7. **Connect → Save Mapping As...** keeps the bindings for other projects.

### 17.4 Tutorial 4 — Video clip as texture on an object

**Goal**: a video that loops on a sphere.

1. Add `sphere.mesh` from the **Asset Browser**, and select it.
2. Drop your video file on the window. BBFx converts it if needed (section 12.1), creates a `TheoraClipNode` and links it to the sphere.
3. Select the sphere: **Picture on**, **Picture size** and **Picture repeat** place the picture, **Screen light** makes it shine.
4. Select the `TheoraClipNode`: `speed` sets the speed, `loop` at 1 starts it again at the end.
5. To follow the tempo, write a number of beats in **Length in beats**: the video lasts exactly that long.
6. To cut it on the drums, create a `MusicNode` (category *Audio*) and link `snare` to `jump`: the video jumps to the place of **Jump to** on each snare.

### 17.5 Tutorial 5 — Prepare a live performance (triggers, faders and set)

**Goal**: three presets on the wheel, a set of three projects, a macro and a MIDI fader.

**Preparation:**

1. Start from a template: **File → New from Template ▶ → techno**.
2. In the **Preset Browser**, open **Classics** and **right-click** `fire` → **Add to Wheel**. Do the same with `galaxy` and `tunnel_infinite`.
3. In the **Set Editor**, click **+ Add Segment** three times and name them *Intro*, *Drop* and *Outro*. For each, choose its project with **...**, its duration and its transition.
4. Give a macro to a pad, here from the console. This one turns the node `scene_drop` on, waits four beats, then turns `scene_intro` off (use the names of your own nodes):
   ```lua
   dbg.trigger_set_macro(0, 0, {"enable:scene_drop", "wait:4", "disable:scene_intro"})
   ```
   This is the first pad of the first page. In Performance Mode, **right-click the pad → Edit Macro ▶** does the same.
5. **Connect → MIDI Mapping**: choose a number, click **Learn Fader** and move a fader of the controller.

**During the show:**

1. **F5** opens the Performance Mode.
2. **1** to **9** and the row of letters below play the pads, **Tab** changes page.
3. The mouse wheel chooses a preset on the **Preset Wheel**, a click plays it.
4. **F5** or **Escape** comes back.

**Emergency:** **PANIC** puts the scene back as it was before your moves. **Ctrl+Shift+1** also resets the outputs and puts the lamps in blackout. **Ctrl+Z** undoes both.

---

## 18. Plugins & Community (v3.5)

### 18.1 Plugin Manager (Ctrl+Shift+X)

**Plugins → Manage...** lists the installed plugins. The checkbox turns each one on or off; the word before its name says its state:

| Word | State |
|---|---|
| **VALIDATED**, **DISABLED** | Off |
| **ENABLED** | On |
| **FAILED** | Stopped by an error. Rest the mouse on **[error]** to read it, and tick the box to try again |

- **Search** and **Sort** find a plugin in a long list.
- **...** — **Open folder**, **Homepage**, **Reload** after a change, **Uninstall...**, which deletes its folder after asking.
- **Enable all** and **Disable all**. The three delivered examples, off at first, are turned on one by one.
- **Needs:**, under a plugin, names those it needs. Turning it on turns them on too; turning one off stops those that need it.

A plugin that is on puts its presets under **Plugins** in the Preset Browser, and its nodes under **Community** in the Node Editor.

**Installing a plugin:**

- drop its `.zip` on the window;
- or **Community Browser** (section 18.2);
- or `bbfx-studio.exe --install path\to\plugin.zip`, without opening the window.

BBFx shows first what the plugin asks for (network, files, panels, MIDI…): nothing is installed before you accept. From the command line, no question is asked. An installed plugin stays off until you turn it on. To update one, uninstall the old version first.

A plugin of the online list is downloaded only from a secure address (`https`) and only when the list gives its SHA-256; the file is refused if it does not match.

What a plugin can reach:
- **without any permission**: calculations, shapes, pictures, video files, the tempo and its own node;
- **with a permission**: only what this permission names;
- **files**: its own folder, the contents of BBFx and `Documents\BBFx`. Never another file of the PC;
- **never**: the classes of the engine, the graph, or the code of a Lua node.

### 18.2 Community Browser

**Plugins → Community Browser...** (**Ctrl+Shift+C**) shows the plugins of the online list, in three columns:

1. **Search & Filters** — words, category, license, author, lowest rating, version of BBFx, **Featured only**;
2. the plugins, sorted by trend, installs, date, rating or name;
3. the chosen one: its permissions, its **README**, its details, **Homepage** and **Report**.

**Install** downloads it, compares its SHA-256, then shows what it asks for. A click on the name of an author shows all their plugins.

### 18.3 Plugin Authoring

**From the scene** — **File → Export Plugin ▶** writes the plugin for you:

- **Subgraph as Plugin...** — the selected nodes with their links, or the whole graph when nothing is selected;
- **Scene Preset Plugin...** — the whole scene;
- **Output Template Plugin...** — the layout of the outputs.

Give a name, an author, a description and a license, then **Generate**. The plugin is in the Plugin Manager, off. Turning it on puts back what it holds: selected nodes add up to the scene, while a scene or outputs **replace** those in place.

**From a model** — in the console, `dbg.plugin_new_wizard("my-name.trial", "node_fx")` creates a working plugin in `Documents\BBFx\plugins`. Models: `node_fx`, `node_generator`, `preset`, `shader`, `panel`, `output_template`.

**dependencies** (manifest): identifiers of the plugins this one needs, for instance `"dependencies": ["author.shapes"]`. They are started first; if one is not installed, the plugin does not start and says which one is missing.

**Reading again**: BBFx reads a plugin again by itself when one of its Lua files changes. After a change to a picture, a material or a shader, use **... → Reload**.

The full guide is [plugin-authoring-guide.md](plugin-authoring-guide.md).

### 18.4 Publishing to Community

1. Check the plugin: `bbfx-studio.exe --validate-plugin path\to\plugin`.
2. Put its folder in a `.zip` file: anyone can install it by dropping it on BBFx.
3. To have it in the online list, propose it to the community repository with a pull request: [community-plugins-repo/CONTRIBUTING.md](community-plugins-repo/CONTRIBUTING.md) gives the steps and the files to add.

### 18.5 Command Palette (Ctrl+Shift+P)

Type one or several words, choose with the arrows, confirm with **Enter**:

- a panel: `timeline`;
- a node or a preset to add: `light`, `perlin pulse`;
- a recent project, a template, a technical example: `mesh morph`;
- a command: `save`, `panic`;
- a plugin to turn on, to turn off or to remove.

### 18.6 Deep Links

A web page can ask BBFx to act:

| Address | Effect |
|---|---|
| `bbfx://install/author.plugin-name` | Shows the plugin in the Community Browser |
| `bbfx://enable/author.plugin-name` | Turns it on, after you agree |
| `bbfx://disable/author.plugin-name` | Turns it off |
| `bbfx://run/author.plugin-name/NodeName` | Turns it on, after you agree, and adds this node to the scene |

**File → Settings... → Open them with this BBFx** gives these links to this program. When BBFx is already open, it receives them.

### 18.7 Plugin Errors (Ctrl+Shift+E)

**Plugins → Errors** lists the errors of the plugins: a file that cannot be read, a line of code that fails, a function that the plugin has no right to use.

- **Severity** and **Plugin id filter** narrow the list.
- **Acknowledge all** marks them as read, **Clear** empties the list.
- **Re-enable** starts a stopped plugin again.

A node of a plugin that fails ten times in a row is paused; the rest of the show goes on. To start it again, set its `enabled` input to 0, then to 1.

---

## 19. Gamepad (v3.5)

### 19.1 Gamepad Panel

Plug the controller in, then **Connect → Gamepad...** (**Ctrl+Shift+G**). With several controllers, **Gamepad** chooses the one shown.

The panel shows every control live: sticks, triggers, buttons and, when the controller has them, the gyroscope and the touchpad. **Last control moved** gives the name of the last one touched.

| Button | Effect |
|---|---|
| **Rumble test**, **Trigger rumble test**, **Stop rumble** | Tries the vibrations |
| **Light bar (LED)**, then **Apply** | Color of the light |
| **LED cycle 3s** | Goes through the colors |
| **Calibrate gyro** | Lay the controller flat, click, and leave it for three seconds |
| **Reset rotation** | Puts the picture of the gyroscope back |
| **Mapping preset**, then **Apply preset** | Gives the controller one of the three delivered profiles (section 19.3) |

> These functions were tried with a simulated controller: vibrations, gyroscope and light have not been tried on a real one.

### 19.2 GamepadNode

It gives every control of the controller as an output, 33 in all: sticks from -1 to 1, triggers from 0 to 1, buttons 0 or 1, gyroscope, accelerometer, touchpad and battery. **Gamepad Index** chooses the controller: 1 for the second one.

Example, an object that turns with the left stick: link `leftStickX` to `in` of a `MapperNode`, then its `out` to `rotation.y` of the object. In the `MapperNode`, set `in_min` to -1, `out_min` to -180 and `out_max` to 180.

A `JoystickRouterNode` lets a stick through only while a button is held, or turns a button into a switch.

### 19.3 Gamepad Profiles

Each profile links a controller to the faders and the pads of the Performance Mode. It replaces the gamepad links made in the Learn Panel.

| Control | PS5 DualSense - VJ default | Xbox - DJ setup | Switch Pro - Performance |
|---|---|---|---|
| Left stick | faders 3 and 4 | faders 1 and 2 | faders 1 and 2 |
| Right stick | faders 5 and 6 | faders 3 and 4 | faders 3 and 4 |
| Triggers | faders 1 and 2 | faders 5 and 6 | pads 11 and 12 |
| Right buttons: down, right, left, up | pads 1 to 4 | pads 1 to 4 | pads 1 to 4 |
| Directional pad: up, right, down, left | pads 5 to 8 | — | pads 5 to 8 |
| Bumpers | — | pads 5 and 6 | pads 9 and 10 |

To write your own: [gamepad-mapping-guide.md](gamepad-mapping-guide.md).

### 19.4 Learn Mode

To link a control to any input: **View → Learn Panel** (**Ctrl+Shift+L**), **Learn** on its line, then move the control. A stick gives -1 to 1, a trigger 0 to 1: **Scale** multiplies it, **Offset** adds to it, **Invert** gives 1 minus the result. For a rotation, which counts in degrees, write 180 in **Scale**.

**Auto-map all** goes through the lines shown, one after the other: move one control for each. A control already given during this pass is ignored. **Escape** or **Cancel learn** stops.

To turn a node on or off with a button, use **G** in the **Effect Rack** (section 10.3).

---

## 20. The gallery, the shows and your music

### 20.1 The gallery

**File → Gallery...** (**Ctrl+Shift+H**). It opens at startup; untick **Open at startup** at the bottom to go straight to the workspace.

| Page | Content |
|---|---|
| **Shows** | Eleven complete shows, written to the beat of their own music |
| **Scenes** | Fifty worlds to play on any music |
| **Effects** | Eighty-three effects, by family, to drop into a project |
| **Technical examples** | Small projects that each explain one part of BBFx |
| **Your music** | A show written for your track |

A preview moves while the mouse is on it. In **Effects**, **Search** finds an effect by its name or its family.

| Button | Effect |
|---|---|
| **Play** | The show goes full screen. **Esc** comes back, **Space** pauses, **F5** shows the controls |
| **Try** | Same thing for an effect, on a small scene made for it |
| **How it's made** | Opens the real project of the show, with a guide that explains it part by part |
| **Open** | Opens the project |
| **Add to my project** | Adds the scene or the effect to the current project |

**Showcase** plays every show, one after the other, without end: a screen in a hall, a booth, a waiting room. **Left** and **Right** change show.

### 20.2 The eleven shows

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
| **Vertige** | A fall down a tunnel of films, stairs with no up and no down, a canyon, then the way out |
| **Encre** | A drop of ink on a white sheet becomes a face, posters, a cloud of points, then washes away |
| **Lumière** | One stage, hung in the dark. The light uncovers it a floor at a time, then leaves as it came: by a filament |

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

**Help → Guided Tour**: six steps, about five minutes. Choose a track, bring a scene in, wire the kick, put a video on an object, write two sections, make a video of it. **Show me** opens the panel of the step; the button beside it does the step for you.

---

## 21. The score, scenes and camera shots

### 21.1 Scenes

A **SceneNode** groups objects, lights, effects and a camera into a world of its own. Only the scenes on screen are computed: a sleeping scene costs nothing.

- In the Node Editor, a scene shows as a frame. A node dropped in the frame belongs to the scene.
- A 3D object belongs to one scene; numbers can travel between scenes.
- **Right-click the title of a selected node → Scene ▶ → Make a scene of the selection**; **Move to ▶** puts the nodes in another scene, **Take out of the scene** brings them out.
- **Right-click a scene frame**: **Show now**, **Show on the next bar**, **Select the scene and its nodes**, **Save as a scene file...** (in `Documents\BBFx\scenes`; it then appears in the Preset Browser), **Dissolve (keep its nodes)**.

**The eight commands.** Every delivered scene answers to the same settings, held by its **ControlsNode**: **Energy**, **Speed**, **Density**, **Color**, **Camera**, **Light**, **Deform** and **Surprise**. In Performance Mode, the eight faders drive them, whatever the scene.

**Transitions**: `cut`, `crossfade`, `fade_black`, `flash`, `wipe`, `zoom`, `glitch`, `mask`. Each scene has its own transition and its length in beats (`mask` uses a picture or the node linked to **mask_source**).

### 21.2 The score

The colored band at the top of the Timeline. It says what happens, bar after bar.

| Action | Effect |
|---|---|
| **+** | Adds a section after the last one |
| **Double-click** in an empty part | Adds a section of four bars there |
| **Drag** a section or its edge | Moves it or changes its length, on whole bars |
| **Double-click** a section | Goes there at the end of the bar |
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
| `path` | Follows the places you add with **Add this view** |

- **beats**: length of the shot. **ease**: how it starts and stops. **after**: what follows (`stay`, `again`, `back and forth`, `go on`).
- **blend**: beats to glide from the previous shot; 0 cuts.
- **lens** is the vertical angle of view, in degrees: a small angle brings closer, a wide one shows more. 45 at first. **lens_end** zooms.
- **punch** and **shake**: link them to a drum. Their **size** and **fall** set the strength and the length.
- **aperture** and **focus** blur what is far from the point looked at; **shutter** blurs what moves.
- **activate** launches the shot; the score does it for you.

In the Inspector: **Take this view** starts the shot where the view is, **End here** gives its arrival, **Play** tries it. For a `path`, **Add this view** adds a place and **Clear** forgets them all.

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
| **Finishing** | Smooth edges, grain, vignette, aberration, contact shade and its size |

**Moods**: Cold night, Dawn, Black gold, Neon, Cathedral, Steel, Ember, Deep sea, Old film, Black and white, Acid, Powder pink.

**Color table** reads a `.cube` file or a strip picture placed in the folders of the project. A **right-click** on a setting gives it back its first value. To animate the look, use the image effect **Look** of a `PostProcessNode`: a scene that has its own uses that one instead of the panel.

### 22.2 Surroundings

An **EnvironmentNode** lights the scene with a place: studio, burning sky, night city, desert, church… It also gives the reflections, the background (**background**, **background_blur**) and a floor (**floor**, **floor_mirror** for a mirror, **floor_gloss**, **floor_relief**).

Without an EnvironmentNode, a plain studio lights the physical materials, softly as soon as the scene has its own lights.

### 22.3 Physical materials

The materials named `Matter/...` (Asset Browser, *Materials*) are made of metal, stone, glass, lacquer, fabric… and take their light from the scene. The **Material Editor** (section 13.2) changes them: color, metal, roughness, relief, varnish, glow, a second color laid as a pattern, and one picture per map.

### 22.4 Lights

- A **LightNode** has an **angle**, a **softness**, a **reach**, shadows, a visible **beam** and a **pattern** cut in the light. Linked to **target**, it aims at an object.
- A **LightRigNode** is a set of 1 to 16 lamps in a line, a circle or a grid. **fan**, **sweep**, **spread** and **speed** move them; **chase** makes the light run from lamp to lamp.
- A **FogNode** makes beams visible in the whole scene.

For lamps that exist, with their channels, see [Stage lighting](#28-stage-lighting).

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
| **TunnelNode** | An endless tunnel around the view, lined with up to four pictures or films, cut into slabs, that bends, twists and divides |
| **WorldNode** | An endless place to travel through: arches, stairs, canyon, caves, towers, dunes. The way in the middle is always free |
| **FluidNode** | Ink, smoke, paint or oil that flow for real. It gives a picture, to link wherever a picture goes |
| **GraphicNode** | Flat shapes with sharp edges, alone or crossed two by two; a film printed in dots |
| **FacesNode** | One picture for each face of the object linked to it, or one picture over all of them |

**From one shape to another.** Swarms and particles have two shapes; **passage** goes from the first (0) to the second (1). Link it to a lane, a fader or an envelope.

**With the music.** Every one of these nodes has a **sound** input: at 1, each copy, letter or ribbon follows its own note of the spectrum, without any link. **burst** (swarms, text), **blow** (particles) and **hits** (shapes, deformations) are made for the drums.

**Dressing them.** **material** gives a material, **material_source** a picture or a video: a swarm then spreads the picture over its copies.

**Point clouds.** Set **shape** of a **GpuParticleNode** to `cloud` and choose a `.ply` file: a place scanned in 3D, or one of the two delivered ones. `linked picture` spreads the grains over a picture, a film, a camera or a fluid, and **relief** brings its light parts forward. **undo** takes the shape apart, by wind, burst or fall. The look `points` draws sharp dots that keep their size from near and far.

**Traveling.** **speed** of a tunnel or a world is counted in rings, or in cells, for each beat; below 0 it goes backwards. The outputs **ahead** of a **TunnelNode** give a place in front of the view: link a lamp or an object to it.

**Projecting on a volume.** Link the object to a **FacesNode**, then a picture to **face_1**, **face_2**... A face left empty keeps its material. **depth** opens a room behind each face. To work on your own volume, give your 3D file in **Mesh** of the object: each material of the file is a face.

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
| **Picture** | 720p, 1080p, 1440p, 4K, or any width and height; 25, 30, 50 or 60 images per second |
| **Where** | A dated name in `Documents\BBFx\exports` is suggested |

BBFx computes every image with an exact time step: the video is smooth and at the right speed on any PC. The bars before the chosen part are played first, without being written, so that trails and particles are already there. **Stop Export** ends it. An existing file is never replaced. Nothing goes to the lamps, nor out by MIDI or OSC, meanwhile.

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
3. On the others, choose it under **Or follow another PC:**, type the code and press **Follow**. If the list stays empty, type its address.

The other PCs follow the tempo, the position, the section, the scene, the chords, the light desk and **PANIC**. Only the leader drives the real lamps. The leader can also share some faders. Up to four PCs follow one leader.

A PC that has already paired joins without a code; **Forget them** cancels that. When the network drops, each PC goes on by itself, and joins again as soon as the network is back.

The picture is computed by each PC: no video travels, so any resolution works. The first time, Windows may ask to allow BBFx on private networks.

### 25.2 Commands from other PCs

**Let other PCs send commands (port 33195)** is off by default. It needs a password of eight characters or more (**Set the password**), which never travels in clear. Other PCs can then play and adjust the show, but cannot open files or start programs.

**Full access** removes that limit: whoever has the password can then read, change and delete files, and start programs, on this PC. Keep it for a network you control.

### 25.3 MIDI clock

In the Timeline, choose **MIDI clock** instead of **Own tempo**: tempo, start and stop come from a drum machine, a mixer or another program. BBFx shows *waiting* until it receives a clock.

---

## 26. Speed

**Connect → Performance Meter** lists what each node, image effect, drawing step and panel costs, in milliseconds, for the processor and for the graphics card. The heaviest comes first; **Freeze the order** keeps the list still.

At 60 images per second, a picture has 16.7 ms. When it takes longer:

1. In **Settings**, tick **Lower it when the graphics card falls behind**, or lower **Render scale**, or choose a smaller **Picture size** in the **Output Manager**.
2. Reduce **quality** on a `SculptNode`, **count** on a swarm or a particle node, and the shadows of the lights.
3. Close the panels you do not use, or go to **Performance Mode** (**F5**).

Models, materials, pictures and videos load in the background: what was on screen stays until the new one is ready.

---

## 27. The assistant

The assistant knows BBFx. It answers your questions, searches the library, builds and sets a scene with you, and finds why something does not work. It works in BBFx itself: you see the picture change.

### 27.1 Turning it on

The assistant is not inside BBFx: it goes through a program you already have, with your subscription.

1. Open **File → Settings...**, tab **Assistant**.
2. In **Who answers**, choose **Codex**, **Claude Code** or **Online service** (section 27.5).
3. Press **Check**. BBFx looks for the program, for its connection, then asks it one real question.
4. When everything is green, **Use the assistant** is ticked. Press **Save**.

If the program is not connected, open a terminal: `claude`, then `/login`; or `codex login`.

### 27.2 Talking to it

**Ctrl+I**, **View → Assistant**, or **Assistant** at the end of the menu bar. **Enter** sends, **Shift+Enter** starts a new line. It knows which project is open, which panel you look at and which nodes are selected: "this one" is the selected node.

A quiet line says what it does while it answers; click it for the detail. **Stop** interrupts. A question written while it answers waits for its turn.

**Conversations** keeps the earlier ones: they go on where they were, even after a restart. A right click renames, pins, saves as text or deletes one.

### 27.3 Going back, and agreeing

**Undo this answer** puts the project back as it was before the answer; so does **Ctrl+Z**. One answer is one step of the undo history.

What cannot be undone, or shows outside, asks first, on a card written by BBFx: opening a project, a template or a show; saving, exporting; opening, changing or closing an output; running Lua code, shown in full. In **Performance Mode**, everything that changes the picture asks too, unless you untick it in the settings. Without an answer, a card is refused after ten minutes.

It can never delete a file, install or remove a plugin, publish anything, open the remote access, or change its own settings.

### 27.4 What leaves your computer

What you write goes to the maker of the program that answers, with the names in your project, and a picture of the image when the assistant looks at it. Your files, videos, music and keys stay on your computer. Claude Code and Codex are started without their own tools: they cannot read your files, run a command or go on the Internet.

### 27.5 With an API key

**Online service** works with any service compatible with the OpenAI API, or with a model that runs on your computer. Fill in **Address**, **API key** and **Model**, then **Check**. With a key, the service bills each answer.

| Service | Address |
|---|---|
| OpenAI | `https://api.openai.com/v1` |
| OpenRouter | `https://openrouter.ai/api/v1` |
| LM Studio, on this PC | `http://localhost:1234/v1` |
| Ollama, on this PC | `http://localhost:11434/v1` |

The model must be able to use tools. The key is encrypted by the system and never shown.

### 27.6 From another AI program

**Let the AI programs of this PC use BBFx**, in the same tab, gives the same 52 tools to a program that speaks MCP, with the same cards. **Copy the MCP configuration** copies what it needs. No other computer can enter. **Stage → Network** shows what these programs asked for.

---

## 28. Stage lighting

BBFx lights a stage in the picture: moving heads, washes, LED panels, tubes, bars, blinders and the trusses that hold them, with their beams in the haze. The same lamps can drive the real ones, by **Art-Net** or **sACN**, and a real lighting desk can drive those of the picture.

Three words come back everywhere:

| Word | Meaning |
|---|---|
| **Universe** | 512 channels on one DMX cable. A channel holds a value from 0 to 255 |
| **Address** | The first channel of a lamp. `1.33` is channel 33 of universe 1 |
| **Box** | The device that takes the network and gives DMX cables. Some lamps take the network themselves |

> What BBFx sends was checked on the network of one computer, with a stand-in for the box. It has not been tried on a real lamp yet. Try it calmly, well before the show, with one lamp first.

### 28.1 A first rig

1. **File → New from Template ▶ Small Concert**: a club stage with fourteen lamps and three looks.
2. Open **Connect → Lights** (**Ctrl+Shift+D**).
3. Click **Verse**, **Chorus**, **Bridge**: the light goes from one to the next in a few beats.
4. Press **Blackout**, then again.

To start from nothing: in a new project, **Add lamps**, choose a model, **How many**, a **Layout**, then **Add 6 lamps**. They take their place in the scene, already lit.

Beams need the picture in **High dynamic range** (section 22.1), as in every new project. A **FogNode** makes the haze thicker; the **Beam** of the lamps says how much they show in it.

### 28.2 Fixtures

A `FixtureNode` holds one to 128 identical lamps. Its settings are in the Inspector; those the model does not have are hidden.

| Setting | Effect |
|---|---|
| **Fixture**, **Mode** | The model, and its channel mode: the same one as on the menu of the real lamp |
| **Lamps**, **Layout** | How many, and how they stand: `line`, `circle`, `grid`, `arch`, `column`, `fan` or `wall` |
| **Spacing**, **Row spacing** | In meters. At 0 the lamps touch. In the scene, one meter is 20 units |
| **Facing**, **On end** | Where the lamps look when they do not move; bars and tubes upright |
| **Lamp order** | From which side a pattern or a figure starts |
| **Dimmer**, **Color**, **Strobe** | The light |
| **Pan**, **Tilt**, **Fan**, **Twist per lamp** | Where the beams go. **Fan** opens them from the middle; **Twist per lamp** turns each lamp a little more than the one before |
| **Figure**, **Figure size**, **Speed**, **Offset per lamp** | A movement: `sweep`, `circle`, `eight`, `wave`, `random`. The speed counts in turns per beat |
| **Zoom**, **Focus**, **Gobo**, **Prism**, **Frost** | The shape of the beam |
| **Beam** | How much the beam shows in the haze |
| **Afterglow** | Seconds that a filament takes to die out |
| **Shadows** | What stands in the beam cuts it |
| **Source** | `show`: BBFx decides. `network`: a lighting desk does (28.9) |

Link an object to **target**: every lamp aims at it, and follows it.

A scene holds 500 lamps at most; those beyond stay dark. Those placed outside any scene count in each of them.

### 28.3 Trusses

A `TrussNode` draws what holds the lamps: `bridge`, `arch`, `circle`, `mast`, `grid` or `frame`, in aluminium or black. Its lengths are in meters. It carries nothing by itself: give the lamps the same position, a little lower.

### 28.4 Patterns

A pattern paints light on the lamps, point by point. Create a `LightPatternNode` and link its `light` output to the `light` input of the lamps.

| Kind | Patterns |
|---|---|
| Runs | `run`, `wave`, `bounce`, `lighthouse`, `fill`, `river`, `drops` |
| Listens | `spectrum`, `meter` |
| Fills | `clouds`, `fire`, `sparkle`, `checks`, `discs`, `bars` |
| Says | `morse` (in **Words**), `drawing` (an eye, a heart, a star…) |

- **Driven by** chooses what moves it: `time`, `sound`, `hit` (kick, snare or hat), `notes` or `section`.
- **Speed** counts in turns per beat: the pattern stays in time when the tempo changes.
- **Grain** plays by point, by lamp, by row or by column. Seen from far away, a pattern drawn point by point melts into one light: choose the whole lamp, or wide stripes.
- **Blend** says how it covers what is below: `multiply`, `replace`, `add`, `brightest`, `darkest` or `cut`.

Several patterns can go to the same lamps: they pile up in the order of their links.

Two more nodes link the same way:

- A `PictureLightsNode` plays a picture on the lamps: a video, a text, a fluid, a camera, or the scene itself.
- A `LightGroupNode` holds several groups of lamps in one hand: one **Dimmer**, one **Color**, one **Flash**.

In Lua:

```lua
dbg.create("FixtureNode", "beams")
dbg.set_param("beams", "profile", "bbfx/beam-head")
dbg.set_param("beams", "count", "8")
dbg.set("beams", "tilt", 30)
dbg.create("LightPatternNode", "run")
dbg.set_param("run", "pattern", "wave")
dbg.link("run", "light", "beams", "light")
```

### 28.5 The desk

The desk is at the top of the **Lights** panel, and in **Performance Mode** as soon as the project has a lamp. **Master**, **Blackout**, **Flash** and the looks act on the picture and on the real lamps alike; **Freeze**, on the real lamps only.

| Control | Effect |
|---|---|
| **Master** | Every lamp at once. Right-click: back to full |
| **Blackout** (**Ctrl+Shift+B**, everywhere) | Every light off. The motors stay where they are. A few modes have no channel that turns the lamp off: the Inspector says so. It is not an emergency stop: cut the power of a lamp before you work on it |
| **Freeze** | The real lamps hold what they do now, while the picture goes on |
| **Flash** | Every lamp as full as **Master** allows, while the button is held |
| **Flash limit** | How many times per second the whole light may flash, on the real lamps: 4 at first |

> Fast flashes can trigger epileptic seizures, even in people who never had one. Above four per second, warn the public at the entrance and on the posters. The limit works on the whole light sent to the lamps. In the picture, it holds only the **Strobe** of the lamps: a blinking dimmer, a video or an effect still flashes freely on a screen or a projector. It does not see two groups that take turns, nor the programs inside a lamp, nor what another desk sends.

A **look** is what every lamp does at one moment.

1. Set the lamps, then **Keep this look** and give it a name.
2. Click its picture to call it back. **Fade time** says how many beats it takes.
3. Right-click it to keep the present light in its place, to **Put it on a free pad**, to choose the **Way of its fade** (from left to right, from the center outwards…), to rename it or to delete it.

A look keeps the settings of the lamps and of their patterns. It leaves alone what a link drives, and the rig itself: models, number, places and addresses.

The same gestures exist elsewhere:

| From | How |
|---|---|
| A pad | Right-click it, **Lights ▶**. **All on pads**, beside **Keep this look**, gives one to every look that has none |
| The score | Right-click a section: under **Lights**, write the bar, then choose a look, the blackout or the freeze in **Add at this bar** |
| A macro (10.2.8) | `look:Chorus`, `look:Chorus@8` (in eight beats), `blackout`, `freeze`, `flash:2`, `master:0.8` |
| OSC (11.4) | `/bbfx/light/master 0.8`, `/bbfx/light/blackout`, `/bbfx/light/freeze`, `/bbfx/light/flash`, `/bbfx/light/look "Chorus"`. Without a value, the state changes; with 1 or 0, it is set |
| Lua | `bbfx.light("look:Chorus@8")` |
| A take (24.1) | It records the gestures of the desk with the others |

**PANIC** does not touch the lamps. **PANIC ALL** puts them in blackout; **Ctrl+Z** undoes it.

### 28.6 Addresses

**Rig** lists the groups of lamps with their model, mode, universe, channel and addresses. Above it: the number of lamps and universes, their power and their weight.

- An empty **Channel** shows `auto`: the lamps follow those before, in the alphabetical order of their names. A lamp is never cut between two universes.
- Write a channel, and the group stays there. Two groups of the same scene on the same channels are shown in red.
- Two scenes may use the same channels: they drive the same real lamps, one after the other.

Once the real lamps are set, open **Number them ▶ Keep the addresses as they are now**: adding a lamp no longer moves the others. **In a row, from universe 1** numbers everything again, and **Automatic: each one after the others** goes back to the start.

**Patch sheet** writes a table with one line per lamp, to print or to open in a spreadsheet.

**Locate** lights one group in white, on the picture and for real. **One by one** goes from lamp to lamp and tells the address of each. A LED panel located alone keeps its first row and its first column full: their corner is its first LED, so you see which way it hangs. **Master** and **Blackout** still win. Press **Done** when you have finished.

**DMX map** shows the 512 channels of a universe, as BBFx sends them or as they arrive. Point at a square to read its lamp, its role and its value.

### 28.7 Boxes

**Boxes** says where each universe goes. This PC keeps the list. The project carries only the name of each universe, its protocol and its number on the box, never the network address.

1. Link the PC and the box by cable, with addresses of the same range: `192.168.1.10` and `192.168.1.20`, for instance.
2. **Look for boxes** asks the network. **Use it** adds the box you choose. If yours does not answer, **Add a box** and write the address shown on its screen.
3. Check **Universe** (in the project) and **Box universe** (on the box).

| Column | Meaning |
|---|---|
| **Protocol** | **Art-Net**, or **sACN** (E1.31) |
| **Address** | The address of one box; an address that reaches the whole network is refused. Empty in sACN: every box that wants this universe listens, on every network card of the PC |
| **Box universe** | **Art-Net counts from 0, sACN from 1.** Universe 1 of the project usually goes to Art-Net universe 0. When a box shows Net, Subnet and Universe, write Net × 256 + Subnet × 16 + Universe |
| **Priority** | sACN only. When two desks drive the same lamps, the highest wins; 100 is usual |
| **Together** | Every universe of the box changes at the same instant. Leave it off if the lamps freeze |
| **State** | How many times per second BBFx sends: up to 40 while the light changes, one or two when it does not. This shows what leaves the PC, not what the box receives. **other network**: the PC and the box have addresses that do not start alike. **twice**: two lines go to the same place |

Two boxes can play the same universe: add one line for each, with the same **Universe**. **Add several universes** fills the list for a box that plays many.

### 28.8 Sending to the real lamps

**Nothing goes to a real lamp until you say so.**

1. Check that nobody stands near a moving head, looks into a beam or works on the cables.
2. Press **Send to the lamps**. The first time, BBFx asks, with the list of universes and addresses.
3. **Lamps on** shows at the end of the menu bar as long as BBFx sends. A click there opens the desk.
4. **Stop sending** turns the lamps dark, then sends nothing more.

Your yes is kept for this project, on this PC. When the project opens again, BBFx still waits for your click; if the file was changed elsewhere, it asks again. Sending stops by itself when you change project or close BBFx.

- Nothing goes to the lamps while a video is being exported, not even darkness: the box keeps the last light, or turns it off, as its own menu says. The same goes for a cable that comes out.
- When several PCs share a show (chapter 25), the one that leads drives the lamps.
- The assistant cannot press this button, choose a box, nor raise the flash limit.

If a lamp stays dark, read the sentence beside **Send to the lamps**: it says what holds the light back. Then look at these in order: **Blackout** and **Master**; the channel mode and the address, on the menu of the lamp; **Box universe**; the network address of the box; then its cable.

A dimmer at half does not always send 128. For most lamps BBFx sends about 55, so that half looks like half to the eye. If the menu of the lamp offers a dimmer curve, choose the linear one.

Two nodes send other values: a `DmxOutputNode` puts a link on a channel (a haze machine, a motor), and an `ArtnetVideoMapperNode` turns a picture into LED pixels. Both use the universes of the project, and wait for the same yes.

### 28.9 Receiving a lighting desk

In **Boxes**, tick **Listen to what arrives**. Each source shows its name, its address and its universe; a click shows its channels in the **DMX map**. Windows may ask to open the network.

- **To see the light of a desk in BBFx**, right-click the group in **Rig**, then **Follow the lighting desk**: this sets **Source** to `network`. The lamps follow the channels of their addresses. The line of their universe in **Boxes** says which universe of the network they listen to; without a line, universe 1 of the project listens to Art-Net universe 0 and to sACN universe 1. Give these lamps a universe of their own: BBFx then sends nothing on it. On a shared one, both would send, and the motors would hesitate.
- **When the desk falls silent**, the lamps of the picture go dark where they are: after 2.5 seconds in sACN, 10 in Art-Net. When two desks play the same universe, the highest priority wins in sACN; otherwise the highest value wins, channel by channel.
- **To drive anything else**, use a `DmxInputNode`: protocol, universe, first channel, and one output from 0 to 1 per channel. **When the source is lost** chooses between keeping the last values and going back to zero.
- **When another program of the same PC** already listens to Art-Net, the panel tells you to send to `127.0.0.2` instead of `127.0.0.1` (Windows).

**Record** keeps everything that arrives in `Documents\BBFx\recordings`. **Play it here** puts the recording in the scene, as a `DmxTapeNode`: the lamps set to `network` play the show again without the desk, and it goes into an exported video.

### 28.10 ELIDY and PIXELIDY panels

This version is a tribute to EREIMUL ("light" in French, read backwards), a maker from Rennes, and to its ELIDY and PIXELIDY panels. BBFx is not one of its products; its models of these panels follow the published documents.

On these panels, each LED is a very narrow warm white spotlight: the drawing does not stay on the surface, it goes on through the haze. This is what BBFx shows.

| Model | Points | Modes |
|---|---|---|
| **ELIDY S** | 5 × 5 | **Pixel Engine**: one channel per LED. **Animation Maker**: 8, 4 or 2 channels |
| **ELIDY Big**, **ELIDY Wall** | 15 × 15 | **Pixel Engine**: 225 channels. **Animation Maker**: 14, 4 or 2 channels. Both linked |
| **ELIDY Strip 5**, **ELIDY Strip 15** | 5 or 15 in a row | **Pixel Engine**. **Animation Maker**: 6 or 2 channels |
| **PIXELIDY S** | — | **Pixelidy Drive**, 16 or 8 bits |

In **Pixel Engine** mode, a power supply takes 225 channels, so a universe holds two of them: at 1 and at 226.

To play the template **ELIDY Wall** on two real panels:

1. On each power supply, choose the patch mode `1x Big/Wall`, set **Pixel Engine** to 225 channels and **Animation Maker** to off. If both ran, the highest value would win, and the animation would show through.
2. In `Setup > Curve`, choose V1.x or V2.x, not off: BBFx counts on this curve.
3. Give the address 1 to the panel on the left, seen from the audience, and 226 to the one on the right, both on Art-Net universe 0.
4. Give this PC an address of the same network. A power supply set to `Auto` is in 2.x.x.x or 10.x.x.x, with the mask 255.0.0.0: 2.0.0.1, for instance.
5. In **Boxes**, add one line for each power supply: **Universe** 1, **Box universe** 0, and its own address.
6. Lower **Master**, then **Send to the lamps**, and raise it slowly. The manual warns that these LEDs are very powerful: never look straight into them.

The names of these menus come from the maker's published manual.

A few habits that suit these panels: warm light, thick haze, the panel behind the subject, and simple drawings. A checkerboard of single points melts into plain light a step away; whole panels and wide stripes carry to the back of the room.

The effects **Elidy Wall** and **Elidy Floor**, and the scenes **Amber Columns**, **Backlit Diamonds**, **Lit Path**, **Dancer on Light**, **Trio in Haze** and **Strip Arcs** show what they can do.

### 28.11 The library, and your files

**Add lamps** opens the library: ten models written for BBFx, six EREIMUL models, and about 2,000 more from the Open Fixture Library and from QLC+. Search a maker or a model, or choose a kind. When a file does not give its beam or its brightness, BBFx estimates them from the kind of lamp, and says so.

**Import a file**, or drop it on the window:

| File | What it brings |
|---|---|
| `.gdtf` | A lamp, from its maker |
| `.qxf` | A lamp, from QLC+ |
| `.json` | A lamp, from the Open Fixture Library, or one written for BBFx (by the button only) |
| `.mvr` | A whole rig, from another program: lamps, places and addresses. **Add this rig** puts it in the scene |

Imported lamps go to `Documents\BBFx\fixtures`, and are marked **yours**. A project takes a copy of the models it uses: it opens on another PC. When a model is missing, a plain lamp stands for it, and the panel says which file to import.

When a GDTF file holds the 3D shape of its lamp, BBFx draws it. Otherwise it draws a body of the same kind.

---

# Appendix A — Complete node reference

This appendix lists the **93 node types** of the Node Editor (**Right-click → Create Node → \<category\> → \<type\>**), by category. I = inputs, O = outputs.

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
| **BeatTriggerNode** | Fires on every beat or subdivision, with an attack/decay envelope. `phase` goes from 0 to 1 between two shots | I: `beat`, `beatFrac`, `dt` — O: `envelope`, `phase`, `trigger` — settings: `subdivision`, `attack`, `decay`, `intensity` |
| **TriggerNode** | Fires when a value crosses a threshold, with a hold time. `gate` stays at 1 while the chosen condition is true | I: `dt`, `in`, `mode`, `threshold` — O: `gate`, `trigger` — settings: `mode`, `hold_time` |
| **SplitterNode** | Copies a signal to several outputs | I: `in` — O: `out_1` to `out_4` — settings: `outputs` |
| **StepSequencerNode** | Eight tracks of 16 or 32 steps, eight patterns (section 21.4) | I: `beat` — O: `step`, `track_1` to `track_8` — settings: `pattern`, `steps`, `swing`, `grid_A` to `grid_H`, `attack_1` to `attack_8`, `release_1` to `release_8` |
| **ControlsNode** | The few big settings of an effect or a scene; its inputs and outputs carry the names you give | I and O: one per name — settings: `knobs` |

## Audio

Capture, analysis and beat detection.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **AudioCaptureNode** | Captures the default audio input of Windows, or the track of the project. A microphone plugged in later is heard at once | O: `audio`, `samples_ready` — settings: `source` |
| **AudioAnalyzerNode** | Splits the sound into eight frequency bands, with level and peak | I: `audio` — O: `audio`, `band_0` to `band_7`, `peak`, `rms` |
| **BeatDetectorNode** | Finds the beats and the tempo | I: `audio`, `dt`, `sensitivity` — O: `beat`, `bpm` |
| **BandSplitNode** | Groups the eight bands into low, mid and high | I: `band_0` to `band_7`, `dt`, `entity`, `smoothing` — O: `high`, `low`, `mid` |
| **MusicNode** | Drums, level and place in the track of the project | I: `loop`, `play`, `seek`, `volume` — O: `energy`, `hat`, `high`, `kick`, `low`, `mid`, `playing`, `position`, `section`, `section_progress`, `snare` — settings: `track`, `kick_fall`, `snare_fall`, `hat_fall` |

## FX

Effects on scene objects, and texture generators.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **PerlinFxNode** | Perlin deformation (animated vertex noise). `timeDensity` slows it down: 4 is slower than 0.5 | I: `density`, `displacement`, `dt`, `entity`, `timeDensity` — O: `mesh_dirty` |
| **ShaderFxNode** | GLSL shader applied to an object. Its uniforms are inputs. It stays over the material and the pictures of the object, and reads its picture as `tex0`; `time`, when linked, replaces the clock | I: `dt`, `entity`, `time`, and one per uniform of the shader — settings: `vert_shader`, `frag_shader` |
| **WaveVertexShader** | A wave that runs through the object linked | I: `amplitude`, `axis`, `dt`, `entity`, `frequency`, `speed` — O: `mesh_dirty` — settings: `model` (`linked`, or `ogre_head` as before 3.6.1) |
| **DeformNode** | Twist, sway, melt, slices, shatter, breathe or ripple (chapter 23) | I: `amount`, `detail`, `entity`, `hits`, `sound`, `speed` — settings: `kind`, `target_entity` |
| **ColorShiftNode** | Shifts hue, saturation and brightness of a material | I: `brightness`, `entity`, `hue_shift`, `saturation` |
| **FluidNode** | Ink, smoke, paint or oil that flow (chapter 23) | I: `amount`, `color.r/g/b`, `direction`, `fade`, `force`, `jet_1` to `jet_8`, `material_source`, `melt`, `obstacle_source`, `push`, `push_source`, `rise`, `spread`, `stir`, `swirl`, `thickness`, `width`, `wipe`, `x`, `y`… — O: `ink`, `movement`, `texture_ready` — settings: `look`, `format`, `fineness`, `borders`, `arrangement`, `jet_colors`, `picture_as`, `words`, `font`, `words_as`, `see_through` |
| **GrayscaleNode** | Turns a texture into shades of grey | I: `intensity`, `mix`, `source` — O: `texture_ready` — settings: `source_texture`, `mix`, `intensity`, `texture_out` |
| **NoiseTextureNode** | Procedural noise texture (perlin, simplex, worley) | I: `displacement_x`, `displacement_y`, `lacunarity`, `persistence`, `scale`, `time_offset` — O: `texture_ready` — settings: `noise_type`, `resolution`, `scale`, `octaves`, `seed`, `lacunarity`, `persistence`, `texture_out` |
| **SpectrogramTextureNode** | Scrolling spectrogram of the sound, from an AudioCaptureNode or an AudioAnalyzerNode | I: `audio`, `time_offset` — O: `texture_ready` — settings: `width`, `height`, `frequency_scale`, `intensity_scale`, `colormap`, `texture_out` |
| **TextureBlendNode** | Three-layer blend: A, mask, B (the 2006 *TextureFader*) | I: `dt`, `factor`, `mask_offset_u`, `mask_offset_u_speed`, `mask_offset_v`, `mask_offset_v_speed`, `rotate_a`, `rotate_a_speed`, `rotate_b`, `rotate_b_speed`, `scroll_u_a`, `scroll_u_a_speed`, `scroll_u_b`, `scroll_u_b_speed`, `scroll_v_a`, `scroll_v_a_speed`, `scroll_v_b`, `scroll_v_b_speed`, `tex_a_source`, `tex_b_source`, `tex_scale_u_a`, `tex_scale_u_b`, `tex_scale_v_a`, `tex_scale_v_b`, `u_amp`, `v_amp` — O: `material_ready` — settings: `tex_a`, `tex_b`, `mask`, `blend_mode`, `mask_invert`, `material_out` |
| **TextureBlitterNode** | Fills a texture with a colour or a pattern | I: `a`, `b`, `g`, `pattern`, `r` — O: `texture_dirty` |
| **TextureFeedbackNode** | Feedback loop (visual echoes) | I: `clear`, `decay`, `displacement.x/y`, `rotate`, `source_texture`, `zoom` — O: `material_ready` — settings: `decay`, `zoom`, `blend_mode`, `material_out` |

## Color

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **PaletteNode** | Three matching colors from four sets | I: `place` — O: `main.r/g/b`, `accent.r/g/b`, `deep.r/g/b` — settings: `first_set` to `fourth_set` |

## Environment

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **SkyboxNode** | Background: cube sky, plain colour or gradient | I: `rotation` — settings: `sky_type`, `bg_color`, `material` |
| **FogNode** | Linear or exponential fog (`exp`, `exp2`), with drifting patches | I: `color.r/g/b`, `density`, `drift`, `dust`, `end`, `ground`, `ground_height`, `patches`, `start` — settings: `fog_type`, `color` |
| **EnvironmentNode** | Place that lights and reflects, background and floor (section 22.2) | I: `ambient.r/g/b`, `background`, `background_blur`, `floor_gloss`, `floor_height`, `floor_mirror`, `floor_relief`, `floor_size`, `rotation`, `strength` — settings: `surroundings`, `floor` |

## Scene

Objects of the 3D scene, their textures and materials.

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **SceneObjectNode** | 3D object | I: `material_source`, `mesh_source`, `picture_repeat`, `picture_size`, `position.x/y/z`, `projector`, `rotation.x/y/z`, `scale.x/y/z`, `screen`, `visible` — O: `entity` — settings: `mesh_file`, `material`, `parent_node`, `picture_part`, `picture_place` |
| **LightNode** | Light (point, directional, spot), with shadow, beam and pattern | I: `angle`, `beam`, `diffuse.r/g/b`, `direction.x/y/z`, `position.x/y/z`, `power`, `reach`, `softness`, `target` — O: `entity` — settings: `light_type`, `shadow`, `pattern` |
| **LightRigNode** | One to sixteen lamps that move together (section 22.4) | I: `angle`, `beam`, `chase`, `color.r/g/b`, `fan`, `pan`, `power`, `reach`, `second.r/g/b`, `size`, `speed`, `spread`, `sweep`, `target`, `tilt`… — settings: `layout`, `count`, `pattern`, `shadow` |
| **CameraNode** | Show camera: orbit, flight, tracking, crane, shake | I: `crane_amplitude`, `crane_radius`, `crane_speed`, `damping`, `dolly_speed`, `dt`, `fly_speed`, `fov`, `orbit_height`, `orbit_radius`, `orbit_speed`, `shake_intensity`, `track_distance` — settings: `mode`, `look_at`, `fly_axis`, `target_distance`, `transition_time` |
| **ShotNode** | Camera shot with a beginning and an end (section 21.3) | I: `activate`, `angle`, `aperture`, `beats`, `blend`, `focus`, `from.x/y/z`, `height`, `height_end`, `lens`, `lens_end`, `look.x/y/z`, `punch`, `punch_fall`, `punch_size`, `radius`, `roll`, `shake`, `shake_fall`, `shake_size`, `shake_speed`, `shutter`, `target`, `to.x/y/z`, `turn`, `wobble` — O: `live`, `position.x/y/z` — settings: `kind`, `ease`, `after`, `avoid`, `points` |
| **SceneNode** | World of its own, with its transition (section 21.1) | I: `activate`, `mask_source` — O: `active`, `beat`, `entered`, `presence` — settings: `transition`, `beats`, `mask`, `background` |
| **ParticleNode** | OGRE particle system. `emission_rate` at -1 keeps the rate of the model; 0 stops the emission, unless `rate_zero` is `ignored` | I: `color.r/g/b/a`, `emission_rate`, `entity`, `lifetime`, `particle_size`, `position.x/y/z`, `speed`, `velocity` — settings: `template`, `rate_zero` |
| **GpuParticleNode** | Up to 500,000 particles that take shapes (chapter 23) | I: `blow`, `flow`, `glow`, `gravity`, `life`, `opacity`, `passage`, `pull`, `sound`, `source`, `speed`, `swirl`, `trail`… — O: `entity` — settings: `count`, `birth`, `shape`, `second_shape`, `model`, `second_model`, `shape_picture`, `words`, `font`, `look`, `color_by` |
| **SwarmNode** | Up to 20,000 copies of an object (chapter 23) | I: `appeared`, `burst`, `glow`, `material_source`, `noise`, `passage`, `size`, `sound`, `spin`, `variety`, `wave`… — O: `entity` — settings: `mesh`, `count`, `layout`, `second_layout`, `columns`, `surface`, `words`, `font`, `shape_picture`, `order`, `moves`, `spin_around`, `glow_place`, `gradient`, `picture_place`, `shadow`, `material` |
| **TextNode** | Solid text (chapter 23) | I: `appeared`, `burst`, `depth`, `glow`, `material_source`, `size`, `sound`, `spacing`, `sway`, `wave`… — O: `entity` — settings: `text`, `font`, `entrance`, `material` |
| **RibbonNode** | Ribbons of light (chapter 23) | I: `color.r/g/b`, `follow`, `glow`, `length`, `opacity`, `pulse`, `size`, `sound`, `speed`, `spread`, `taper`, `width`… — O: `entity` — settings: `path`, `count` |
| **SculptNode** | Twelve shapes with no model (chapter 23) | I: `detail`, `form`, `glow`, `hits`, `material_source`, `melting`, `quality`, `size`, `sound`, `speed`… — O: `entity` — settings: `shape`, `material` |
| **TunnelNode** | An endless tunnel lined with pictures (chapter 23) | I: `along`, `bend`, `branch`, `cascade`, `fork_every`, `gap`, `glow`, `hits`, `joints`, `length`, `material_source`, `passage`, `removed`, `ring`, `runs`, `scroll`, `size`, `slab_sound`, `sound`, `source_2` to `source_4`, `speed`, `squeeze`, `twist`, `wave`… — O: `ahead.x/y/z`, `entity`, `forking`, `turn.x/y/z` — settings: `section`, `second_section`, `path`, `fork_by`, `slabs`, `slab_notes`, `picture_order`, `picture_top`, `material`, `mirror`, `shadow` |
| **WorldNode** | An endless place to travel through (chapter 23) | I: `bend`, `bend_length`, `detail`, `form`, `glow`, `hits`, `material_source`, `mix`, `picture_size`, `quality`, `runs`, `screen`, `shine`, `sight`, `size`, `sound`, `speed`… — O: `depth_ahead`, `entity`, `room` — settings: `world`, `material`, `seed` |
| **GraphicNode** | Flat shapes with sharp edges (chapter 23) | I: `bulge`, `color.r/g/b`, `fill`, `ground.r/g/b`, `material_source`, `phase`, `redraw`, `renew`, `repeat`, `size`, `sound`, `speed`, `spin`, `swap`, `tiles`, `turn`, `wave`, `x`, `y`, `zoom`…, and the same for the second shape — O: `entity`, `texture_ready` — settings: `shown`, `shape`, `second_shape`, `crossing`, `picture_as`, `renew_colors`, `format`, `fineness` |
| **FacesNode** | One picture for each face of an object (chapter 23) | I: `beats`, `depth`, `edge.r/g/b`, `edges`, `entity`, `faces`, `face_1`…, `picture_size`, `projector`, `screen`, `shift`, `sound` — settings: `spread`, `laid`, `fit` |
| **TextureNode** | Puts a texture on an object (the last one linked wins) | I: `entity` — settings: `texture`, `lighting_mode` |
| **MaterialNode** | Puts a material on an object (the last one linked wins). With a `Matter/...` material, its settings are inputs | I: `color.r/g/b`, `entity`, `film`, `glass`, `glow`, `glow_color.r/g/b`, `grain`, `metal`, `opacity`, `relief`, `roughness`, `tile_x`, `tile_y`, `varnish` — settings: `material`, `filled_from`, `color_picture`, `relief_picture`, `parts_picture`, `glow_picture` |
| **MaterialAnimNode** | Animates the settings of a material | I: `alpha`, `dt`, `rotate_speed`, `scroll_u_speed`, `scroll_v_speed`, `tex_scale_u`, `tex_scale_v` — settings: `target_material`, `layer_index` |
| **MaterialBridgeNode** | Carries the material or texture of a node to an object or an overlay | I: `entity`, `material_source` — settings: `material_in`, `lighting_mode` |
| **TextureCycleNode** | Steps through a list of textures (beat, BPM or sound). `texture_ready` is 1 when the picture shown is loaded | I: `beat`, `dt`, `goto_index`, `index`, `next`, `prev` — O: `current_index`, `next_index`, `texture_ready`, `transition_progress` — settings: `textures`, `mode`, `transition_time`, `auto_advance_bpm`, `random_seed`, `current_texture`, `next_texture` |
| **TextureSetNode** | Set of synchronised textures (the 2006 *Fanions*) | I: `dt`, `goto_index`, `next`, `prev` — O: `current_index`, `factor`, `texture_a_ready`, `texture_b_ready`, `transition_progress` — settings: `presets`, `transition_time`, `current_index_param`, `current_texture_a`, `current_texture_b`, `current_factor` |
| **MultiTextureBankNode** | Bank of textures: each `slot_` output gives the texture of its slot to the node linked | I: `dt`, `goto_index`, `next_preset`, `preset_index`, `prev_preset` — O: `current_preset_index`, `slot_0` to `slot_3` — settings: `presets`, `slot_count`, `mode`, `texture_out` |
| **BillboardLayerNode** | Flat panel facing the camera, with a material or a video. Its rotation is in radians | I: `alpha`, `material_source`, `position.x/y/z`, `rotation.x/y/z`, `scale.x/y/z`, `visible` — O: `entity` — settings: `material`, `width`, `height`, `face_camera` |
| **FixtureNode** | One to 128 lamps of one model, with their channels (28.2) | I: `afterglow`, `air`, `color.r/g/b`, `dimmer`, `fan`, `figure_size`, `focus`, `frost`, `gobo`, `gobo_turn`, `light`, `pan`, `phase`, `position.x/y/z`, `prism`, `prism_turn`, `rotation.x/y/z`, `row_spacing`, `spacing`, `speed`, `spread`, `strobe`, `target`, `tilt`, `twist`, `zoom` — O: `channels`, `level` — settings: `profile`, `mode`, `count`, `layout`, `facing`, `on_end`, `columns`, `order`, `figure`, `shadow`, `source`, `universe`, `channel` |
| **TrussNode** | What holds the lamps (28.3) | I: `arc`, `bend`, `depth`, `height`, `length`, `position.x/y/z`, `roll`, `rotation.x/y/z`, `width` — O: `entity` — settings: `shape`, `section`, `inner`, `finish`, `plates`, `shadow` |
| **FullscreenOverlayNode** | Full-screen picture, in front of or behind the scene, or at a distance from the camera | I: `alpha`, `distance`, `material_source`, `size`, `visible` — O: `entity` — settings: `material`, `mode` |

## Light

Patterns for the lamps, and DMX channels (chapter 28).

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **LightPatternNode** | One of 17 patterns, painted on the lamps (28.4) | I: `amount`, `center.x/y/z`, `color.r/g/b`, `fall`, `from`, `gate`, `hit`, `iris`, `level`, `note`, `number`, `orbit`, `phase`, `second.r/g/b`, `size`, `speed`, `spin`, `spread`, `tail`, `turn`, `twist`, `variety` — O: `light` — settings: `pattern`, `drive`, `blend`, `grain`, `direction`, `plane`, `order`, `band`, `hit_by`, `colors`, `words`, `drawing`, `mirror`… |
| **PictureLightsNode** | Plays a picture, or the scene, on the lamps (28.4) | I: `contrast`, `level`, `picture`, `saturation`, `scale`, `scroll.x/y`, `shift.x/y`, `soft`, `spin`, `turn` — O: `light` — settings: `reads`, `blend`, `projection`, `fit`, `beyond`, `takes` |
| **LightGroupNode** | Several groups of lamps in one hand (28.4) | I: `amount`, `color.r/g/b`, `dimmer`, `flash` — O: `light` — settings: `blend` |
| **DmxInputNode** | Reads channels from a lighting desk, by Art-Net or sACN (28.9) | O: `age`, `connected`, `ch1`… — settings: `protocol`, `universe`, `channel`, `count`, `when_lost` |
| **DmxOutputNode** | Puts values on the channels of a universe of the project (28.8) | I: `ch1`… — settings: `universe`, `channel`, `count`, `in_dark` |
| **DmxTapeNode** | Plays a recording of a lighting desk (28.9) | I: `offset`, `start` — O: `length`, `playing`, `position` — settings: `file`, `loop`, `about` |

## Animation

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **AnimationStateNode** | Plays an animation of a rigged mesh (ninja, robot, fish…); the `time` input, when linked, sets the position | I: `dt`, `entity`, `play`, `speed`, `time` — settings: `animation_name`, `loop`, `available_animations` |

## PostProcess

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **PostProcessNode** | Image effect over the whole scene, one of 32 (see ch. 14) | I: `strength` and the settings of the chosen effect — settings: `compositor`, `order` |
| **CompositorNode** | Former name of PostProcessNode, kept for existing projects | same as PostProcessNode |

## Input

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **MidiInputNode** | Receives the MIDI messages of a device | I: `dt` — O: `aftertouch`, `bank_lsb`, `bank_msb`, `cc1` to `cc8`, `cc_number`, `cc_value`, `clock_beat`, `clock_bpm`, `clock_pulse`, `gate`, `note`, `pitch_bend`, `program`, `transport`, `trig1` to `trig4`, `velocity` — settings: `channel`, `cc1_number` to `cc8_number`, `cc_mode`, `trig1_note` to `trig4_note` |
| **OscInputNode** | Receives OSC messages on an address | I: `dt` — O: `trigger`, `value1` to `value8` — settings: `port`, `address` |
| **ArtnetInputNode** | Receives DMX data over Art-Net (UDP 6454). `DmxInputNode` also reads sACN and starts at any channel | O: `age`, `ch1` to `ch8`, `connected` — settings: `universe`, `channel_count`, `when_lost` |
| **GamepadNode** | SDL3 gamepad (sticks, buttons, gyro, touchpad, rumble, LED) | O: `accelX`, `accelY`, `accelZ`, `back`, `batteryPercent`, `buttonA`, `buttonB`, `buttonX`, `buttonY`, `dpadDown`, `dpadLeft`, `dpadRight`, `dpadUp`, `gyroX`, `gyroY`, `gyroZ`, `leftBumper`, `leftStickBtn`, `leftStickX`, `leftStickY`, `leftTrigger`, `rightBumper`, `rightStickBtn`, `rightStickX`, `rightStickY`, `rightTrigger`, `start`, `touchpad0Down`, `touchpad0X`, `touchpad0Y`, `touchpad1Down`, `touchpad1X`, `touchpad1Y` — settings: `gamepad_index` |
| **JoystickRouterNode** | Turns a gamepad button into a toggle, a gate or a trigger | I: `axis`, `button`, `gamepad` — O: `gated_value`, `toggled`, `trigger` — settings: `button_index`, `axis_index`, `mode` |

## Output

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **OscOutputNode** | Sends OSC messages | I: `dt`, `send`, `value1` to `value8` — settings: `target_ip`, `target_port`, `address`, `max_rate` |
| **MidiOutputNode** | Sends MIDI messages (CC, Note, Clock) | I: `bpm`, `cc_number`, `cc_value`, `dt`, `led_note`, `led_velocity`, `note`, `send_cc`, `send_note`, `velocity` — settings: `channel`, `mode`, `device`, `output_device` |
| **NdiOutputNode** | NDI network stream of the picture | settings: `source_name`, `width`, `height`, `fps` |
| **SpoutOutputNode** | Former name of TextureShareOutputNode | settings: `source_name`, `width`, `height` |
| **TextureShareOutputNode** | Texture sharing with another program — not available in this version | settings: `source_name`, `width`, `height` — *off by default* |
| **ArtnetOutputNode** | Sends DMX over Art-Net, once **Send to the lamps** is on. Without `dest_ip`, its universe is one of the project. Turned off, it sets its channels to zero | I: `ch1` to `ch3` — settings: `dest_ip`, `universe`, `channel_count` |
| **ArtnetVideoMapperNode** | Turns a texture into LED pixels, once **Send to the lamps** is on. Without `target_ip`, it uses the universes of the project | I: `source_texture` — O: `packet_count` — settings: `target_ip`, `start_universe`, `start_channel`, `pixel_layout`, `pixel_count_x`, `pixel_count_y`, `pixel_format`, `white`, `gamma`, `readback_rate_hz` |

## Video

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **TheoraClipNode** | Plays a video, on the beat or at its own speed (chapter 12) | I: `beats`, `dt`, `jump`, `jump_to`, `key_color.r/g/b`, `key_reach`, `key_soft`, `loop`, `play`, `repeat`, `repeat_beats`, `reverse`, `screen_lines`, `screen_strength`, `speed`, `time_control` — O: `brightness`, `color.r/g/b`, `frame_ready`, `material_ready`, `playing` — settings: `filename`, `quantize`, `key`, `screen`, `reverse_filename`, `material_out` |
| **LiveCameraNode** | The picture of a camera of this PC (section 12.7) | I: `colors`, `contrast`, `delay`, `film_beats`, `freeze`, `light`, `rotation`, `x`, `y`, `zoom` — O: `brightness`, `film_playing`, `playing`, `texture_ready` — settings: `camera`, `size`, `rate`, `mirror`, `film` |
| **SilhouetteNode** | Cuts a person out of a camera or a film, and measures the gestures (section 12.7) | I: `forget`, `ground.r/g/b`, `learn`, `line`, `material_source`, `softness`, `threshold`, `wait`, `color.r/g/b` — O: `learning`, `motion`, `motion.x/y`, `presence`, `texture_ready` — settings: `method`, `show`, `see_through` |
| **VideoCrossfadeNode** | Crossfade between two videos | I: `auto_crossfade_bpm`, `beta`, `clip_a`, `clip_b`, `dt` — O: `material_ready` — settings: `material_out` |
| **VideoLibraryNode** | Video playlist (loop, ping-pong, BPM sync) | I: `dt`, `goto_index`, `index`, `next`, `pause`, `play`, `prev`, `seek`, `stop` — O: `current_index`, `duration`, `is_playing`, `material_ready`, `progress`, `time` — settings: `clips`, `play_mode`, `bpm_sync`, `current_name`, `material_out` |
| **VideoSlicerNode** | Plays a section of a video, with scrubbing | I: `clip`, `dt`, `playhead` — O: `material_ready`, `playhead_normalized` — settings: `in_point`, `out_point`, `auto_play`, `playback_speed`, `material_out` |

## Stage

Multi-projector output (warping, blending).

| Node | Role | Inputs, outputs, settings |
|---|---|---|
| **WarpNode** | Quad or grid warp, can be animated. The corners are named as seen on the wall | I: `bl_x`, `bl_y`, `br_x`, `br_y`, `output_id`, `tl_x`, `tl_y`, `tr_x`, `tr_y` — settings: `output_id`, `counted_from` |
| **BlendNode** | Edge blending for several projectors | I: `bottom`, `gamma`, `left`, `output_id`, `right`, `top` — settings: `output_id`, `counted_from` |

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
| **Ctrl+I** | Assistant |
| **Ctrl+Z** | Undo |
| **Ctrl+Y** | Redo |
| **Ctrl+D** | Duplicate selection |
| **Ctrl+Q** / **Alt+F4** | Exit |
| **Space** | Timeline Play / Pause |
| **+ / -** | BPM ±1 (**Ctrl + / -** = ±5) |
| **Escape** | Close a window / leave the current mode / clear the selection. Never closes the Studio |
| **F1** | Documentation |
| **F11** | Full screen: the output, or BBFx when no output is open |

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
| **Ctrl+Shift+D** | Lights |

## Stage lighting

| Shortcut | Action |
|---|---|
| **Ctrl+Shift+B** | **Blackout**: every lamp off, in the picture and for real. Again: they come back |

## Stage (v3.4)

| Shortcut | Action |
|---|---|
| **Ctrl+Shift+O** | Output Manager |
| **Ctrl+Shift+S** | Surface Editor |
| **Ctrl+Shift+N** | Network |
| **Ctrl+Shift+M** | Master View |
| **Ctrl+Shift+1** | **PANIC ALL** — puts the scene back, resets the outputs, puts the lamps in blackout |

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
| **Right button held + W A S D** (Z Q S D on a French keyboard) | Flies in the scene |
| **Right button held + E** / **C** | Goes up / down |
| **Right button held + Ctrl** | Turns around the object at the center |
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
| **Wheel** on the ruler or the chords | Zooms around the mouse |
| **M** | Adds a cue at the playhead |
| **L** | Loop on / off |
| **Ctrl+C** / **Ctrl+V** | Copy / paste keyframes |
| **Delete** | Removes the selected keyframes or the cue |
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
| **Tab** | Completes a command or, between quotes, the name of a node, a type or a preset |
| **Enter** | Runs the command (**Shift+Enter** in **Multi-line**) |
| **Up** / **Down** | Previous / next line of the history |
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
| **.gdtf .qxf** | Adds a lamp to the library |
| **.mvr** | Opens a lighting rig |
| **.zip** | Installs a plugin |

---

# Appendix C — Preset catalog

The effects shipped with BBFx live in `lua/presets/`, the scenes in `lua/scenes/`. To add one:

- **From the Preset Browser** (F6): double-click, or drag it to the 3D view or the Node Editor
- **From the console or a Lua script**: `dbg.preset("<name>")`
- **From the Preset Wheel** of Performance Mode (chapter 10)

Each preset adds its nodes, their links and their settings to the scene. Its file is short Lua code: `version = 3` for the effects of 3.6.0, `version = 2` for the older ones.

## The gallery

The **50 scenes** and the **83 effects** of the gallery. They follow the music at once.

### Scenes (50)

| Name | File | Description |
|---|---|---|
| **Amber Columns** | `amber_columns` | Eight panels hang flat above a band: columns of amber light fall through the haze |
| **Aurora Field** | `aurora_field` | Curtains of light wave over a black lake |
| **Backlit Diamonds** | `backlit_diamonds` | Diamonds of light face the crowd: raised hands cut their shadows in the haze |
| **Beam Cathedral** | `beam_cathedral` | Sixty moving heads draw the pillars and the vaults of a cathedral that is not there |
| **Black and White** | `black_and_white` | Huge black and white shapes that only exist against each other |
| **Black Sun** | `black_sun` | A dark star that spikes with the drums, wrapped in ribbons of light |
| **Clockwork** | `clockwork` | Copper wheels mesh and turn exactly on the beat |
| **Crossing Corridor** | `crossing_corridor` | Twenty-four crosses of light in a row: a single one from the front, a whole corridor one step aside |
| **Crossroads** | `crossroads` | A maze of galleries at night: at every crossroads, the music picks the way |
| **Crowd in Dots** | `crowd_in_dots` | The room itself becomes a relief of points. Without a camera, a dancer takes its place |
| **Crystal Cave** | `crystal_cave` | A corridor of glowing crystals that never ends |
| **Dancer on Light** | `dancer_on_light` | A dancer turns on a floor of light, inside the column that rises around her |
| **Deep Shoal** | `deep_shoal` | Three hundred thousand lights swim like a shoal |
| **Dune Sea** | `dune_sea` | Dunes roll like waves under a wide evening sky |
| **Festival Night** | `festival_night` | The big stage seen from the crowd: trusses, moving heads, washes and blinders |
| **Film Descent** | `film_descent` | A film runs down the walls of a tunnel that keeps dividing |
| **Fire Bull** | `fire_bull` | A bull's head forged in a storm of embers |
| **Fractal Canyon** | `fractal_canyon` | A golden canyon that folds back on itself, down to the smallest stone |
| **Fractal Garden** | `fractal_garden` | A three-dimensional fractal opens like a flower among its pollen |
| **Galaxy Moon** | `galaxy_moon` | A galaxy turns behind a moon of embers |
| **Ghost Street** | `ghost_street` | A street drawn in points comes apart as you walk down it |
| **Glass Knot** | `glass_knot` | A knot of glass turns in the light, bubbles all around |
| **Gold Rain** | `gold_rain` | A golden lion under a rain of cut stones and sparks |
| **Ink on Paper** | `ink_on_paper` | Black and red ink bursts and curls across white paper |
| **Laser Nave** | `laser_nave` | Thin beams sweep a nave of stone arches |
| **Light Rose** | `light_rose` | Three crowns of bars behind a guitarist: the spectrum grows in rays, then the rose opens an eye |
| **Liquid Chrome** | `liquid_chrome` | Drops of chrome melt into each other over a mirror |
| **Lit Path** | `lit_path` | A man walks on a floor of light: only the tiles under his steps shine, and the wall spells a word as he goes by |
| **Living Cube** | `living_cube` | A cube in the dark, with a room behind every face and something going on in each |
| **Mandala Machine** | `mandala_machine` | A spinning jewel folded into a mandala |
| **Marble Hall** | `marble_hall` | A stone queen among the pillars, wrung by the music |
| **Nested Frames** | `nested_frames` | Five square frames of light, one inside the other, make a funnel, a plateau, then a pyramid, and turn red at the peak |
| **Night City** | `night_city` | A city at night; every tower plays its own note |
| **Oil and Light** | `oil_and_light` | A film of iridescent oil, seen from very close |
| **Poster Machine** | `poster_machine` | One poster a bar: words, flat shapes, three colors |
| **Rain Ceiling** | `rain_ceiling` | A ceiling of hanging tubes seen from below, where the light falls drop by drop |
| **Smoke Dancer** | `smoke_dancer` | A dancer made of smoke moves in the dark. Turn the camera on and it is you |
| **Stage Set** | `stage_set` | A backdrop of tall panels opens on the light behind, then closes again |
| **Stairwell** | `stairwell` | Stairs with no up and no down, in morning light |
| **Steel Ocean** | `steel_ocean` | Ten thousand steel columns roll like a sea and play the spectrum |
| **Strip Arcs** | `strip_arcs` | Ninety bars of light on three curved trusses draw curtains that open and close |
| **Television Wall** | `television_wall` | A curved wall of screens shares one video; a small set plays it too |
| **The Cage** | `the_cage` | Forty bars of light around a dancer: the light turns, the bars lean, and the door opens |
| **The Twist** | `the_twist` | Forty-eight bars on a single axle, each a few degrees further than the last: a helix that winds and unwinds |
| **Trio in Haze** | `trio_in_haze` | Three musicians in the dark, and two warm panels behind them |
| **Video Temple** | `video_temple` | A rose window made of video lights a nave |
| **Warehouse** | `warehouse` | A long hall seen from the crowd: bars on the walls, pods under the roof, and light that races towards you |
| **White Corridor** | `white_corridor` | A clean white corridor, cut by lines of colored light |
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

### Light (21)

| Name | File | Description |
|---|---|---|
| **Rose Light** | `cathedral_light` | One wide beam cut by a stained-glass pattern, full of dust |
| **Concert Rig** | `concert_rig` | A line of moving heads that swing on the beat and flash with the kick |
| **Halo Ring** | `halo_ring` | A crown of lamps over the scene; the light runs around it |
| **Laser Fan** | `laser_fan` | Thin beams that open and close like a fan, one lamp after the other |
| **Searchlights** | `searchlights` | Strong beams rise from the ground, sweep the night and cross |
| **Strobe Wall** | `strobe_wall` | A wall of lamps facing the audience: the snare lights it, the hi-hat runs along it |
| **Beam Ballet** | `beam_ballet` | Two rows of moving heads, above and below, draw the same circles one after the other, like dancers in canon |
| **Beam Fan** | `beam_fan` | Beams rise from the floor and open like a fan; every kick runs from the middle to the edges |
| **Blinder Hit** | `blinder_hit` | An arch of audience blinders behind the subject: every kick runs down both sides, and the filaments die out in red |
| **Chase Bars** | `chase_bars` | Two rows of beam bars, above and on the floor; sheets of light run right on top and left below, on the beat |
| **Color Wash** | `color_wash` | Soft floods of light over the whole stage; one color slowly washes over the other, from side to side |
| **Crossing Beams** | `crossing_beams` | Two towers of moving heads face each other; their beams meet in a knot that travels behind the subject |
| **Elidy Floor** | `elidy_floor` | A floor of LED panels: a warm circle under the subject, and columns of light that rise from its tiles on every kick |
| **Elidy Wall** | `elidy_wall` | A wall of LED panels behind the subject: a warm sun beats with the bass in the haze, every kick sends a ring out of it |
| **Falling Drops** | `falling_drops` | Drops of light fall along hanging tubes, a shower for every kick, and splash at the bottom |
| **Gobo Forest** | `gobo_forest` | Slanted shafts of light cut by leaves, like the sun through a forest: the wind sways them and their shadows run on the floor |
| **Light Halo** | `light_halo` | A turning ring of moving heads above the subject: its beams close on it like a cage or open like a crown, and widen on the kick |
| **Picture in the Haze** | `picture_in_the_haze` | A film, or your own video, played by LED panels: every point is a small beam, so the picture comes out into the haze |
| **Spectrum Tubes** | `spectrum_tubes` | Tall tubes of light play the spectrum of the music: the lows in the middle, the highs at the edges |
| **Strobe Bar** | `strobe_bar` | A bar of strobes low behind the subject: the snare lights them all, the hi-hat jumps from one to the next, and a drum roll keeps it lit instead of making it flicker |
| **Tube Curtain** | `tube_curtain` | A curtain of light tubes with slow folds behind the subject: it opens in the middle and shivers on every kick |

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
| **Comic Print** | `comic_print` | The picture is printed like a comic book: flat colors, dots and ink. The dots swell and the paper lights up on the kick |
| **Endless Echo** | `endless_echo` | The picture falls into its own echo, wider with the bass |
| **Glitch Snare** | `glitch_kick` | The picture breaks on the snare and mends itself |
| **Kaleidoscope Drop** | `kaleidoscope_drop` | The whole picture folds into a mandala that breathes with the kick |
| **Zoom Hit** | `zoom_hit` | Every kick pulls the picture towards the audience |

### Tunnels (4)

| Name | File | Description |
|---|---|---|
| **Film Tunnel** | `film_tunnel` | A film runs down the walls of a tunnel, one ring after the other. Link your own video |
| **Slab Corridor** | `slab_corridor` | A square corridor of glowing slabs: each one lights up on its own note |
| **Split Decision** | `split_decision` | The tunnel keeps dividing and the music picks the way: bass to the left, treble to the right |
| **Word Spiral** | `word_spiral` | Your words wind all around the view and carry it away. Write them in the words node |

### Worlds (3)

| Name | File | Description |
|---|---|---|
| **Endless Arches** | `endless_arches` | Stone arches as far as the eye can see, with veins of light that follow the notes |
| **Fractal Flight** | `fractal_flight` | A flight along the bottom of a canyon that repeats itself down to the smallest stone |
| **Impossible Stairs** | `impossible_stairs` | Stairs in every direction, that slowly turn over. Their steps light up on the notes |

### Fluids (4)

| Name | File | Description |
|---|---|---|
| **Burning Word** | `burning_word` | A word goes up in smoke on the kick, then comes back. Write yours in the fluid node |
| **Ink Drops** | `ink_drops` | Drops of ink burst on white paper with every hit of the drums |
| **Oil Slick** | `oil_slick` | Iridescent oil slides over an object and swirls with the music |
| **Wet Paint** | `wet_paint` | Thick wet paint, pushed around by the bass |

### Point Clouds (3)

| Name | File | Description |
|---|---|---|
| **Falling Apart** | `falling_apart` | A marble bust collapses into grains at the start of every bar, then stands up again |
| **Film in Relief** | `film_in_relief` | A film becomes a relief of points: what is bright comes forward. Link your own video or a camera |
| **Scanned Nave** | `scanned_nave` | A nave drawn in points. A wave sweeps through it and pulls it apart for a moment |

### Graphic (4)

| Name | File | Description |
|---|---|---|
| **Halftone Film** | `halftone_film` | A film printed in big dots on a light ground, like an old magazine. Link your own video or a camera |
| **One Word a Beat** | `one_word_a_beat` | One huge word on every beat. Write your own list in the words node |
| **Op Art** | `op_art` | Black and white circles and stripes cross, and turn over where they meet. The kick swells the middle |
| **Paper Shapes** | `paper_shapes` | Cut-out shapes in three bold colors: a new arrangement every bar, and on the snare when Change is up |

### Live Camera (2)

| Name | File | Description |
|---|---|---|
| **Echo Dancers** | `echo_dancers` | Whoever dances in front of the camera leaves a trail of outlines behind |
| **Mirror of Ink** | `mirror_of_ink` | Whoever stands in front of the camera becomes ink, and every gesture stirs it |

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
| **wave_morph** | A wave runs through the object |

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
| **retro_arcade** | The picture of an old terminal: a few colors, written with characters |
| **starwars_tribute** | BBFx 2006 StarWars tribute — multiple particle systems under an orbiting camera |
| **texture_vjing** | An object changes its texture on every beat |
| **tunnel_infinite** | Infinite tunnel with pulsation |
| **tunnel_party** | Particle tunnel that rushes and flares on every beat |
| **waveform_ring** | A ring that swells with the tempo, or with the sound once an AudioAnalyzerNode is linked to its shader |

## VJ (7)

Bigger setups that show how nodes work together.

| Name | Description |
|---|---|
| **fanions_dans_la_plaine** | The 2006 set: ten pairs of textures blended through a mask. Button A: next pair. B held: the stick makes them scroll |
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

**One node with its settings** — in the Node Editor, right-click its title → **Save as Preset**, a name, **Save** (section 5.11).

**Several linked nodes** — make a scene of them and save it as a scene file (section 21.1), or write a preset by hand: a Lua file in `Documents\BBFx\presets`, named like the preset. It appears in the Preset Browser under **My Presets**.

`Documents\BBFx\presets\my_ball.lua`, a ball whose bumps come and go:

```lua
return {
    name = "my_ball", version = 2, category = "Geometry",
    description = "A ball that breathes",
    tags = { "ball" },
    build = function()
        return {
            primary = "wave",
            nodes = {
                { name = "ball",  type = "SceneObjectNode", params = { mesh_file = "geosphere4500.mesh" } },
                { name = "bumps", type = "PerlinFxNode" },
                { name = "wave",  type = "LFONode" },
                { name = "scale", type = "MapperNode" },
            },
            links = {
                { from = "ball",  fromPort = "entity", to = "bumps", toPort = "entity" },
                { from = "wave",  fromPort = "out",    to = "scale", toPort = "in" },
                { from = "scale", fromPort = "out",    to = "bumps", toPort = "displacement" },
            },
        }
    end,
}
```

The preset does not light itself: add a lamp to the scene. `lua/show.lua` gives a shorter way, with music and colors: see [documentation/developpeurs/ecrire-preset.md](documentation/developpeurs/ecrire-preset.md) (in French).

---

# Appendix D — Template catalog

The **23 templates** shipped with BBFx are complete starter projects stored in `lua/templates/*.lua`. Each one pre-configures a scene and a BPM suited to a musical style or a use case.

To open one: **File → New from Template ▶**. The template replaces the current scene; BBFx asks first when there is unsaved work.

## General-purpose templates

| File | Display name | BPM | Description |
|---|---|---|---|
| `empty.lua` | **Empty Project** | 120 | Nothing but the clock `time` |
| `bonneballe_basic.lua` | **BonneBalle Basic** | 120 | The ball of 2006: turquoise, Perlin bumps, orbiting camera |
| `full_performance.lua` | **Full Performance** | 128 | Turquoise ball, smoke, two lamps and Bloom: a base to build on |

## By musical style

| File | Name | BPM | Description |
|---|---|---|---|
| `ambient.lua` | **Ambient** | 70 | Ball with small slow spikes, whose color goes round in twenty seconds |
| `hiphop.lua` | **Hip-Hop** | 90 | Green ring, gently deformed |
| `house.lua` | **House** | 124 | Orange Perlin ball with Bloom |
| `beat_machine.lua` | **Beat Machine** | 128 | Green Perlin ball and smoke. Nothing follows the tempo yet: place your chords in the Timeline |
| `techno.lua` | **Techno** | 135 | Deformed cube in the middle, a ring on the left, a ball on the right |
| `dubstep.lua` | **Dubstep** | 140 | Blue ball with large spikes, seen as on a worn tape (VHS) |
| `dnb.lua` | **Drum & Bass** | 172 | Blue ball with nervous spikes and smoke, with ChromaticAberration |

## By use case

| File | Name | BPM | Description |
|---|---|---|---|
| `audio_reactive.lua` | **Audio Reactive** | 120 | The microphone sets the size of the spikes of a red ball. Needs an audio input. The tempo then follows the sound |
| `shader_lab.lua` | **Shader Lab** | 120 | Upright screen painted by a shader, to try the delivered ones |
| `particle_show.lua` | **Particle Show** | 140 | Fire, sparks, snow and stars |
| `video_mix.lua` | **Video Mix** | 120 | Two videos that fade into each other. Replace them with yours |
| `vj_dual_video_crossfade.lua` | **VJ Dual Video Crossfade** | 120 | Two videos and their crossfade, by gamepad: hold **A** and lean the left stick |
| `vj_hybrid_3d_overlay.lua` | **VJ Hybrid 3D Overlay** | 128 | Deformed 3D ball with a video over it |
| `vj_texture_set_classic.lua` | **VJ Texture Set Classic** | 144 | Two series of pictures mixed by a mask, as in 2006. By gamepad: **A** goes to the next pictures |

## Projection on a volume

The volume, the zones and the points of view are in place for two projectors. Give your own 3D file in **Mesh** to work on your own volume.

| File | Name | BPM | Description |
|---|---|---|---|
| `mapping_cube.lua` | **Mapping a Cube** | 120 | A cube seen by its edge, one projector for each side |
| `mapping_facade.lua` | **Mapping a Building** | 120 | The front of a building, shared between two projectors whose pictures melt together |
| `mapping_stage.lua` | **Mapping a Stage** | 126 | Seven panels and a DJ booth, lit by a projector on each side of the stage |

## Stage lighting

The lamps have their models and their addresses, and looks are ready in the light desk ([chapter 28](#28-stage-lighting)).

| File | Name | BPM | Description |
|---|---|---|---|
| `light_small_concert.lua` | **Small Concert** | 120 | A club stage: six beams behind the band, four washes above it, four blinders for the choruses, on a single universe |
| `light_elidy_wall.lua` | **ELIDY Wall** | 120 | Two LED panels behind a singer, on one universe: one power supply each, at 1.1 and 1.226 |
| `light_tubes.lua` | **Tube Installation** | 120 | Twenty-five standing tubes in two arcs around a visitor: 32 colored cells each, five tubes per universe |

## Creating a template

A template is a Lua file that builds a small project:

```lua
return {
    name = "my_template",
    bpm = 120,
    description = "A cube and a lamp",
    setup = function()
        dbg.create("SceneObjectNode", "cube")
        dbg.create("LightNode", "lamp")
    end,
}
```

Put it in `lua/templates`, beside the program: at the next launch, **File → New from Template ▶** lists it under the name of its file.

---

# Appendix E — Glossary

Terms used in the interface and this manual.

## DAG concepts

**Node** — A functional unit of the graph (SceneObjectNode, ShaderFxNode, etc.). Has input/output ports and parameters.

**Port** — A node's connection point. **Input** (left, one connection) or **output** (right, many connections).

**Link** — Connection between an output port and an input port. Drawn as a coloured Bézier curve.

**DAG** (*Directed Acyclic Graph*) — Directed, acyclic graph. The BBFx graph forbids cycles (feedback loops).

**Singleton** — Unique node (`RootTimeNode`) that cannot be duplicated or deleted. *File → New* preserves it.

**Preset** — Ready-made piece of graph that adds itself to the scene (e.g. `fire`). See Appendix C.

**Template** — Complete starter project (a scene and its tempo) tuned for a style. Stored in `lua/templates/*.lua`. See Appendix D.

**ParamSpec** — Description of the settings of a node (kind, limits, label), from which the Inspector draws them.

## Animation and time

**Beat** — Musical time unit. The Timeline indexes keyframes in beats (not seconds).

**BPM** (*Beats Per Minute*) — Project tempo. From 20 to 1200, in the Timeline or with **+** and **-**.

**Keyframe** — Animation point on a lane (beat + value). Connected to its neighbour by an interpolation curve (linear, ease, bezier, etc.).

**Lane** — Automation curve for a specific port (`node.port`). Can be *muted*, *armed* (for recording), *collapsed*.

**Chord** — Part of the track (Intro, Verse, Chorus…), able to hold a *snapshot*.

**Snapshot** — Values kept to be brought back at once: those of the inputs that have a lane for a chord of the Timeline, those of the whole graph for a pad.

## Live performance

**Trigger** — Trigger button in Performance Mode (4×4 grid, 16 per page). Played by the mouse, a key (1-9, Q-W-E-R-T), a MIDI note or a gamepad button.

**Fader** — Vertical slider driving a continuous value (assignable to a DAG port or a MIDI CC).

**Crossfader** — Goes from a state A to a state B of the graph; *Auto* does it in four beats.

**Preset Wheel** — Circular wheel in Performance Mode showing presets marked *Add to Wheel*.

**Macro** — List of actions on a pad, played in order; `wait:N` waits N beats.

**PANIC** — Puts the scene back as it was before your moves. *PANIC ALL* (Ctrl+Shift+1) also resets the outputs and puts the lamps in blackout.

## Stage lighting

**DMX** — The language of stage lamps: 512 channels per cable, each from 0 to 255.

**Universe** — The 512 channels of one cable.

**Address** — First channel of a lamp: `1.33` is channel 33 of universe 1.

**Patch** — Who holds which channels. The **Patch sheet** prints it.

**Rig** — All the lamps of a project, with their places and addresses.

**Box** — Device that takes the network and gives DMX cables (often called a node).

**Look** — What every lamp does at one moment, kept under a name.

**Wash**, **beam**, **blinder** — Soft and wide light; narrow and sharp light; lamp turned towards the audience.

## Rendering and outputs (v3.4)

**Output slot** — A projector or secondary display output window. Managed in *Output Manager* (Ctrl+Shift+O).

**Warp** — Geometric deformation of the output (4-corner quad or N×M grid) to correct projection on non-flat or oblique surfaces.

**Blend** (*edge blending*) — Progressive edge attenuation to blend two adjacent projectors seamlessly.

**Zone** — Sub-rectangle of the global render, assignable to an output slot (multi-zone mapping). Edited in *Surface Editor* (Ctrl+Shift+S).

**Gizmo** — 3D manipulation handle in the Viewport (translation arrows, rotation rings, scale cubes).

**Image effect** (*compositor*) — Processing over the whole picture (bloom, blur, colours…). Effects are chained in the *Compositor Stack*.

**Render target** (RT) — Picture kept in the memory of the graphics card, drawn before it is shown.

## External

**MIDI Learn** — Listening mode for creating a MIDI binding. The next received message (CC or Note) is bound to the target.

**Binding** — Persisted MIDI assignment (type, CC/Note number, channel, DAG target or fader/trigger, min/max).

**OSC** (*Open Sound Control*) — Network control protocol (addresses like `/my/path/42`).

**Art-Net**, **sACN** (E1.31) — The two ways to carry DMX over a network. Art-Net counts its universes from 0, sACN from 1.

**Spout** / **NDI** — Sharing the picture with other applications: Spout on the same Windows PC, NDI over the network. The delivered program includes neither library, so these outputs send nothing.

## Interface (ImGui)

**Dockspace** — Dock grid accepting panels. Drag-and-drop to rearrange.

**Modal popup** — Blocking dialog (About, Settings, Recover Autosave, Save as Preset, Edit Comment, etc.).

**Selectable** — Clickable list item (presets, nodes in hierarchy, assets).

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

- Check that the scene holds a **lamp** (`LightNode`, `LightRigNode`) or surroundings (`EnvironmentNode`): without light, objects are black.
- Press **Home** to put the camera back.
- Tick **View → Use Editor Camera**: the 3D view then shows the working camera instead of the one of the scene.
- When a set plays, its last segment may end in black (`fade_out`): press **Stop** in the Set Editor.

### Objects gradually disappear / 3D render degrades

This was corrected; no case is known since 3.6.1. If it happens, close the outputs (**Stage → Output Manager → Remove**), start the Studio again, and report it with the log `%APPDATA%\BBFx\bbfx.log`.

## Audio

### Status bar shows *"Sound input: OFF"*

- No `AudioCaptureNode` in the graph. Create one and link it to an `AudioAnalyzerNode`.
- BBFx listens to the default audio input of Windows: check it in the sound settings.
- Verify the system grants access to the device (Windows → Privacy → Microphone).

### The beat does not flash in Performance Mode

- Check a `BeatDetectorNode` is linked to the `AudioAnalyzerNode`
- Adjust `sensitivity` in the Inspector
- Without a detector, the tempo is the one of the timeline

## MIDI

### Status bar shows *"MIDI: Off"*

- No MIDI device detected. A device can be plugged in at any time: it is recognized within a few seconds. Another program may be holding it: close that program.
- In the console: `dbg.midi_devices()` lists devices; `dbg.midi_open(0)` opens the first one.

### I move a MIDI knob, nothing happens

- Check in **Connect → MIDI Activity** that messages arrive (they should appear in the log).
- If yes but no effect: no active binding. Open **Connect → MIDI Mapping**, inspect the bindings table, or run **MIDI Learn** on the desired target.
- A binding made on a channel answers only to this channel.
- A control linked to a fader or a pad answers only in Performance Mode.
- Bindings have **Min/Max** — if both are 0, the value does not move.

### MIDI bindings are lost at the next launch

- Bindings are saved in the project: save it (**Ctrl+S**).
- To use them in another project: **Connect → Save Mapping As...**, then **Connect → Load Mapping Preset ▶**.

## Node Editor

### *"Smart wire: no compatible ports"*

Ctrl+L tried to auto-link two selected nodes, but no compatible port pair was found. Create the link manually (drag from one pin to the other).

### Ctrl+V pastes nothing

Nothing was copied: select nodes in the Node Editor, then **Ctrl+C**. When the Timeline has the keyboard, **Ctrl+C** and **Ctrl+V** deal with keyframes.

### The selection rectangle does not appear

The rectangle is triggered by click-drag in an **empty** area (no node or link under the cursor). Dragging over a node moves it instead of selecting.

## Outputs (v3.4)

### No render on the open output window

- In **Output Manager**, check its **Monitor**, then click **Fullscreen**.
- In **Master View**, check that the output is not hidden.
- From the console: `dbg.output_list()` to list slots
- Try a warp reset: `dbg.output_warp_reset(0)`
- Press **F11** to toggle fullscreen / windowed

### The projected picture is cut on the sides, or at the top and bottom

An output fills its screen without distorting the picture: when the two shapes differ, the edges that overflow are cut, as in the 3D view. To choose the part shown yourself, assign a **zone** to this output: a zone fills the output exactly.

### Output image upside down or distorted

- In **Output Manager**, click **Reset Warp** and **Reset Grid** for this output.
- **PANIC Warp** puts back the corners of every output; **Ctrl+Shift+1** (PANIC ALL) resets everything.
- Check the direction of the screen in the display settings of Windows, and the menu of the projector.

### Crash when adding a 2nd or 3rd output

- Update the driver of the graphics card: each output is a window drawn by OpenGL 3.3.
- Join to the report the file left in `%APPDATA%\BBFx\crashes`.

## Lights

### A real lamp stays dark

Look at these in order:

1. The menu bar says **Lamps on**. Otherwise: **Connect → Lights**, then **Send to the lamps**.
2. **Blackout** is off and **Master** is up.
3. **Boxes** holds a line for the universe of the lamp, with the address of the box. **Box universe** is the one written on the box: Art-Net counts from 0.
4. The lamp has the channel mode and the address shown in **Rig**.
5. The PC and the box have addresses of the same range, and the firewall of Windows lets BBFx through.

### The lamps of the picture are lit, but no beam shows

- **Connect → Look → Image** must be on **High dynamic range**.
- Raise **Beam** on the lamps, or add a **FogNode**.

### Nothing arrives from my lighting desk

- Tick **Boxes → Listen to what arrives**: the panel shows each source, or says what prevents it.
- When the desk is a program of the same PC, send to the address the panel gives (`127.0.0.2` on Windows).

## Performance and FPS

### Very low FPS (< 30)

- **Connect → Performance Meter** says what costs the most (chapter 26).
- **Settings**: lower **Render scale**, or tick **Lower it when the graphics card falls behind**.
- Turn off the nodes you do not need in the **Effect Rack** (**F9**).
- Heavy shaders: in the `ShaderFxNode` Inspector, reduce `complexity`, `octaves` or `iterations` when the shader has one
- Too many image effects: turn them off one by one in the **Compositor Stack** (**O** button)

## Projects and files

### A project does not open, or opens incomplete

- An unreadable file is refused and the current project stays in place.
- An incomplete project opens with a list of what is missing. The nodes concerned are kept and come back with the plugin or the file.

### I cannot find my presets

They are in `Documents\BBFx\presets`, and under **My Presets** in the Preset Browser.

### Video export produces frames but no .mp4 file

An MP4 file needs `ffmpeg` on this PC: `winget install ffmpeg`, then start BBFx again. Without it, the export writes images and the sound (`sound.wav`) in a dated folder. Once `ffmpeg` is installed, they can be put together:

```
ffmpeg -framerate 60 -i frame_%06d.png -i sound.wav -c:v libx264 -pix_fmt yuv420p film.mp4
```

## Misc

### A panel disappeared, I cannot find it

Every panel can be re-opened from **View**, **Connect** or **Stage**. Use the F2-F8 shortcuts for the main ones.

### The theme / some colours look wrong

The theme is not user-configurable. If some elements are miscoloured, it is likely a bug — a corrupt `imgui.ini` may be the cause (deleting `%APPDATA%\BBFx\imgui.ini` restores the default layout).

### The manual mentions a feature I cannot find

- Check you are in version **3.9.0** (**Help → About**)
- Some features are only available in specific modes (e.g. **Performance Mode** → triggers / faders)
- Report through the project's channels

## Plugins (v3.5)

### A plugin fails to load with "sandbox violation"

The plugin used something no plugin may reach: `io`, `os.execute`, `debug`, `require("ffi")`… It stays stopped. **Plugins → Errors** (**Ctrl+Shift+E**) gives the detail; its author must change it.

### A plugin that worked before finds `nil`

Since 3.6.1 a plugin receives only a written list of functions. If a plugin used a class of the engine (`bbfx.Animator`, `bbfx.Engine`, a node class), it must be changed by its author: the node it declares receives `self`, which gives its name, its ports and the objects linked to it.

### Installed plugin nodes do not appear in the menu

- Turn the plugin on: tick its box in **Plugins → Manage...**, its word becomes **ENABLED**.
- Its nodes are in **Create Node → Community**.
- After a change to the plugin, use **... → Reload**.

### Community Browser shows "Community index load failed"

- Check the internet connection, and the access to `raw.githubusercontent.com`.
- Without a connection, the list read last time is shown (`Documents\BBFx\.community-cache`).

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
| `dbg.test()` | Internal test suite |
