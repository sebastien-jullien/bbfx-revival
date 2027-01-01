# Changelog

All notable changes to BBFx Revival are documented in this file.

## [3.9.0] - 2027-01-01 — Limelight

Real stage lighting in the 3D scene, and the real lamps on the other side of the cable. This version is a tribute to EREIMUL, a lighting maker in Rennes, and to its ELIDY and PIXELIDY panels.

### Lamps in the scene
- **`FixtureNode`** places up to 128 lamps of one model, in a row, an arc, a circle, a wall or on a truss: moving heads, washes, LED panels, tubes, bars, blinders, strobes. They turn at the speed of their motors, and their channels are those of the real lamp.
- **Beams in the haze**, cut by whatever stands in them, with gobos, prisms, zoom and frost. Every LED of a panel has its own beam: the picture of the panel comes out into the air. Hundreds of lamps at a time; eight of them can cast shadows.
- **The equipment is modeled**: the ELIDY S, Big, Wall, Strip 5, Strip 15 and the PIXELIDY S, ten lamps without a brand, trusses of every shape (`TrussNode`), instruments, musicians, a dancer and an audience.
- **Patterns and pictures on the lamps** (`LightPatternNode`, `PictureLightsNode`): chases, waves, sparkles, spectrum, fire, or any picture or film of BBFx, spread over the real place of each LED. `LightGroupNode` holds several groups under one fader.

### The real lamps
- **The Lights panel** (**Connect > Lights**, Ctrl+Shift+D): a desk with looks that fade into one another, the rig and its addresses, the 512 channels of each universe, the boxes of the network. Ctrl+Shift+B puts everything in blackout.
- **Art-Net and sACN**, sent 40 times a second whatever the picture does. **Nothing leaves the computer until you say yes**, for each project and each computer. The lamps go dark when BBFx closes, changes project or stops suddenly.
- **Flashes are limited to four a second** for the whole light, unless you decide otherwise. This lowers the risk for people with epilepsy; it does not remove it. The guide says what it does not cover.
- **A lighting desk can drive BBFx**, and what it sends can be recorded and played again without it (`DmxTapeNode`).
- **About 2,000 models** from the Open Fixture Library and QLC+. Your own files open too: Open Fixture Library, QLC+, GDTF and MVR.
- The sending was checked byte by byte with a simulated box, on the network of one computer. **It has not been tried on a real lamp yet.**

### Contents
- **A show, Lumière**, with its own music, **fifteen scenes and fifteen effects** of light, six of them made for ELIDY panels, and **three project templates**: two ELIDY Wall panels, a small concert, twenty-five tubes. The gallery now holds 11 shows, 50 scenes and 83 effects.
- Seven more tools for the assistant, 52 in all. None of them can open the sending.

### Changed
- `ArtnetOutputNode` and `ArtnetVideoMapperNode` no longer send by themselves: they wait for the same yes. Projects made before keep their address.
- A series of pictures (`TextureCycleNode`, `TextureSetNode`) now melts from one to the next, and the mist `exp2` is a real one. Projects made before keep the old way.
- F1 opens the documentation.
- `/bbfx/play` with a false value pauses.
- Nothing goes out by MIDI, OSC or Art-Net while a video is being exported.

### Corrected
- Once a show had played to its end, the next content picked in the Gallery did not open, and `--showcase` never went on to the second show. Both dated from 3.6.0.
- **The whole code from before was read again**, and every defect found was corrected, each with its test: time and score, nodes, shaders, sound, video, network, Lua, plugins, panels. A correction that would change the picture of an old project keeps the old way for it; [the documentation](docs/documentation/reference/format-projet.md) lists them.
- **Under a MIDI clock, or when one BBFx follows another**, movements counted in seconds stopped and the score did not play its actions. Both work now.
- The floor mirror shows a lamp at its real place.
- A program started by BBFx and still open after it kept the network ports of BBFx, which then found them taken.
- A MIDI fader learned on the target of a shot, the direction of a lamp or the angle of the copies of a swarm only went from 0 to 1. It now covers a useful range, both ways.
- The Lua console did not show the value of an expression.
- The Performance Meter counted the time spent waiting for a copy of the picture as work of the graphics card. It now shows the work alone.
- On Linux, an accented file name in an archive made by Windows came out unreadable.
- The Asset Browser and the assistant offered, for an object, the shaders that BBFx keeps for itself. Only those made for an object remain.
- In the 3D view, a deformed object no longer takes a click made beside it.
- A program that BBFx refuses on its command port reads the reason before the line closes.
- A long list of the Inspector can be searched.

### For developers
- A complete build takes 42 % less time, with headers read once (`BBFX_PRECOMPILED_HEADERS`).

## [3.8.0] - 2026-12-30 — New Worlds

Six new directions for the picture, a live camera, and the contents that go with them.

### New worlds
- **Tunnels** (`TunnelNode`): an endless tunnel around the view, round, square, star or slit, with bends, narrow passages and waves. Up to four pictures or films run along its walls; its slabs light up on their own notes; it divides, and the music can pick the way.
- **Worlds without end** (`WorldNode`): arches, impossible stairs, a canyon that repeats itself down to the smallest stone, caves, a city, dunes. The way in the middle is always free, and objects, lamps and mist stand inside the world.
- **Fluids** (`FluidNode`): real ink, smoke, thick paint or oil, computed on the graphics card. The music opens eight jets, a film or a camera pushes the fluid, a word or a picture melts into it and comes back.
- **Point clouds**: `GpuParticleNode` shows a place scanned in 3D (`.ply`), turns a film into a relief of points, undoes a shape and puts it back, and follows the current of a fluid. Two clouds come with BBFx.
- **Flat graphics** (`GraphicNode`): discs, stripes, checks, rays with perfectly sharp edges, two shapes that turn over where they cross, a new drawing every bar, a film printed in dots. **Look > Exact colors** shows colors exactly as they were chosen.
- **Volumes** (`FacesNode`): a picture for each face of an object, or a room that seems to open behind it. Three project templates are ready for a projection: a cube, a building, a stage.

### A live camera
- **`LiveCameraNode`** puts a camera of the PC anywhere a video goes. **It never turns on without your agreement**, asked for each project; a light shows that it films, and one click turns it off. Nothing is recorded nor sent. Without a camera, and during an export, a film plays in its place.
- **`SilhouetteNode`** cuts a person out, draws the silhouette or the outline, and measures gestures: how much moves, and where. It compares the picture with the empty stage: no artificial intelligence model.
- The assistant asks before turning the camera on, and before every photo while it films.

### Contents
- **Two shows**: **Vertige**, a fall through a tunnel of films, and **Encre**, a drop of ink that becomes a face, posters and a cloud of points, each with its own music.
- **Fifteen scenes and twenty effects**, in six new families: Tunnels, Worlds, Fluids, Point Clouds, Graphic, Live Camera. The gallery now holds 10 shows, 35 scenes and 68 effects.
- Two tracks, two films, two point clouds and seven models.

### Corrections
- **A lamp that casts a shadow no longer darkens the surface it lights.** The lower the lamp, the more light was lost: 10 % at the usual range, more than half on a very wide ground. Scenes with such a lamp are now a little brighter. Shadows themselves have not moved. In the contents delivered before, the picture as a whole gains 2 levels out of 255 at most; the difference shows on the highlights.
- In the light of a sun, the particles with the look Beads cast huge shadows, and drawing them could stop the picture. They now cast a shadow of their own size.
- A video export could hold one picture without any shadow, lost at random by the driver of some graphics cards. All of them now have their shadows.
- Two exports of the same part now give the same pictures with `PerlinFxNode`, `WaveVertexShader` and `VideoLibraryNode` too: they went on from where they were. `TextureCycleNode` and `MultiTextureBankNode`, in time with the beat, no longer count the jump to the start of an export as beats played.
- A Theora video written without its repeated pictures, as the ffmpeg of Debian does, played too fast: six seconds of still pictures lasted half a second. BBFx now follows the times written in the file.
- With the graphics driver of WSL, the corners of the picture were lit instead of darkened. The picture is now the same as on Windows.
- A swarm that shows a picture as a mosaic covers it exactly. Since 3.6, each copy showed a part slightly off its place.
- A panel or a full screen picture that receives a drawing without a background lets what is behind it show. The **Alpha** of a panel still works after its picture has changed.
- Read-only settings are no longer written in projects.
- The families of the gallery go to the next line instead of leaving the window.

### Tests
- New stages: `tunnel`, `fluid`, `camera`, `points`, `worlds`, `graphic` and `volumes`. The camera is tested with a stand-in: no real camera is turned on.

## [3.7.0] - 2026-12-29 — Internationalization & AI Assistant

BBFx in French and in English, and an assistant that works inside it.

### Two languages
- **The whole interface is in French and in English**: menus, panels, messages, help texts, names of the nodes, of their inputs and of their settings. BBFx starts in the language of the computer; **Settings > Language** changes it at once, without a restart.
- Projects, Lua scripts, OSC addresses and the console keep the technical names: a project made in one language opens unchanged in the other. The technical name shows when the mouse rests on a name in the Inspector.
- Searches understand both languages. The names of the keys follow the language too.
- A language is one file, `resources/lang/<code>.json`. A plugin can bring its own translations. `tools/lang` holds the glossary and the checks.
- The font now has the letters it was missing (œ, Œ, Ÿ).

