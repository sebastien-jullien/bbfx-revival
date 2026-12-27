-- ignition.lua — « Ignition », techno, 128 BPM, 64 mesures
--
-- Un monolithe noir dans la brume. Dix mille colonnes de métal montent du sol comme un égaliseur
-- géant et finissent par forger le nom BBFX dans une gerbe d'étincelles.
--
--   mesures  1-8   Brume      une silhouette, un sol noir, un seul rai de lumière
--            9-16  Éveil      les colonnes sortent du sol
--           17-32  Forge      plein spectre, un plan toutes les quatre mesures
--           33-40  Survol     la musique respire, la caméra plane au-dessus du champ
--           41-48  Braise     le métal rougit
--           49-64  Ignition   éclatement, puis le nom
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Ignition", {
    music = "resources/pack/music/ignition.ogg", bpm = 128,
    about = "Ten thousand steel columns play the spectrum, then forge a name.",
    look = { exposure = 1.1, bloom = 0.5, bloom_radius = 0.75, grade = "acier", mood_amount = 0.6, vignette = 0.4, grain = 0.12, occlusion = 0.8, contrast = 1.14, saturation = 1.15 },
})
local at = show.at

show:add("MusicNode", "music", { kick_fall = 0.16 })

-- ── Le champ ── Un seul décor pour les cinq premières parties : le même lieu change de lumière.
local field = show:scene("field")
field:add("EnvironmentNode", "ground", {
    surroundings = "studio_rim", strength = 0.35, ambient = { 0.004, 0.006, 0.01 },
    floor = "Black Mirror", floor_height = 0, floor_size = 700, floor_mirror = 0.8,
})
field:add("FogNode", "mist", { fog_type = "exp2", color = { 0.03, 0.055, 0.1 }, density = 0.0012, ground = 0.005, ground_height = 8, patches = 0.9, dust = 1 })

field:add("SwarmNode", "columns", {
    mesh = "cube.mesh", layout = "grid", count = 10000, size = 330, copy_size = 2.35, copy_height = 0.6,
    order = "centre", moves = "height", material = "Matter/Brushed Steel",
    sound = 0, noise = 0, noise_size = 42, noise_speed = 0.25, wave = 0, wave_repeats = 3, wave_speed = 0.25,
    color = { 0.2, 0.23, 0.28 }, second = { 0.12, 0.5, 1 }, gradient = "movement", glow_moves = 0, glow_place = "their tips",
})
field:add("SceneObjectNode", "monolith", { mesh_file = "cube.mesh", position = { 0, 34, 0 }, scale = { 0.26, 0.68, 0.075 }, material = "Matter/Black Mirror" })
-- Une colonne de quarante diodes traverse le monolithe : il respire, puis joue le spectre à son tour.
field:add("SwarmNode", "signal", {
    mesh = "cube.mesh", layout = "wall", count = 80, columns = 2, size = 1.5, copy_size = 1.1, copy_height = 7.3, position = { 0, 34, 0 }, order = "rows", moves = "height",
    material = "Matter/Matte Black", sound = 2.5, wave = 0.6, wave_repeats = 2, wave_speed = 0.25, color = { 0.35, 0.7, 1 }, second = { 0.8, 0.95, 1 }, gradient = "movement", glow = 0, glow_moves = 5,
})

-- Un contre-jour froid, une rampe au-dessus du champ, une lueur au pied du monolithe.
field:add("LightNode", "back", { light_type = "spot", position = { 0, 95, -190 }, direction = { 0, -0.42, 1 }, power = 5, diffuse = { 0.55, 0.75, 1 }, angle = 46, beam = 0.045, reach = 700 })
field:add("LightRigNode", "rig", {
    layout = "circle", count = 12, position = { 0, 130, 0 }, size = 150, tilt = 28, angle = 17, softness = 0.5, reach = 420, power = 0,
    color = { 0.5, 0.72, 1 }, second = { 1, 0.95, 0.85 }, gradient = 0.4, sweep = 16, speed = 0.125, spread = 1, beam = 0.22, lamp_size = 5,
})
field:add("LightNode", "core", { light_type = "point", position = { 0, 6, 14 }, power = 0, diffuse = { 1, 0.36, 0.08 }, reach = 260 })

