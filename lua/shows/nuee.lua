-- nuee.lua — « Nuée », drum and bass, 172 BPM, 88 mesures
--
-- Un demi-million de grains se comportent comme un banc de poissons, prennent une forme,
-- explosent, recommencent.
--
--   mesures  1-16  Naissance   quelques lueurs, puis un nuage
--           17-40  Nage        le banc tourne sur lui-même, les rubans l'accompagnent
--           41-64  Formes      un cheval, un masque, un mot
--           65-80  Tempête     chaque coup le fait éclater
--           81-88  Dispersion  les grains s'éloignent
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Nuée", {
    music = "resources/pack/music/nuee.ogg", bpm = 172,
    about = "Half a million grains swim like a shoal, take a shape, burst and start again.",
    look = { exposure = 1.05, bloom = 0.6, bloom_radius = 0.8, grade = "grand_fond", mood_amount = 0.5, vignette = 0.4, grain = 0.08, contrast = 1.1 },
})

show:add("MusicNode", "music", { kick_fall = 0.14, snare_fall = 0.18 })

-- ── Le large ── Un seul banc, une eau noire, des rubans de lumière.
local sea = show:scene("sea")
sea:add("EnvironmentNode", "deep", { surroundings = "studio_rim", strength = 0.2, ambient = { 0, 0.002, 0.004 } })
sea:add("FogNode", "water", { fog_type = "exp2", color = { 0.004, 0.02, 0.035 }, density = 0.0016, dust = 1 })
sea:add("GpuParticleNode", "shoal", {
    count = 500000, birth = "spiral", birth_size = 120, life = 7, speed = 1.5, flow = 14, flow_size = 62, flow_speed = 0.3, swirl = 12, pull = 9, drag = 0.7,
    grain = 0.17, trail = 0.035, look = "light", color_by = "speed", color = { 0.03, 0.34, 1 }, second = { 0.6, 1, 0.85 }, glow = 0.9, opacity = 0, rotation = { 18, 0, 8 },
})
sea:add("RibbonNode", "wake", { path = "orbit", count = 9, size = 150, spread = 0.3, speed = 0.3, length = 2.4, width = 0.8, taper = 0.8, color = { 0.2, 0.75, 1 }, second = { 0.7, 1, 0.85 }, glow = 1.1, opacity = 0 })
show:curve("shoal.opacity", { { 1, 0, "smooth" }, { 3, 0.34 }, { 15, 0.36, "smooth" }, { 17, 0.7 }, { 24.9, 0.7 }, { 25, 0.3 }, { 32.9, 0.3 }, { 33, 0.7 }, { 41, 0.75 } })
show:curve("shoal.glow", { { 15, 0.9, "smooth" }, { 17, 1.5 }, { 24.9, 1.3 }, { 25, 0.8 }, { 32.9, 0.8 }, { 33, 1.7 }, { 41, 1.7 } })
show:curve("shoal.pull", { { 1, 9 }, { 16, 9, "smooth" }, { 17, 26 }, { 25, 18 }, { 33, 32 }, { 41, 24 } })
show:curve("shoal.flow", { { 1, 4, "smooth" }, { 16, 10 }, { 17, 20 }, { 25, 22 }, { 33, 24 }, { 41, 20 } })
show:curve("shoal.swirl", { { 1, 3, "smooth" }, { 16, 9 }, { 17, 30 }, { 25, 18 }, { 33, 40 }, { 41, 26 } })
show:curve("wake.opacity", { { 24, 0, "smooth" }, { 26, 0.55 }, { 41, 0.55 } })
sea:add("ShotNode", "spark", { kind = "travel", from = { 30, 60, 150 }, to = { 10, 26, 84 }, look = { 0, 0, 0 }, lens = 46, beats = 64, ease = "smooth" })
sea:add("ShotNode", "birth", { kind = "orbit", radius = 74, angle = -70, turn = 70, height = -8, height_end = 30, look = { 0, 0, 0 }, lens = 50, beats = 32, ease = "smooth" })
sea:add("ShotNode", "circle", { kind = "orbit", radius = 118, angle = 20, turn = 90, height = 52, height_end = 14, look = { 0, 0, 0 }, lens = 50, beats = 32, after = "go on", punch_size = 0.05 })
sea:add("ShotNode", "inside", { kind = "travel", from = { 62, 16, 60 }, to = { -40, 4, 34 }, look = { 0, 0, -20 }, lens = 64, beats = 32, roll = 10, punch_size = 0.06, shutter = 0.3 })
sea:add("ShotNode", "crown", { kind = "top", radius = 128, turn = 120, look = { 0, 0, 0 }, lens = 50, beats = 32, punch_size = 0.05 })
show:link("music.kick", "circle.punch", "inside.punch", "crown.punch")