### The assistant
- **A new panel, Assistant (Ctrl+I)**: ask in your own words, it answers and works in BBFx. It reads the project, looks at the picture and measures it, searches the library, builds and sets nodes, scenes, scores and automation, and finds why something does not work.
- **It uses the subscription you already have**, through Claude Code or Codex installed on this computer. Both are started without their own tools: no file, no command, no Internet. A third choice is an API key, for any service compatible with the OpenAI API, or a model on this computer (LM Studio, Ollama).
- **One answer is one step of the undo history.** **Undo this answer** puts the project back as it was.
- **What cannot be undone asks first**, on a card written by BBFx: opening or saving a file, making a video, changing an output, running Lua code. In Performance mode, everything that changes the picture asks too; this can be turned off.
- Deleting a file, installing a plugin, publishing, remote access and keys stay out of its reach.
- Conversations are kept, can be searched, renamed, pinned, saved as text, and go on after a restart.
- Off by default. Without it, BBFx opens no more connection than before.

### BBFx from another AI program
- **`bbfx-mcp`** gives the same 44 tools to any program on this computer that speaks MCP. Off by default; **Settings > Assistant > Copy the MCP configuration** writes what the other program needs. No other computer can enter.
- **Stage > Network** shows what these programs asked for.

### Help
- **Help > Documentation** opens the whole documentation inside BBFx, in French, with a search. The assistant opens it at the right page.
- The documentation shows the French interface, with the technical name of every node, input and setting beside it.

### Corrections
- The names of a song's parts (Verse, Chorus…) are written the same way in every panel, in the language of the interface. Chords and sections are found by either name.
- The settings of image effects have readable names instead of the names of their shader variables.
- **A light you add lights the object.** It arrived inside the object at the center of the scene and lit almost nothing. It now arrives at the upper right, in front of it, aimed at the center, whether you add it or the assistant does. Existing projects, ready-made contents and scripts do not change.
- **A setting shows the value in use.** When a fader, a pad, the Timeline or a link moved an input, the setting of the same name kept its old value in the Inspector and in the saved project. The **Visible** box of an object says what is seen, and returns to your choice when its link is removed.
- On a very busy PC, an export gave up on a video picture that took more than five seconds to come, and the video then stayed one picture late until the end. The export now waits for it.

### Tests
- New stages: `language`, `texts`, `assistant`, `answers`, `bridge`, and the interface, the panels and the shortcuts once more in French. The assistant is tested with a stand-in program and a stand-in service: nothing goes to the Internet.

## [3.6.2] - 2026-12-28 — Linux

Corrections, and BBFx on a second system.

### Linux
- **BBFx runs on Linux**: Debian 13, Ubuntu 24.04 and later, on X11 and on Wayland (through XWayland). Same program, same shows, same project files. One archive to unpack, nothing to install in the system.
- Files go to the documents folder and to `~/.config/BBFx`. The GitHub token and the paired PCs are encrypted with a key kept by the keyring of the desktop; without a keyring they are not kept.
- A content is found whatever the capital letters of its name, as on Windows. Folders are read in the same order on both systems, and particles draw the same lots: a show gives the same picture.
- **Open them with this BBFx** opens `.bbfx-project` files and `bbfx://` links from the desktop. An abrupt stop leaves its trace in `crashes`, as a text file.
- `bbfx-studio`, `bbfx`, `run-demo.sh` and `bbfx-tests` work from the repository, with the same options. The continuous integration builds and tests both systems.

### Projection
- **Picture size**, in the Output Manager: the picture sent to the projectors no longer depends on the size of the BBFx window. By default it takes the size of the largest output, up to 1080p; 720p, 1080p, 1440p and 4K can be chosen. A line tells when an output receives a smaller picture than its own size.

### Keyboard
- **Ctrl+Z and Ctrl+Y always answer.** A field that held the keyboard without anything typed in it kept them for itself: nothing was undone.

### Links
- A `bbfx://` link that starts BBFx shows its question in front: the Gallery used to cover it.

### Files
- An animated GIF that cannot be read to its end is refused, instead of being read as if it were whole. A folder given in place of a picture, a song or a text file is refused the same way on both systems.

### Export
- **The sound of an MP4 keeps its loud hits as they are.** The AAC encoder of ffmpeg replaced their noise with a synthetic one, sometimes louder than the song: a hit could click.

### Tests
- The ten technical examples are held to 60 frames per second, like the eight shows: 20 checks in the `rate` stage. New stages `picture` and `keyboard`.

### Code
- `StudioApp.cpp` and `Debugger.cpp`, the two largest files, are divided by subject, without any change in what they do: `StudioProject`, `StudioNodeTypes`, `StudioDialogs`, `StudioTests` and `Autotest`.

## [3.6.1] - 2026-12-26 — Corrective

Corrections only.

### Safety
- **The Lua code of a project no longer runs without an agreement.** A project whose nodes hold code never allowed on this PC opens with this code stopped, and asks. Code delivered with BBFx, written here or already allowed runs as before.
- **Plugins** reach only a written list of functions: calculations, pictures and their own node without any permission, the rest with the permission that names it. Before, a plugin without any permission could reach the engine, replace the code of a node or write a file.
- The files a plugin reads stay in its folder, in the contents of BBFx and in `Documents\BBFx`. A preset is opened by its name, never by a path.
- **Every installation shows the permissions first**, from the Community Browser and the command palette too, over a secure address and after comparing the SHA-256.
- Internet addresses are limited to `http` and `https`; a redirection cannot leave `https`.

### Projection
- An output shows the same part of the picture as the 3D view, without distortion, on every screen shape. The small views of the Output Manager and of the Master View show exactly what is projected.
- A zone placed at the top of the plan projected the bottom of the picture. It now projects the top. Zones placed with an earlier version keep the picture they projected.
- **An open output no longer slows BBFx down.** Every output used to wait for its own screen, after the main window had waited for its own: 42 frames per second with two outputs, 60 now.

### Files
- Projects and settings are written to the disk before they replace the previous file: a power cut leaves one or the other, never a half-written file.
- Two BBFx open at the same time no longer share the same automatic backup.
- After an abrupt stop, the state of the program is kept in `%APPDATA%\BBFx\crashes` (the five latest ones).
- An error while a panel is drawn no longer stops the program.
- A plugin or a script that gives a text where a number is expected no longer stops the graph.

### Smoothness
- **Adding a model, surroundings, particles or an effect during a show no longer stops the picture.** Large pictures go to the graphics card in slices, and shapes are computed beside. Before, some of them froze it for up to three tenths of a second.
- **The first launch prepares the graphics card once**, with a bar, in a few seconds. The next ones find everything ready: until now, the programs that were kept were never read again.
- The interface takes a third less time with two hundred nodes.
- **Swarms**: only the copies in sight are lit. A dense field is up to eight times faster.
- **Melting drops** (sculpted shapes): twice as fast. Ignition and Organique, the two heaviest shows, now hold 60 frames per second from start to end.
- A deformed copy waits for the pictures of its model instead of appearing white.

### Work that was lost
- The **parent** of an object, the preset **wheel** and the **crossfader** of the Performance Mode come back when a project is opened.
- **Several effects on one object** (deformation, shader, texture, material) stay together: turning one off, or removing it, gives back what was under it.
- A plugin is never removed without a question, from the command palette either. **Play Set** asks whether to save the project in place.
- A project keeps the date it was created, and lists the videos and shaders it shows.
- **BBFx could freeze at random while drawing**: the graphics driver compiled programs beside the picture and waited for itself. It no longer does.

### Outputs and 3D view
- The **Custom Camera** of a zone shows its own picture. **PANIC Warp**, **Reset Warp** and **Reset Grid** can be undone.
- A warp turned on with four corners in place no longer moves the picture.
- In a narrow 3D view, a click falls on what is under the mouse, and an object dropped above the horizon lands in front of the camera.
- The **G**, **R** and **S** keys do what they say whatever the tool of the bar, and a rotation circle is taken by its circle.

### Performance Mode and set
- A **Momentary** pad holds with the keyboard. **PANIC** also removes a preset launched by the wheel. The menu of a pad can give it a **Chord**. A preset launched by a pad goes to the selected object.

### Graph and nodes
- Two value links to one input no longer stay drawn. **Enable** and **Disable** apply to every selected node. The `enabled` box and the `enabled` input always say the same thing.
- A node linked to several objects no longer runs several times faster.
- **WaveVertexShader** bends the object linked to it, whatever it is. It showed an ogre head in its place: a project made before 3.6.1 keeps it, and **Model** gives the choice.
- **TextureBlendNode**: `mask_invert` inverts the mask, and the mask counts in every mode.
- **SpectrogramTextureNode** draws the sound of an AudioAnalyzerNode too. **MultiTextureBankNode** has one output per slot.
- **LFONode** on the beat no longer jumps. **TriggerNode** and **BeatTriggerNode**: `gate` and `phase` follow the settings.
- **ParticleNode**: 0 stops the particles, -1 gives back the rate of the model. In a project made before 3.6.1, 0 still changes nothing: **Rate 0** gives the choice. **TheoraClipNode**: `time_control` accepts 0.
- **ShaderFxNode** stays over its object. Changing the material, linking a picture or changing the model used to remove it without a word. It reads the picture of the object as it is now, and a plain white when there is none, instead of a yellow and black checkerboard. `time` drives the shader.
- **Art-Net**: a node turned off sets its channels to zero, and an RGBW LED is never cut between two universes.
- Colors and vectors of an older preset reach the node. A personal preset named like a delivered one shows beside it.
- A microphone plugged in after the node is heard at once.