-- Le spectre lève les colonnes ; chaque coup gonfle la lumière.
show:curve("columns.copy_height", { { 1, 0.05 }, { 7, 0.05, "smooth" }, { 9, 0.6, "smooth" }, { 17, 2 }, { 33, 2, "smooth" }, { 35, 1 }, { 49, 1 } })
show:curve("columns.sound", { { 9, 0, "ease_in" }, { 16.5, 9 }, { 17, 12 }, { 24.9, 12 }, { 25, 11 }, { 32.75, 11, "smooth" }, { 33.5, 3 }, { 41, 3, "ease_in" }, { 49, 16 } })
show:curve("columns.noise", { { 1, 0, "smooth" }, { 5, 0.8, "smooth" }, { 16, 3 }, { 17, 0 }, { 33, 0, "smooth" }, { 34, 9 }, { 40, 9, "smooth" }, { 42, 0 } })
show:curve("back.power", { { 1, 0, "smooth" }, { 4, 5 }, { 17, 5 }, { 33, 7 }, { 41, 7, "smooth" }, { 48, 1.5 } })
show:curve("rig.power", { { 9, 0, "smooth" }, { 16, 2.5 }, { 17, 6 }, { 32.75, 6, "smooth" }, { 33.5, 1.5 }, { 41, 1.5 }, { 48, 0.4 } })
show:curve("rig.speed", { { 17, 0.125 }, { 25, 0.25 }, { 33, 0.0625 } })
show:curve("core.power", { { 16.5, 0 }, { 17, 4 }, { 33, 4, "smooth" }, { 34, 0 }, { 41, 0, "ease_in" }, { 49, 26 } })
show:curve("signal.glow", { { 1, 0, "smooth" }, { 2.5, 3.5 }, { 16, 3.5 }, { 17, 6 }, { 33, 6, "smooth" }, { 35, 3 }, { 41, 3, "ease_in" }, { 49, 9 } })
show:curve("signal.color.r", { { 41, 0.35, "smooth" }, { 45, 1 } })
show:curve("signal.color.g", { { 41, 0.7, "smooth" }, { 45, 0.32 } })
show:curve("signal.color.b", { { 41, 1, "smooth" }, { 45, 0.06 } })
-- Les pointes s'allument avec le spectre ; le métal rougit pendant la montée.
show:curve("columns.glow_moves", { { 14, 0, "smooth" }, { 17, 1.3 }, { 24.9, 1.3 }, { 25, 2 }, { 28.9, 2 }, { 29, 2.4 }, { 30.9, 2.4 }, { 31, 2 }, { 32.75, 2, "smooth" }, { 34, 3 }, { 41, 3, "ease_in" }, { 49, 14 } })
show:curve("columns.second.r", { { 41, 0.12, "smooth" }, { 45, 1 } })
show:curve("columns.second.g", { { 41, 0.5, "smooth" }, { 45, 0.3 } })
show:curve("columns.second.b", { { 41, 1, "smooth" }, { 45, 0.05 } })

field:add("ShotNode", "arrival", { kind = "travel", from = { -46, 7, 210 }, to = { 14, 11, 120 }, look = { 0, 30, 0 }, lens = 34, beats = 32, ease = "smooth", aperture = 0.25 })
field:add("ShotNode", "waking", { kind = "crane", radius = 150, angle = 24, turn = -30, height = 14, height_end = 74, look = { 0, 18, 0 }, lens = 44, beats = 32 })
field:add("ShotNode", "orbit", { kind = "orbit", radius = 225, angle = 200, turn = 60, height = 76, height_end = 44, look = { 0, 18, 0 }, lens = 44, beats = 16, after = "go on", punch_size = 0.1, shutter = 0.4 })
field:add("ShotNode", "low_pass", { kind = "travel", from = { 200, 24, 130 }, to = { 60, 30, 215 }, look = { 0, 24, 0 }, lens = 40, beats = 16, punch_size = 0.12, shutter = 0.4 })
field:add("ShotNode", "above", { kind = "top", radius = 230, turn = 60, look = { 0, 0, 0 }, lens = 52, beats = 16, punch_size = 0.1 })
field:add("ShotNode", "face", { kind = "travel", from = { 0, 70, 225 }, to = { 0, 48, 118 }, look = { 0, 28, 0 }, lens = 42, beats = 16, ease = "start slow", punch_size = 0.14, shutter = 0.5 })
field:add("ShotNode", "glide", { kind = "travel", from = { -170, 70, 150 }, to = { 120, 52, 70 }, look = { 0, 12, 0 }, lens = 50, beats = 32, aperture = 0.2 })
field:add("ShotNode", "embers", { kind = "orbit", radius = 185, angle = -30, turn = 110, height = 74, height_end = 40, look = { 0, 20, 0 }, lens = 42, beats = 32, ease = "start slow", shake_size = 0.8 })
for _, shot in ipairs({ "orbit", "low_pass", "above", "face" }) do show:link("music.kick", shot .. ".punch") end

