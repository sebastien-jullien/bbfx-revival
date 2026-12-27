-- cathedrale.lua — « Cathédrale », lent, 84 BPM, 44 mesures
--
-- Des statues dans des faisceaux de lumière poussiéreux. Un buste se défait en poussière et se
-- recompose en une tête de lion, puis la rosace s'allume.
--
--   mesures  1-8   Entrée       un seul faisceau, au fond de la nef
--            9-20  Galerie      travelling entre les statues
--           21-32  Dissolution  le buste devient poussière, la poussière devient lion
--           33-40  Renaissance  la rosace
--           41-44  Sortie       la lumière se retire
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Cathédrale", {
    music = "resources/pack/music/cathedrale.ogg", bpm = 84,
    about = "Marble, dust and light: a bust crumbles into a hundred thousand grains and comes back as a lion.",
    look = { exposure = 1.1, bloom = 0.55, bloom_radius = 0.85, grade = "cathedrale", mood_amount = 0.75, vignette = 0.45, grain = 0.14, occlusion = 0.9, contrast = 1.08 },
})

show:add("MusicNode", "music", { kick_fall = 0.5 })

-- ── La nef ── Une enfilade d'ogives de trente mètres, deux rangs d'arcades, quatre statues sur leur socle.
local nave = show:scene("nave")
nave:add("EnvironmentNode", "stone", { surroundings = "gothic_church", strength = 0.3, ambient = { 0.012, 0.013, 0.018 }, floor = "Black Marble", floor_height = 0, floor_size = 900, floor_mirror = 0.45 })
nave:add("FogNode", "dusty", { fog_type = "exp2", color = { 0.05, 0.06, 0.085 }, density = 0.0011, ground = 0.0025, ground_height = 12, patches = 0.7, drift = 0.5, dust = 1.3 })
nave:add("SwarmNode", "vaults", { mesh = "gothic_arch.mesh", layout = "grid", count = 9, columns = 1, size = 150, copy_size = 430, position = { 0, 0, -225 }, material = "Matter/Polished Concrete", color = { 0.8, 0.76, 0.7 } })
nave:add("SwarmNode", "arcades", { mesh = "gothic_arch.mesh", layout = "grid", count = 18, columns = 9, size = 1200, copy_size = 300, position = { 0, 0, -300 }, rotation = { 0, 90, 0 }, material = "Matter/Polished Concrete", color = { 0.7, 0.67, 0.62 } })

local statues = {
    { "queen", "gothic_statue.mesh", 0, 34, -330, 0, 9 }, { "emperor", "marble_bust.mesh", -44, 44, 40, 38, 5 },
    { "stallion", "horse_statue.mesh", 44, 44, -70, -48, 5.4 }, { "guardian", "lion_head.mesh", -44, 42, -180, 52, 5 },
}
for _, s in ipairs(statues) do
    local name, mesh, x, y, z, turn, size = table.unpack(s)
    nave:add("SceneObjectNode", name, { mesh_file = mesh, position = { x, y, z }, rotation = { 0, turn, 0 }, scale = { size, size, size } })
    if name ~= "queen" then
        nave:add("SceneObjectNode", name .. " base", { mesh_file = "soft_box.mesh", position = { x, 9, z }, scale = { 3.4, 1.9, 3.4 }, material = "Matter/White Marble" })
    end
end

-- Un faisceau par statue ; celui du fond brille seul au début.
nave:add("LightNode", "far_beam", { light_type = "spot", position = { 24, 270, -250 }, direction = { -0.1, -1, -0.34 }, power = 8, diffuse = { 1, 0.86, 0.62 }, angle = 18, softness = 0.5, beam = 0.4, reach = 460, shadow = true })
-- Le jour entre par les arcades de droite, en trois lames obliques.
for i, z in ipairs({ -300, -150, 0 }) do
    local name = "window " .. i
    nave:add("LightNode", name, { light_type = "spot", position = { 215, 260, z + 30 }, direction = { -1, -1.12, -0.12 }, power = 0, diffuse = { 0.66, 0.8, 1 }, angle = 20, softness = 0.35, beam = 0.24, reach = 520, shadow = true })
    show:curve(name .. ".power", { { 1 + i, 0, "smooth" }, { 3 + i, 10 }, { 9, 10, "smooth" }, { 11, 3.5 }, { 20, 3.5 } })
