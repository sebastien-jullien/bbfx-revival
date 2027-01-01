-- Cinq cadres emboîtés, de un à cinq mètres : ils s'ouvrent en entonnoir, s'aplatissent, se referment en pyramide.
-- Soixante tubes, vingt câbles : tout ce qui bouge tient à un treuil et reste sous 0,4 m par seconde.
local M = 20
local st, stage = require("show").stage("Nested Frames", {
    about = "Five square frames of light, one inside the other, make a funnel, a plateau, then a pyramid, and turn red at the peak",
    colors = { "ice", "gold", "violet", "forest" }, start = { light = 0.7, deform = 0.35, density = 0.4 } })
stage:add("EnvironmentNode", "hall", { surroundings = "none", strength = 0, ambient = { 0.004, 0.004, 0.005 }, floor = "Polished Concrete", floor_height = 0, floor_size = 900, floor_mirror = 1 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0009, dust = 0.8 })

-- ── Le grill et ses quatre pieds. ──
local ROOF = 7.8
stage:add("TrussNode", "roof", { shape = "grid", length = 7.6, depth = 7.6, inner = 0, finish = "black", position = { 0, ROOF * M, 0 } })
-- Un seul pont au milieu, en travers : rien ne passe derrière le rayon.
stage:add("TrussNode", "spine", { shape = "bridge", length = 7.6, finish = "black", position = { 0, ROOF * M, 0 } })
for i, at in ipairs({ { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } }) do
    stage:add("TrussNode", "leg " .. i, { shape = "mast", height = ROOF, finish = "black", position = { at[1] * 3.66 * M, 0, at[2] * 3.66 * M } })
end

-- ── La forme : elle met deux phrases à passer de l'entonnoir à la pyramide. L'inclinaison suit, décalée. ──
stage:add("LFONode", "form", { frequency = 1 / 64, waveform = 0, amplitude = 1, phase = 0.2, beat_sync = 1 })
stage:add("LFONode", "lean", { frequency = 1 / 32, waveform = 0, amplitude = 0.35, offset = 0.65, beat_sync = 1 })
stage:add("MathNode", "tilt", { operation = 2 })
st:link("time.beatFrac", "form.beatFrac", "lean.beatFrac")
st:link("lean.out", "tilt.a")
st:link("controls.deform", "tilt.b")

local HANG = 4.05
for i = 1, 5 do
    local side = i * 1.02 * M
    local front, wing, bars, up = "front " .. i, "sides " .. i, "frame " .. i, "height " .. i
    -- Chaque côté compte autant de tubes que le cadre a de mètres.
    stage:add("FixtureNode", front, { profile = "bbfx/tube-1m", count = i * 2, layout = "grid", columns = i, spacing = 1.02, row_spacing = i * 1.02, facing = "down", position = { 0, HANG * M, 0 } })
    stage:add("FixtureNode", wing, { profile = "bbfx/tube-1m", count = i * 2, layout = "grid", columns = i, spacing = 1.02, row_spacing = i * 1.02, facing = "down", position = { 0, HANG * M, 0 }, rotation = { 0, 90, 0 } })
    stage:add("TrussNode", bars, { shape = "frame", section = "ladder", length = i * 1.02 + 0.06, height = i * 1.02 + 0.06, width = 0.1, finish = "black", position = { 0, HANG * M, 0 }, rotation = { 90, 0, 0 } })
    -- Hauteur : la place dans la forme, moins la chute de la commande Surprise. Le petit cadre s'arrête au-dessus des mains levées.
    stage:add("MixerNode", up, { mode = 3 })
    st:drive("form.out", up .. ".in_1", (i - 3) * 0.6 * M, HANG * M)
    st:drive("controls.surprise", up .. ".in_2", (i == 1 and -0.7 or -1.1) * M)
    st:link(up .. ".out", front .. ".position.y", wing .. ".position.y")
    st:drive(up .. ".out", bars .. ".position.y", 1, 1.6)
    -- Inclinaison : le petit cadre à peine, le grand le plus, la face allumée tournée vers le public.
    st:drive("tilt.out", front .. ".rotation.x", -i * 6)
    st:drive("tilt.out", wing .. ".rotation.z", -i * 6)
    st:drive("tilt.out", bars .. ".rotation.x", -i * 6, 90)
    -- Quatre câbles par cadre, deux devant, deux derrière : ils restent droits quand le cadre penche.
    for _, end_ in ipairs({ { "a", 1 }, { "b", -1 } }) do
        local cable, foot = "cables " .. i .. end_[1], "foot " .. i .. end_[1]
        stage:add("SwarmNode", cable, { mesh = "stage_cable_drop.mesh", layout = "grid", count = 2, columns = 2, size = side * 2, copy_size = 1, copy_height = ROOF * M, material = "Stage/Black", position = { 0, HANG * M, end_[2] * side * 0.4 }, shadow = false })
        stage:add("MixerNode", foot, { mode = 3 })
        st:link(up .. ".out", foot .. ".in_1")
        st:drive("tilt.out", foot .. ".in_2", end_[2] * side * 0.4 * math.tan(math.rad(i * 6)), 2)
        st:link(foot .. ".out", cable .. ".position.y")
    end