### Image effects and materials
- **MotionTrail** leaves a trail, **ASCII** writes characters, **DOF** blurs by distance. Before, they did none of it.
- `BBFx/Chrome` and `BBFx/Reflective` reflect a picture instead of showing yellow and black. The material lists no longer show the internal materials of the program.

### Plugins, command line and texts
- `--install` no longer stops BBFx abruptly with a plugin that loads a material. The `bbfx-studio` launcher passes every option on, and accepts a full path.
- `dependencies` of a manifest is followed: the plugins it names start first.
- `bbfx://run/<plugin>/<node>` adds the node. `bbfx.ui.image` shows a picture that nothing had loaded yet.
- **Undo History** goes where you click. **Auto-map all** gives one control to each port. **Mapping preset** shows with any controller.
- The manual, the guided tour and the first show guide name the buttons and the settings as they are.

### Shows, effects and exports
- **Changing a speed while it plays no longer makes the picture jump**: light rigs, ribbons, sculpted shapes, swarms, text, orbiting cameras and LFONode go on from where they are. A movement counted in beats falls back on the beat by itself.
- **Exporting the same part twice gives exactly the same files.** 3.6.0 announced it, but cameras, particles, ribbons, videos and the Glitch effect kept something from before the export. In a picture narrower than 1024 points, some of the particles computed by the graphics card could also fall a little behind. A node that counts (AccumulatorNode, TriggerNode) keeps its count.
- A picture captured from the console is never covered with small squares any more: with other 3D programs on the graphics card, it happened once in tens of thousands.
- A preview or a capture taken while an export starts no longer shifts the film by one picture.
- **Every effect listens to the music.** Nine did not: Endless Echo has a new `Bass` control; Comic Print, Rose Light, Halo Ring, Laser Fan, Searchlights, Hologram, Projected Statue and Video Word have a new `Kick` control. At 0, they are as before.
- Every control of every scene shows. `Speed` did nothing in Crystal Cave and Glass Knot; `Density` and `Deform` were too weak in Video Temple, `Density` in Fractal Garden.
- Light beams no longer show a woven pattern in the new rendering.

### Contents
- The sculpted tunnel of Organique no longer ends in the middle of a fold: at moments, its edge was ragged.
- `retro_arcade`, `wave_morph`, `multibank_chamber` and `vj_complete_show` show what their description says. `datamosh`, `glitch_fx`, `motion_trail` and `pixel_sort` work on a picture instead of a checkerboard.
- **Technical examples**: the waves of Mesh and Deformers, Shader Lab and Full VJ Graph bend their knot and their sphere, and the particles of four examples follow the beat.

### Delivery
- The licenses of all the libraries come with the program, in `licenses`.
- The README announces what is delivered: Windows, OpenGL.
- **The launchers and the acceptance suite are in the repository**: `bbfx-studio.ps1`, `bbfx-studio`, `bbfx` and `bbfx-tests.ps1` start from its root. They find the CMake of the PC (3.25 or later) when `extern/cmake` is not there.
- **All the guides are in `docs/`**: first show, why BBFx, plugins, gamepads, security, community catalogue, illustrated catalogue, and the complete documentation in French with its pictures (`docs/documentation`).
- The README, the manual, `USAGE.md`, `architecture.md`, `dependencies.md` and the guides were compared with the program line by line, and corrected. The history of the versions has its own page, `docs/history.md`.
- The Lua demos of `lua/demos` start again: several called functions that no longer existed.
- Community catalogue: each entry gives an `https` address and its SHA-256, written by the continuous integration when a plugin is merged.
- `gem.obj`, the model of an import example, was missing from the repository.
- Windows installer (NSIS): the file associations are written with their exact registry keys.
- The project compiles again on a PC that has never compiled it: the recipe of `kubazip`, a library whose author re-issued the 0.3.6 archive, is in `vcpkg-ports`.

## [3.6.0] - 2026-12-25 — Showtime

BBFx plays the music, follows a score, and comes with shows worth watching.

### Watch
- **Gallery** at startup: eight shows, twenty scenes and forty-eight effects, with moving previews. One click plays them full screen.
- **"How it's made"** opens the real project of a show, commented step by step. A guided tour explains the program in six steps.
- **"Your Music"**: drop a track, BBFx writes a whole show for it. `--showcase` plays every show without end.
- Shows: Ignition, Cathédrale, Néon 2084, X-Ray Day, Nuée, Organique, Régie (played live), Façade (projection mapping).

### Music and score
- WAV, FLAC, MP3 and Ogg tracks, played by BBFx. The sound card gives the time: picture and music never drift apart.
- Tempo, first bar, drums and parts are found automatically, and can be corrected by hand.
- **Score**: colored sections on the Timeline call scenes, transitions, camera shots and patterns, on the bar.
- **Scenes**: a scene that sleeps costs nothing. Eight transitions. Scenes can be saved and played from the pads.
- Step sequencer, and actions triggered by a beat or a detected drum hit.
- The Timeline zooms around the mouse, out to the whole show at once.

### Picture
- **High dynamic range** rendering: glow, twelve color moods, film grain, vignette, smooth edges. New projects use it; older ones keep their look until you change it.
- **Physical materials**: metal, roughness, relief, varnish, glass. Thirty-one ready to use, twelve surroundings that light and reflect, a mirror floor. The Material Editor sets them all.
- Soft shadows, visible light beams, fog on the ground, light rigs of up to sixteen lamps.
- **Camera shots** chained on the bars: orbit, travel, crane, shoulder, path, with depth of field and motion blur.

### Matter
- **Swarms** of up to 20,000 objects, **500,000 particles** computed by the graphics card, that take the shape of a model, a text or a picture.
- 3D text, light ribbons, twelve sculpted shapes, seven deformations, two new image effects (Glitch, Comic).
- A picture can be projected onto an object from any light or object linked to it.
- **Video on objects**: beat-synchronized playback, jumps, repeats and reverse, green-screen keying, tube and LED screens. MP4, MOV and WebM files are converted on import.

### Play
- **Take**: record what you play, replay it, export it as a video or turn it into automation lanes.
- **MP4 export** with the music: whole show, one section, some bars or a seamless loop. `--render` does it from the command line.
- **Shared show**: two BBFx, or up to five, find each other on the network and play the same show, paired with a code.
- Commands from another PC, off by default, with a password that never travels. External MIDI clock.

### Speed
- Unchanged calculation nodes rest, graphics programs are kept from one start to the next, videos are converted by the graphics card.
- **Models, materials, pictures, videos and surroundings load in the background**: the show goes on, and what was on screen stays until the new one is ready.
- The editor itself is lighter: every panel open costs a few milliseconds, with hundreds of nodes too. A graph seen from afar no longer writes what nobody could read.
- During a transition, a scene that does not show is no longer drawn. The particles of a sleeping scene sleep too.
- **Performance Meter**: what each node, effect, drawing step and panel costs. Optional adaptive picture size.
- An impossible number (division by zero) stops at the first input and is reported once.

Processor time of one frame, in milliseconds, measured with the same scenes on the same PC (60 frames per second leave 16.6 ms):

| Scene | Editor, 3.5.3 | Editor, 3.6.0 | Performance Mode, 3.5.3 | Performance Mode, 3.6.0 |
|---|---|---|---|---|
| Empty scene | 1.90 | 1.10 | 0.68 | 0.62 |
| 25 painted textures | 2.22 | 1.49 | 0.42 | 0.61 |
| Spectrogram | 1.97 | 1.16 | 1.04 | 0.65 |
| One 1080p video | 1.98 | 1.19 | 0.54 | 0.63 |
| Four 1080p videos | 4.58 | 1.49 | 3.39 | 0.66 |
| 500 nodes | 11.91 | 6.84 | 0.56 | 0.70 |
| 100 objects | 6.58 | 4.74 | 0.55 | 0.95 |
| `demo_vj_full` | 5.70 | 4.13 | 1.09 | 0.90 |
| `demo_video_wall` | 4.39 | 2.92 | 0.31 | 0.29 |
| `demo_shader_lab` | 5.23 | 3.98 | 0.69 | 0.68 |

Without the editor, a light scene can cost a fraction of a millisecond more than before: that is the price of the new rendering chain.

### Behavior changes
- The lists of materials show only those that come with BBFx, those of a plugin and yours, no longer the copies that nodes make for themselves.
- The gallery opens at startup (Settings can turn that off). `File > Open Demo` is now `File > Technical Examples`.
- The Preset Browser shows effects and scenes first; the presets from before 3.6.0 are under "Classics".
- `Network Sync` is replaced by the `Network` window.

