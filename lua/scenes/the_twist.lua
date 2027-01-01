-- Quarante-huit barres sur un même axe, chacune un peu plus tournée que la précédente : l'ensemble se vrille et se déroule.
local st, stage = require("show").stage("The Twist", { about = "Forty-eight bars on a single axle, each a few degrees further than the last: a helix that winds and unwinds",
    colors = { "white", "gold", "ice", "blood" }, start = { speed = 0.4, light = 0.65, deform = 0.4 } })
local COUNT, GAP, HIGH = 48, 0.4, 46
local HALF = (COUNT - 1) * GAP * 10
stage:add("EnvironmentNode", "hall", { surroundings = "studio_rim", strength = 0.025, ambient = { 0.002, 0.002, 0.002 }, floor = "Black Mirror", floor_height = 0, floor_size = 1200, floor_gloss = 0.85 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0012, dust = 1 })
-- Toujours allumées : un souffle lent les parcourt, et chaque coup envoie un éclat du fond vers nous.
stage:add("LightPatternNode", "breath", { pattern = "wave", direction = "depth", size = 0.3, tail = 0.6, speed = 0.0625, level = 0.7 })
stage:add("LightPatternNode", "flash", { pattern = "wave", drive = "hit", hit_by = "kick", direction = "depth", blend = "brightest", size = 0.06, tail = 0.25, speed = 0.7, fall = 0.5 })
stage:add("FixtureNode", "bars", { profile = "bbfx/tube-2m", layout = "column", facing = "up", count = COUNT, spacing = GAP, position = { 0, HIGH, 0 }, rotation = { 90, 0, 0 }, universe = 1 })
for _, layer in ipairs({ "breath", "flash" }) do st:link(layer .. ".light", "bars.light") end
-- L'arbre qui les porte, pendu au plafond par trois échelles.
stage:add("TrussNode", "axle", { shape = "bridge", section = "ladder", length = HALF / 10 + 0.8, width = 0.1, finish = "black", position = { 0, HIGH, -3 }, rotation = { 0, 90, 0 } })
for i, z in ipairs({ -HALF - 4, 4, HALF - 12 }) do stage:add("TrussNode", "hanger " .. i, { shape = "mast", section = "ladder", height = 8, width = 0.1, finish = "black", position = { 0, HIGH, z } }) end
stage:add("SceneObjectNode", "visitor", { mesh_file = "stage_spectator_4.mesh", position = { 30, 0, 120 }, rotation = { 0, 250, 0 }, scale = { 20, 20, 20 } })
-- Deform enroule, Speed berce, Energy serre avec les graves ; Surprise remet toutes les barres dans le même plan.
st:turn("bars.pan", 11.25)
stage:add("LFONode", "sway", { waveform = 0, frequency = 1 / 32, beat_sync = 1 })
st:drive("controls.speed", "sway.amplitude", 11.5)
stage:add("MixerNode", "wind", { mode = 3 })
st:drive("controls.deform", "wind.in_1", 23, 2)
st:link("sway.out", "wind.in_2")
st:hit("music.low", "controls.energy", "wind.in_3", 3.4)
stage:add("MathNode", "held", { operation = 2 })
st:link("wind.out", "held.a")
st:drive("controls.surprise", "held.b", -1, 1)
st:link("held.out", "bars.twist")
-- De trois quarts, puis presque dans l'axe.
stage:add("ShotNode", "camera", { kind = "travel", from = { 150, 62, 270 }, to = { 60, HIGH, 275 }, look = { 0, 38, 90 }, lens = 34, beats = 32, after = "back and forth", ease = "smooth", punch_size = 0.04, avoid = false })
st:drive("controls.camera", "camera.from.x", -210, 270)
st:drive("controls.camera", "camera.from.z", 110, 210)
st:drive("controls.camera", "camera.to.z", -130, 340)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.energy", "flash.level", 1.6)
st:drive("controls.density", "breath.number", 5, 1)
st:drive("controls.light", "bars.dimmer", 0.8, 0.15)
st:drive("controls.light", "bars.air", 2, 0.4)
st:tint("colors.main", "bars.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "light", "tubes", "helix", "white", "installation" })