end
for i, s in ipairs(statues) do
    if i > 1 then
        local side = s[3] < 0 and 1 or -1
        nave:add("LightNode", s[1] .. " light", { light_type = "spot", position = { s[3] + side * 95, 190, s[5] + 46 }, direction = { -side * 0.62, -1, -0.32 }, power = 0,
            diffuse = i % 2 == 0 and { 1, 0.88, 0.68 } or { 0.62, 0.78, 1 }, angle = 22, softness = 0.45, beam = 0.35, reach = 380 })
    end
end
show:curve("far_beam.power", { { 1, 2, "smooth" }, { 2.5, 10 }, { 9, 10, "smooth" }, { 12, 5 }, { 20, 5 } })
show:curve("emperor light.power", { { 8, 0, "smooth" }, { 9.5, 8 }, { 20, 8 } })
show:curve("stallion light.power", { { 12, 0, "smooth" }, { 13.5, 8 }, { 20, 8 } })
show:curve("guardian light.power", { { 16, 0, "smooth" }, { 17.5, 8 }, { 20, 8 } })

nave:add("ShotNode", "enter", { kind = "travel", from = { 0, 20, 190 }, to = { 0, 34, -130 }, look = { 0, 50, -330 }, lens = 40, beats = 32, ease = "smooth" })
nave:add("ShotNode", "emperor_shot", { kind = "travel", from = { 26, 36, 116 }, to = { 6, 50, 84 }, look = { -40, 47, 40 }, lens = 38, beats = 16, ease = "smooth", aperture = 0.35 })
nave:add("ShotNode", "stallion_shot", { kind = "orbit", radius = 92, angle = -72, turn = 44, height = 30, height_end = 66, look = { 40, 44, -70 }, lens = 40, beats = 16, ease = "smooth", aperture = 0.3 })
nave:add("ShotNode", "guardian_shot", { kind = "travel", from = { 28, 58, -112 }, to = { -6, 38, -128 }, look = { -42, 42, -180 }, lens = 38, beats = 16, ease = "smooth", aperture = 0.35 })