### Fixed
- Changing the fog or adding a light could turn an object white, or stop the program.
- A video export plays the bars before the chosen part first, without writing them: trails and particles are already there on the first picture. The show then goes back to where it was. Exporting the same part twice gives exactly the same pictures.
- Opening a video for the first time no longer stops the picture, and is ten times quicker.
- A video still being converted no longer appears in the Asset Browser.
- In the new rendering, the particles from before 3.6.0 keep their colors instead of adding up to white.
- In the new rendering, light falls where it should on the cube and the two geospheres. Their files have had wrong normals since 2006; older projects keep the picture they had.
- A new camera node shows the whole object instead of starting inside it, whatever its mode: it looks at the middle of the object, from a distance that fits. `dolly_zoom` really keeps the size of the object while the camera moves. The horizon stays level when the mode changes. Cameras of older projects do not move.
- The node of the project clock can no longer be deleted from the console, which closed the program. Loading a preset after `dbg.test()` no longer closes it either.
- `--d3d11` is an option of `bbfx.exe` only: the Studio says so and starts, instead of stopping.
- `bbfx.RootTimeNode()` returns the clock of the project instead of making a second one. Both Lua examples of the README now run as written.
- An `AccumulatorNode` made by a script stays in the graph: Lua no longer destroys it on its own.
- Opening a project with an animated character just after leaving a scene could fail to prepare its material.
- A video with a reversed twin could stay on a green picture when a technical example was opened again.
- A long hitch no longer shifts the beat when BBFx follows a MIDI clock.
- A replayed take pauses at the exact place, even when the PC is too slow for the show.
- Moving the 3D view, or pressing Home, while a show drives the camera no longer stops the program. A deleted camera node always gives the view back to the editor, even with several of them.
- The previews of the gallery and of the materials show their own picture, never a piece of the 3D scene.
- Undo after typing a value with a double-click goes back to the value before the first click.
- Surface Editor: clicking a zone no longer moves it, its settings fit in the window, and moving, resizing or renaming a zone can be undone.
- `Target Entity` shows the linked object on every effect, and is gone from the nodes that have no target.

## [3.5.3] - 2026-12-23 — Stabilization

Corrections only. What was announced and did not work now works; what cannot work yet is no longer offered.

### Engine
- Each node is computed exactly once per frame, in dependency order (up to 5 times before). A loop advances by one step per frame.
- The `enabled` port is the only source of a node's state; a disabled node withdraws its effect.
- A node in error is reported and isolated instead of stopping the graph.
- Node names with spaces or accents, file names with accents, and big graphs are supported. Boost is no longer needed.

### Projects
- Everything is saved and restored: node state, outputs, warps, blends, zones, pads, faders, wheel, bindings, groups, comments, view, automation, chords and their snapshots.
- Safe save (the file is replaced only once complete), backup of projects from an earlier version, report of what is missing at opening, nodes of a missing plugin kept.
- Save / Don't save / Cancel before leaving a modified project. Autosave beside the project, recovery after a crash.
- Undo covers deletion with links and settings, transforms, parameters, groups, automation, PANIC.
- Renaming a node keeps its faders, pads, automation lanes, chords, bindings, group and comment.

### Presets, templates and demos
- The 100 presets, 17 templates and 10 Studio demos have been corrected and looked at one by one. The 22 script demos all run.
- Shaders, textures, particles and compositors named by a preset exist; missing media created.

### Audio, tempo, video
- Capture without gaps, spectrum, beat detection and level meters; BBFx works without any audio input.
- One tempo everywhere. Below 10 frames per second the tempo stays exact and animations slow down.
- Video follows the show time: exact speed, loop, reverse, pause, first frame shown. Several videos at once. The file of a video node can be chosen in the Inspector.

### Performance mode and control
- Pads, pages, momentary mode, macros, faders, crossfader and wheel do what they show. PANIC returns to the rest state and can be undone. PANIC ALL also resets warps and blends.
- MIDI: hot-plug, device remembered by name, output opened on first message, clock, learn for pads, faders and ports. OSC input shared by several nodes.
- Shortcuts follow the keyboard layout and never act while typing. **Escape no longer closes the Studio.**
- The grid, handles and selection outline of the editor never appear on outputs, in Performance Mode or in an export. A scene with a single material no longer disappears when an output opens.
- **Image effects work again and show everywhere**: 3D view, Performance Mode, outputs, screenshots, export. Every setting of an effect is an input of its node (graph, timeline, faders, MIDI). The Compositor Stack orders, solos, adds and removes them.
- **Set Editor**: a segment opens a project, plays its transition (cut, crossfade, from or to black) and sets the tempo; sets are saved as `.bbfx-set` files.
- Automation lanes, faders and learned MIDI knobs take the range of the input they drive: a full turn for a rotation, not 0 to 1.
- Resizing the window or entering Performance Mode while an image effect is active no longer crashes the program.
- Outputs: reopened as saved, correct image and corrections, screen unplugged during a show.

### Plugins
- Nodes, presets and scenes of a plugin are really created. The three shipped plugins work. Subgraph, scene and output template export produce a plugin that reloads.
- Reinforced sandbox: no file, network or account access without permission.

### Delivery
- The program starts from any folder and never writes in its own folder: documents in `Documents\BBFx`, settings and log in `%APPDATA%\BBFx`.
- Image export with an exact time step, at any size, from the play position. An existing export is never overwritten.
- One take = one dated file. Every setting of the Settings window has an effect.
- The local command port (33195) is limited to this PC and can be turned off. The GitHub token is encrypted.
- `bbfx://` links and project files are associated only on request, or by the installer.
- Self-contained ZIP package, program icon and version.

### Behaviour changes
- Settings that depended on the number of computations per frame were converted: shipped contents keep their look; personal projects that used a node several times per frame can look slower.
- Network sync between two BBFx is hidden until 3.6.0, where it comes with a password.
- Replaying a take in the Studio, video export with sound: 3.6.0.
- Plugin sandbox: classes giving access to files, network or the online account are no longer available; `string.dump` is removed.
- The scale tool moved from **R** to **T**; duplicates are named `_copy`.

### Quality
- `bbfx-tests.ps1`: the whole campaign in one command, Debug and Release, about 2,400 checks, plus real clicks and keys through the ImGui Test Engine. Memory checked with AddressSanitizer.

## [3.5.2] - 2026-05-11 — VJ Reference Edition

### Added
- **14 new DAG nodes** (FullscreenOverlay, TextureCycle, TextureBlend, VideoCrossfade, VideoLibrary, BillboardLayer, JoystickRouter, MaterialAnim, TextureFeedback, VideoSlicer, MultiTextureBank, NoiseTexture, SpectrogramTexture, ArtnetVideoMapper, MaterialBridge, Grayscale) — **64 registered node types** total (Syphon SKIP: Apple IOSurface only)
- **Fanions parity** preset `fanions_dans_la_plaine.lua` reproducing the historical 2006 `setFanions.textures.lua` (screen-aligned FullscreenOverlay + gray/color TextureCycle + vertical mask sweep TextureBlend + Theora VideoCrossfade, joystick-routed)
- **LearnPanel** unified MIDI/Gamepad/Keyboard learn (LearnBindingManager + live poller)
- **AssetManifest** with SHA-256 asset/video resolution from CDN cache (Heritage Pack gray/color textures + VJ video loops)
- Live Lua REPL
- 100 presets + 17 scene templates
- DAG patterns: `material_out`/`texture_out` ParamSpec mirrors, entity-link `material_source` ports, cross-class `mApplySeq` cascade, universal `enabled` DAG port on every node

### Removed
- FullscreenOverlay `camera_locked` mode (never rendered — circular billboard↔camera reference) — see Lot AW
- VideoLibrary `volume` param (TheoraClip decodes video only, no audio) — see Lot AW

#### Lot AW (post-release functional audit) - 2026-05-30

##### Fixed
- **59/59 dead controls/stubs wired**: Mixer `weighted` mode + weight ports, Splitter dynamic outputs, Accumulator min/max/wrap/reset, NoiseTexture real Gustavson simplex + lacunarity/persistence, BeatTrigger subdivision + attack ramp, Math `noise` op, Skybox real skybox/color/gradient, Camera transitions armed, TextureBlitter RGBA + 6 patterns, LFO/Ramp `beat_sync`
- **TextureFeedback** real CPU feedback loop (256² accumulator with decay/zoom/rotation trails)
- **ArtnetVideoMapper** real RTT readback + `readback_rate_hz`
- LearnPanel live MIDI/gamepad/keyboard poller, MIDI learn outside Performance Mode
- CompositorStack real delete, NodeEditor "Save as Preset" serializes real params, undoable ParamSpec edits (EditParamCommand), Art-Net POSIX send path

##### Added
- **+68 anti-regression tests** (`dbg.test()` 378 → **446 PASS / 0 FAIL**); studio + headless build, 0 warnings

### Statistics
- 14 new DAG nodes (64 types total), 100 presets + 17 templates, **446 tests PASS / 0 FAIL**, build studio + headless exit 0 / 0 warnings
- 250 iterations, 36 lots (A-AJ), 8 sprints — RELEASED FINAL 2026-05-11

## [3.5.1] - 2026-04-28 — Asset Library & Polish

### Added
- **Professional asset library**: 32 procedural meshes (≥25 req), 58 shaders (≥30), 29 PostProcess effects (≥22), 23 particle templates, 8 VJ materials + 5 skybox, 14 scene templates, 6 camera modes + transitions
- **PostProcessStack**: ping-pong RTT pipeline independent of OGRE Compositor (Rectangle2D + direct `_render()`, bypasses CompositorManager / avoids ImGui FBO corruption), feedback `prevFrame` RTT auto-detection
- **AssetBrowserPanel** (~450 lines): 9 sidebar categories, 64x64 grid + list view, instant search, multi-select tags, favorites, drag&drop with 8 typed payloads + double-click (Ctrl+Shift+A)
- **EffectRackPanel** (standalone, ~420 lines): MIDI/Gamepad/Keyboard learn per row + LED feedback, undoable bypass, serialization (F9)
- **CameraNode** 6-mode dispatch (orbit/fly_through/shake/dolly_zoom/track/crane) with smoothstep+Slerp transitions
- **ParticleNode** 8 DAG ports (color/size/velocity/lifetime/emission_rate), signature 2006 ParticleTunnel + 9 other BBFx templates
- GPU shaders: 5 vertex + 8 fragment generators + 7 post-process fragments; ShaderFxNode vec2/3/4 support
- 14 functional scene templates (by music genre + performance presets), 14 enriched composition presets, 93 presets + 6 aliases

