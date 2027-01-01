-- Un hangar de cinquante mètres, vu du milieu de la foule : la lumière part du fond et court vers la caméra.
local M = 20
local st, stage = require("show").stage("Warehouse", {
    about = "A long hall seen from the crowd: bars on the walls, pods under the roof, and light that races towards you",
    colors = { "steel", "ember", "acid", "violet" }, start = { light = 0.7, density = 0.7, camera = 0.9 } })
stage:add("EnvironmentNode", "hall", { surroundings = "none", strength = 0, ambient = { 0.004, 0.004, 0.005 }, floor = "none", floor_height = 0 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0007, dust = 1.2 })

-- ── Le bâtiment : deux murs, des poteaux tous les quatre mètres, une charpente. ──
local WIDE, TALL, DEEP, BACK = 7.5, 10.5, 52, -46          -- mètres ; le mur du fond est à BACK
local MIDDLE = (BACK + DEEP / 2) * M
for i, x in ipairs({ -1, 1 }) do
    stage:add("SceneObjectNode", "wall " .. i, { mesh_file = "cube_1m.mesh", material = "Matter/Polished Concrete", position = { x * (WIDE + 0.1) * M, TALL * M / 2, MIDDLE }, scale = { 4, TALL * M, DEEP * M } })
    stage:add("SwarmNode", "posts " .. i, { mesh = "cube_1m.mesh", layout = "grid", count = 14, columns = 1, size = 4 * M, copy_size = 7, copy_height = TALL * M, material = "Matter/Rusted Iron", position = { x * (WIDE - 0.1) * M, 0, MIDDLE } })
end
stage:add("SceneObjectNode", "slab", { mesh_file = "cube_1m.mesh", material = "Matter/Polished Concrete", position = { 0, -2, MIDDLE }, scale = { 2 * WIDE * M, 4, DEEP * M } })
stage:add("SceneObjectNode", "end wall", { mesh_file = "cube_1m.mesh", material = "Matter/Polished Concrete", position = { 0, TALL * M / 2, BACK * M - 4 }, scale = { 2 * WIDE * M, TALL * M, 4 } })
stage:add("TrussNode", "roof", { shape = "grid", length = DEEP, depth = 2 * WIDE, inner = 8, width = 0.4, finish = "black", position = { 0, (TALL - 0.4) * M, MIDDLE }, rotation = { 0, 90, 0 } })

-- ── Les murs de lumière : une barre de deux mètres entre deux poteaux, sur trois hauteurs. ──
for i, x in ipairs({ -1, 1 }) do
    stage:add("FixtureNode", "bars " .. i, { profile = "bbfx/tube-2m", count = 39, layout = "grid", columns = 13, spacing = 4, row_spacing = 2.06, facing = "down", pan = 90, position = { x * (WIDE - 0.1) * M, 4.2 * M, MIDDLE }, rotation = { -90, -x * 90, 0 }, air = 1.8 })
end

-- ── Six nacelles : huit barres en carré, une cage de pont, quatre câbles. ──
local PODS, STEP, SIDE, FIRST = 6, 6, 2.1, -4.5
local BAR = 1.03                                          -- mètres, bord à bord
-- La première nacelle a ses propres appareils : la commande Surprise ne garde qu'elle.
stage:add("FixtureNode", "first flanks", { profile = "bbfx/bar-18", count = 4, layout = "grid", columns = 2, spacing = BAR, row_spacing = SIDE, facing = "down", position = { 0, 6 * M, FIRST * M }, rotation = { 0, 90, 0 }, zoom = 0, air = 1.6 })
stage:add("FixtureNode", "first ends", { profile = "bbfx/bar-18", count = 4, layout = "grid", columns = 2, spacing = BAR, row_spacing = SIDE, facing = "down", position = { 0, 6 * M, FIRST * M }, zoom = 0, air = 1.6 })
local first, others = { "first flanks", "first ends" }, {}
local ROW = (FIRST - STEP * PODS / 2) * M                 -- le milieu de la file des cinq autres
for i, z in ipairs({ -1, 1 }) do
    local flank, tip = "pod flanks " .. i, "pod ends " .. i
    stage:add("FixtureNode", flank, { profile = "bbfx/bar-18", count = (PODS - 1) * 2, layout = "grid", columns = PODS - 1, spacing = STEP, row_spacing = SIDE, facing = "down", position = { 0, 6 * M, ROW + z * BAR / 2 * M }, rotation = { 0, 90, 0 }, zoom = 0, air = 1.6 })
    stage:add("FixtureNode", tip, { profile = "bbfx/bar-18", count = (PODS - 1) * 2, layout = "grid", columns = 2, spacing = BAR, row_spacing = STEP, facing = "down", position = { 0, 6 * M, ROW + z * SIDE / 2 * M }, zoom = 0, air = 1.6 })
    table.insert(others, flank)
    table.insert(others, tip)