-- ── Les formes ── Deux nuées se relaient au masque, sans qu'on voie le passage.
local forms = show:scene("forms")
forms:add("EnvironmentNode", "stage", { surroundings = "studio_rim", strength = 0.25, floor = "Black Mirror", floor_height = -48, floor_size = 420, floor_mirror = 0.9 })
forms:add("FogNode", "breath", { fog_type = "exp2", color = { 0.006, 0.02, 0.03 }, density = 0.001, dust = 1.2 })
local common = { count = 260000, birth = "shape", life = 4, speed = 0.6, flow_size = 30, flow_speed = 0.5, drag = 1.1, trail = 0.02, look = "light", color_by = "speed", glow = 1.7, opacity = 0 }
local function swarm(name, more)
    local settings = {}
    for k, v in pairs(common) do settings[k] = v end
    for k, v in pairs(more) do settings[k] = v end
    forms:add("GpuParticleNode", name, settings)
end
swarm("beast", { shape = "model", model = "horse_statue.mesh", second_shape = "model", second_model = "gas_mask.mesh", shape_size = 92, grain = 0.16, color = { 0.12, 0.55, 1 }, second = { 1, 0.95, 0.8 } })
swarm("word", { shape = "model", model = "gas_mask.mesh", second_shape = "text", words = "BBFX", font = "Anton", shape_size = 92, grain = 0.2, color = { 0.12, 0.55, 1 }, second = { 1, 0.95, 0.8 } })
show:curve("beast.opacity", { { 41, 1 }, { 49, 1, "smooth" }, { 51, 0.7 }, { 53, 0.7 }, { 54, 0 } })
show:curve("word.opacity", { { 52, 0 }, { 53, 0.7 }, { 65, 0.7 } })
show:curve("beast.hold", { { 41, 0, "smooth" }, { 43, 1 }, { 48, 1, "ease_in" }, { 49, 0.1 }, { 49.5, 0.1, "smooth" }, { 51, 1 } })
show:curve("beast.passage", { { 48.5, 0, "smooth" }, { 50.5, 1 } })
show:curve("word.hold", { { 41, 1 }, { 56, 1, "ease_in" }, { 57, 0.1 }, { 57.5, 0.1, "smooth" }, { 59, 1 }, { 64, 1, "ease_in" }, { 65, 0 } })
show:curve("word.passage", { { 56.5, 0, "smooth" }, { 58.5, 1 } })
show:drive("music.snare", "beast.flow", 16, 3)
show:drive("music.snare", "word.flow", 16, 3)
show:curve("beast.rotation.y", { { 41, -40 }, { 49, 30, "smooth" }, { 53, 0 } })
forms:add("LightRigNode", "halo", { layout = "circle", count = 10, position = { 0, 96, 0 }, size = 150, tilt = 18, angle = 14, reach = 300, power = 3, beam = 0.35, sweep = 14, speed = 0.25, spread = 1, color = { 0.15, 0.6, 1 }, second = { 0.6, 1, 0.9 }, gradient = 1, lamp_size = 4 })
forms:add("ShotNode", "horse_shot", { kind = "orbit", radius = 135, angle = -46, turn = 60, height = -6, height_end = 22, look = { 0, 0, 0 }, lens = 46, beats = 32, ease = "smooth", punch_size = 0.04 })
forms:add("ShotNode", "mask_shot", { kind = "travel", from = { 40, 14, 130 }, to = { -10, 0, 96 }, look = { 0, 0, 0 }, lens = 46, beats = 32, ease = "smooth", punch_size = 0.05 })
forms:add("ShotNode", "word_shot", { kind = "travel", from = { -34, -26, 130 }, to = { 16, -4, 116 }, look = { 0, 0, 0 }, lens = 48, beats = 32, ease = "smooth", punch_size = 0.05 })
show:link("music.kick", "horse_shot.punch", "mask_shot.punch", "word_shot.punch")

