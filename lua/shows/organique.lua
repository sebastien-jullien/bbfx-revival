-- organique.lua — « Organique », house, 122 BPM, 60 mesures
--
-- De la matière vivante : des gouttes de métal liquide qui fusionnent, des fractales traversées de
-- l'intérieur, de l'encre qui se propage.
--
--   mesures  1-8   Goutte     une goutte, puis une autre
--            9-24  Fusion     la matière danse
--           25-40  Traversée  on entre dedans
--           41-52  Encre      la couleur envahit l'eau
--           53-60  Retour     le métal, une dernière fois
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Organique", {
    music = "resources/pack/music/organique.ogg", bpm = 122,
    about = "Living matter: liquid metal melts together, a fractal opens and lets us in, ink takes over the water.",
    look = { exposure = 1.08, bloom = 0.5, bloom_radius = 0.8, grade = "rose_poudre", mood_amount = 0.55, vignette = 0.4, grain = 0.08, contrast = 1.1, saturation = 1.08 },
})

show:add("MusicNode", "music", { kick_fall = 0.24, snare_fall = 0.2 })

-- ── Le métal ── Des gouttes de chrome dans une lumière rose.
local metal = show:scene("metal")
metal:add("EnvironmentNode", "studio", { surroundings = "studio_neon", strength = 1.5, ambient = { 0.014, 0.008, 0.016 }, floor = "Black Mirror", floor_height = -46, floor_size = 520, floor_mirror = 1 })
metal:add("FogNode", "air", { fog_type = "exp2", color = { 0.07, 0.022, 0.05 }, density = 0.0012, dust = 1 })
metal:add("SculptNode", "drops", { shape = "drops", size = 40, form = 0.08, detail = 0.5, melting = 0.2, speed = 0.6, material = "Matter/Chrome", second = { 1, 0.25, 0.5 }, gradient = 0.3, glow = 0.7 })
show:curve("drops.size", { { 1, 52, "smooth" }, { 8, 78 }, { 9, 86 }, { 25, 92 }, { 53, 92 }, { 59, 92, "ease_in" }, { 61, 24 } })
show:curve("drops.melting", { { 1, 0.05, "smooth" }, { 8, 0.35 }, { 9, 0.3 }, { 16.5, 0.75, "smooth" }, { 25, 0.4 }, { 53, 0.6 }, { 61, 0.1 } })
show:curve("drops.detail", { { 1, 0.1 }, { 8, 0.4 }, { 9, 0.75 }, { 17, 0.9 }, { 53, 0.8 } })
show:curve("drops.sound", { { 1, 0.3 }, { 8, 0.6 }, { 9, 1.3 }, { 25, 1.6 } })
show:curve("drops.speed", { { 1, 0.5 }, { 9, 1.4 }, { 25, 2 } })
show:link("music.kick", "drops.hits")
show:turn("drops.rotation.y", 5.625)
metal:add("RibbonNode", "silk", { path = "wave", count = 14, size = 230, spread = 0.8, speed = 0.25, length = 6, width = 2.2, taper = 0.9, position = { 0, 10, -80 }, color = { 1, 0.2, 0.45 }, second = { 1, 0.62, 0.35 }, glow = 0.9, opacity = 0, pulse = 0.5, sound = 0.6 })
show:curve("silk.opacity", { { 9, 0 }, { 10, 0.55, "smooth" }, { 24, 0.55 }, { 53, 0.55 }, { 60, 0.55 }, { 61, 0 } })
metal:add("LightRigNode", "petals", { layout = "circle", count = 10, position = { 0, 104, 0 }, size = 170, tilt = 22, angle = 10, softness = 0.8, reach = 340, power = 0, beam = 0.3, sweep = 20, speed = 0.25, spread = 1, color = { 1, 0.22, 0.5 }, second = { 0.42, 0.3, 1 }, gradient = 1, lamp_size = 5 })
show:curve("petals.power", { { 5, 0, "smooth" }, { 8, 2 }, { 9, 6 }, { 24, 7 }, { 53, 8 }, { 60, 8, "smooth" }, { 61, 0 } })
metal:add("LightNode", "lamp", { light_type = "spot", position = { -70, 120, 90 }, direction = { 0.5, -0.9, -0.65 }, power = 6, diffuse = { 1, 0.85, 0.8 }, angle = 34, softness = 0.6, beam = 0.12, reach = 380, shadow = true })
metal:add("ShotNode", "first_drop", { kind = "travel", from = { 26, -10, 104 }, to = { 0, 2, 84 }, look = { 0, 0, 0 }, lens = 44, beats = 32, ease = "smooth", aperture = 0.2 })
metal:add("ShotNode", "dance", { kind = "orbit", radius = 158, angle = -30, turn = 70, height = 10, height_end = 34, look = { 0, 0, 0 }, lens = 48, beats = 16, punch_size = 0.06 })
metal:add("ShotNode", "low", { kind = "travel", from = { 96, -34, 100 }, to = { -70, -26, 112 }, look = { 0, 2, 0 }, lens = 50, beats = 16, punch_size = 0.06 })
metal:add("ShotNode", "near", { kind = "orbit", radius = 104, angle = 60, turn = -80, height = 26, height_end = -6, look = { 0, 0, 0 }, lens = 48, beats = 16, roll = 6, punch_size = 0.05, aperture = 0.25 })
metal:add("ShotNode", "crown", { kind = "crane", radius = 170, angle = 0, turn = 40, height = 120, height_end = 20, look = { 0, 0, 0 }, lens = 48, beats = 16, punch_size = 0.06 })
metal:add("ShotNode", "away", { kind = "travel", from = { 0, 6, 130 }, to = { 0, 20, 260 }, look = { 0, 0, 0 }, lens = 46, beats = 16, ease = "start slow", punch_size = 0.05 })
show:link("music.kick", "dance.punch", "low.punch", "near.punch", "crown.punch", "away.punch")

