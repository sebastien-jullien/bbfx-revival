-- Les losanges : des panneaux groupés par quatre, tournés d'un huitième de tour, face au public. Mains levées à contre-jour.
-- Univers 1 à 6 : les trois losanges, deux panneaux par univers. Univers 7 et 8 : les carrés des côtés.
local M = 20
local st, stage = require("show").stage("Backlit Diamonds", { about = "Diamonds of light face the crowd: raised hands cut their shadows in the haze", colors = { "sunset", "gold", "ocean", "violet" }, start = { light = 0.6 } })

stage:add("EnvironmentNode", "hall", { surroundings = "studio_softbox", strength = 0.02, ambient = { 0.002, 0.002, 0.003 }, floor = "Matte Black", floor_height = 0, floor_size = 700, floor_mirror = 0 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0010, color = { 0.002, 0.0016, 0.0012 }, dust = 0.7 })

local DIAMONDS = { { "left", -3.0, 5.2, -50 }, { "middle", 0, 4.9, -84 }, { "right", 3.0, 5.2, -50 } }
local layers = {}
for i, d in ipairs(DIAMONDS) do
    local name = d[1] .. " diamond"
    stage:add("FixtureNode", name, { profile = "ereimul/elidy-big", mode = "Pixel Engine", count = 4, layout = "wall", columns = 2, facing = "front", spacing = 1.0, row_spacing = 1.0, position = { d[2] * M, d[3] * M, d[4] }, rotation = { 0, 0, 45 }, universe = i * 2 - 1, channel = 1, shadow = true, air = 0.4 })
    table.insert(layers, name)
end
for i, side in ipairs({ -1, 1 }) do
    local name = side < 0 and "left squares" or "right squares"
    stage:add("FixtureNode", name, { profile = "ereimul/elidy-big", mode = "Pixel Engine", count = 2, layout = "column", facing = "front", spacing = 1.2, position = { side * 4.9 * M, 3.1 * M, -56 }, rotation = { 4, side * -8, 0 }, universe = 6 + i, channel = 1, air = 0.4 })
    table.insert(layers, name)
end
local function on_all(layer) for _, name in ipairs(layers) do st:link(layer .. ".light", name .. ".light") end end
stage:add("LightPatternNode", "turning", { pattern = "run", direction = "one after the other", grain = "fixture", size = 0.2, tail = 0.8, speed = 0.25 })
on_all("turning")
stage:add("LightGroupNode", "all", {})
on_all("all")
-- Les ponts, une chaîne par losange, un mât derrière chaque paire de carrés.
stage:add("TrussNode", "grid", { shape = "grid", length = 11, depth = 2.1, inner = 0, finish = "black", position = { 0, 7.6 * M, -72 } })
for _, d in ipairs(DIAMONDS) do
    stage:add("SceneObjectNode", d[1] .. " chain", { mesh_file = "cube.mesh", material = "Stage/Steel", position = { d[2] * M, (7.6 + d[3]) / 2 * M, d[4] - 5 }, scale = { 0.012, (7.6 - d[3]) * M / 100, 0.012 } })
end
for _, side in ipairs({ -1, 1 }) do stage:add("TrussNode", side < 0 and "left mast" or "right mast", { shape = "mast", height = 4.5, finish = "black", position = { side * 4.9 * M, 0, -66 } }) end

local function thing(name, mesh, x, y, z, turn)
    stage:add("SceneObjectNode", name, { mesh_file = "stage_" .. mesh .. ".mesh", position = { x * M, y * M, z * M }, rotation = { 0, turn or 0, 0 }, scale = { M, M, M } })
end
thing("riser left", "riser", -1, 1, -2.2)
thing("riser right", "riser", 1, 1, -2.2)
thing("desk", "dj", 0, 1.4, -2.0)
thing("player", "spectator_2", 0, 1.4, -2.55)
-- Les premiers rangs, tout près de l'œil.
local HANDS = { { 1, -2.1, 4.6 }, { 2, -1.2, 5.3 }, { 1, 0.5, 4.9 }, { 3, 1.35, 5.4 }, { 1, 2.3, 4.5 }, { 2, -3.1, 4.0 }, { 4, -0.4, 4.2 }, { 1, 3.2, 3.9 }, { 2, 1.2, 3.6 }, { 1, -1.5, 3.5 } }
for i, h in ipairs(HANDS) do
    stage:add("SceneObjectNode", "hands " .. i, { mesh_file = "stage_spectator_" .. h[1] .. ".mesh", material = "Matter/Matte Black", position = { h[2] * M, 0, h[3] * M }, rotation = { 0, 180 + (i * 37) % 24 - 12, 0 }, scale = { M, M, M } })
end
local TALL = { 41, 38, 36, 33 }                -- unités, de chaque silhouette du public
for i = 1, 4 do
    stage:add("SwarmNode", "crowd " .. i, { mesh = "stage_spectator_" .. i .. ".mesh", layout = "grid", count = 24, columns = 8, size = 260, copy_size = TALL[i], variety = 0.1, sound = 0, position = { i * 9 - 22, 0, 60 + i * 5 }, copy_turn = { 0, 180, 0 }, material = "Matter/Matte Black" })
end
stage:add("FixtureNode", "wash", { profile = "bbfx/wash-head", count = 6, layout = "line", facing = "up", spacing = 1.9, position = { 0, -36, -130 }, universe = 11, channel = 1, tilt = -8, zoom = 0.8, frost = 1, air = 3.5 })
st:tint("colors.main", "wash.color")

stage:add("ShotNode", "camera", { kind = "orbit", beats = 64, angle = -10, turn = 20, after = "back and forth", ease = "smooth", look = { 0, 66, -50 }, lens = 46, punch_size = 0.04 })
st:drive("controls.camera", "camera.radius", -80, 275)
st:drive("controls.camera", "camera.height", 0, -26)
st:drive("controls.camera", "camera.height_end", 0, -26)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.speed", "turning.speed", 0.5)
st:drive("controls.density", "turning.size", 0.9)
st:swell("controls.light", "all.dimmer", 0.65, 0.1, "music.kick", "controls.energy", 0.5)
st:drive("controls.light", "wash.dimmer")
st:drive("controls.deform", "left diamond.rotation.z", 90, 0)
st:drive("controls.deform", "right diamond.rotation.z", -90, 90)
st:hit("music.snare", "controls.surprise", "all.flash", 1.4)
return st:pack("Scenes", { "light", "panels", "diamonds", "crowd", "concert", "haze" })
