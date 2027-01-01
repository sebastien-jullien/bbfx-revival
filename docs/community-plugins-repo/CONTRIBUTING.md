# Contributing a plugin

Welcome! To contribute a plugin:

1. Write it, or let BBFx Studio write one from your work with **File → Export Plugin**. It
   arrives in `Documents\BBFx\plugins\<id>\` (`~/Documents/BBFx/plugins/<id>/` on Linux).
2. Try it in BBFx: **Plugins → Manage...** shows its state and its errors.
3. Fork this repository, put the folder under `plugins/<id>/`, commit, and open a pull
   request.

The CI checks every pull request against
[`schema/manifest.schema.json`](schema/manifest.schema.json), the rules BBFx applies when it
reads a manifest. Its log names the wrong field. Once merged, it writes the archive, its
SHA-256 and the catalogue: you have nothing else to provide.

## Plugin id convention

`<author>.<plugin-name>` — two kebab-case segments separated by
exactly one dot. Regex : `^[a-z0-9-]+\.[a-z0-9-]+$`.

Good :
- `sjullien.plasma-wave`
- `studio-nord.strobe-pack`
- `bonneballefx.starter-pack`

Bad :
- `PlasmaWave` (uppercase)
- `sjullien.plasma.wave` (two dots)
- `sjullien_plasma` (no dot)

## Required files

- `plugins/<id>/manifest.json` — metadata, schema-validated.
- `plugins/<id>/init.lua` — entry point, returns a table with at
  least `onEnable = function() end`.
- `plugins/<id>/README.md` — shown in the Community Browser detail
  panel. Markdown supported.

## Optional files

- `plugins/<id>/thumbnail.png` — 256×256 picture. BBFx 3.9.0 does not show it; it
  helps the readers of this repository.
- `plugins/<id>/shaders/*.frag` — shaders you reference from your
  materials.
- `plugins/<id>/textures/*.png` — textures loaded via
  `bbfx.plugin.loadTexture`.
- `plugins/<id>/materials/*.material` — OGRE materials.

## Permissions

Your manifest's `permissions` array must list every BBFx namespace
your plugin touches. BBFx Studio asks the user to approve these at
install time, and strips unauthorized namespaces from the plugin's
sandbox. Forgetting to declare a permission is a runtime error.

| Permission      | Grants access to                                                    |
|-----------------|---------------------------------------------------------------------|
| `audio`         | `bbfx.music.*` (the track of the project)                           |
| `midi`          | `bbfx.midi.*` (CC, notes, learn)                                    |
| `osc`           | `bbfx.osc.*` (send, subscribe)                                      |
| `artnet`        | `bbfx.artnet.*` (DMX)                                               |
| `texture-share` | `bbfx.textureShare.*` (not included in the delivered BBFx)          |
| `network`       | `bbfx.http.*`, `bbfx.assets.*`                                      |
| `fs`            | `bbfx.fs.*` (restricted to your plugin dir)                         |
| `ui`            | `bbfx.ui.*` (ImGui widgets + registerPanel)                         |
| `gamepad`       | `bbfx.gamepad.*` (sticks, haptic, gyro, touchpad, LED)              |
| `models`        | `bbfx.models.*` (Assimp 3D import)                                  |
| `scene`         | `bbfx.scene.*`, `bbfx.score.*`, `bbfx.output.*`                     |

## PR review

A maintainer will look at :

1. Does the CI pass (schema, and the file named by `entry`).
2. Plugin description is clear and honest about what it does.
3. Requested permissions match actual usage (no "asks for network
   without needing it").
4. Licence declared.

Expect a review within 7 days. Ping
[@bonneballefx](https://github.com/bonneballefx) if not.