-- ── L'intérieur ── Une fractale de l'extérieur, puis son corridor.
local bulb = show:scene("bulb")
bulb:add("EnvironmentNode", "ember", { surroundings = "studio_dusk", strength = 0.7, ambient = { 0.008, 0.005, 0.01 }, floor = "Black Mirror", floor_height = -60, floor_size = 520, floor_mirror = 0.8 })
bulb:add("FogNode", "warm", { fog_type = "exp2", color = { 0.05, 0.02, 0.03 }, density = 0.0014, dust = 1 })
bulb:add("SculptNode", "flower", { shape = "bulb", size = 116, form = 0.6, detail = 0.6, speed = 0.8, sound = 0.6, hits = 0.2, material = "Matter/Candy Blue", second = { 1, 0.2, 0.42 }, gradient = 0.85, glow = 1.5 })
show:curve("flower.form", { { 25, 0.5, "smooth" }, { 29, 0.95, "smooth" }, { 33, 0.7 } })
-- De tout près, la fleur remplit l'écran : un peu moins fine, puis cachée par le passage au conduit.
show:curve("flower.quality", { { 25, 0.2 }, { 25.3, 0.25 }, { 25.6, 0.55 }, { 29, 0.45 }, { 31.5, 0.35 }, { 32.75, 0.12 } })
show:curve("drops.quality", { { 1, 0.6 }, { 24.7, 0.6 }, { 25, 0.2 }, { 25.6, 0.2 }, { 53, 0.6 } })
show:curve("flower.detail", { { 25, 0.6 }, { 29, 0.6, "smooth" }, { 31, 0.45 }, { 32.99, 0.45 }, { 33, 0 } })
show:turn("flower.rotation.y", 5.625)
bulb:add("LightNode", "sun", { light_type = "spot", position = { 90, 120, 100 }, direction = { -0.7, -0.95, -0.75 }, power = 10, diffuse = { 1, 0.78, 0.62 }, angle = 36, softness = 0.6, beam = 0.12, reach = 400, shadow = true })
bulb:add("LightNode", "cold", { light_type = "point", position = { -90, 10, 40 }, power = 9, diffuse = { 0.4, 0.42, 1 }, reach = 260 })
bulb:add("ShotNode", "discover", { kind = "orbit", radius = 175, angle = -60, turn = 80, height = 30, height_end = -10, look = { 0, 0, 0 }, lens = 48, beats = 16, punch_size = 0.04 })
bulb:add("ShotNode", "dive", { kind = "travel", from = { 24, 18, 130 }, to = { 4, 4, 58 }, look = { 0, 2, 0 }, lens = 50, beats = 16, ease = "start slow", roll = 10, punch_size = 0.03 })
show:link("music.kick", "discover.punch", "dive.punch")

local corridor = show:scene("corridor")
corridor:add("EnvironmentNode", "inside", { surroundings = "studio_neon", strength = 0.6, ambient = { 0.006, 0.004, 0.01 } })
corridor:add("FogNode", "depth", { fog_type = "exp2", color = { 0.03, 0.01, 0.03 }, density = 0.004, dust = 1 })
corridor:add("SculptNode", "gut", { shape = "tunnel", size = 240, form = 0.4, detail = 0.3, speed = 2.6, sound = 1, hits = 0.35, material = "Matter/Candy Blue", second = { 1, 0.2, 0.5 }, gradient = 0.8, glow = 1.5 })
corridor:add("SculptNode", "heart", { shape = "spikes", size = 74, position = { 0, 0, -108 }, form = 0.4, detail = 0.5, speed = 1, sound = 1, material = "Matter/Pearl", second = { 1, 0.5, 0.3 }, gradient = 1, glow = 3 })
show:curve("gut.speed", { { 33, 1.4 }, { 37, 3.5 }, { 41, 6 } })
show:curve("gut.form", { { 33, 0.3, "smooth" }, { 37, 0.8, "smooth" }, { 41, 0.4 } })
corridor:add("LightNode", "torch", { light_type = "point", position = { 0, 0, -20 }, power = 5, diffuse = { 1, 0.6, 0.5 }, reach = 160 })
corridor:add("LightNode", "ember glow", { light_type = "point", position = { 0, 0, -84 }, power = 7, diffuse = { 1, 0.45, 0.3 }, reach = 160 })
show:drive("music.kick", "torch.power", 6, 3)
show:link("music.kick", "heart.hits")
corridor:add("ShotNode", "fall", { kind = "travel", from = { 0, 0, 104 }, to = { 0, 0, -36 }, look = { 0, 0, -120 }, lens = 60, beats = 32, ease = "start slow", roll = 60, punch_size = 0.05, shutter = 0.3 })
show:link("music.kick", "fall.punch")

