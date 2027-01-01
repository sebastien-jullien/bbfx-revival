# BBFx Plugin Authoring Guide

> **Audience** : developers creating Lua+GLSL plugins for BBFx v3.5+.
> **Status** : up to date with BBFx v3.9.0.
> **Reference** : every function is described in [`plugin-api.md`](plugin-api.md), the
> closed space of plugins in [`sandbox-security.md`](sandbox-security.md).

BBFx v3.5 lets you extend the engine without recompiling the C++ core. A plugin
is a directory containing a manifest, some Lua scripts, and optional assets
(shaders, textures, materials, particles). Plugins run inside a sandboxed Lua
environment, discover their resources through a dedicated OGRE resource group,
and integrate with the Studio (node editor, inspector, preset browser, ...) via
the `bbfx.plugin.*` API.

---

## 1. Plugin directory layout

```
my-plugin/
├── manifest.json          # metadata + permissions (required)
├── init.lua               # entry point (required)
├── nodes/                 # custom node type scripts (optional)
├── presets/               # preset definitions (optional)
├── shaders/               # GLSL shaders (optional)
├── textures/              # PNG/JPG/... (optional)
├── materials/             # OGRE .material scripts (optional)
├── particles/             # OGRE .particle templates (optional)
├── lang/                  # translations, one file per language (optional)
├── thumbnail.png          # 256x256 preview, used by browsers (optional)
├── screenshots/           # additional screenshots (optional)
├── CHANGELOG.md           # version history (optional)
└── README.md              # user-facing documentation (optional)
```

BBFx scans two directories at startup:

- **User dir** : `Documents\BBFx\plugins\`, on Linux `BBFx/plugins/` in your
  documents folder (created automatically). This is
  where installed / authored plugins live and where you should drop your plugin
  during development. If a user-installed plugin has the same `id` as a bundled
  plugin, the user version wins.
- **Bundled dir** : `<exe>/lua/plugins/` — plugins shipped with BBFx. Flagged
  `is_builtin = true`; they cannot be uninstalled by the user.

Use `bbfx.plugin.userDir()` and `bbfx.plugin.bundledDir()` from Lua (or
`dbg.plugin_user_dir()` in the Console) to print the actual paths on your
system.

---

## 2. The `manifest.json` file ✅

Every plugin must ship a `manifest.json` at its root. The schema is formally
defined in [`docs/plugin-manifest-schema.json`](plugin-manifest-schema.json)
(JSON Schema draft-07). The validator refuses to load any plugin whose
manifest fails schema validation — the resulting `state` is `FAILED` and
`last_error` describes the first problem encountered.

### 2.1 Required fields

| Field          | Type   | Notes |
|----------------|--------|-------|
| `id`           | string | Reverse-DNS style, pattern `^[a-z0-9-]+\.[a-z0-9-]+$` (e.g. `sjullien.plasma-wave`) |
| `name`         | string | 1..64 characters, displayed in UI |
| `version`      | string | Strict semver `MAJOR.MINOR.PATCH` (optional `-prerelease`) |
| `bbfx_version` | string | Compatibility constraint against the running BBFx (see §2.3) |
| `author`       | object | `{ "name": "...", "url": "https://..." }` (url optional) |
| `description`  | string | Max 512 characters |
| `category`     | enum   | `Geometry`, `Color`, `PostProcess`, `Particle`, `Camera`, `Audio`, `Scene`, `Gamepad`, `Custom`, `OutputTemplate`, `ScenePreset` |
| `license`      | enum   | `MIT`, `Apache-2.0`, `GPL-3.0`, `BSD-3-Clause`, `CC0-1.0`, `Proprietary` |
| `entry`        | string | Path to the Lua entry point relative to the plugin directory (typically `init.lua`) |

### 2.2 Optional fields

| Field          | Type     | Notes |
|----------------|----------|-------|
| `tags`         | string[] | Keywords shown in the Community Browser |
| `homepage`     | string   | URL |
| `nodes`        | string[] | Lua files of your nodes. BBFx only checks that they exist: run them with `dofile("nodes/my-node.lua")` in `init.lua` |
| `presets`      | string[] | Lua files of your presets, run in the same way |
| `resources`    | object   | `{ "shaders": [...], "textures": [...], "materials": [...], "particles": [...] }` — paths must exist |
| `dependencies` | string[] | Plugin ids this plugin needs. They start first; without one of them, this plugin does not start and says which |
| `permissions`  | enum[]   | See §2.4. Absent/empty = default set only |

Every path listed in `entry`, `nodes`, `presets`, and `resources.*` is
validated at scan time. A missing file downgrades the plugin to `FAILED`.

### 2.3 The `bbfx_version` constraint

BBFx reports its current version through `bbfx.plugin.currentBBFxVersion()`,
which is derived from the app's single source of truth `BBFX_VERSION_STRING`
(returns `"3.9.0"` in v3.9.0, and tracks the app version on every release).
Your manifest's `bbfx_version` acts as a gate (the running app version is
matched against the constraint; bare versions mean an exact `==` match) :

| Constraint     | Matches (running app)    | Rejects examples |
|----------------|--------------------------|------------------|
| `3.5.2`        | `3.5.2`                  | anything else    |
| `==3.5.2`      | `3.5.2`                  | anything else    |
| `>=3.5`        | `3.5.0`, `3.5.2`, `3.9.0`, `4.0.0`| `3.4.x` |
| `^3.5.2`       | `3.5.2`, `3.5.9`, `3.6.0`| `4.0.0`, `3.5.1` |
| `~3.5.2`       | `3.5.2`, `3.5.9`         | `3.6.0`, `4.0.0` |

### 2.4 Permissions

Permissions gate access to sensitive APIs in the plugin sandbox. For a plugin
without the relevant permission, the namespace is `nil`. Always request the minimum set you
need: the user sees this list, and agrees to it, before any installation.

| Permission       | Grants access to                          |
|------------------|-------------------------------------------|
| `audio`          | The track of the project (`bbfx.music`)   |
| `midi`           | MIDI input/output, learn                  |
| `osc`            | OSC send/receive                          |
| `artnet`         | Artnet/DMX in/out                         |
| `texture-share`  | Pictures shared with other programs (not included in the delivered BBFx) |
| `network`        | HTTP and shared files                     |
| `fs`             | Read/write inside the plugin directory    |
| `ui`             | Custom ImGui panels and inspector widgets |
| `gamepad`        | Advanced gamepad input (haptic/gyro)      |
| `models`         | Runtime 3D import (Assimp)                |
| `scene`          | Scene content, score, outputs             |

### 2.5 Minimal valid manifest

```json
{
  "id": "my-org.hello-world",
  "name": "Hello World",
  "version": "1.0.0",
  "bbfx_version": ">=3.5",
  "author": { "name": "Jane Doe", "url": "https://example.com" },
  "description": "Smallest possible BBFx plugin — registers a single node type.",
  "category": "Custom",
  "license": "MIT",
  "entry": "init.lua"
}
```

---

## 3. Discovery and state machine ✅

The lifecycle below is implemented by `PluginManager` (`src/plugin/`). Each
plugin carries a `state` that you can inspect from Lua:

```
DISCOVERED  ──►  VALIDATED  ──►  LOADED  ──►  ENABLED  ◄──►  DISABLED
                      │                             │
                      └────────────► FAILED ◄───────┘
                                        │
                                        ▼
                                     UNLOADED
