-- Les colonnes d'ambre : huit panneaux suspendus à plat, à des hauteurs différentes, versent leur lumière sur un groupe.
-- Univers 1 à 4, deux panneaux par univers, adresses 1 et 226 : la paire du milieu d'abord, puis vers les bords.
local M = 20
local st, stage = require("show").stage("Amber Columns", { about = "Eight panels hang flat above a band: columns of amber light fall through the haze", colors = { "copper", "ocean", "blood", "violet" }, start = { light = 0.75, density = 0.7 } })

stage:add("EnvironmentNode", "hall", { surroundings = "studio_softbox", strength = 0.02, ambient = { 0.002, 0.002, 0.002 }, floor = "Matte Black", floor_height = -20, floor_size = 700, floor_mirror = 0 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0010, color = { 0.002, 0.0016, 0.0012 }, dust = 1.1 })

-- ── Les panneaux, par paires symétriques. ──
local HEIGHT = { 4.9, 4.2, 5.2, 5.9 }           -- mètres, du milieu vers les bords
local DEEP = { -0.6, 0.1, -1.0, -0.3 }
for i = 1, 4 do
    local pair = "pair " .. i
    stage:add("FixtureNode", pair, { profile = "ereimul/elidy-big", mode = "Pixel Engine", count = 2, layout = "line", facing = "down", spacing = 2.6 * (i - 0.5), position = { 0, (HEIGHT[i] + 0.55) * M, DEEP[i] * M }, universe = i, channel = 1, shadow = true, air = 3 })
    st:drive("controls.deform", pair .. ".position.y", (HEIGHT[i] - 4.7) * 2 * M, (4.7 + 0.55) * M)
end
-- Les ponts au-dessus ; chaque panneau y monte et descend au bout de sa chaîne.
stage:add("TrussNode", "grid", { shape = "grid", length = 10.4, depth = 1.5, inner = 0, finish = "black", position = { 0, 8.4 * M, -0.45 * M } })
for i = 1, 4 do
    for k, side in ipairs({ -1, 1 }) do
        stage:add("SceneObjectNode", ("chain %d %d"):format(i, k), { mesh_file = "cube.mesh", material = "Stage/Steel", position = { side * 1.3 * (i - 0.5) * M, 0, DEEP[i] * M }, scale = { 0.01, 0.6, 0.01 } })
    end
    st:drive("controls.deform", ("chain %d 1.position.y"):format(i), (HEIGHT[i] - 4.7) * 2 * M, (4.7 + 0.55 + 1.5) * M)
    st:link(("x chain %d 1 position y.out"):format(i), ("chain %d 2.position.y"):format(i))
end
local function on_all(layer) for i = 1, 4 do st:link(layer .. ".light", "pair " .. i .. ".light") end end
-- Des colonnes rondes, que chaque coup élargit.
stage:add("LightPatternNode", "round", { pattern = "discs", plane = "each", drive = "hit", hit_by = "kick", size = 1.25, tail = 0.35, fall = 1 })
on_all("round")
-- La lumière passe d'une colonne à l'autre, des bords vers le milieu.
stage:add("LightPatternNode", "passing", { pattern = "run", direction = "width", grain = "fixture", mirror = "halves", size = 0.4, tail = 0.5, speed = 0.125 })
on_all("passing")
stage:add("LightGroupNode", "all", { flash = 0 })
on_all("all")

-- ── Le groupe. ──
local function thing(name, mesh, x, y, z, turn)
    stage:add("SceneObjectNode", name, { mesh_file = "stage_" .. mesh .. ".mesh", position = { x * M, y * M, z * M }, rotation = { 0, turn or 0, 0 }, scale = { M, M, M } })
end
thing("deck", "floor", 0, 0, 0)
thing("riser left", "riser", -1, 0, -1.9)
thing("riser right", "riser", 1, 0, -1.9)
thing("riser left back", "riser", -1, 0, -2.9)
thing("riser right back", "riser", 1, 0, -2.9)
thing("drums", "drums", 0, 0.4, -2.3)
thing("drummer", "drummer", 0, 0.4, -2.3)
thing("singer", "singer", -0.65, 0, 0.0)
thing("microphone", "microphone", -0.65, 0, 0.0)
thing("guitarist", "guitarist", -3.2, 0, -0.5, 14)
thing("guitar amp", "amp", -4.2, 0, -1.7, 10)
thing("keyboard", "keyboard", 1.95, 0, 0.75, -10)
thing("keyboard player", "spectator_4", 2.05, 0, 0.2, -10)
thing("bass amp", "amp", 4.1, 0, -1.7, -10)
for i, x in ipairs({ -2.5, 0, 2.4 }) do thing("monitor " .. i, "monitor", x, 0, 2.7, x * 5) end

-- ── Le public, à contre-jour. ──
local TALL = { 41, 38, 36, 33 }                -- unités, de chaque silhouette du public
for i = 1, 4 do
    stage:add("SwarmNode", "crowd " .. i, { mesh = "stage_spectator_" .. i .. ".mesh", layout = "grid", count = 30, columns = 10, size = 330, copy_size = TALL[i], variety = 0.1, sound = 0, position = { i * 8 - 20, -20, 150 + i * 8 }, copy_turn = { 0, 172 + i * 4, 0 }, material = "Matter/Matte Black", shadow = false })
end

-- ── La lueur du fond. ──
stage:add("FixtureNode", "glow", { profile = "bbfx/wash-head", count = 5, layout = "line", facing = "up", spacing = 2.4, position = { 0, -50, -130 }, universe = 21, channel = 1, tilt = -5, zoom = 0.8, frost = 1, air = 3.5 })
st:tint("colors.main", "glow.color")

stage:add("ShotNode", "camera", { kind = "orbit", beats = 64, angle = -14, turn = 28, after = "back and forth", ease = "smooth", look = { 0, 50, 0 }, lens = 40, punch_size = 0.03 })
st:drive("controls.camera", "camera.radius", -170, 330)
st:drive("controls.camera", "camera.height", 0, -30)
st:drive("controls.camera", "camera.height_end", 0, -30)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.energy", "round.amount", 0.6)
st:drive("controls.speed", "passing.speed", 0.5)
st:drive("controls.density", "passing.size", 1)
for i = 1, 4 do st:drive("controls.light", "pair " .. i .. ".dimmer", 0.95, 0.05) end
st:drive("controls.light", "glow.dimmer")
st:hit("music.snare", "controls.surprise", "all.flash", 1.4)
return st:pack("Scenes", { "light", "panels", "columns", "band", "concert", "haze" })
