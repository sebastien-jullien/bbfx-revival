-- Quarante barreaux de lumière autour d'une danseuse ; la lumière tourne, les barreaux penchent, la porte se lève.
local st, stage = require("show").stage("The Cage", { about = "Forty bars of light around a dancer: the light turns, the bars lean, and the door opens", colors = { "white", "blood", "ice", "gold" }, start = { deform = 0, light = 0.6 } })
stage:add("EnvironmentNode", "ground", { surroundings = "studio_rim", strength = 0.1, ambient = { 0.003, 0.003, 0.004 }, floor = "Black Mirror", floor_height = 0, floor_size = 900, floor_mirror = 1, floor_gloss = 1.2 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0012, dust = 2 })
-- Le cercle touche la tête des barreaux par le dehors et pend à quatre câbles.
stage:add("TrussNode", "ring", { shape = "circle", section = "triangle", length = 4.5, width = 0.2, finish = "black", position = { 0, 47, 0 } })
stage:add("SwarmNode", "wires", { mesh = "cube_1m.mesh", layout = "grid", count = 4, columns = 2, size = 64, position = { 0, 130, 0 }, copy_size = 0.35, copy_height = 162, material = "Stage/Black", variety = 0, shadow = false })
stage:add("SceneObjectNode", "dancer", { mesh_file = "stage_dancer.mesh", scale = { 20, 20, 20 } })
-- Une seule lampe, très haut au-dessus d'elle : son faisceau descend dans la cage.
stage:add("TrussNode", "bridge", { length = 6, finish = "black", position = { 0, 176, 0 } })
stage:add("FixtureNode", "lamp", { profile = "bbfx/spot-head", count = 1, position = { 0, 173, 0 }, zoom = 0.02, air = 3, shadow = true })
stage:add("ShotNode", "camera", { kind = "orbit", radius = 150, angle = -44, turn = 88, height = -8, height_end = 14, look = { 0, 25, 0 }, lens = 42, beats = 64, after = "back and forth", punch_size = 0.05 })
-- Huit grilles de cinq barreaux, tournées vers le dedans. La première est la porte.
local names, lights = { "door" }, {}
for i = 2, 8 do names[i] = "side " .. i end
for i, name in ipairs(names) do
    local turn = (i - 1) * 45
    local x, z = 40 * math.sin(math.rad(turn)), 40 * math.cos(math.rad(turn))
    stage:add("FixtureNode", name, { profile = "bbfx/tube-2m", count = 5, facing = "down", spacing = 0.33, pan = 90, position = { x, 25, z }, rotation = { 90, turn, 0 }, air = 1.4 })
    lights[i] = name .. ".light"
end
stage:add("LightPatternNode", "patrol", { pattern = "run", direction = "around", plane = "top", grain = "fixture", number = 2, size = 0.2, tail = 0.25, level = 0.97 })
stage:add("LightPatternNode", "bars", { pattern = "sparkle", drive = "hit", grain = "fixture", amount = 0.25, fall = 1, blend = "add" })
-- Le fond de la cage ne s'éteint jamais tout à fait : la danseuse reste à contre-jour.
stage:add("LightGroupNode", "back", { blend = "brightest", dimmer = 0.9 })
st:link("patrol.light", table.unpack(lights))
st:link("back.light", "side 4.light", "side 5.light", "side 6.light")
st:link("bars.light", table.unpack(lights))
st:turn("dancer.rotation.y", 5.625)
st:drive("controls.energy", "bars.level", 1.6)
st:hit("music.kick", "controls.energy", "camera.punch", 1.4)
st:drive("controls.speed", "patrol.speed", 0.25)
st:drive("controls.density", "patrol.size", 0.4)
st:drive("controls.camera", "camera.radius", -150, 205)
for _, name in ipairs(names) do
    st:drive("controls.light", name .. ".dimmer", 0.8, 0.2)
    st:drive("controls.deform", name .. ".pan", 38, 90)
    st:tint("colors.main", name .. ".color")
end
st:drive("controls.surprise", "door.position.y", 46, 25)
st:swell("controls.light", "lamp.dimmer", 0.5, 0, "music.snare", "controls.energy", 0.5)
st:tint("colors.accent", "bars.color", "back.color", "lamp.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "light", "tubes", "dance", "dark" })
