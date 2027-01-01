# Licenses of the BBFx resources

Every file of this folder is covered by one line of a table below. The names between back quotes are patterns, relative to
`resources/`: `*` stands for any part of a name. The test run checks that no file is left out (`bbfx-tests.ps1`, stage `pack`).

BBFx itself, its shaders, materials, music and computed contents are under the MIT License (see `LICENSE`):
Copyright (c) 2006-2026 Sebastien JULLIEN, Thomas LEFORT.

## Made for BBFx — MIT License

| Files | What it is |
|---|---|
| `pack/music/*` | The eleven tracks and their maps, composed and computed for BBFx by `tools/music` |
| `pack/video/*` | The fourteen video loops, computed by `tools/loops`. `portrait` is filmed in BBFx itself: the marble bust of Poly Haven listed below |
| `pack/clouds/*` | The two point clouds, a nave and a street: places built from our own models, then scanned by `tools/models/clouds.py` |
| `pack/stage/*` | The stage lights, trusses, instruments, musicians, dancers and spectators, computed by `tools/models/stage.py`. The EREIMUL panels and strips are drawn from the dimensions and pictures their maker publishes |
| `pack/thumbs/*` | Animated previews of the effects, scenes, shows and light rigs, recorded by BBFx |
| `pack/models/bead.mesh` `pack/models/brick.mesh` `pack/models/brilliant.mesh` `pack/models/crystal.mesh` `pack/models/crt_tv.mesh` `pack/models/curved_screen.mesh` `pack/models/dna_helix.mesh` `pack/models/facade*.mesh` `pack/models/round_opening.mesh` `pack/models/gear.mesh` `pack/models/gothic_arch.mesh` `pack/models/gothic_pillar.mesh` `pack/models/mobius_band.mesh` `pack/models/pennant.mesh` `pack/models/rose_window.mesh` `pack/models/soft_box.mesh` `pack/models/spiral_shell.mesh` `pack/models/support_arch.mesh` `pack/models/support_classic.mesh` `pack/models/support_cube.mesh` `pack/models/support_modern.mesh` `pack/models/support_panels.mesh` `pack/models/support_three_cubes.mesh` `pack/models/torus_knot.mesh` `pack/models/tower_*.mesh` | Models computed by `tools/models` |
| `shaders/*` | Shaders. Perlin noise, fractals and the usual image effects follow published techniques |
| `materials/scripts/bbfx*` `materials/scripts/debug_compositor.compositor` `materials/scripts/skybox.material` `materials/scripts/smoke.material` `materials/scripts/Particles.material` | Materials and image effects |
| `materials/textures/bbfx_none.png` `materials/textures/gradient.png` `materials/textures/test.png` `materials/textures/transition_mask.png` `materials/textures/2049x2049_map.png` | Textures of the project |
| `materials/textures/CVS/*` | Notes of the 2006 version control |
| `particles/bbfx*.particle` | Particle systems |
| `sequences/*` | Picture sequences computed for the demos |
| `mappings/*` | Gamepad profiles |
| `fixtures/bbfx/*` | Ten generic lights, written for BBFx: they describe no maker's product |
| `fixtures/ereimul/*` | EREIMUL panels and strips, written for BBFx from the published manual, brochure and web site of their maker |
| `models/gem.obj` | Test model |
| `lang/*` | Languages of the interface |
| `assistant/*` | Guide given to the model that answers in the assistant |
| `LICENSES.md` `icon.ico` `icon.png` | This list and the program icon |

## Poly Haven — CC0 1.0 (public domain)

Source: https://polyhaven.com. Converted to the OGRE format by BBFx (`dbg.mesh_save`); names in brackets are those of Poly Haven.

| Files | What it is |
|---|---|
| `pack/models/marble_bust*` | Marble bust (`marble_bust_01`) |
| `pack/models/lion_head*` | Lion head (`lion_head`) |
| `pack/models/gothic_statue*` | Gothic statue (`gothic_statue`) |
| `pack/models/horse_statue*` | Rearing horse (`horse_statue_01`) |
| `pack/models/horse_head*` | Horse head (`horse_head`) |
| `pack/models/bull_head*` | Bull head (`bull_head`) |
| `pack/models/cat_statue.mesh` `pack/models/concrete_cat_statue*` | Cat statue (`concrete_cat_statue`) |
| `pack/models/old_tv.mesh` `pack/models/television_01*` | Television (`Television_01`) |
| `pack/models/small_tv.mesh` `pack/models/television_02*` | Television (`television_02`) |
| `pack/models/boombox*` | Boombox (`boombox`) |
| `pack/models/gas_mask.mesh` `pack/models/old_gas_mask*` | Gas mask, without its hose (`old_gas_mask`) |
| `pack/models/moon_rock*` | Moon rock (`moon_rock_01`) |
| `pack/environments/small_studio.hdr` | Surroundings (`studio_small_09`) |
| `pack/environments/photo_studio.hdr` | Surroundings (`brown_photostudio_02`) |
| `pack/environments/moonless_night.hdr` | Surroundings (`moonless_golf`) |
| `pack/environments/desert_night.hdr` | Surroundings (`dikhololo_night`) |
| `pack/environments/city_river_night.hdr` | Surroundings (`shanghai_bund`) |
| `pack/environments/burning_sky.hdr` | Surroundings (`the_sky_is_on_fire`) |
| `pack/environments/gothic_church.hdr` | Surroundings (`ulmer_muenster`) |
| `pack/environments/venice_sunset.hdr` | Surroundings (`venice_sunset`) |

