-- Vingt-quatre croix en enfilade : de face on n'en voit qu'une, un pas de côté montre les autres.
local st, stage = require("show").stage("Crossing Corridor", { about = "Twenty-four crosses of light in a row: a single one from the front, a whole corridor one step aside",
    colors = { "ice", "blood", "violet", "acid" }, start = { energy = 0.6, speed = 0.4, density = 0.4, light = 0.7, deform = 0 } })
stage:add("EnvironmentNode", "hangar", { surroundings = "studio_rim", strength = 0.025, ambient = { 0.002, 0.002, 0.003 }, floor = "Black Mirror", floor_height = 0, floor_size = 1200, floor_gloss = 0.85 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0013, dust = 1.2 })
-- Une lueur qui ne s'éteint pas, une croix qui avance, un envoi par coup de grosse caisse, deux par caisse claire.
stage:add("LightPatternNode", "rest", { pattern = "fill", speed = 0, level = 2 })
stage:add("LightPatternNode", "advance", { pattern = "run", direction = "depth", blend = "brightest", size = 0.04, tail = 0.16 })
stage:add("LightPatternNode", "burst", { pattern = "run", drive = "hit", hit_by = "kick", direction = "depth", blend = "brightest", size = 0.05, tail = 0.22, fall = 1 })
stage:add("LightPatternNode", "double", { pattern = "run", drive = "hit", hit_by = "snare", direction = "depth", blend = "brightest", number = 2, size = 0.04, tail = 0.12, fall = 1 })
-- Quatre bras de deux mètres par croix ; chacun tient par son milieu à une poutre qui court le long du couloir.
local ARM, HIGH = 15, 36
for i, a in ipairs({ { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } }) do
    local arm, lean = "arm " .. i, -45 * a[1] * a[2]
    stage:add("FixtureNode", arm, { profile = "bbfx/tube-2m", layout = "column", facing = "up", count = 24, spacing = 0.8, position = { a[1] * ARM, HIGH + a[2] * ARM, -190 }, rotation = { 90, 0, 0 }, pan = lean, universe = 1 })
    for _, layer in ipairs({ "rest", "advance", "burst", "double" }) do st:link(layer .. ".light", arm .. ".light") end
    st:drive("controls.light", arm .. ".dimmer", 0.75, 0.25)
    st:drive("controls.light", arm .. ".air", 3, 0.3)
    st:drive("controls.deform", arm .. ".pan", 65, lean)
    stage:add("TrussNode", "rail " .. i, { shape = "bridge", section = "ladder", length = 19.8, width = 0.1, finish = "black", position = { a[1] * ARM, HIGH + a[2] * ARM, -193 }, rotation = { 0, 90, 0 } })
end
for i, z in ipairs({ -388, -193, 2 }) do stage:add("TrussNode", "gate " .. i, { shape = "arch", length = 4, height = 3.9, width = 0.2, finish = "black", position = { 0, 0, z } }) end
stage:add("SceneObjectNode", "visitor", { mesh_file = "stage_walker_1.mesh", position = { 12, 0, 16 }, rotation = { 0, 180, 0 }, scale = { 20, 20, 20 } })
-- Dans l'axe, puis un pas de côté : la commande Camera approche et élargit le pas.
stage:add("ShotNode", "camera", { kind = "travel", from = { 0, HIGH, 112 }, to = { 60, 40, 112 }, look = { 0, HIGH, -130 }, lens = 46, beats = 16, after = "back and forth", ease = "smooth", punch_size = 0.05, avoid = false })
st:drive("controls.camera", "camera.to.x", 130)
for _, last in ipairs({ "from", "to" }) do st:drive("controls.camera", "camera." .. last .. ".z", -75, 160) end
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.energy", "burst.level", 1.5)
st:drive("controls.energy", "double.level", 1.2)
st:drive("controls.density", "advance.number", 7, 1)
-- Surprise : tout repart vers le fond.
stage:add("MathNode", "pace", { operation = 2 })
st:drive("controls.speed", "pace.a", 0.6, 0.05)
st:drive("controls.surprise", "pace.b", -2, 1)
st:link("pace.out", "advance.speed")
for _, layer in ipairs({ "burst", "double" }) do st:drive("controls.surprise", layer .. ".speed", -1.4, 0.7) end
st:tint("colors.deep", "rest.color", "haze.color")
st:tint("colors.main", "advance.color", "double.color")
st:tint("colors.accent", "burst.color")
return st:pack("Scenes", { "light", "tubes", "corridor", "perspective", "installation" })