```

A plugin that fails keeps its error, readable in the Plugin Manager. Correct its
files, then enable or reload it: BBFx reads them again. Rescanning the folders
leaves the active plugins active.

### Inspecting plugins

In the console of the Studio:

```lua
bbfx.plugin.scan()               -- (re)scan both directories, returns count
local ids = bbfx.plugin.list()   -- array of installed plugin ids
for _, id in ipairs(ids) do
    local info = bbfx.plugin.info(id)
    print(info.id, info.state, info.name, info.version)
end

local r = bbfx.plugin.validatePath("/path/to/some/plugin")
if not r.ok then for _, e in ipairs(r.errors) do print("  error:", e) end end
```

From the Studio Console you can use the matching `dbg.*` helpers:

```
dbg.plugin_scan()
dbg.plugin_list()
dbg.plugin_info("my-org.hello-world")
dbg.plugin_validate("C:/path/to/plugin")
dbg.plugin_user_dir()
```

---

## 4. From an idea to a plugin

1. In the console, `dbg.plugin_new_wizard("my-org.my-plugin", "node_fx")` writes a working
   plugin from one of the six models of `lua/plugin/`. **File → Export Plugin** turns
   the current scene, the selected nodes or the output setup into a plugin.
2. Edit `init.lua`. With hot reload on, saving the file is enough.
3. Errors appear in **Plugins → Errors**, with the file and the line.
4. `bbfx-studio --validate-plugin <folder>` checks a plugin before you share it.

Three plugins are shipped as examples, in `<exe>/lua/plugins/`:

| Plugin                 | Shows how to                                             |
|------------------------|----------------------------------------------------------|
| `example.lsystem-tree` | publish a mesh and show it through `mesh_source`         |
| `example.sdf-raymarch` | build a mesh from a distance field, ship a GLSL shader   |
| `example.plasma-wave`  | follow the tempo and drive a shader setting              |

---

## Translating a plugin

BBFx is in French and in English. Write your plugin in English, then add a `lang` folder with one
file per language, named after its code (`lang/fr.json`):

```json
{
  "texts": { "Petal count": "Nombre de pétales" },
  "nodes": {
    "my-name.my-plugin.flower": {
      "name": "Fleur",
      "help": "Une fleur qui s'ouvre avec la musique.",
      "names": { "petals": "Pétales" },
      "helps": { "petals": "Nombre de pétales." }
    }
  }
}
```

`nodes` names your node types, their ports and their settings; projects keep the technical names.
Name each node as in `registerNodeType`, or write its full name: the `id` of the plugin, a dot, then that name.
Without this folder, your names show as you wrote them. The translations come and go with the plugin.