-- ── Le nom ── Les colonnes éclatent et se rangent en lettres ; les étincelles suivent.
local forge = show:scene("forge")
forge:add("EnvironmentNode", "anvil", {
    surroundings = "studio_rim", strength = 0.5, ambient = { 0.01, 0.004, 0.002 },
    floor = "Black Mirror", floor_height = -34, floor_size = 600, floor_mirror = 1,
})
forge:add("FogNode", "smoke", { fog_type = "exp2", color = { 0.08, 0.03, 0.012 }, density = 0.001, ground = 0.004, ground_height = 14, dust = 1.2 })
forge:add("SwarmNode", "letters", {
    mesh = "cube.mesh", layout = "cloud", second_layout = "text", words = "BBFX", count = 9000, size = 170, copy_size = 1.5, variety = 0.35,
    order = "columns", moves = "size", material = "Matter/Brushed Steel", color = { 1, 0.6, 0.16 }, second = { 1, 0.3, 0.05 }, gradient = "order", glow = 1,
    spin = 0, sound = 0, position = { 0, 2, 0 },
})
show:curve("letters.passage", { { 49, 0 }, { 50, 0, "smooth" }, { 53, 1 } })
show:curve("letters.burst", { { 49, 0, "ease_out" }, { 50, 140, "smooth" }, { 53, 0 }, { 64, 0, "ease_in" }, { 65, 90 } })
show:curve("letters.spin", { { 49, 1.5, "smooth" }, { 53, 0 } })
show:curve("letters.sound", { { 53, 0, "smooth" }, { 55, 1.6 } })
forge:add("GpuParticleNode", "sparks", {
    count = 160000, birth = "shape", shape = "text", words = "BBFX", shape_size = 170, position = { 0, 2, 0 }, life = 1.8, speed = 5, flow = 14, flow_size = 26, gravity = 26,
    blow_force = 110, drag = 0.8, grain = 0.22, trail = 0.05, look = "light", color_by = "age", color = { 1, 0.75, 0.35 }, second = { 1, 0.18, 0.03 }, glow = 4, opacity = 1,
})
show:link("music.kick", "sparks.blow")
show:drive("music.kick", "letters.glow", 1.5, 1.6)
forge:add("LightRigNode", "wings", {
    layout = "line", count = 10, position = { 0, 92, -70 }, size = 240, tilt = -24, fan = 40, angle = 14, reach = 420, power = 9,
    color = { 1, 0.5, 0.16 }, second = { 0.45, 0.7, 1 }, gradient = 1, sweep = 14, speed = 0.25, spread = 1, chase = 0.5, chase_width = 0.4, beam = 1, lamp_size = 6,
})
-- Au-dessus des lettres : plus bas, son reflet dans l'acier en cacherait une.
forge:add("LightNode", "heat", { light_type = "point", position = { 0, 124, 84 }, power = 14, diffuse = { 1, 0.42, 0.12 }, reach = 320 })
show:drive("music.kick", "heat.power", 18, 6)

forge:add("ShotNode", "blast", { kind = "travel", from = { 0, 4, 90 }, to = { 0, 8, 190 }, look = { 0, 2, 0 }, lens = 50, beats = 16, ease = "end slow", shake_size = 2.2, shutter = 0.6 })
forge:add("ShotNode", "name_low", { kind = "travel", from = { -92, -22, 118 }, to = { -34, -18, 128 }, look = { 0, 4, 0 }, lens = 48, beats = 16, punch_size = 0.08 })
forge:add("ShotNode", "name_turn", { kind = "orbit", radius = 175, angle = 34, turn = -68, height = 22, look = { 0, 0, 0 }, lens = 48, beats = 16, punch_size = 0.08 })
forge:add("ShotNode", "name_front", { kind = "travel", from = { 0, 6, 150 }, to = { 0, 6, 205 }, look = { 0, 0, 0 }, lens = 48, beats = 16, ease = "smooth", punch_size = 0.06 })
show:link("music.kick", "blast.shake", "name_low.punch", "name_turn.punch", "name_front.punch")

-- ── La partition ──
-- Au ras du champ, les colonnes cachent le sol : son reflet se repose le temps du plan.
show:curve("ground.floor_mirror", { { 20.99, 0.8 }, { 21, 0 }, { 24.99, 0 }, { 25, 0.8 } })
show:section { "Brume", bars = 8, scene = "field", hue = 0.60, shots = { { "arrival" } } }
show:section { "Éveil", bars = 8, scene = "field", hue = 0.55, shots = { { "waking" } } }
show:section { "Forge", bars = 16, scene = "field", hue = 0.08, transition = "flash", beats = 1,
    shots = { { "orbit" }, { "low_pass", bar = 5 }, { "above", bar = 9 }, { "face", bar = 13 } } }
show:section { "Survol", bars = 8, scene = "field", hue = 0.62, shots = { { "glide" } } }
show:section { "Braise", bars = 8, scene = "field", hue = 0.03, shots = { { "embers" } } }
show:section { "Ignition", bars = 16, scene = "forge", hue = 0.09, transition = "flash", beats = 1,
    shots = { { "blast" }, { "name_low", bar = 5 }, { "name_turn", bar = 9 }, { "name_front", bar = 13 } } }

show:group("The field", "The field: ten thousand columns that play the spectrum. Try 'sound' and 'order' on it.", { "columns", "monolith", "signal", "ground", "mist" })
show:group("Lights of the field", "Back light, rig and heat. Their power is written on the Timeline.", { "back", "rig", "core" })
show:group("The forge", "The same columns become letters: change 'words' to write your own name.", { "letters", "sparks", "anvil", "smoke", "wings", "heat" })
show:try("Write your own name in the words of the letters, and in those of the sparks.", "letters", "sparks")
show:try("Set the order of the columns to columns or random: the same spectrum draws another landscape.", "columns")
show:try("Choose crystal.mesh for the columns, with a copy height of 3: the field becomes a crystal plain.", "columns")

return show:document()