end
local function on_all(layer) for i = 1, 5 do st:link(layer .. ".light", "front " .. i .. ".light", "sides " .. i .. ".light") end end

-- ── La lumière : des cercles qui s'élargissent dans des carrés. ──
stage:add("LightPatternNode", "ripples", { pattern = "run", direction = "from an axis", plane = "top", size = 0.16, tail = 0.5, number = 1 })
stage:add("LightPatternNode", "sweep", { pattern = "lighthouse", plane = "top", blend = "brightest", size = 0.12, tail = 0.3, number = 2, speed = -0.0625, level = 0.5 })
-- Le rouge efface tout le reste et court dans l'autre sens ; la grosse caisse allonge ses traînées.
stage:add("LightPatternNode", "red", { pattern = "run", direction = "from an axis", plane = "top", blend = "replace", size = 0.35, tail = 0.7, number = 2, speed = -0.5, color = { 1, 0.015, 0.005 } })
stage:add("LightPatternNode", "hit", { pattern = "run", drive = "hit", hit_by = "kick", direction = "from an axis", plane = "top", blend = "add", size = 0.2, tail = 0.2, speed = 0.8, fall = 1 })
for _, layer in ipairs({ "ripples", "sweep", "hit", "red" }) do on_all(layer) end

-- ── La danseuse, dessous, et le seul rayon de la scène : il descend du grill à travers les cinq cadres. ──
stage:add("FixtureNode", "shaft", { profile = "bbfx/beam-head", count = 1, facing = "down", position = { 0, (ROOF - 0.2) * M, 0 }, zoom = 1, air = 1.2 })
st:drive("controls.light", "shaft.dimmer", 1)
stage:add("SceneObjectNode", "dancer", { mesh_file = "stage_dancer.mesh", scale = { M, M, M } })

stage:camera(272, 100, -34, -54, { look = { 0, 60, 0 }, lens = 54, turn = 40, angle = -20, after = "back and forth", ease = "smooth", punch_size = 0.04 })
st:drive("controls.speed", "ripples.speed", 0.5)
st:drive("controls.density", "ripples.number", 5, 1)
st:drive("controls.density", "ripples.size", 0.4, 0.08)
st:drive("controls.density", "sweep.number", 5, 1)
st:drive("controls.energy", "hit.level", 1.6)
-- Le rouge est tenu en réserve : quand le morceau est plein, les cinq derniers temps d'une double phrase ; plus la commande
-- Energy monte, plus il commence tôt. La commande Surprise l'appelle à tout moment.
stage:add("MathNode", "heat", { operation = 2 })
st:link("music.energy", "heat.a")
st:link("controls.energy", "heat.b")
stage:add("LFONode", "phrase", { frequency = 1 / 32, waveform = 3, amplitude = 0.25, beat_sync = 1 })
st:link("time.beatFrac", "phrase.beatFrac")
stage:add("MixerNode", "call", { mode = 3 })
st:link("heat.out", "call.in_1")
st:link("phrase.out", "call.in_2")
stage:add("MapperNode", "peak", { in_min = 0.61, in_max = 0.63 })
st:link("call.out", "peak.in")
stage:add("MixerNode", "red level", { mode = 1 })
st:link("peak.out", "red level.in_1")
st:link("controls.surprise", "red level.in_2")
st:link("red level.out", "red.level")
st:hit("music.kick", "controls.energy", "red.tail", 1, 0.5)
for i = 1, 5 do
    st:drive("controls.light", "front " .. i .. ".dimmer", 0.98, 0.02)
    st:drive("controls.light", "sides " .. i .. ".dimmer", 0.98, 0.02)
end
st:tint("colors.main", "ripples.color")
st:tint("colors.accent", "sweep.color", "hit.color", "shaft.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "light", "frames", "tubes", "winch", "techno", "geometry" })