### Changed
- MeshGenerator registers 7 canonical procedural meshes at startup; dragon textures + Robot/skybox materials extracted
- Preset deduplication and cleanup (101 → 93 active presets + 6 backward-compat aliases)
- 27-panel UI audit (Lot N): double status bar removed, complete auto-save, persistent docking layout, Console history, dead code removed

### Fixed
- 37 Phase-6 hotfixes: Asset Browser drag&drop audit (isolated nodes now receive `update()`), ParticleNode template-overwrite root cause, Perlin clone material transfer + spherical UVs, viewport camera persistence, mFxHidden flag
- ShaderFxNode BPM fallback (audio-uniform auto-detection → tempo-pulsed envelope)

### Statistics
- ~232 cumulative tests PASS / 0 FAIL, build exit 0 / 0 warnings, 195 iterations (I-1540→I-1735), 15 lots (A-O), 6 phases

## [3.5.0] - 2026-04-18 — BBFx Community

### Added
- **Sandboxed plugin system** (PluginManager/Manifest/Validator/Sandbox with sol::environment isolation, Lua stdlib whitelist, canonical path enforcement, 17 penetration tests PASS)
- **Community Browser** (VS Code Marketplace-style): sidebar filters, grid cards with animated thumbnails, markdown detail panel, CommandPalette (Ctrl+Shift+P)
- **PluginManagerPanel** (Installed/Community tabs, drag&drop ZIP install, Chrome-style permission prompt) + GitHub publish flow (OAuth device flow, fork+branch+commit+PR automation)
- **GamepadManager** next-gen (SDL3): haptic rumble, gyro+accelerometer with Kalman filter, touchpad, LED RGB, battery, GamepadNode with 33 DAG outputs, 3 shipped profiles (PS5/Xbox/SwitchPro)
- **Plugin API Lua 27+ namespaces** (plugin, midi, osc, artnet, textureShare, gamepad, joystick, noise, easing, tempo, timeline, http, websocket, fs, json, ui, media, images, sequences, models, geometry, sdf, fractals, lsystem, renderTexture, frameBuffer, compositor, …)
- HttpClient (libcurl async, SHA256 verification), ZipExtractor (minizip-ng with path-traversal + zip-bomb protection), deep links (`bbfx://`), GitHub ratings overlay
- Content generators: NoiseGenerator, GeometryGenerator, SDFPrimitives + Marching Cubes, fractal shaders, L-system, easing library (30 functions), TempoManager, LuaTimeline
- MeshImporter (Assimp), FFmpegBridge, ImageLoader + SequencePlayer, HotReloader; CLI flags (--install/--uninstall/--validate-plugin/--list-plugins/--export-plugin); 3 example plugins

### Statistics
- 250 iterations (I-1290→I-1539), 23 lots (A-W), **673 automated tests, 0 FAIL**

## [3.4.0] - 2026-04-16 — BBFx Stage

### Added
- **OutputManager** multi-slot architecture (up to 8 independent outputs, uber-shader GL3.3, Win32 native windows, blit-based pipeline)
- **QuadWarp** per-output (4-corner perspective + GLSL distortion, drag handles, keyboard precision), **EdgeBlend** (soft-edge overlap, linear/gamma curves, RGB per-channel), **GridWarp** (NxM control-point mesh distortion)
- **WarpWizard** step-by-step calibration + **SurfaceMap** multi-zone manager (WarpProfile/BlendProfile/GridWarpProfile per zone)
- **SyncManager** network sync (UDP clock protocol, master/slave auto-detect, beat/bar/phase, latency compensation, transport lock) + NetworkPanel
- Output integrations: Spout (TextureShareSender cross-platform), NDI (NdiOutputNode + libndi), Art-Net DMX (ArtnetOutputNode, 8 DAG channels), MIDI Clock output (24ppq, tempo-synced)
- **MasterViewPanel** (mosaic of active outputs, live thumbnails, click-to-select) + SceneSwitcher (ZoneSnapshot capture/apply per zone, crossfade, PANIC restore)

### Changed
- Blit-based rendering pipeline (uber-shader GL3.3 fullscreen quad, Win32 native windows) — works around AMD driver `glBlitFramebuffer`/RenderTexture bug

### Statistics
- 352 iterations (I-938→I-1280 + 11 fix), 17 lots (A-Q) + 62 fix iterations, 34+ automated tests

## [3.3.0] - 2026-04-11 — BBFx Connect

### Added
- **MIDI integration** (rtmidi): MidiDeviceManager (auto-detect, hot-plug, multi-device), MidiInputNode (8 CC outputs + 4 note triggers + clock sync + relative encoder mode + aftertouch), MidiOutputNode (note/CC send + LED feedback)
- **MIDI Learn** (MidiLearnManager singleton with conflict detection, learn from faders/triggers/Inspector/NodeEditor, MidiMappingPanel)
- **OSC control**: thread-safe UdpServer, OscInputNode (glob matching + `/bbfx/set|node|preset|bpm` dispatch), OscOutputNode (rate-limited, delta detection), OscBrowserPanel
- **Dual Output window** (second SDL3 window for projector, 720p/1080p/4K presets, F11 fullscreen, multi-monitor) + OutputPanel preview; NDI output skeleton
- **MappingProfile** class (MIDI+OSC bindings, save/load `.bbfx-mapping`, 3 controller presets)
- Autosave recovery dialog (crash detection via lock file, Recover/Ignore/Delete)

### Changed
- **Performance Mode overhaul**: trigger activate/deactivate with node cleanup, rest snapshot + PANIC restore, ChordSystem ↔ DagSnapshot, trigger menus (Load Preset/Toggle Compositor/Set Param), Quick Assign faders, crossfader lerp fix
- Serialization hardened (macroActions, chord snapshots, MIDI mappings, autosave, link deduplication)

### Fixed
- FX node naming (ColorShiftNode/PerlinFxNode/WaveVertexShader/TextureBlitterNode use instance names), FX cleanup (destroy OGRE clones on delete), ColorShiftNode factory uses existing SceneObjectNode entity

### Statistics
- 224 iterations (I-714→I-937), 14 lots (A-N) + fixes, 101+ automated tests

## [3.2.5] - 2026-04-08 — Performance Pro & Final Polish

### Added
- **Multi-selection** (box select, Shift+click, CompoundCommand delete/copy-paste/align/distribute)
- **Shader Gallery** (animated 64x64 thumbnails, double-click apply) + **Material Editor** (sphere preview, color/texture editing)
- **Crossfader A/B** (DagSnapshot interpolation, auto-crossfade BPM sync, Bounce/Hold) + macro triggers (MacroRunner beat-gated, set_param/wait actions)
- FX Stack in Inspector (Applied Effects: enable/disable/unlink/reorder), quick-add popup (type-ahead, Ctrl+Space), drag-link auto-create, smart wire (Ctrl+L)
- Node comments/groups/collapsed, interactive minimap, ToastSystem, UndoHistoryPanel, preset wheel, auto-assign faders

### Changed
- Infrastructure: Dear ImGui v1.92.7-docking, imgui_test_engine integrated

### Statistics
- **95 automated tests (0 FAIL, 0 SKIP)**, 25 ImGui UI tests, multi-frame Lua coroutine test runner, 20+ dbg automation commands; 89 iterations, 8 lots (B-H)

## [3.2.4] - 2026-04-07 — Asset Pipeline & Visual Application

### Added
- **Unified Asset Browser** with 6 asset types (Meshes, Textures, Particles, Compositors, Shaders, Materials), 64x64 texture thumbnails via TextureThumbnailCache, universal drag-drop with payloads
- **TextureNode** and **MaterialNode** as DAG nodes (entity-link, per-sub-entity save/restore), **ParticleNode** entity-link
- **CompositorStackPanel** (drag-reorder, inline params, solo/bypass)
- Visual texture picker (grid/search/live preview), configurable triggers (chord/enable/disable/preset/reset/compositor) with pages/color/momentary
- Fader learn mode (intelligent labels, ParamSpec range), auto-detect drop on viewport via raycast

### Statistics
- 75 iterations across 11 lots (A-K)

## [3.2.3] - 2026-04-05 — Timeline Automation

### Added
- **AutomationEngine**: per-frame evaluation + DAG injection with multi-mode interpolation (Step, Linear, Smooth, EaseIn, EaseOut, Bezier)
- Automation lanes UI (virtualized rendering), keyframe editing (create/drag/delete, popup, multi-select, quantize, bezier tangents, copy-paste)
- Cue markers with keyboard navigation, loop region, trigger events (chord_jump, preset, enable/disable)
- Real-time recording from faders and Inspector (overdub/replace), LFO generation (sine/square/triangle/sawtooth), chord snapshots with crossfade transitions
- Native multi-target DAG (port multiLink, FX multi-clone from graph, target_entity migration)

### Statistics
- 58 iterations across 9 lots (A-I)

