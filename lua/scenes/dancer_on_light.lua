-- Une danseuse sur un socle de lumière ; deux voiles pendent derrière elle.
local st, stage = require("show").stage("Dancer on Light", { about = "A dancer turns on a floor of light, inside the column that rises around her", colors = { "ocean", "copper", "violet", "steel" }, start = { energy = 0.5, density = 0.4, light = 0.55, deform = 0.4 } })
local floor = -36          -- 1 m = 20 unités
stage:add("EnvironmentNode", "dark", { surroundings = "studio_softbox", strength = 0.008, ambient = { 0.0018, 0.0015, 0.0013 }, floor = "Black Mirror", floor_height = floor, floor_size = 420, floor_mirror = 0.9, floor_gloss = 0.8 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0012, dust = 1 })
stage:add("SceneObjectNode", "plinth", { mesh_file = "cube_1m.mesh", position = { 0, floor + 4, 0 }, scale = { 58, 8, 61 }, material = "Matter/Matte Black" })
-- Neuf ELIDY Wall couchés sur le socle, face au ciel : 45 × 45 points. Deux panneaux par univers.
-- Ils reposent sur le dessus du socle, à 40 cm du sol.
stage:add("FixtureNode", "tiles", { profile = "ereimul/elidy-wall", count = 9, layout = "grid", columns = 3, spacing = 0, facing = "up", position = { 0, floor + 8.3, 0 }, universe = 1, channel = 1, afterglow = 0.35, air = 1.6, shadow = true })
stage:add("SceneObjectNode", "dancer", { mesh_file = "stage_dancer.mesh", position = { 0, floor + 9.3, 0 }, scale = { 20, 20, 20 } })
-- Deux pans de toile pendent d'une perche derrière elle : la lumière du sol les remonte.
stage:add("TrussNode", "veil bar", { section = "ladder", length = 3.2, finish = "black", position = { 0, floor + 76, -20 } })
for _, one in ipairs({ { "left veil", -1 }, { "right veil", 1 } }) do
    local name, side = one[1], one[2]
    stage:add("SceneObjectNode", name, { mesh_file = "pennant.mesh", position = { side * 17, floor + 45, -20 }, rotation = { 0, side * -24, 0 }, scale = { 3.4, 6.2, 5 }, material = "Matter/White Ceramic" })
    stage:add("DeformNode", name .. " sway", { kind = "sway", amount = 0.2, detail = 1, speed = 0.25 })
    st:link(name .. ".entity", name .. " sway.entity")
end
stage:add("LightPatternNode", "pool", { pattern = "discs", plane = "top", number = 1, tail = 0.7, amount = 0.25 })
stage:add("LightPatternNode", "rings", { pattern = "discs", plane = "top", drive = "hit", hit_by = "kick", ring = true, tail = 0.25, fall = 1.5, blend = "brightest" })
-- Deform ouvre le disque en pétales, qui tournent sous elle.
stage:add("LightPatternNode", "petals", { pattern = "bars", plane = "top", direction = "around", number = 5, size = 0.55, tail = 0.8, speed = 0.06 })
stage:add("LightGroupNode", "flash")
for _, layer in ipairs({ "pool", "petals", "rings", "flash" }) do st:link(layer .. ".light", "tiles.light") end
stage:add("FixtureNode", "far wash", { profile = "bbfx/wash-head", count = 5, spacing = 1.8, facing = "up", position = { 0, floor, -210 }, tilt = -4, zoom = 1, frost = 1, universe = 6, channel = 1, air = 0.9 })
-- Un contre-jour de la même teinte, tenu par un pont derrière elle : il dessine ses cheveux et ses bras.
stage:add("TrussNode", "bridge", { length = 4, finish = "black", position = { 0, floor + 132, -78 } })
stage:add("FixtureNode", "back light", { profile = "bbfx/wash-head", count = 2, spacing = 2.6, facing = "down", position = { 0, floor + 128, -78 }, zoom = 0.25, universe = 7, channel = 1, air = 0.35 })
st:link("dancer.entity", "back light.target")
st:tint("colors.main", "back light.color")
st:drive("controls.light", "back light.dimmer", 0.6, 0.25)
stage:add("ShotNode", "camera", { kind = "orbit", radius = 130, angle = -20, turn = 40, look = { 0, floor + 27, 0 }, lens = 34, beats = 64, after = "back and forth", ease = "smooth", punch_size = 0.04, aperture = 0.2 })
st:drive("controls.camera", "camera.radius", -80, 145)
st:drive("controls.camera", "camera.height", 30, 2)
st:drive("controls.camera", "camera.height_end", 36, 6)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:turn("dancer.rotation.y", 11.25)
st:drive("controls.deform", "petals.level", 1)
st:drive("controls.speed", "pool.speed", 0.4, 0.03)
st:drive("controls.speed", "rings.speed", 0.8, 0.1)
st:drive("controls.density", "pool.size", 0.9, 0.12)
st:drive("controls.energy", "rings.level", 1)
st:swell("controls.light", "tiles.dimmer", 0.8, 0.2, "music.low", "controls.energy", 0.3)
st:drive("controls.light", "far wash.dimmer", 0.7, 0.3)
st:hit("music.snare", "controls.surprise", "flash.flash", 1)
st:tint("colors.main", "far wash.color")
st:tint("colors.deep", "haze.color")
return st:pack("Scenes", { "dance", "panels", "silhouette", "floor", "ELIDY" })