end
local pods = { first[1], first[2], table.unpack(others) }
local LOW, HIGH = 3.4 * M, 7.6 * M
for _, rig in ipairs(pods) do st:drive("controls.deform", rig .. ".position.y", LOW - HIGH, HIGH) end
for i = 1, PODS do
    local z = (FIRST - STEP * (i - 1)) * M
    stage:add("TrussNode", "cage " .. i, { shape = "frame", section = "ladder", length = SIDE + 0.1, height = SIDE + 0.1, width = 0.2, finish = "black", position = { 0, HIGH, z }, rotation = { 90, 0, 0 } })
    stage:add("SwarmNode", "cables " .. i, { mesh = "stage_cable_drop.mesh", layout = "grid", count = 4, columns = 2, size = 2 * SIDE * M, copy_size = 1, copy_height = TALL * M, material = "Stage/Black", position = { 0, HIGH, z }, shadow = false })
    st:drive("controls.deform", "cage " .. i .. ".position.y", LOW - HIGH, HIGH + 3)
    st:drive("controls.deform", "cables " .. i .. ".position.y", LOW - HIGH, HIGH + 3)
end

-- ── Le fond : le contre-jour qui découpe les têtes. ──
stage:add("FixtureNode", "backlight", { profile = "bbfx/wash-head", count = 6, layout = "line", facing = "front", spacing = 2.2, position = { 0, 2.6 * M, (BACK + 1) * M }, zoom = 0.6, air = 2.5 })

-- ── Le public. ──
for i = 1, 4 do
    stage:add("SwarmNode", "crowd " .. i, { mesh = "stage_spectator_" .. i .. ".mesh", layout = "grid", count = 56, columns = 8, size = 272, copy_size = 38, variety = 0.12, sound = 0, position = { i % 2 * 17 - 8, 0, -100 + i * 8 }, shadow = false, copy_turn = { 0, 180, 0 }, material = "Matter/Matte Black" })
end

-- ── La lumière court du fond vers la caméra. ──
stage:add("LightPatternNode", "race", { pattern = "run", direction = "depth", size = 0.08, tail = 0.35, number = 1 })
stage:add("LightPatternNode", "kick run", { pattern = "run", drive = "hit", hit_by = "kick", direction = "depth", blend = "add", size = 0.05, tail = 0.25, speed = 0.5, fall = 2 })
-- Une braise : aucune barre ne s'éteint tout à fait, la fuite des murs se lit toujours.
stage:add("LightGroupNode", "embers", { blend = "brightest", dimmer = 0.05 })
local rigs = { "bars 1", "bars 2", table.unpack(pods) }
for _, layer in ipairs({ "race", "kick run", "embers" }) do
    for _, rig in ipairs(rigs) do st:link(layer .. ".light", rig .. ".light") end
end
-- Surprise : tout s'éteint, sauf la première nacelle, pleine et blanche au-dessus des têtes.
stage:add("LightGroupNode", "blackout", { dimmer = 0, amount = 0 })
stage:add("LightGroupNode", "full", { blend = "replace", amount = 0 })
for _, rig in ipairs({ "bars 1", "bars 2", "backlight", table.unpack(others) }) do st:link("blackout.light", rig .. ".light") end
for _, rig in ipairs(first) do st:link("full.light", rig .. ".light") end
st:link("controls.surprise", "blackout.amount", "full.amount")

stage:add("ShotNode", "camera", { kind = "travel", from = { -30, 38, 95 }, to = { 30, 38, 95 }, look = { 0, 82, -300 }, lens = 56, beats = 64, after = "back and forth", ease = "smooth", punch_size = 0.05, avoid = false })
st:hit("music.kick", "controls.energy", "camera.punch", 1.4)
st:drive("controls.energy", "kick run.level", 1.6)
st:drive("controls.speed", "race.speed", 0.5)
st:drive("controls.density", "race.number", 5, 1)
st:drive("controls.density", "race.tail", 0.5, 0.1)
for _, way in ipairs({ "from", "to" }) do
    st:drive("controls.camera", "camera." .. way .. ".z", -170, 180)
    st:drive("controls.camera", "camera." .. way .. ".y", -14, 45)
end
for _, rig in ipairs(rigs) do st:drive("controls.light", rig .. ".dimmer", 0.98, 0.02) end
st:swell("controls.light", "backlight.dimmer", 0.6, 0.02, "music.snare", "controls.energy", 0.7)
st:tint("colors.main", "race.color", "embers.color")
st:tint("colors.accent", "kick run.color", "backlight.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "light", "warehouse", "techno", "crowd", "tubes" })
