-- Un plafond de 256 tubes, vu d'en dessous : la lumière y tombe goutte à goutte, chaque coup part du milieu.
local st, stage = require("show").stage("Rain Ceiling", { about = "A ceiling of hanging tubes seen from below, where the light falls drop by drop",
    colors = { "violet", "ice", "gold", "blood" }, start = { energy = 0.6, speed = 0.4, density = 0.4, light = 0.65 } })
stage:add("EnvironmentNode", "club", { surroundings = "studio_rim", strength = 0.025, ambient = { 0.002, 0.002, 0.003 }, floor = "Black Mirror", floor_height = 0, floor_size = 420, floor_gloss = 0.8 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0012, dust = 1.2 })
stage:add("TrussNode", "grid", { shape = "grid", section = "ladder", length = 5.6, depth = 5.6, inner = 7, width = 0.12, position = { 0, 102, 0 } })
-- Quatre quarts de 64 tubes, emmêlés : un de deux mètres, trois d'un mètre à trois hauteurs. Chacun regarde son côté.
stage:add("LightPatternNode", "rain", { pattern = "drops", direction = "height", size = 0.05, tail = 0.36, variety = 0.7 })
stage:add("LightPatternNode", "fill", { pattern = "meter", drive = "sound", band = "low", direction = "height", blend = "brightest", size = 0, fall = 0 })
stage:add("LightPatternNode", "ring", { pattern = "wave", drive = "hit", hit_by = "kick", direction = "from an axis", plane = "top", blend = "brightest", size = 0.2, tail = 0.45, speed = 0.8, fall = 0.8 })
stage:add("LightPatternNode", "hole", { pattern = "discs", plane = "top", blend = "cut", amount = 0, tail = 0.3, size = 0 })
local groups = { { "long", "bbfx/tube-2m", -1, -1, 0, 79 }, { "short", "bbfx/tube-1m", 1, 1, 180, 89 }, { "low", "bbfx/tube-1m", 1, -1, 90, 69 }, { "middle", "bbfx/tube-1m", -1, 1, 270, 79 } }
for _, g in ipairs(groups) do
    local tubes = g[1] .. " tubes"
    stage:add("FixtureNode", tubes, { profile = g[2], layout = "wall", facing = "front", count = 64, columns = 8, spacing = 0.7, pan = 90, position = { g[3] * 3.5, g[6], g[4] * 3.5 }, rotation = { 90, g[5], 0 }, universe = 1 })
    for _, layer in ipairs({ "rain", "fill", "ring", "hole" }) do st:link(layer .. ".light", tubes .. ".light") end
    st:drive("controls.light", tubes .. ".dimmer", 0.75, 0.25)
    st:drive("controls.light", tubes .. ".air", 1.6, 0.2)
end
for i, p in ipairs({ { "stage_spectator_1.mesh", -25, 6, 150 }, { "stage_spectator_3.mesh", 12, -24, 205 }, { "stage_spectator_4.mesh", 30, 4, 240 } }) do
    stage:add("SceneObjectNode", "guest " .. i, { mesh_file = p[1], position = { p[2], 0, p[3] }, rotation = { 0, p[4], 0 }, scale = { 20, 20, 20 } })
end
-- Ce que tant de tubes renvoient d'en haut sur les épaules.
stage:add("LightNode", "glow", { light_type = "point", position = { 0, 54, 0 }, reach = 90 })
-- De loin, les trois étages ; au milieu, le public ; tout près, le zénith.
stage:add("ShotNode", "camera", { kind = "orbit", angle = 20, turn = 90, look = { 0, 56, 0 }, lens = 74, beats = 64, after = "go on", punch_size = 0.06 })
st:drive("controls.camera", "camera.radius", -140, 172)
st:drive("controls.camera", "camera.height", -24, -27)
st:drive("controls.camera", "camera.height_end", -24, -27)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.energy", "ring.level", 1.6)
st:swell("controls.light", "glow.power", 0.5, 0, "music.kick", "controls.energy", 1.6)
st:drive("controls.energy", "fill.level", 0.3)
st:drive("controls.speed", "rain.speed", 0.9, 0.08)
st:drive("controls.density", "rain.amount", 0.95, 0.05)
st:drive("controls.deform", "low tubes.position.y", -24, 81)
st:drive("controls.deform", "middle tubes.position.y", -10, 84)
st:swell("controls.surprise", "hole.size", 0.4, 0, "music.snare", "controls.surprise", 0.25)
st:tint("colors.main", "rain.color", "fill.color", "glow.diffuse")
st:tint("colors.accent", "ring.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "light", "tubes", "ceiling", "club", "rain" })