-- ── L'encre ── Une vidéo d'encre se verse dans une sphère, puis gagne tout l'espace.
local ink = show:scene("ink")
ink:add("EnvironmentNode", "paper", { surroundings = "studio_rim", strength = 0.45, floor = "Black Mirror", floor_height = -54, floor_size = 520, floor_mirror = 1 })
ink:add("FogNode", "milk", { fog_type = "exp2", color = { 0.05, 0.02, 0.06 }, density = 0.001, dust = 1 })
ink:add("TheoraClipNode", "ink film", { filename = "resources/pack/video/ink.ogg", beats = 16 })
ink:add("SceneObjectNode", "drop", { mesh_file = "geosphere8000.mesh", position = { 0, 4, 0 }, scale = { 0.42, 0.42, 0.42 }, picture_place = "projected", picture_size = 200, screen = 0.7 })
show:link("ink film.material_ready", "drop.material_source")
ink:add("DeformNode", "wobble", { kind = "ripple", amount = 0.1, detail = 4, speed = 0.5, sound = 0.8, hits = 0.8 })
show:link("drop.entity", "wobble.entity")
ink:add("GpuParticleNode", "bloom", { count = 260000, birth = "sphere", birth_size = 58, position = { 0, 4, 0 }, life = 6, speed = 3, flow = 16, flow_size = 34, flow_speed = 0.35, swirl = 6, drag = 0.8, grain = 0.2, trail = 0.05, look = "light", color_by = "chance", color = { 1, 0.12, 0.42 }, second = { 0.32, 0.25, 1 }, glow = 0.8, opacity = 0.3 })
show:curve("bloom.flow", { { 41, 4, "smooth" }, { 45, 14 }, { 49, 26 }, { 53, 40 } })
show:curve("bloom.birth_size", { { 41, 56, "smooth" }, { 53, 120 } })
ink:add("LightNode", "ink key", { light_type = "point", position = { -60, 80, 90 }, power = 1.6, diffuse = { 1, 0.75, 0.9 }, reach = 400 })
ink:add("ShotNode", "pour", { kind = "orbit", radius = 186, angle = -24, turn = 48, height = 34, height_end = 8, look = { 0, 2, 0 }, lens = 48, beats = 24, ease = "smooth" })
ink:add("ShotNode", "drown", { kind = "travel", from = { 44, 12, 186 }, to = { 0, 6, 128 }, look = { 0, 4, 0 }, lens = 56, beats = 24, ease = "start slow", roll = -8 })

show:section { "Goutte", bars = 8, scene = "metal", hue = 0.9, shots = { { "first_drop" } } }
show:section { "Fusion", bars = 16, scene = "metal", hue = 0.94, transition = "flash", beats = 1, shots = { { "dance" }, { "low", bar = 5 }, { "near", bar = 9 }, { "crown", bar = 13 } } }
show:section { "Traversée", bars = 8, scene = "bulb", hue = 0.03, transition = "crossfade", beats = 1, shots = { { "discover" }, { "dive", bar = 5 } } }
show:section { "Dedans", bars = 8, scene = "corridor", hue = 0.97, transition = "zoom", beats = 2, shots = { { "fall" } } }
show:section { "Encre", bars = 12, scene = "ink", hue = 0.85, transition = "mask", beats = 4, shots = { { "pour" }, { "drown", bar = 7 } } }
show:section { "Retour", bars = 8, scene = "metal", hue = 0.92, transition = "flash", beats = 1, shots = { { "dance" }, { "away", bar = 5 } } }

show:group("The metal", "Melting: how willingly the drops join. Size, sound and speed are on the Timeline.", { "drops", "silk", "petals", "studio", "air" })
show:group("The fractal", "Form opens the flower. Try another shape in the Inspector.", { "flower", "sun", "cold", "ember" })
show:group("The corridor", "The same kind of node, seen from inside.", { "gut", "heart", "torch", "depth" })
show:group("The ink", "Link another video to the drop.", { "ink film", "drop", "wobble", "bloom" })
show:try("Choose Matter/Gold for the drops, then coral as their shape.", "drops")
show:try("Set the shape of the flower to sponge or gem and move its form.", "flower")
show:try("Choose liquid.ogg in the ink film: the drop changes its skin.", "ink film", "drop")

return show:document()
