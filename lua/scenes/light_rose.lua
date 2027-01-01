-- Une rosace sans verre : soixante-douze barres en trois couronnes, derrière un musicien seul.
-- Le spectre y pousse en rayons ; à la fin de chaque double phrase, les barres dessinent un œil.
local M = 20
local st, stage = require("show").stage("Light Rose", {
    about = "Three crowns of bars behind a guitarist: the spectrum grows in rays, then the rose opens an eye",
    colors = { "gold", "ice", "rose", "aurora" }, start = { light = 0.7, deform = 0 } })
stage:add("EnvironmentNode", "hall", { surroundings = "none", strength = 0, ambient = { 0.006, 0.006, 0.006 }, floor = "Black Mirror", floor_height = 0, floor_size = 900, floor_mirror = 0.8 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0009, dust = 1 })

-- ── Les couronnes : vingt-quatre barres d'un mètre chacune, sur un cercle de pont. ──
local HIGH, BACK = 4.35 * M, -2.4 * M
local COUNT = 24
-- Deform fait pivoter chaque barre sur son milieu : le rayon devient spirale, puis cercle. À zéro, elles respirent à peine.
stage:add("LFONode", "breath", { frequency = 1 / 32, waveform = 0, amplitude = 9, beat_sync = 1 })
st:link("time.beatFrac", "breath.beatFrac")
stage:add("MixerNode", "pivot", { mode = 3 })
st:link("breath.out", "pivot.in_1")
st:drive("controls.deform", "pivot.in_2", 81)
stage:add("LFONode", "turned", { frequency = 3 / 360, waveform = 3, amplitude = 180, offset = 180, beat_sync = 1 })      -- de 0 à 360 degrés, sans à-coup quand Speed change
st:link("time.beatFrac", "turned.beatFrac")
for i, radius in ipairs({ 1.15, 2.25, 3.35 }) do
    local crown, way = "crown " .. i, i % 2 == 1 and 1 or -1
    stage:add("FixtureNode", crown, { profile = "bbfx/tube-1m", layout = "circle", facing = "down", count = COUNT, spacing = radius * 2 * math.sin(math.pi / COUNT), pan = 90, position = { 0, HIGH, BACK }, rotation = { 0, -90, 90 } })
    stage:add("TrussNode", "ring " .. i, { shape = "circle", section = "ladder", length = radius * 2, width = 0.12, finish = "black", position = { 0, HIGH, BACK - 3 }, rotation = { 90, 0, 0 } })
    -- Deux couronnes tournent dans un sens, celle du milieu dans l'autre.
    stage:add("MathNode", "angle " .. i, { operation = 2, b = way })
    st:link("turned.out", "angle " .. i .. ".a")
    st:link("angle " .. i .. ".out", crown .. ".rotation.x")
    stage:add("MapperNode", "pan " .. i, { in_min = 0, in_max = 90, out_min = 90, out_max = 90 + way * 90, clamp = false })
    st:link("pivot.out", "pan " .. i .. ".in")
    st:link("pan " .. i .. ".out", crown .. ".pan")
end
-- L'arche qui porte tout : les cercles pendent à sa poutre, une échelle les tient entre eux.
stage:add("TrussNode", "arch", { shape = "arch", length = 8.9, height = 9, finish = "black", position = { 0, 0, BACK + 4 } })
stage:add("TrussNode", "spine", { shape = "mast", section = "ladder", height = 8, width = 0.2, plates = false, finish = "black", position = { 0, 0.7 * M, BACK - 5 } })
stage:add("TrussNode", "beam", { shape = "bridge", section = "ladder", length = 7.6, width = 0.2, finish = "black", position = { 0, HIGH, BACK - 5 } })
local function on_all(layer) for i = 1, 3 do st:link(layer .. ".light", "crown " .. i .. ".light") end end

-- ── La lumière. ──
stage:add("LightPatternNode", "rays", { pattern = "spectrum", drive = "sound", direction = "around", plane = "front", upright = true, mirror = "quarters", tail = 0.15, colors = "place" })
stage:add("LightPatternNode", "pulse", { pattern = "run", drive = "hit", hit_by = "kick", direction = "from an axis", plane = "front", blend = "add", size = 0.1, tail = 0.35, speed = 0.8, fall = 1 })
-- Des pétales lents, entre les rayons.
stage:add("LightPatternNode", "petals", { pattern = "lighthouse", plane = "front", blend = "brightest", number = 4, size = 0.1, tail = 0.4, speed = -0.03125 })
stage:add("LightPatternNode", "eye", { pattern = "drawing", drawing = "eye", plane = "front", blend = "replace", size = 0.4, speed = 0.125 })
for _, layer in ipairs({ "rays", "petals", "pulse", "eye" }) do on_all(layer) end
-- Les charlestons piquent la couronne du bord.
stage:add("LightPatternNode", "sparks", { pattern = "sparkle", drive = "hit", hit_by = "hat", blend = "add", amount = 0.12, fall = 0.4 })
st:link("sparks.light", "crown 3.light")
-- L'œil s'ouvre les huit derniers temps d'une double phrase, ou quand la commande Surprise l'appelle.
stage:add("LFONode", "phrase", { frequency = 1 / 32, waveform = 3, amplitude = 1, beat_sync = 1 })
st:link("time.beatFrac", "phrase.beatFrac")
stage:add("MapperNode", "last bars", { in_min = 0.5, in_max = 0.56 })
st:link("phrase.out", "last bars.in")
stage:add("MixerNode", "opens", { mode = 1 })
st:link("last bars.out", "opens.in_1")
st:link("controls.surprise", "opens.in_2")
st:link("opens.out", "eye.level")

-- ── Le musicien, à contre-jour. ──
stage:add("SceneObjectNode", "riser", { mesh_file = "stage_riser.mesh", scale = { M, M, M } })
stage:add("SceneObjectNode", "guitarist", { mesh_file = "stage_guitarist.mesh", position = { 0, 8, 0 }, scale = { M, M, M } })
-- Une lyre posée au sol, cachée derrière lui, borde son dos sans se montrer dans l'air.
stage:add("FixtureNode", "rim", { profile = "bbfx/beam-head", count = 1, facing = "up", tilt = 35, position = { 0, 0, -18 }, zoom = 0.4, air = 0, shadow = true })

stage:camera(290, 90, -36, -34, { look = { 0, 64, -20 }, lens = 54, turn = 40, angle = -20, after = "back and forth", ease = "smooth", punch_size = 0.04 })
st:drive("controls.energy", "pulse.level", 1.6)
st:drive("controls.energy", "sparks.level", 1.4)
st:drive("controls.density", "petals.level", 1)
st:drive("controls.density", "petals.number", 6, 2)
st:drive("controls.light", "rim.dimmer", 1)
st:drive("controls.speed", "turned.frequency", 6 / 360)
for i = 1, 3 do st:drive("controls.light", "crown " .. i .. ".dimmer", 0.98, 0.02) end
st:tint("colors.main", "rays.color", "petals.color", "eye.color")
st:tint("colors.accent", "rays.second", "pulse.color", "sparks.color", "rim.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "light", "rose", "tubes", "spectrum", "concert", "guitar" })