-- ── La tempête ──
local storm = show:scene("storm")
storm:add("EnvironmentNode", "sky", { surroundings = "studio_rim", strength = 0.2, ambient = { 0.003, 0.001, 0 } })
storm:add("FogNode", "ash", { fog_type = "exp2", color = { 0.03, 0.01, 0.006 }, density = 0.0014, dust = 1 })
storm:add("GpuParticleNode", "embers", {
    count = 500000, birth = "sphere", birth_size = 60, life = 3.2, speed = 6, flow = 30, flow_size = 48, flow_speed = 0.7, swirl = 34, pull = 24, blow_force = 32, drag = 0.9,
    grain = 0.17, trail = 0.05, look = "light", color_by = "speed", color = { 0.9, 0.1, 0.02 }, second = { 1, 0.62, 0.28 }, glow = 1.2, opacity = 0.75,
})
show:link("music.kick", "embers.blow")
storm:add("RibbonNode", "lightning", { path = "knot", count = 30, size = 170, spread = 0.4, speed = 0.5, length = 4, width = 0.5, taper = 0.7, color = { 1, 0.45, 0.12 }, second = { 1, 0.9, 0.7 }, glow = 0.8, opacity = 0.5 })
show:drive("music.snare", "lightning.glow", 0.4, 0.4)
show:curve("embers.opacity", { { 65, 0.75 }, { 81, 0.75 }, { 86, 0.6, "smooth" }, { 88.9, 0 } })
show:curve("lightning.opacity", { { 65, 0.5 }, { 80, 0.5, "smooth" }, { 83, 0 } })
show:curve("embers.pull", { { 65, 24 }, { 80.5, 24, "smooth" }, { 82, -5 }, { 88, -9 } })
show:curve("embers.swirl", { { 65, 34 }, { 73, 60 }, { 80.5, 60, "smooth" }, { 84, 4 } })
storm:add("ShotNode", "eye", { kind = "orbit", radius = 140, angle = 0, turn = 120, height = 20, look = { 0, 0, 0 }, lens = 54, beats = 16, after = "go on", punch_size = 0.1, shake_size = 0.8, shutter = 0.4 })
storm:add("ShotNode", "through", { kind = "travel", from = { 0, 0, 170 }, to = { 0, 6, 26 }, look = { 0, 0, -40 }, lens = 66, beats = 16, roll = 14, punch_size = 0.1, shutter = 0.5 })
storm:add("ShotNode", "under", { kind = "travel", from = { 80, -60, 90 }, to = { -70, -40, 100 }, look = { 0, 8, 0 }, lens = 56, beats = 16, punch_size = 0.1, shake_size = 0.8, shutter = 0.4 })
storm:add("ShotNode", "drift", { kind = "travel", from = { 0, 10, 130 }, to = { 0, 24, 220 }, look = { 0, 0, 0 }, lens = 46, beats = 32, ease = "start slow" })
show:link("music.kick", "eye.punch", "through.punch", "under.punch", "eye.shake", "under.shake")

show:section { "Naissance", bars = 16, scene = "sea", hue = 0.55, shots = { { "spark" }, { "birth", bar = 9 } } }
show:section { "Nage", bars = 24, scene = "sea", hue = 0.5, transition = "flash", beats = 1, shots = { { "circle" }, { "inside", bar = 9 }, { "crown", bar = 17 } } }
show:section { "Formes", bars = 24, scene = "forms", hue = 0.6, transition = "crossfade", beats = 2, shots = { { "horse_shot" }, { "mask_shot", bar = 9 }, { "word_shot", bar = 17 } } }
show:section { "Tempête", bars = 16, scene = "storm", hue = 0.04, transition = "flash", beats = 1, shots = { { "eye" }, { "through", bar = 5 }, { "under", bar = 9 }, { "eye", bar = 13 } } }
show:section { "Dispersion", bars = 8, scene = "storm", hue = 0.08, shots = { { "drift" } } }

show:group("The shoal", "Half a million grains. Flow, swirl and pull are written on the Timeline.", { "shoal", "wake", "deep", "water" })
show:group("The shapes", "Change 'words' of the second swarm to write your own name.", { "beast", "word", "halo", "stage" })
show:group("The storm", "Every kick blows the grains away.", { "embers", "lightning", "ash" })
show:try("Write your own name in the words of the second swarm.", "word")
show:try("Give the first swarm bull_head.mesh as its model: the grains find their new shape by themselves.", "beast")
show:try("Change the two colors of the shoal: the sea takes them.", "shoal", "water")

return show:document()