## Fonts — SIL Open Font License 1.1

Source: https://github.com/google/fonts. The full license is next to each font.

| Files | What it is |
|---|---|
| `pack/fonts/Anton*` | Anton, by Vernon Adams and the Anton Project Authors |
| `pack/fonts/Orbitron*` | Orbitron, by Matt McInerney and the Orbitron Project Authors |
| `pack/fonts/SpaceGrotesk*` | Space Grotesk, by Florian Karsten and the Space Grotesk Project Authors |

## OGRE 3D and its sample media

Source: https://www.ogre3d.org, https://github.com/OGRECave/ogre. OGRE is under the MIT License, Copyright (c) 2000-present
Torus Knot Software Ltd. The credits below are those given by OGRE in `Docs/License.md`.

| Files | What it is |
|---|---|
| `OgreMain/*` `RTShaderLib/*` | Programs needed by the engine, MIT License |
| `models/ninja.*` `models/robot.*` `materials/textures/nskingr.jpg` `materials/textures/r2skin.jpg` | Ninja and robot, by Psionic |
| `models/razor.mesh` `models/RZR-002.mesh` `materials/textures/RZR-002.png` `materials/scripts/RZR-002.material` | Razor, by Dennis Verbeek, free use |
| `models/facial.mesh` `materials/scripts/facial.material` `materials/textures/Dr_Bunsen_Head.jpg` | Courtesy of Avid Technology, Inc., (c) 2004 Avid Technology, Inc. |
| `materials/textures/skybox/cloudy_noon*` `materials/textures/skybox/early_morning*` `materials/textures/skybox/evening*` `materials/textures/skybox/morning*` `materials/textures/skybox/stormy*` `materials/textures/skybox/README` | Skies, (c) Johannes Schlorb, used by OGRE with permission |
| `materials/textures/skybox/*` | Other skies of the OGRE samples |
| `models/Barrel.mesh` `models/WoodPallet.mesh` `models/athene.mesh` `models/column.mesh` `models/cube.mesh` `models/fish.*` `models/geosphere*.mesh` `models/knot.mesh` `models/ogrehead.mesh` `models/sphere.mesh` | Models of the OGRE samples |
| `materials/scripts/*` | Materials of the OGRE samples |
| `materials/textures/*` | Textures of the OGRE samples |
| `particles/Example*.particle` `particles/smoke.particle` | Particle systems of the OGRE samples |

## Library of lights — Open Fixture Library and QLC+

`tools/fixtures/build.py` turns both libraries into the format of BBFx: channels, ranges, colors, sizes and beams are kept, what
is missing is estimated from the kind and size of the light and marked so, pictures and gobo drawings are left out. Each
light names its source and its authors. The names of makers and products belong to their owners and only say which light
is meant.

| Files | What it is |
|---|---|
| `fixtures/catalogue.zip` | About 2,000 lights, modified as said above. A quarter come from the Open Fixture Library, https://open-fixture-library.org, MIT License, Copyright (c) 2017 Florian & Felix Edelmann. The others come from the fixture definitions of QLC+, https://www.qlcplus.org, Apache License 2.0, by Massimo Callegari, Heikki Junnila and the QLC+ contributors |
| `fixtures/open-fixture-library.LICENSE.txt` `fixtures/qlcplus.LICENSE.txt` | The full text of both licenses |

## Archive film

| Files | What it is |
|---|---|
| `video/bombe*` | Footage of nuclear tests of the 1940s and 1950s, edited for BBFx in 2006. The film of the "X-Ray Day" show |

## Xiph.Org — BSD License

| Files | What it is |
|---|---|
| `video/*.dll` | Ogg and Theora libraries of the first versions, left in the author's folder, neither in the repository nor installed |