## [3.2.2] - 2026-03-30 — Multi-Object Scene

### Added
- **Scene Hierarchy panel (F8)** with visibility/lock toggles, Blender-style intelligent naming (ogrehead→Ogre with auto-increment)
- Right-click context menus for object creation and FX application, drag-drop mesh/FX from browser to viewport
- Object duplication (Ctrl+D), parent-child hierarchy with relative transforms, cascade FX (multiple FX on one object)
- Unified entity linking for all node types, dynamic target resolution

## [3.2.1] - 2026-03-29 — Interactive Viewport

### Added
- Orbit/pan/zoom camera controller (Alt+LMB/MMB/scroll)
- Ray-query object picking with bidirectional selection sync
- Translation gizmo with axis constraints and undo
- Procedural infinite grid, viewport toolbar (Select/Translate modes via Q/W)
- Safe deletion with full OGRE cleanup, mesh-to-FX auto-linking, "Use Editor Camera" toggle

## [3.2.0] - 2026-03-28 — BBFx Studio Content

### Added
- **41 presets** across 6 categories, **8 procedural fragment shaders**, **13 BBFx compositors**
- **ParamSpec system** with auto-generated Inspector widgets
- Enable/disable nodes with visual [OFF] feedback, preset browser organized by category
- **13 new node types**: SceneObject, Light, Particle, Camera, Compositor, Skybox, Fog, Math, Mapper, Mixer, Splitter, Trigger, BeatTrigger

## [3.1.0] - 2026-03-28 — BBFx Studio++

### Added
- **NodeTypeRegistry**: extensible node type registry with categorized context menu (17+ types in 7 categories)
- **CommandManager**: undo/redo system (Command pattern, stack 100) with Ctrl+Z/Ctrl+Y
- **Commands**: CreateNode, DeleteNode, CreateLink, DeleteLink, EditPortValue, RenameNode, AddChord, DeleteChord, RenameChord, ResizeChord
- **ConsolePanel**: integrated Lua REPL with autocompletion, command history, error display
- **SettingsManager**: persistent settings (auto-save interval, BPM, viewport scale, font size) in %APPDATA%/BBFx/settings.json
- **StudioEngine::captureFrame()**: PNG frame capture via OGRE RenderTexture::writeContentsToFile()
- **LuaAnimationNode::setUpdateFunction()**: hot-swap Lua callback at runtime
- **Animator::renameNode()**: rename nodes with automatic port fullname updates
- **Timeline zoom/scroll/seek**: mouse wheel zoom (10-200 px/beat), Ctrl+drag scroll, click-to-seek
- **Chord editing**: add (+), rename, recolor (ColorPicker), delete, resize by edge drag with beat snap
- **Node duplication**: Ctrl+D single/multi with internal link preservation
- **Flow animation**: animated dots on links via ned::Flow()
- **Bookmarks**: Ctrl+1..9 save / 1..9 restore canvas position/zoom
- **Drag & drop**: SDL_EVENT_DROP_FILE for .bbfx-project, .lua, .glsl, .ogg files
- **Help > About**: version, credits dialog
- **Help > Keyboard Shortcuts**: complete shortcut reference
- **Status bar**: FPS, node count, link count, audio status, dirty indicator
- **lua/studio_chord.lua**: name-based chord activation API for Studio GUI
- Lua-only node types in registry (LFONode, RampNode, DelayNode, EnvelopeFollowerNode, BandSplitNode, SubgraphNode)

### Changed
- **ExportDialog**: now calls captureFrame() instead of logging — export actually produces PNG files
- **InspectorPanel**: Lua editor "Apply" button compiles and hot-swaps callback; rename field calls Animator::renameNode()
- **PerformanceModePanel**: triggers connected to ChordSystem, faders connected to DAG ports, VU meters read AudioAnalyzerNode
- **PresetBrowserPanel**: Quick Access buttons activate chords or instantiate presets
- **NodeEditorPanel**: context menu uses NodeTypeRegistry categories, all mutations via CommandManager
- **ProjectSerializer**: format v3.1 with node positions, chords, timeline, performance config, media; backward compatible with v3.0
- **CMakeLists.txt**: version 3.1.0, 8 new source files

### Fixed
- **Export stub**: ExportDialog::tickExport() was logging instead of capturing frames
- **Lua editor stub**: InspectorPanel "Apply" button was not connected to sol2 compilation
- **Rename stub**: InspectorPanel rename field was only updating UI, not the DAG
- **Performance triggers stub**: buttons were logging instead of activating chord states
- **VU meters stub**: were displaying static data instead of reading AudioAnalyzerNode
- **Quick Access stub**: buttons were logging instead of triggering actions
- **Node positions lost**: positions now saved/loaded in .bbfx-project via GetNodePosition/SetNodePosition
- **Limited node creation**: menu now offers 17+ types instead of 2

## [3.0.0] - 2026-03-28 — BBFx Studio

### Added
- **BBFx Studio** (`bbfx-studio`): GUI application with Dear ImGui (docking branch) + imgui-node-editor
- **StudioEngine**: OGRE renders off-screen to `RenderTexture`, shared SDL3/OpenGL context with ImGui
- **Viewport Panel**: live OGRE render with FPS/resolution/mode overlay, dynamic resize
- **Node Editor Panel**: interactive DAG (imgui-node-editor), link create/delete, node context menu, color by type, selection sync
- **Inspector Panel**: float sliders, enum dropdowns (waveform/interpolation/mode), Lua source editor with error display, ShaderFx uniforms, rename/delete
- **Timeline Panel**: beat/bar markers, animated playhead, draggable chord blocks (snap-to-beat), transport (Play/Pause/Stop/Record), BPM, 8-band spectrum
- **Preset Browser Panel**: filesystem scan `lua/presets/`, drag-to-graph, effect rack with bypass, 8-slot quick access bar
- **Performance Mode (F5)**: fullscreen viewport 80%, 4x4 trigger grid, 8 faders, VU meters, BPM overlay, PANIC button, keyboard navigation
- **ProjectSerializer**: `.bbfx-project` JSON save/load (atomic write), auto-save 120s, recent projects
- **ExportDialog**: frame-by-frame PNG export with progress bar, offline rendering
- **CPack NSIS**: Windows installer with shortcuts and `.bbfx-project` file association
- **Dark theme**: #1A1A1A background, cyan #00FFFF accents, auto-dock layout on first launch
- `AnimationNode::getTypeName()` virtual method on all node subclasses
- `Engine` two-phase init for StudioEngine inheritance
- `lua/demos/demo_studio.lua`: default studio scene (ogrehead + rotation)
- `lua/presets/perlin_pulse.lua`: sample preset file
- Launcher script `./bbfx-studio [--build] [script.lua]`

### Fixed
- **OGRE GL3Plus FBO cache bug**: `mActiveRenderTarget` cache causes OGRE to skip FBO re-bind after ImGui renders to framebuffer 0 between frames. Fix: capture FBO ID on first render, force `glBindFramebuffer()` before each `rt->update()`
- **Node Editor links not visible**: `syncLinksFromDAG()` rebuilds `mLinks` from `Animator::getLinks()` each frame so DAG edges created via Lua/REPL appear in the editor
- **Link creation fires during drag**: guarded DAG mutation behind `AcceptNewItem()` return value (true only on mouse release)
- **Right-click link deletion**: added `ShowLinkContextMenu()` with "Delete Link" option that calls `Animator::unlink()`
- **Oscillator min/max**: added `min` and `max` input ports to oscillator node (output remapped to `[min, max]` range)
- **rotate_head speed port**: added `speed` input, set `angle` output, continuous rotation driven by `time * speed`
- **ViewportPanel resize race**: separated size detection (ImGui frame) from OGRE render to prevent rendering to a just-destroyed texture
- `OldTV.material` invalid parameter `frameShape` (removed duplicate line)
- `AudioAnalyzer.h` `Uint64` → `uint64_t` for MSVC portability
- OGRE 14.x API: `TexturePtr.isNull()`/`.setNull()` → `!ptr`/`.reset()`
- imgui-node-editor `BeginDelete()` called twice per frame → merged into single scope
- `GetSelectedNodes()` called outside `Begin()/End()` scope → moved inside

### Changed
- CMake version bumped to 3.0.0
- Tri-cible build: `bbfx-core` (static lib), `bbfx` (headless), `bbfx-studio` (GUI)
- FetchContent: imgui (docking), imgui-node-editor (develop branch)
- vcpkg: nlohmann-json added

## [2.9.0] - 2026-03-27

### Added
- **InputRecorder** (`src/record/InputRecorder.h/.cpp`): records keyboard/joystick/audio beat events with timestamps to `.bbfx-session` files (JSON Lines format, flushed per event)
- **InputPlayer** (`src/record/InputPlayer.h/.cpp`): replays `.bbfx-session` files, dispatching events at correct timestamps. Simple JSON parser, no external dependency
- **VideoExporter** (`src/record/VideoExporter.h/.cpp`): captures each rendered frame as PNG via `RenderTarget::writeContentsToFile()`, sequential numbering (frame_000001.png)
- **Mode offline** (`Engine::setOfflineMode/setOnlineMode`): fixed dt (1/fps) instead of real-time clock, renders at max speed without vsync
- **Lua wrappers**: `recorder.lua` (record/stoprecord), `player.lua` (replay/stopreplay), `exporter.lua` (export_start/stopexport)
- **functional.lua**: `map(t, fn)`, `filter(t, fn)`, `reduce(t, fn, init)`, `keys(t)`, `values(t)` — Lua functional utilities
- **remdebug.lua**: mobdebug integration for remote Lua debugging via VS Code, `debug()` REPL command
- **Demo production** (`lua/demos/demo_production.lua`): pipeline end-to-end — R=record, P=replay offline, E=export PNG