-- ── La poussière ── Le marbre s'efface au moment où ses grains prennent la relève.
local dust = show:scene("dust")
dust:add("EnvironmentNode", "void", { surroundings = "studio_rim", strength = 0.5, ambient = { 0.004, 0.004, 0.006 }, floor = "Black Mirror", floor_height = -44, floor_size = 420, floor_mirror = 0.7 })
dust:add("FogNode", "veil", { fog_type = "exp2", color = { 0.035, 0.03, 0.025 }, density = 0.0012, dust = 1.2 })
dust:add("SceneObjectNode", "bust", { mesh_file = "marble_bust.mesh", scale = { 8, 8, 8 } })
dust:add("SceneObjectNode", "lion", { mesh_file = "lion_head.mesh", scale = { 8, 8, 8 }, material = "Matter/Gold", visible = false })
dust:add("GpuParticleNode", "grains", {
    count = 420000, birth = "shape", shape = "model", model = "marble_bust.mesh", second_shape = "model", second_model = "lion_head.mesh", shape_size = 80,
    life = 5, speed = 0.4, hold = 1, flow = 0, flow_size = 24, flow_speed = 0.4, drag = 1.2, grain = 0.17, trail = 0.015,
    look = "light", color_by = "chance", color = { 1, 0.9, 0.74 }, second = { 1, 0.62, 0.26 }, glow = 1.3, opacity = 0,
})
dust:add("LightNode", "key", { light_type = "spot", position = { -70, 130, 110 }, direction = { 0.5, -0.92, -0.8 }, power = 9, diffuse = { 1, 0.9, 0.76 }, angle = 34, softness = 0.6, beam = 0.16, reach = 420, shadow = true })
dust:add("LightNode", "rim", { light_type = "point", position = { 90, 40, -70 }, power = 2.4, diffuse = { 0.5, 0.68, 1 }, reach = 300 })
for _, name in ipairs({ "bust", "grains", "lion" }) do show:curve(name .. ".rotation.y", { { 21, -38 }, { 33, 34 } }) end
show:curve("bust.visible", { { 21, 1, "step" }, { 23, 0, "step" } })
show:curve("lion.visible", { { 21, 0, "step" }, { 31, 1, "step" } })
show:curve("grains.opacity", { { 22, 0, "smooth" }, { 23, 0.75 }, { 30.5, 0.75, "smooth" }, { 32, 0.12 } })
show:curve("grains.hold", { { 21, 1 }, { 23, 1, "smooth" }, { 25, 0.06 }, { 27, 0.06, "smooth" }, { 30, 1 } })
show:curve("grains.flow", { { 23, 0, "smooth" }, { 25, 20 }, { 27, 20, "smooth" }, { 30, 0 } })
show:curve("grains.passage", { { 25.5, 0, "smooth" }, { 28.5, 1 } })
dust:add("ShotNode", "bust_shot", { kind = "travel", from = { 34, 8, 128 }, to = { 0, 6, 104 }, look = { 0, 2, 0 }, lens = 44, beats = 16, ease = "smooth", aperture = 0.2 })
dust:add("ShotNode", "cloud_shot", { kind = "orbit", radius = 118, angle = 34, turn = -62, height = 6, height_end = 34, look = { 0, 0, 0 }, lens = 50, beats = 20, ease = "smooth" })
dust:add("ShotNode", "lion_shot", { kind = "travel", from = { -46, -14, 104 }, to = { -14, -4, 92 }, look = { 0, 4, 0 }, lens = 44, beats = 12, ease = "end slow", aperture = 0.2 })

