-- Quatre-vingt-dix barres de points sur trois ponts cintrés : des rideaux de lumière qui s'ouvrent et se ferment.
local st, stage = require("show").stage("Strip Arcs", { about = "Ninety bars of light on three curved trusses draw curtains that open and close", colors = { "copper", "ocean", "violet", "steel" }, start = { energy = 0.5, density = 0.5, light = 0.55, deform = 0.35 } })
local floor = -50          -- 1 m = 20 unités
stage:add("EnvironmentNode", "hall", { surroundings = "studio_softbox", strength = 0.01, ambient = { 0.002, 0.0017, 0.0015 }, floor = "Black Mirror", floor_height = floor, floor_size = 700, floor_mirror = 0.8, floor_gloss = 0.7 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0009, dust = 3.2 })
-- Trois demi-cercles l'un derrière l'autre. Trente ELIDY Strip 15 par pont : deux alimentations, un univers.
for i, z in ipairs({ 50, 0, -50 }) do
    local name = ({ "near", "middle", "far" })[i]
    stage:add("TrussNode", name .. " truss", { shape = "arch", length = 12.6, height = 6.3, bend = 1, section = "ladder", finish = "aluminium", position = { 0, floor, z } })
    stage:add("FixtureNode", name .. " strips", { profile = "ereimul/elidy-strip-15", count = 30, layout = "arch", facing = "down", spacing = 0.64, position = { 0, floor, z }, pan = 90, universe = i, channel = 1, afterglow = 0.25, air = 4, shadow = i == 2 })
end
stage:add("SceneObjectNode", "singer", { mesh_file = "stage_singer.mesh", position = { 0, floor, 60 }, scale = { 20, 20, 20 } })
-- Le rideau s'ouvre depuis le milieu ; une vague court dessus ; la caisse claire rallume une poignée de barres.
stage:add("LightPatternNode", "curtain", { pattern = "fill", drive = "time", direction = "width", mirror = "halves", tail = 0.4, level = 0.72 })
stage:add("LightPatternNode", "ripple", { pattern = "wave", direction = "one after the other", grain = "fixture", number = 5, size = 0.5, tail = 0.5, level = 0.6 })
stage:add("LightPatternNode", "hits", { pattern = "sparkle", drive = "hit", hit_by = "snare", grain = "fixture", amount = 0.2, fall = 1, blend = "brightest" })
stage:add("LightGroupNode", "flash")
for _, name in ipairs({ "near", "middle", "far" }) do
    for _, layer in ipairs({ "curtain", "ripple", "hits", "flash" }) do st:link(layer .. ".light", name .. " strips.light") end
    st:swell("controls.light", name .. " strips.dimmer", 0.6, 0.35, "music.kick", "controls.energy", 0.5)
    st:drive("controls.deform", name .. " strips.fan", 260, -90)
end
stage:add("FixtureNode", "far wash", { profile = "bbfx/wash-head", count = 7, spacing = 1.9, facing = "up", position = { 0, floor, -150 }, tilt = -8, zoom = 1, frost = 1, universe = 4, channel = 1, air = 0.9 })
-- Au pied de chaque pont, une lampe rase le treillis.
for i, side in ipairs({ "left", "right" }) do
    stage:add("FixtureNode", side .. " feet", { profile = "bbfx/par-led", count = 3, spacing = 2.5, facing = "up", position = { (i * 2 - 3) * 116, floor, 0 }, rotation = { 0, 90, 0 }, tilt = 0, universe = 5, channel = i * 100 - 99, air = 0.5 })
    st:drive("controls.light", side .. " feet.dimmer", 0.7, 0.3)
    st:tint("colors.main", side .. " feet.color")
end
stage:add("ShotNode", "camera", { kind = "orbit", radius = 230, angle = -10, turn = 20, look = { 0, floor + 58, 0 }, lens = 50, beats = 64, after = "back and forth", ease = "smooth", punch_size = 0.05 })
st:drive("controls.camera", "camera.radius", -130, 265)
st:drive("controls.camera", "camera.height", -40, -20)
st:drive("controls.camera", "camera.height_end", -36, -16)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.speed", "curtain.speed", 0.12, 0.01)
st:drive("controls.speed", "ripple.speed", 0.5, 0.05)
st:drive("controls.density", "ripple.size", 1, 0.1)
st:hit("music.snare", "controls.energy", "hits.level", 1)
st:drive("controls.light", "far wash.dimmer", 0.6, 0.2)
st:hit("music.snare", "controls.surprise", "flash.flash", 1)
st:tint("colors.main", "far wash.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "bars", "arches", "curtain", "stage", "ELIDY" })