### Technical
- `.bbfx-session` format: JSON Lines (NDJSON), one event per line, flushed immediately
- InputPlayer: simple JSON key extraction without external lib
- VideoExporter uses `std::filesystem::create_directories` for output dir
- Engine offline mode modifies dt source for entire DAG chain

## [2.8.0] - 2026-03-27

### Added
- **PerlinGPU** (`resources/shaders/perlin_deform.glsl`): GLSL 330 vertex shader with Perlin 3D noise (Gustavson simplex), uniforms time/displacement/frequency/speed — replaces CPU PerlinVertexShader for 10-100x performance gain
- **Passthrough fragment shader** (`resources/shaders/passthrough.frag`): basic diffuse+ambient lighting for GPU-deformed meshes
- **ShaderFxNode** (`src/fx/ShaderFxNode.h/.cpp`): AnimationNode that loads any GLSL vertex shader, auto-parses float uniforms, creates DAG input ports, pushes values to GPU each frame via `GpuProgramParameters::setNamedConstant()`
- **Shader Lua wrapper** (`lua/shader.lua`): `Shader:load(path, {mesh=entity, uniform=value})` — one-liner to load a GPU shader, wire to DAG, and set initial uniforms. `setUniform()`, `list()`, `ShaderManager` registry
- **Profiler overlay** (`lua/profiler.lua`): real-time frame time display, toggle via `perf()` REPL command
- **Demo GPU** (`lua/demos/demo_gpu.lua`): Perlin GPU + audio RMS → displacement + HUD + profiler

### Technical
- GLSL loaded via `Ogre::HighLevelGpuProgramManager::createProgram()`, uniforms via `GpuProgramParameters`
- Auto-param mapping: worldViewProj, world, lightDiffuse, ambientLight, materialDiffuse
- ShaderFxNode parses `uniform float xxx;` lines from .glsl source to discover custom uniforms
- Shader directory `resources/shaders/` added to `resources.cfg`
- CPU PerlinVertexShader remains available as fallback

## [2.7.0] - 2026-03-26

### Added
- **Audio capture** (`src/audio/AudioCapture.h/.cpp`): SDL3_audio microphone capture, mono 44100Hz float32, ring buffer thread-safe, graceful fallback if no mic
- **AudioCaptureNode**: AnimationNode wrapping AudioCapture, `samples_ready` output port, polls ring buffer each frame
- **FFT analysis** (`src/audio/AudioAnalyzer.h/.cpp`): Radix-2 Cooley-Tukey FFT (header-only `kiss_fft.h`), Hann window, 8 frequency bands + RMS + peak as output ports
- **Beat detection** (`src/audio/BeatDetector.h/.cpp`): onset detection (energy > moving average × threshold), BPM estimation via beat interval averaging, `beat` trigger + `bpm` output ports, `sensitivity` input, 200ms anti-bounce
- **BandSplitNode** (`lua/audio.lua`): LuaAnimationNode aggregating band_0..2 → low, band_3..5 → mid, band_6..7 → high with exponential smoothing
- **Audio Lua wrapper** (`lua/audio.lua`): `Audio:start()` one-liner creates full chain (Capture → Analyzer → BeatDetector + BandSplit), `getRMS/getPeak/getBPM/getBand` accessors
- **OGRE Overlay bindings**: OverlayManager, Overlay, OverlayContainer, TextAreaOverlayElement exposed via sol2 for in-engine HUD
- **Audio HUD** (`lua/hud.lua`): real-time overlay showing BPM, RMS, low/mid/high levels, toggle via `hud()` REPL command
- **Sync auto-mode** (`lua/sync.lua`): `Sync:setAutoMode(audio)` — sequencer follows auto-detected BPM
- **REPL `audio()` command**: displays capture status, BPM, RMS, band levels
- **Demo audio** (`lua/demos/demo_audio.lua`): Perlin geosphere reactive to audio — RMS modulates LFO amplitude, beat triggers camera shake, HUD active

### Technical
- FFT: minimal Radix-2 Cooley-Tukey implementation in `kiss_fft.h` (~60 lines, header-only, public domain)
- SDL3_audio callback runs in separate thread, communicates via `std::mutex` + ring buffer — no Lua in callback
- Beat detection: energy-based onset with moving average (43 frames), BPM via rolling interval median, clamped 40-300 BPM
- vcpkg baseline updated for SDL3 compatibility

## [2.6.0] - 2026-03-26

### Added
- **REPL Lua console** (`lua/console.lua`): LuaConsoleNode in the DAG reads stdin non-blocking via StdinReader C++, evaluates Lua expressions in real-time during rendering
- **Introspection commands**: `graph()`, `ports(name)`, `set(name, port, val)`, `reload(script)`, `help()`, `quit()` — all global Lua functions usable from REPL and TCP
- **StdinReader C++** (`src/input/StdinReader.h/.cpp`): non-blocking stdin reader using `_kbhit()`/`_getch()` on Windows, with line buffer and backspace support
- **TcpServer C++** (`src/network/TcpServer.h/.cpp`): WinSock2 TCP server with `std::thread` listener, `std::mutex` + queue thread safety, max 2 clients, non-blocking I/O
- **ShellServer Lua** (`lua/shell/server.lua`): port of 2006 TCP shell — LuaAnimationNode polls TcpServer each frame, evaluates expressions via ErrorHandler, sends results back
- **Shell client** (`lua/shell/client.py`): Python TCP REPL client for connecting to the BBFx shell from any terminal
- **Hot reload** (`lua/hotreload.lua`): watches Lua files for modification, auto-reloads via `dofile()` with pcall protection; commands `watch()`, `unwatch()`, `watchlist()`
- **Logger** (`lua/logger.lua`): structured logging with info/warn/error levels, stdout + optional file output, timestamped format
- **ErrorHandler** (`lua/errorhandler.lua`): pcall wrapper for eval/dofile with `debug.traceback` stack traces, automatic `Logger.error()` on failure
- **Animator introspection**: `getNodeNames()`, `getNodeByName(name)`, `registerNode()` on Animator; `getInputNames()`, `getOutputNames()` on AnimationNode
- **Demo shell** (`lua/demos/demo_shell.lua`): complete v2.6 demo with REPL + TCP server + hot reload + Perlin scene

### Dependencies
- Added `ws2_32` (WinSock2) link on Windows for TCP networking

### Technical
- `StdinReader` uses `_kbhit()`/`_getch()` (Windows) or `select()` (POSIX) for non-blocking stdin
- `TcpServer` thread never touches `lua_State` — all Lua evaluation happens on the main thread via message queue
- `fileModTime` binding uses `std::filesystem::last_write_time` for portable file timestamp
- Hot reload checks timestamps once per second (not every frame) for performance

## [2.5.0] - 2026-03-26

### Added
- **Temporal nodes** (`lua/temporal_nodes.lua`): LFONode (sin/tri/square/saw), RampNode, DelayNode, EnvelopeFollowerNode — all implemented as LuaAnimationNode wrappers in the DAG
- **Animation spline** (`lua/animation.lua`): Animation:new/addFrames/create/bind/play/stop/setTime — Catmull-Rom spline interpolation in pure Lua, IM_SPLINE and IM_LINEAR modes, looping support
- **SubgraphNode** (`lua/subgraph.lua`): encapsulates a sub-DAG with named internal nodes, exposeInput/exposeOutput for external interface
- **Preset system** (`lua/subgraph.lua`, `lua/presets/`): Preset:define/instantiate/list/save/load with key=value file serialization; built-in preset "PerlinPulse"
- **Declarative graph builder** (`lua/declarative.lua`): `build({nodes, links})` — constructs animation DAG from a table description; types: LFO, Ramp, Delay, Envelope, existing, preset
- **Compo port** (`lua/compo.lua`): port of 2006 production compo.lua — Compo.starwars() with 10 particle systems, 13 spline animations, safe_psys/safe_bind guards, Dictionary:proxy stub
- **Fanions demo** (`lua/sets/demo_fanions.lua`): port of 2006 setFanions.textures.lua with two TextureCycle + two TextureSet, preset {gray, color, factor, rotate} format, swap
- **TextureSet API extended** (`lua/textureset.lua`): TextureSet:new(settings, cycle), on(), off(), setSwap()
- **Complete v2.5 demo** (`lua/demos/demo_v25.lua`): geosphere PerlinFxNode + spline animation + TextureSet + LFO→Ramp→displacement + PerlinPulse preset + declarative wiring + keyboard controls
- **Declarative demo** (`lua/demos/demo_declarative.lua`): LFO→Ramp→PerlinFxNode built in < 15 declarative lines

### Technical
- Catmull-Rom spline: pure Lua implementation (Ogre::SimpleSpline not in ogre-lua bindings)
- Animation:bind() targets Ogre SceneNode directly via LuaAnimationNode internal update
- Temporal node wrappers expose `_node` field for raw bbfx node access
- All particle system creation wrapped in pcall for graceful degradation

## [2.4.0] - 2026-03-26