-- ── La rosace ── Un vitrail peint par une vidéo, et la lumière qui passe au travers.
local rose = show:scene("rose")
rose:add("EnvironmentNode", "choir", { surroundings = "gothic_church", strength = 0.26, ambient = { 0.01, 0.008, 0.01 }, floor = "Black Marble", floor_height = -52, floor_size = 700, floor_mirror = 0.8 })
rose:add("FogNode", "incense", { fog_type = "exp2", color = { 0.05, 0.034, 0.03 }, density = 0.0004, ground = 0.0014, ground_height = 16, dust = 1.6 })
rose:add("TheoraClipNode", "stained", { filename = "resources/pack/video/kaleido.ogg", beats = 32 })
rose:add("SceneObjectNode", "window", { mesh_file = "rose_window.mesh", position = { 0, 62, -120 }, scale = { 19, 19, 19 }, picture_part = 1, picture_place = "projected", screen = 0 })
show:link("stained.material_ready", "window.material_source")
rose:add("LightNode", "through", { light_type = "spot", position = { 0, 150, -340 }, direction = { 0, -0.42, 1 }, power = 0, diffuse = { 1, 0.74, 0.48 }, angle = 42, softness = 0.3, beam = 0.034, reach = 700, pattern = "rose" })
rose:add("SceneObjectNode", "king", { mesh_file = "lion_head.mesh", position = { 0, -14, 10 }, scale = { 7, 7, 7 }, material = "Matter/Gold" })
rose:add("SceneObjectNode", "king base", { mesh_file = "soft_box.mesh", position = { 0, -46, 10 }, scale = { 3.8, 0.6, 3.8 }, material = "Matter/Black Marble" })
rose:add("SwarmNode", "choir arches", { mesh = "gothic_arch.mesh", layout = "grid", count = 3, columns = 1, size = 140, copy_size = 620, position = { 0, -52, 20 }, material = "Matter/Polished Concrete", color = { 0.7, 0.64, 0.58 } })
rose:add("LightNode", "gold_key", { light_type = "spot", position = { 70, 70, 150 }, direction = { -0.5, -0.6, -1 }, power = 0, diffuse = { 1, 0.84, 0.62 }, angle = 28, softness = 0.6, beam = 0, reach = 460 })
rose:add("GpuParticleNode", "motes", { count = 24000, birth = "box", birth_size = 240, position = { 0, 20, 0 }, life = 9, speed = 1.5, flow = 4, flow_size = 50, grain = 0.22, look = "light", color = { 1, 0.8, 0.5 }, second = { 1, 0.55, 0.3 }, color_by = "chance", glow = 0.8, opacity = 0.5 })
show:curve("window.screen", { { 33, 0, "ease_out" }, { 34.5, 3.4 }, { 41, 3.4, "smooth" }, { 45, 0.1 } })
show:curve("through.power", { { 33, 0, "ease_out" }, { 34, 9 }, { 42, 9, "smooth" }, { 45, 0.4 } })
show:curve("gold_key.power", { { 33, 0, "smooth" }, { 34, 10 }, { 41, 10, "smooth" }, { 44.5, 0.5 } })
show:curve("motes.opacity", { { 41, 0.5, "smooth" }, { 44.5, 0 } })
rose:add("ShotNode", "reveal", { kind = "crane", radius = 170, angle = 0, turn = 0, height = -36, height_end = 34, look = { 0, 28, -40 }, lens = 52, beats = 16, ease = "smooth" })
rose:add("ShotNode", "around", { kind = "orbit", radius = 150, angle = -30, turn = 58, height = -26, height_end = 0, look = { 0, 22, -30 }, lens = 54, beats = 16, ease = "smooth" })
rose:add("ShotNode", "leave", { kind = "travel", from = { 0, 4, 130 }, to = { 0, 30, 300 }, look = { 0, 34, -60 }, lens = 46, beats = 16, ease = "start slow" })

show:section { "Entrée", bars = 8, scene = "nave", hue = 0.6, shots = { { "enter" } } }
show:section { "Galerie", bars = 12, scene = "nave", hue = 0.1, shots = { { "emperor_shot" }, { "stallion_shot", bar = 5 }, { "guardian_shot", bar = 9 } } }
show:section { "Dissolution", bars = 12, scene = "dust", hue = 0.08, transition = "crossfade", beats = 4, shots = { { "bust_shot" }, { "cloud_shot", bar = 5 }, { "lion_shot", bar = 10 } } }
show:section { "Renaissance", bars = 8, scene = "rose", hue = 0.95, transition = "flash", beats = 2, shots = { { "reveal" }, { "around", bar = 5 } } }
show:section { "Sortie", bars = 4, scene = "rose", hue = 0.7, shots = { { "leave" } } }

show:group("The nave", "Move a statue, or give it another material in the Inspector.", { "vaults", "arcades", "queen", "emperor", "stallion", "guardian", "stone", "dusty" })
show:group("The dust", "Passage: from one shape to the other. Hold: how firmly the grains keep it.", { "grains", "bust", "lion", "void", "key", "rim" })
show:group("The rose window", "The stained glass is a video: link another one to the window.", { "stained", "window", "through", "king", "motes" })
show:try("Select the queen and choose Matter/Gold as her material: the light finds her at once.", "queen")
show:try("Give horse_head.mesh to the grains as second model, and to the lion as mesh: the dust comes back as a horse.", "grains", "lion")
show:try("Choose another file in the video node: any film becomes the stained glass.", "stained", "window")

return show:document()
