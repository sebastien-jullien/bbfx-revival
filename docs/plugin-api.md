# BBFx v3.9.0 Plugin API reference

> **Audience** : plugin authors. Everything described here can be called from
> a plugin's `init.lua` once the corresponding permission is granted. BBFx gives
> plugins a written list of functions: what is not on this page, or in
> [Studio only](#studio-only), does not exist for a plugin.

## Table of contents

- [Lifecycle](#lifecycle)
- [Permissions](#permissions)
- [Namespaces](#namespaces)
  - [bbfx.plugin](#bbfxplugin)
  - [bbfx.midi](#bbfxmidi)
  - [bbfx.osc](#bbfxosc)
  - [bbfx.artnet](#bbfxartnet)
  - [bbfx.textureShare](#bbfxtextureshare)
  - [bbfx.gamepad](#bbfxgamepad)
  - [bbfx.noise](#bbfxnoise)
  - [bbfx.easing](#bbfxeasing)
  - [bbfx.tempo](#bbfxtempo)
  - [bbfx.music](#bbfxmusic)
  - [bbfx.timeline](#bbfxtimeline)
  - [bbfx.http](#bbfxhttp)
  - [bbfx.websocket](#bbfxwebsocket)
  - [bbfx.assets](#bbfxassets)
  - [bbfx.fs](#bbfxfs)
  - [bbfx.json](#bbfxjson)
  - [bbfx.ui](#bbfxui)
  - [bbfx.media](#bbfxmedia)
  - [bbfx.images](#bbfximages)
  - [bbfx.sequences](#bbfxsequences)
  - [bbfx.models](#bbfxmodels)
  - [bbfx.geometry](#bbfxgeometry)
  - [bbfx.sdf](#bbfxsdf)
  - [bbfx.fractals](#bbfxfractals)
  - [bbfx.lsystem](#bbfxlsystem)
  - [bbfx.renderTexture](#bbfxrendertexture)
  - [bbfx.frameBuffer](#bbfxframebuffer)
  - [bbfx.compositor](#bbfxcompositor)
  - [bbfx.scene](#bbfxscene)
  - [bbfx.score](#bbfxscore)
  - [bbfx.output](#bbfxoutput)
- [Studio only](#studio-only)
- [Migration v3.4 → v3.5](#migration-v34--v35)
- [What changed in 3.5.3](#what-changed-in-353)
- [What changed in 3.6](#what-changed-in-36)
- [Best practices](#best-practices)
- [Common pitfalls](#common-pitfalls)

## Lifecycle

```
  ┌──────────────┐  scanDirectories()  ┌──────────────┐
  │  DISCOVERED  │ ───────────────────▶│  VALIDATED   │
  └──────────────┘                      └──────┬───────┘
                                               │ load()
                                               ▼
       ┌──────────────┐  enable()        ┌──────────────┐
       │   LOADED     │ ────────────────▶│   ENABLED    │
       └──────────────┘◀──── disable() ──└──────────────┘
               │                                 │
               │ unload()                        │ onSandboxViolation
               ▼                                 ▼
       ┌──────────────┐                 ┌──────────────┐
       │  UNLOADED    │                 │    FAILED    │
       └──────────────┘                 └──────────────┘
```

Your plugin's `init.lua` returns a table with hooks:

```lua
return {
    onEnable  = function(ctx) --[[ claim resources, register nodes ]] end,
    onDisable = function()    --[[ release resources ]] end,
}
```

`ctx.plugin` is the sandbox-specific plugin authoring API (see
`bbfx.plugin` below).

`ctx.restored` is `true` when the plugin comes back by itself: BBFx starting,
hot reload, undo of a deactivation. A plugin that changes the scene does so only
when the user asked for it: `if ctx.restored then return end`.

Disabling a plugin leaves its nodes in the scene. They stop where they are, say
why in the editor, are saved with the project with their values and links, and
start again when the plugin is enabled.

## Permissions

Declare permissions in `manifest.json` :

```json
{ "permissions": ["midi", "osc", "fs"] }
```

| Permission      | Grants                                                  |
|-----------------|---------------------------------------------------------|
| `audio`         | `bbfx.music.*`                                          |
| `midi`          | `bbfx.midi.*`                                           |
| `osc`           | `bbfx.osc.*`                                            |
| `artnet`        | `bbfx.artnet.*`                                         |
| `texture-share` | `bbfx.textureShare.*`                                   |
| `network`       | `bbfx.http.*`, `bbfx.websocket.*`, `bbfx.assets.*`      |
| `fs`            | `bbfx.fs.*`, `bbfx.frameBuffer.saveToFile`, `bbfx.gamepadMapping.saveFile` (confined to plugin dir, except its `manifest.json`: a plugin does not grant itself permissions) |
| `ui`            | `bbfx.ui.*`                                             |
| `gamepad`       | `bbfx.gamepad.*`, `bbfx.gamepadMapping.*`, `bbfx.joystick.*` |
| `models`        | `bbfx.models.*`                                         |
| `scene`         | `bbfx.scene.*`, `bbfx.score.*`, `bbfx.output.*`         |

Without any permission, a plugin can compute, draw, follow the tempo and hold its
own nodes: `bbfx.plugin`, `noise`, `easing`, `tempo`, `timeline`, `json`, `media`,
`images`, `sequences`, `geometry`, `sdf`, `fractals`, `lsystem`, `renderTexture`,
`frameBuffer` (except `saveToFile`), `compositor`, `bbfx.texturedMaterial(texture)`,
which returns the name of a material that shows a texture, and `bbfx.version`.

Missing permission → the namespace is `nil` in your plugin's environment: test it
(`if bbfx.midi then … end`) to do without. Calling a method on `nil` while the
plugin starts is a Lua error, and the plugin goes to the `FAILED` state.

**Reading a file.** `images.load`, `media.openVideo`, `sequences.*`, `models.import`,
`music.load`, `gamepadMapping.loadFile` and `assets.*` look in the folder of the plugin
first, then in the contents of BBFx and in `Documents\BBFx` (on Linux, the folder `BBFx` of
your documents). Anywhere else, they raise an error. An Internet address also asks for the `network` permission.

## Namespaces

### bbfx.plugin

In-plugin authoring API (`ctx.plugin` inside `onEnable`).

| Method                           | Description                            |
|----------------------------------|----------------------------------------|
| `registerNodeType(id, spec)`     | Register a custom AnimationNode type.  |
| `registerPreset(id, preset)`     | Register a preset for the browser.     |
| `loadShader(relPath) → name`     | Full name of a shader of the plugin, `<plugin id>/<path>`, for `vert_shader` and `frag_shader`. |
| `loadTexture(relPath) → name`    | Load a picture of the plugin, under its full name. Any node can show it. |
| `loadMaterial(relPath) → name`   | Load an OGRE material file. Name of its first material, `nil` without one. |
| `loadParticleTemplate(relPath) → name` | Name of the first particle system of the file, in alphabetical order, `nil` without one. |
| `getId() → string`               | Plugin id.                             |
| `getVersion() → string`          | Plugin version.                        |
| `getDir() → string`              | Plugin directory absolute path.        |
| `getResourceGroup() → string`    | OGRE resource group of the plugin.     |
| `list()`, `info(id)`             | Installed plugins, and one of them.    |
| `currentBBFxVersion() → string`  | Version of BBFx.                       |

#### registerNodeType

```lua
ctx.plugin.registerNodeType("Wobble", {
    category = "Geometry",
    color    = { 0.3, 0.8, 0.4, 1.0 },
    inputs   = { "speed", "amount" },
    outputs  = { "value", "meshName" },
    params   = {                                   -- optional, one entry per input
        speed  = { default = 1,   min = 0, max = 10 },
        amount = { default = 0.5, min = 0, max = 1  },
    },
    process = function(self, ports, state)
        state.mesh = state.mesh or bbfx.geometry.createSphere(self:getName() .. "_ball", 1, 16, 16)
        local beat = bbfx.tempo.getBeat()
        ports.value = math.sin(beat * ports.speed) * ports.amount
        ports.meshName = state.mesh                -- text output
    end,
})
```

The node type is called `<plugin id>.<name>`, here `my-org.my-plugin.Wobble`.

- `self` : the node. `getName()`, `getErrorText()`, `getInputNames()`, `getOutputNames()`, `getInput(name)`,
  `getOutput(name)`, `getTargetNodeName()`, `getTargetNodeNames()`, and the objects linked to its `entity` input:
  `getTargetSceneNode()`, `getTargetSceneNodes()`. An object answers `getName`, `setPosition`, `getPosition`,
  `setOrientation`, `getOrientation`, `setScale`, `getScale`, `translate`, `yaw`, `pitch`, `roll`, `lookAt` and
  `setVisible`, nothing else of the engine (no parent, no children, no attached object). You may keep `self`, a port or
  an object: once it is deleted, every call raises an error that says « no longer exists ».
- `ports` : read the inputs, write the outputs, by name.
- `state` : a table kept for this node alone. Two nodes of the same type never
  share anything through it. It is new at the start of an export, so that two exports
  give the same pictures; the live show then finds its own again. A node linked to
  several objects is called for each of them, with one `state` per object.
- Writing a string to an output publishes it as a read-only setting of the node.
  Link a mesh name to the `mesh_source` input of a `SceneObjectNode` to show it,
  a texture name to `material_source`, `tex_a_source` or `tex_b_source`.
- An error stops this call only. After ten errors in a row the node is
  suspended, with one entry in Plugin Errors. It starts again when it is switched
  off and on, or when the plugin is reloaded.

#### registerPreset

```lua
ctx.plugin.registerPreset("wobbly_sphere", {
    category = "Geometry",
    nodes = {
        { name = "wobble", type = "my-org.my-plugin.Wobble", params = { speed = 2 } },
        { name = "object", type = "SceneObjectNode" },
    },
    links = {
        { from = "wobble", fromPort = "value",    to = "object", toPort = "position.y" },
        { from = "wobble", fromPort = "meshName", to = "object", toPort = "mesh_source" },
    },
    primary = "wobble",      -- node that receives the general settings of the preset
})
```

It appears in the preset browser as `<plugin id>.<name>`.

### bbfx.midi

```lua
local ports     = bbfx.midi.listInputPorts()
local cc        = bbfx.midi.getCC(channel, cc)          -- 0..1
local noteOn    = bbfx.midi.isNoteOn(channel, note)
local velocity  = bbfx.midi.getNoteVelocity(channel, note)   -- 0..1
bbfx.midi.sendCC   (outDevId, channel, cc,   value)          -- 0..127
bbfx.midi.sendNoteOn (outDevId, channel, note, velocity)
bbfx.midi.sendNoteOff(outDevId, channel, note)
bbfx.midi.learn("paramName", function(kind, ch, num, val) end)
```

### bbfx.osc

```lua
bbfx.osc.listen(port)
local handle = bbfx.osc.on("/bbfx/*/fader", function(addr, val) end)
bbfx.osc.off(handle)
bbfx.osc.send("127.0.0.1:8000", "/bbfx/cue", 0.5, 42, "hello")
local last = bbfx.osc.get("/bbfx/cue")
```

### bbfx.artnet

```lua
bbfx.artnet.listen()
local ok, why = bbfx.artnet.send("127.0.0.1", universe, channel, value)      -- value: 0..255
bbfx.artnet.sendBulk("127.0.0.1", universe, start, { 100, 200, 50 })
bbfx.artnet.release("127.0.0.1", universe)    -- its channels fall back to zero
bbfx.artnet.onReceive(universe, function(u, ch) end)
local ch = bbfx.artnet.getChannels(universe)  -- table of 512 numbers, 0..1
local why = bbfx.artnet.problem()             -- why nothing arrives, or nil
```

Real lamps may be at the other end. `send` and `sendBulk` return `false` and the reason until the
user has clicked **Send to the lamps** in the panel **Lights** and accepted the question of BBFx. No
function opens it for them: tell your users to do it, and do not send again and again meanwhile.
BBFx holds each value until the next one, so one call is enough.

The light desk (`bbfx.light`) and the library of lamps (`bbfx.fixtures`) are not given to plugins.

### bbfx.textureShare

Sharing pictures with other programs is not included in the delivered BBFx: these
functions answer, but no picture leaves or arrives.

```lua
local recv = bbfx.textureShare.createReceiver("obs-source")
print(recv.backend())         -- "Null" in the delivered version
recv.update()
local tex = recv.getTextureName()
recv.release()
```

### bbfx.gamepad

```lua
local n      = bbfx.gamepad.count()
local name   = bbfx.gamepad.getName(0)
local lx, ly = bbfx.gamepad.getLeftStick(0)
local rx, ry = bbfx.gamepad.getRightStick(0)
local lt, rt = bbfx.gamepad.getTriggers(0)
local pressed= bbfx.gamepad.isPressed(0, 0)
bbfx.gamepad.rumble(0, 0.6, 0.9, 200)
bbfx.gamepad.setLED(0, 255, 0, 128)
```

### bbfx.noise

```lua
bbfx.noise.simplex2D(x, y, seed)
bbfx.noise.simplex3D(x, y, z, seed)
bbfx.noise.simplex4D(x, y, z, w, seed)
bbfx.noise.worley2D (x, y, seed)
local cx, cy = bbfx.noise.curl2D(x, y, seed)
bbfx.noise.fbm2D(x, y, { octaves=4, lacunarity=2, gain=0.5, seed=42 })
local tex = bbfx.noise.generateTexture(512, 512,
    { kind="fbm", scale=8, octaves=5, seed=0 })
```

### bbfx.easing

```lua
local v = bbfx.easing.easeInOutCubic(0.5)
local x = bbfx.easing.lerp(0, 100, 0.3, "easeInQuad")
local r,g,b = bbfx.easing.lerpColor(0,0,0, 1,1,1, 0.5, "linear")
local p = bbfx.easing.bezier(0.5, p0, p1, p2, p3)
```

Supported : `linear`, `easeIn{Quad,Cubic,Sine,Expo,Circ,Back,Elastic,Bounce}`
+ `easeOut*` + `easeInOut*`.

### bbfx.tempo

```lua
bbfx.tempo.setSource("manual")   -- "manual" | "midi_clock"; "audio" is the same as "manual":
                                 -- the tempo heard by a BeatDetectorNode of the scene is followed in both cases
bbfx.tempo.setManualBPM(128)
local bpm   = bbfx.tempo.getBPM()
local beat  = bbfx.tempo.getBeat()
local phase = bbfx.tempo.getBeatPhase()
local h = bbfx.tempo.onNextBeat(function() print("beat") end)
bbfx.tempo.onNextBar(function() print("bar") end)
bbfx.tempo.onSubdivision(4, function() print("16th") end)   -- 4 times per beat
bbfx.tempo.off(h)
```

`onNextBeat` and `onNextBar` call the function once; `onSubdivision` repeats until `off`.

A function given to BBFx (tempo, OSC, Art-Net, web, MIDI learn) leaves with the plugin. When it fails, the error
is in **Plugins > Errors**, with the name of the function it was given to.

### bbfx.music

(Requires `audio` permission.) The track of the project. Times are in seconds.

```lua
if bbfx.music.isAnalyzed() then
    local map = bbfx.music.getMap()             -- tempo, hits and sections
end
print(bbfx.music.isPlaying(), bbfx.music.getPosition())
```

Also `load`, `unload`, `play`, `pause`, `stop`, `seek`, `setGrid`, `setVolume`,
`getVolume`, `setLatency`, `getLatency`, `isReady` and `getError`.

### bbfx.timeline

```lua
local t = bbfx.timeline.create({ duration=10, loop=true, speed=1 })
t.addKey(0,   0,  "linear")
t.addKey(5,   50, "easeInOutCubic")
t.addKey(10,  0,  "linear")
t.addEvent(5, function() print("midpoint") end)
t.play()
-- per frame:
t.update(dt)
local v = t.getValue()
```

The curve of a key leads **to** that key. Played again after its end, a timeline starts over; with a
negative speed it runs backwards.

### bbfx.http

```lua
bbfx.http.get("https://example.com", function(r)
    print(r.status, r.body)
end)
local r = bbfx.http.getSync("https://example.com")
bbfx.http.post(url, { body="hello", headers={["Content-Type"]="text/plain"} },
    function(r) end)
bbfx.http.download(url, "dest.bin", {
    sha256 = "hex",
    onProgress = function(d, t) end,
    onComplete = function(ok, path, err) end,
})
```

A missing page is a failure, and a failure leaves the file already in place as it was.

### bbfx.websocket

WebSocket is not included in this version of BBFx: every connection is refused. Use
`bbfx.http` or `bbfx.osc`.

```lua
local ws = bbfx.websocket.connect("wss://example.com/ws", {
    onError = function(err) print(err) end,      -- called at once
})
print(ws:isSupported())                          -- false
```

### bbfx.assets

(Requires `network` permission.) Shared files, known by their SHA-256.

```lua
print(bbfx.assets.load_pack("my_pack.lua"))      -- number of files listed
local name = bbfx.assets.load("my_picture")      -- loads it, returns its file name
```

Also `resolve`, `download(url, sha256)`, `compute_sha256`, `is_cached`, `cache_path`,
`cache_root` and `entry_count`.

### bbfx.fs

```lua
local body = bbfx.fs.readFile("data.txt")
bbfx.fs.writeFile("out.txt", "hello")
local lines = bbfx.fs.readLines("list.txt")
local exists = bbfx.fs.exists("thumb.png")
local entries = bbfx.fs.listDir("textures")
```

All paths are resolved relative to your plugin's directory. Path
traversal (`../..`) and absolute paths are refused. For a file that does not exist, `readFile` gives
`nil`, `readLines` an empty table and `bbfx.http.sha256File` an empty text; the `load…` functions of
`bbfx.plugin` raise an error. `writeFile` returns true once the whole file is on the
disk; otherwise the previous one is kept.

### bbfx.json

```lua
local s = bbfx.json.encode({ a=1, b={1,2,3}, c="hi" })
local t = bbfx.json.decode(s)
```

### bbfx.ui

(Requires `ui` permission.)

```lua
bbfx.ui.registerPanel("My Panel", function()
    bbfx.ui.text("Hello")
    if bbfx.ui.button("Click me!") then print("clicked") end
    local changed, v = bbfx.ui.sliderFloat("Gain", 0.5, 0, 1)
    bbfx.ui.image("Chrome.jpg", 128, 128)
end)
```

`bbfx.ui.image` takes the name of any picture of the resources, or of one loaded with
`bbfx.images.load`. It returns true once the picture is drawn; while it is being read, its place is kept.

A function that edits a value first returns true when it has just changed, then the value to
keep. More than fifty functions: text, button, checkbox, slider, input, color, combo, listBox,
treeNode, columns, image, plot, progressBar, tabs, popup, tooltip. `registerInspectorWidget`
replaces one setting of the Inspector.

### bbfx.media

```lua
local clip = bbfx.media.openVideo("video.mp4", { width=1280, height=720, fps=30 })
clip.play()
clip.setLoop(true)
local tex = clip.getTextureName()
clip.update(dt)  -- per frame
clip.close()
```

### bbfx.images

```lua
local img = bbfx.images.load("my_texture.png")
print(img.getTextureName())
img.release()
```

### bbfx.sequences

```lua
local seq = bbfx.sequences.loadGif("anim.gif")
seq.setFPS(24); seq.setLoop(true); seq.play()
seq.update(dt)
local tex = seq.getTextureName()
```

### bbfx.models

```lua
local mesh = bbfx.models.import("model.obj")
print(mesh.getMeshName())
```

### bbfx.geometry

```lua
bbfx.geometry.createSphere("my_sphere", 1.0, 16, 32)
local verts = { 0,0,0, 0,0,1, 0,0,   10,0,0, 0,0,1, 1,0,   0,10,0, 0,0,1, 0,1 }
bbfx.geometry.createMesh("my_custom", verts, { 0, 1, 2 }, "BaseWhiteNoLighting")
bbfx.geometry.updateVertices("my_custom", verts)
```

Eight numbers per vertex: position, normal, texture coordinates. Three indices per triangle,
from 0. Also `createPlane`, `createCylinder` and `createTorus`. A triangle that uses a missing point is
refused: `createMesh` returns an empty text and the log names it.

### bbfx.sdf

```lua
local d = bbfx.sdf.sphere(x, y, z, cx, cy, cz, radius)
local blend = bbfx.sdf.opSmoothUnion(d1, d2, 0.3)
local meshName = bbfx.sdf.toMesh("my_blob",
    function(x,y,z) return bbfx.sdf.sphere(x,y,z, 0,0,0, 1) end,
    -2, -2, -2, 2, 2, 2, 24)      -- resolution, up to 256
```

### bbfx.fractals

```lua
local m = bbfx.fractals.mandelbrot(1024, 1024, {
    centerX=-0.75, centerY=0, zoom=1.5, maxIter=200, colorScheme="fire" })
local j = bbfx.fractals.julia(1024, 1024, {
    cReal=-0.8, cImag=0.156, maxIter=200, colorScheme="ocean" })
```

Color schemes : `rainbow`, `fire`, `ocean`, `grayscale`.

Each set of options has its own texture, here and with `bbfx.noise.generateTexture`; the last 32 are kept.

### bbfx.lsystem

```lua
local ls = bbfx.lsystem.create({
    axiom="F", rules={ F="F[+F]F[-F]F" },
    iterations=4, angle=25.7, step=1.0 })
local mesh = ls.generateMesh("my_tree")
```

### bbfx.renderTexture

```lua
local rt = bbfx.renderTexture.create("my_rt", 512, 512,
    { format="RGBA16F", msaa=0, depthBuffer=true })
rt.setCamera("MainCamera")      -- the camera of the scene
rt.update()
local pixels = rt.readPixels()  -- red, green, blue, opacity of each point, from the top left
rt.release()
```

The texture shows the scene alone, with its own proportions: no text overlay, no editor marks. With
`depthBuffer=false` the last object drawn covers the others, even nearer ones.

### bbfx.frameBuffer

```lua
bbfx.frameBuffer.saveToFile("capture.png")             -- picture of the scene, needs `fs`
bbfx.frameBuffer.saveToFile("rt.png", "my_rt")         -- a specific texture
local r,g,b,a = bbfx.frameBuffer.getPixel("my_rt", 256, 256)
local w,h = bbfx.frameBuffer.getResolution()
```

### bbfx.compositor

```lua
bbfx.compositor.enable("Bloom")
bbfx.compositor.disable("Bloom")
local all = bbfx.compositor.listAvailable()
bbfx.compositor.registerCustom("MyChain", compositorScriptBody)   -- true if the script defines "MyChain"
```

### bbfx.scene

(Requires `scene` permission.) Used by exported scenes and sub-graphs.

```lua
bbfx.scene.applyPreset({
    nodes = {
        { id = "lfo",  type = "LFONode", position = { x = 0, y = 0 }, ports = { frequency = 0.5 } },
        { id = "cube", type = "SceneObjectNode", params = { mesh_file = "cube.mesh" } },
    },
    links = {
        { from_node = "lfo", from_port = "out", to_node = "cube", to_port = "position.y" },
    },
})
bbfx.scene.applyPreset(graph, { add = true })   -- add instead of replacing
```

Content that cannot work is refused at once with a readable error. The change is
made between two frames and can be undone.

`bbfx.scene.activate(name [, beats])` puts a scene of the project on screen,
`bbfx.scene.transition(name, transition [, duration] [, beats])` chooses how, and
`bbfx.scene.current()` names the one on screen.

### bbfx.score

(Requires `scene` permission.) The score of the project, in bars counted from 1:
`write(sections, moments)`, `build`, `text()`, `section([name])` and `jump(section)`.

### bbfx.output

(Requires `scene` permission.)

```lua
bbfx.output.applyTemplate({
    { width = 1920, height = 1080, blendEnabled = true,
      blend = { left = 0, right = 0.1, top = 0, bottom = 0, gamma = 2.2 } },
})
```

## Studio only

These are available in the Studio console and in scripts started with BBFx, never
inside a plugin: `bbfx.authoring`, `bbfx.hotreload`, `bbfx.github`,
`bbfx.community`, `bbfx.ratings`, `bbfx.deeplink`.

```lua
local id = bbfx.authoring.suggestId("Jane Doe", "My Plugin")   -- "jane-doe.my-plugin"
local path, why = bbfx.authoring.exportScenePreset(meta, graph) -- nil + reason if refused
local path, why = bbfx.authoring.exportSubgraph(meta, graph)
local path, why = bbfx.authoring.exportOutputTemplate(meta, outputs)
local path, why = bbfx.authoring.writePlugin(meta, initLuaBody, extraFiles)
```

A name already used is refused, unless `meta.overwrite = true`: the plugin in place
is then kept in `.<id>.previous` beside the new one. A plugin that would not be
valid is never put in place.

## Migration v3.4 → v3.5

- **`io.*` and `os.*` are now sandboxed.** Replace any `io.open`,
  `io.read`, `os.remove` with `bbfx.fs.*` (requires `fs` permission).
- **`load`, `loadfile` and `dofile` are sandboxed.** Text only, plugin-dir-relative
  paths only: compiled code is refused and stops the plugin.
- **`bbfx.JoystickManager` → `bbfx.gamepad`** — `bbfx.joystick` is another
  name of `bbfx.gamepad`, kept for older scripts.
- **Plugin ids must match `^[a-z0-9-]+\.[a-z0-9-]+$`** — one dot,
  kebab-case only.

## What changed in 3.5.3

- `process(self, ports, state)` really receives `ports`, and has its own `state`.
- `math`, `string`, `table`, `coroutine` and `utf8` are copies: changing them only
  affects your plugin. The engine's functions and classes cannot be changed.
- `string.dump` is gone. `getmetatable` only answers for tables.
- `bbfx.TcpServer`, `bbfx.StdinReader`, `bbfx.VideoExporter`, `bbfx.InputRecorder`
  and `bbfx.InputPlayer` are no longer given to plugins.
- `registerPreset` presets appear in the browser and can be loaded.
- A setting declared in `params` appears in the inspector with its limits.

## What changed in 3.6

- 3.6.0 adds `bbfx.music`, `bbfx.score`, `bbfx.scene.activate`, `transition` and `current`.
- 3.6.1 gives plugins **a written list of functions**. The classes of the engine
  (`bbfx.Animator`, `bbfx.Engine`, the nodes, `Ogre`…) are not on it any more: a plugin
  works through its own nodes, `bbfx.scene.applyPreset` and the links the user makes.
- Files are read only in the folder of the plugin, the contents of BBFx and `Documents\BBFx`.
- `dependencies` is followed: the plugins it names start first, and a plugin stops with those
  it needs.
- `bbfx.ui.image` shows a picture that nothing had loaded yet.
- 3.6.2 adds no function. Plugins run on Linux too: write the names of your files with their exact
  capital letters and `/` between folders. `bbfx.fs.readFile` refuses a folder on both systems.
- 3.7.0 adds no function. A plugin can bring its translations: see
  [Translating a plugin](plugin-authoring-guide.md#translating-a-plugin).
- 3.8.0 adds no function. A plugin cannot turn the camera on: `LiveCameraNode` films only after the
  agreement of the user, whoever creates it.
- 3.9.0 adds `bbfx.artnet.release` and `bbfx.artnet.problem`. `send` and `sendBulk` now answer, and
  send nothing until the user has turned the lamps on for the project.
- 3.9.0 also corrects: `readPixels` gives red, green, blue, opacity (it gave blue, green, red); `bbfx.osc.send`
  sends `42` as an integer and `42.0` as a decimal number; the curves of `bbfx.timeline` are followed; `depthBuffer=false`
  is followed; `..` in a path stops at the folder of the plugin; two noises or fractals with different options no longer
  share one texture; reading a missing file no longer stops the plugin; two plugins can have files of the same name;
  `load` and `loadfile` follow the environment they are given.
- 3.9.0 lets a plugin keep `self`, a port or a linked object: once deleted, they raise an error instead of being read. A
  linked object has no `getParentSceneNode`, `createChildSceneNode`, `attachObject` nor `detachObject` any more.
- 3.9.0 no longer lets a plugin write its own `manifest.json`. Enabling a plugin always reads its folder again, and a
  refusal is written in **Plugins > Errors**. Installing a newer version of a running plugin stops it (`onDisable`, then
  `onUnload`) and starts the new one, with the plugins that need it; removing it gives back the plugin delivered with BBFx.

## Best practices

1. **Declare the minimum set of permissions** your plugin actually
   uses. Users notice over-permissioned plugins.
2. **Use `onDisable` to release resources** (close videos, release
   textures). Not releasing leaks between hot-reloads. Panels, node types
   and the functions given to BBFx leave with the plugin by themselves.
3. **Keep `process()` cheap.** Node process runs every frame for
   every enabled node. Cache computed meshes / textures keyed on
   input parameters.
4. **Use `bbfx.tempo.onNextBeat`** instead of polling `getBeatPhase()`
   for rhythmic events — it's callback-based and won't miss beats.
5. **Ship a README.md** — the Community Browser displays it in the
   details panel.

## Common pitfalls

- **Path traversal refused** : `bbfx.fs.readFile("../../secrets")`
  → sandbox violation → plugin FAILED.
- **UI permission required for `bbfx.ui.*`** : even reading it
  requires the permission; otherwise the whole namespace is `nil`.
- **`generateMesh` returns `""`** if the LSystem / SDF expression
  produces an empty set. Check before linking it to `mesh_source`.
- **Async callbacks fire between two frames.** In a script started with
  `bbfx`, without the Studio, call `bbfx.http.pump()` yourself.