### Added
- **Theora video system**: complete port of 2006 C++ code (10 files) to C++20/OGRE 14.5
  - `OggReader`: Ogg container format reader via libogg
  - `TheoraReader`: Theora video decoder using libtheora 1.2 (th_* API)
  - `TheoraBlitter`: YUV→RGBA conversion with static lookup tables, OGRE texture upload
  - `TheoraClip`: Threaded video playback via `std::jthread` with `std::atomic`/`std::condition_variable`
  - `ReversableClip`: Forward/reverse playback with reader swapping
  - `TextureCrossfader`: Manual blend between two texture layers
  - `TheoraSeekMap`: Frame-level seek index with JSON serialization (replaces Lua C API)
- **TheoraClipNode**: AnimationNode wrapper for video clips (ports: dt, time_control → playing, frame_ready)
- **sol2 bindings**: TheoraClip, ReversableClip, TextureCrossfader, TheoraClipNode
- **video.lua**: Lua video management module (createClip, overlay, crossfade)
- **textureset.lua**: Texture control system (TextureControl, SweepControl, TextureCycle, TextureSet)
- **demo_video.lua**: Video playback demo with keyboard controls (P play/pause, S stop)
- **Media**: bombe.ogg video file in resources/video/

### Dependencies
- Added `libtheora` 1.2.0 and `libogg` 1.3.6 via vcpkg

### Technical
- Thread-safe video decoding: `std::jthread` with `stop_token`, `std::atomic<bool>` flags
- Seek map cache in system temp directory (`std::filesystem::temp_directory_path()`)
- No pthreads, no volatile, no SWIG — fully C++20/sol2

## [2.3.0] - 2026-03-26

### Added
- **ogre-lua bindings**: ParticleSystem (emitters, affectors via StringInterface), CompositorManager (add/remove/toggle), Viewport, RenderWindow extensions, MeshManager, Plane
- **Scene Builder** (`object.lua`): Factory pattern ported from 2006 production code — fromMesh, fromBillboard, fromLight, fromPsys, fromCamera, fromFloorPlane + transform helpers
- **Scene Effects** (`effect.lua`): skybox, sky dome, fog, background color, shadows, ambient light, clearScene
- **Camera** (`camera.lua`): Camera setup + SphereTrack orbital camera controlled by azimuth/elevation/distance
- **Compositors** (`compositors.lua`): Wrapper for OGRE CompositorManager — add/remove/toggle Bloom, B&W, OldTV, DOF, Glass, Embossed
- **Joystick Mapping** (`joystick_mapping.lua`): SDL3 joystick enumeration, lookup by name, axis/button binding to AnimationNode ports
- **Controller** (`controller.lua`): Value mapping as AnimationNodes — linear, smooth (exponential), slide (ramp)
- **Waveforms** (`ogre_controller.lua`): Pure Lua waveform generators — sin, triangle, square, sawtooth
- **Keymap** (`keymap.lua`): SDL3 keyboard hotkey binding system with chord state shortcuts
- **Note system** (`note.lua`): Polymorphic note dispatch — Animation, Object, Effect, Action subtypes with on/off
- **Chord system** (`chord.lua`): State machine for compositions — named states containing timed note events
- **Sequencer** (`sequencer.lua`): Beat-based scheduler in pure Lua — schedules note on/off at BPM-driven beats
- **Sync** (`sync.lua`): Time synchronization — BPM to beat/bar/cycle mapping with event scheduling
- **Threads** (`threads.lua`): Coroutine scheduler integrated with frame loop via LuaAnimationNode
- **Helpers** (`helpers.lua`): UID generator, curry function, global accessors
- **Demo Geosphere**: Perlin noise on mesh + SphereTrack camera + joystick control
- **Demo Particles**: Particle system toggle (Aureola, PurpleFountain, Rain) + compositor toggle
- **Demo Set Jouable** (`sets/demo_set.lua`): First playable VJ set — geosphere + particles + compositors + chord states (F4-F7) + camera orbit
- **Media assets**: Compositor scripts (Bloom, DOF, Glass, OldTV, B&W, Embossed), particle scripts (Aureola, PurpleFountain, Rain, Snow, Smoke)
- Architecture documentation: section 15 "Composition Engine & Live Pipeline (v2.3)"

### Changed
- ogre-lua `scene_bindings.cpp` extended with 8 new OGRE types
- `resources.cfg` includes particles/ directory

### Recovery
- All 6 "lost" Lua modules from 2006 production code successfully recovered and ported
- 87 original production Lua files analyzed for architecture insights
- Global roadmap updated with recovered modules and corrected architecture descriptions

## [2.2.0] - 2026-03-26

### Added
- **Perlin optimization**: all noise functions use `float` instead of `double`, zero heap allocations in render loop
- **Stats overlay**: FPS counter with `Ogre::OverlayManager`, toggle with F3
- **Screenshot**: capture PNG with F12 via `RenderWindow::writeContentsToTimestampedFile`
- **Fullscreen toggle**: F11 via `SDL_SetWindowFullscreen`
- **PerlinFxNode**: AnimationNode wrapper for PerlinVertexShader (composition pattern), with ports: displacement, density, timeDensity, enable → mesh_dirty
- **TextureBlitterNode**: AnimationNode wrapper for TextureBlitter, with ports: r, g, b, a → texture_dirty
- **WaveVertexShader**: sinusoidal vertex deformation effect (AnimationNode + SoftwareVertexShader), with ports: amplitude, frequency, speed, axis → mesh_dirty
- **ColorShiftNode**: dynamic HSV→RGB material color shift (AnimationNode), with ports: hue_shift, saturation, brightness
- **Export DOT**: `Animator::exportDOT(filename)` serializes the animation DAG to Graphviz DOT format
- **Safe node cleanup**: `Animator::removeNode(node)` removes all connected edges before vertex deletion; `~AnimationNode()` auto-calls removeNode
- **Interactive demo**: `demo.lua` with 5 modes (minimal, perlin, wave, colorshift, combined), keyboard control (1-5 modes, ↑↓ params)
- Architecture documentation: FX-as-AnimationNode pattern documented in `docs/architecture.md` section 14

### Changed
- `PerlinVertexShader` pre-allocates position and normal buffers as members (no per-frame allocation)
- `Perlin.h` uses `float` throughout (was `double`)
- `Engine` handles F3/F11/F12 key events in the render loop
- `demo.lua` rewritten as multi-mode interactive demo (was minimal + perlin only)

## [2.1.0] - 2026-03-25

### Added
- OGRE resource loading via `resources.cfg` (19 models, 5 materials, 86 textures)
- AnimationPort Lua bindings (getName, getValue, setValue, getNode)
- SoftwareVertexShader with CPU mesh cloning and dynamic vertex buffers
- PerlinVertexShader with 3D Perlin noise deformation (C++20 constexpr)
- TextureBlitter for manual texture creation and pixel blitting
- FX Lua bindings (PerlinVertexShader, TextureBlitter)
- Unified demo.lua with minimal and perlin modes
- Command-line argument passing to Lua via `arg` table

### Changed
- Windows renderer switched to OpenGL 3+ (D3D11 debug abort workaround)

## [2.0.0] - 2026-03-25

### Added
- Complete rewrite from scratch in C++20
- OGRE 14.5.2 rendering engine (upgraded from OGRE 1.2)
- SDL3 window management and input (replaces OIS and raw X11/Win32)
- sol2 Lua bindings (replaces SWIG code generation)
- Lua 5.4+ scripting (upgraded from Lua 5.1)
- ogre-lua library: 50+ OGRE types exposed to Lua via sol2
- Boost.Graph 1.90 for animation DAG (upgraded from older Boost)
- CMake + vcpkg build system (replaces SCons + manual dependencies)
- Cross-platform support: Windows (D3D11) and Linux (Vulkan/OpenGL)
- GitHub Actions CI for Ubuntu and Windows
- Headless test runner for ogre-lua bindings
- Regression test suite (test_regression.lua)
- 60-second stability test (test_longrun.lua)
- Performance benchmarks (benchmark.lua)

### Changed
- `Engine` constructor takes `sol::state&` instead of raw `lua_State*`
- `Animator` uses `std::recursive_mutex` instead of POSIX `pthread_mutex_t`
- `LuaAnimationNode` uses `sol::function` instead of `luaL_ref`
- Input devices use SDL3 gamepad/keyboard/mouse APIs instead of OIS/libjsw
- All `std::auto_ptr` replaced with `std::unique_ptr`
- All `NULL` replaced with `nullptr`
- Platform abstraction via `platform.h` (no `#ifdef` in main code)

### Removed
- SWIG bindings and `swig.lua` reflection layer (replaced by sol2)
- SCons build system (`SConstruct`, `SConscript`)
- OIS input library dependency
- libjsw joystick library dependency
- POSIX pthread dependency (uses `<mutex>`)
- X11/OpenGL direct includes in core code
- Python 2 build-time dependency

### Architecture
- **Rendering**: OGRE 14.5.2 with D3D11 (Windows) / Vulkan (Linux), OpenGL 3+ fallback
- **Windowing**: SDL3 (cross-platform, replaces per-platform code)
- **Scripting**: Lua 5.4+ via sol2 (type-safe, header-only)
- **Animation**: Boost.Graph DAG with BFS propagation (unchanged architecture)
- **Build**: CMake 3.20+ with vcpkg dependency management
- **CI**: GitHub Actions (Ubuntu + Windows)
