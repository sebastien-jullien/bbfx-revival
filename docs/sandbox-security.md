# BBFx plugin sandbox — security model

This document describes the sandbox that isolates every Lua plugin in
BBFx, as it is in v3.9.0. It is the canonical reference for plugin developers and
security researchers.

## Goals

1. **A plugin writes only in its own directory.** It reads there, in the
   contents of BBFx and in `Documents\BBFx` (on Linux, the folder `BBFx` of your
   documents), nowhere else.
2. **A plugin cannot open arbitrary sockets.** Network access is
   permission-gated and confined to `bbfx.http` and `bbfx.assets`. OSC and
   Art-Net have their own permissions, `osc` and `artnet`.
3. **A plugin cannot import arbitrary modules.** `require` is
   whitelisted ; `dofile` and `loadfile` are path-confined, and nothing
   runs compiled code.
4. **A plugin cannot touch the engine**: neither the graph, nor the nodes
   of others, nor the functions of BBFx and of the other plugins.

## Implementation layers

### 1. `sol::environment`

Every plugin gets its own `sol::environment` in which its `init.lua`
runs. This is a fresh Lua `_ENV` : the plugin cannot reach the host
state through the upvalues.

### 2. Stdlib whitelist

Only safe standard library modules are given to the plugin, as copies: changing
one affects this plugin alone.

| Module     | Exposed                                  |
|------------|------------------------------------------|
| `math`     | full                                     |
| `string`   | without `string.dump`                    |
| `table`    | full                                     |
| `coroutine`| full                                     |
| `utf8`     | full                                     |
| `os`       | `clock`, `time`, `date`, `difftime` only |
| `io`       | **absent** (use `bbfx.fs` instead)       |
| `package`  | **absent**                               |
| `debug`    | **absent**                               |

### 3. Dynamic code loading guards

- `require(name)` : only `math`, `string`, `table`, `coroutine` and `utf8`.
  Anything else is a violation.
- `loadfile(path)`, `dofile(path)` : the path is resolved against the plugin
  directory and refused if canonicalization escapes it.
- `load(str)` : accepted, but the resulting chunk inherits the same
  restricted environment.
- Compiled code is refused by the three, and is a violation.
- `getmetatable` only answers for tables.

### 4. A written list of `bbfx` functions

A plugin does not receive the `bbfx` of the engine. `PluginSandboxApi` holds a written
list, `kGiven`: each name it gives, and the permission it asks for. A name that is not on the
list does not exist for a plugin, so a function added to BBFx stays closed until someone
judges it. The classes of the engine (`Animator`, `Engine`, the nodes, `Ogre`) are not on it:
their methods can run text and write files.

What is given is a copy. Reading `bbfx.midi` without the `midi` permission yields `nil`.
The permissions are described in [`plugin-api.md`](plugin-api.md#permissions).

### 5. Path sanitization

`PluginSandbox::canAccess(path, folder)` canonicalizes both paths, symlinks included, and
compares them part by part: the first must start with the second.

- **Writing** (`bbfx.fs.writeFile`, `bbfx.http.download`, `frameBuffer.saveToFile`,
  `gamepadMapping.saveFile`) and all of `bbfx.fs`: the plugin directory only. An absolute path
  outside, or `../..`, is a violation: the plugin goes to the `FAILED` state and stops.
- **Reading** a picture, a video, a model, a track or a list of files: the plugin directory,
  the contents of BBFx and `Documents\BBFx`. Anywhere else, the function raises an error. An
  Internet address asks for the `network` permission.

### 6. The manifest

`PluginValidator` rejects a plugin before any Lua runs if a path declared in its
`manifest.json` (`entry`, `nodes`, `presets`, `resources.*`) is absolute or contains a `..`
segment. Such a plugin is `FAILED` and is never loaded.

### 7. Installing and starting

- From the Community Browser or an address, a plugin is installed only over **`https`** and
  only if the catalogue gives its **SHA-256**. The archive received is compared with it.
- **Every installation shows the permissions first** and waits for the agreement of the user.
- A `bbfx://` address that comes from outside asks before it turns a plugin on.
- Removing a plugin always asks.

## Penetration tests

The canonical pen-tests live in `lua/tests/test_plugin_lot_o.lua` :

| Test ID | Attack                         | Expected outcome                    |
|---------|-------------------------------|-------------------------------------|
| O-050   | Plugin without `fs` permission | `bbfx.fs == nil`                    |
| O-051   | Plugin with `fs`, inside dir  | Read/write succeeds                 |
| O-052   | Plugin with `fs`, `../../..`  | Sandbox violation → FAILED          |
| O-053   | Plugin with `fs`, absolute    | Sandbox violation → FAILED          |

`lua/tests/test_plugin_lot_b.lua` covers the stdlib whitelist and dynamic code loading.
`lua/tests/v361_safety.lua` holds the tests of 3.6.1 (`SAF-…`): what a plugin receives with
every permission and with none, files read and written elsewhere, Internet addresses,
fingerprints of archives, and the Lua code of a project received from someone else. They run
with `.\bbfx-tests -Only safety,plugins`.

## Threat model

| Threat                          | Mitigation                               |
|---------------------------------|------------------------------------------|
| Read arbitrary FS               | Three known folders, checked at each call |
| Write arbitrary FS              | `fs` or `network` permission, plugin directory only |
| Exfiltrate via network          | `network` permission (explicit)          |
| Exfiltrate via OSC              | `osc` permission (explicit)              |
| Light or move real lamps        | `artnet` permission, and nothing leaves until the user turns sending on in the panel Lights; the desk, its looks and its flash limit are not given |
| Replace code in a node of the scene | The engine and its nodes are not given |
| Execute subprocess              | No `os.execute`, no FFI                  |
| Inject C code                   | No FFI, no `package.loadlib`             |
| Abuse `load()` with raw bytecode| `load()` refuses bytecode chunks         |
| Crash the host                  | `sol::protected_function` wraps every callback |

## What the sandbox does NOT protect against

- **Resource exhaustion** : a plugin can allocate a very large table,
  spin in a tight loop, or create 10 000 nodes. The host has no
  hard memory/CPU quota. The **Performance Meter** shows what each node
  costs. A node whose `process` fails ten times in a row is suspended.
- **Side-channel timing** : a plugin can read `os.clock()` and measure
  latency precisely.
- **UI annoyance** : a plugin with `ui` permission can register
  floating windows that the user has to disable manually.
- **Picture and tempo** : without any permission, a plugin can turn picture
  effects on and off and change the tempo.
- **What it may read, it may send** : `network` together with another
  permission can carry out what that permission reads.
- **The Lua code of a project** is not in this sandbox. Unknown code stays stopped
  until the user agrees; once accepted, it can do everything.

## Reporting a vulnerability

Open a private security advisory on the GitHub repository of BBFx (**Security → Report a
vulnerability**). Please do not file public issues for sandbox bypasses.
