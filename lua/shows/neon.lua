-- neon.lua — « Néon 2084 », synthwave, 104 BPM, 52 mesures
--
-- Une ville de tours couvertes d'écrans, un sol mouillé qui double chaque lumière, un soleil rayé
-- à l'horizon. La ville bat avec la basse.
--
--   mesures  1-8   Lever     l'avenue, le soleil au bout
--            9-20  Survol    au-dessus des toits, les écrans s'allument un à un
--           21-32  Rue       au ras du sol, le mur de téléviseurs
--           33-44  Nuit      toute la ville diffuse une seule image
--           45-52  Horizon   les fenêtres s'éteignent, le soleil reste
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Néon 2084", {
    music = "resources/pack/music/neon.ogg", bpm = 104,
    about = "A night city made of video: every tower, every television and at last the whole town is a screen.",
    look = { exposure = 1.05, bloom = 0.6, bloom_radius = 0.8, grade = "neon", mood_amount = 0.7, vignette = 0.35, grain = 0.1, aberration = 0.25, contrast = 1.1, saturation = 1.1 },
})

show:add("MusicNode", "music", { kick_fall = 0.2 })

-- ── La ville ── Deux quartiers de part et d'autre de l'avenue ; chaque toit suit une note du spectre.
local city = show:scene("city")
city:add("EnvironmentNode", "sky", { surroundings = "studio_neon", strength = 0.3, ambient = { 0.012, 0.006, 0.022 }, floor = "Wet Asphalt", floor_height = 0, floor_size = 1500, floor_mirror = 0.9 })
city:add("FogNode", "smog", { fog_type = "exp2", color = { 0.12, 0.035, 0.15 }, density = 0.0011, ground = 0.002, ground_height = 14, patches = 0.8, dust = 1 })
city:add("TheoraClipNode", "sunset", { filename = "resources/pack/video/sunset_grid.ogg", beats = 16, key = "dark", key_reach = 0.12, key_soft = 0.1 })
city:add("SceneObjectNode", "sun", { mesh_file = "bbfx_plane.mesh", position = { 0, 128, -620 }, rotation = { 90, 0, 0 }, scale = { 860, 1, 484 }, screen = 6 })
show:link("sunset.material_ready", "sun.material_source")
for i, side in ipairs({ -1, 1 }) do
    city:add("SwarmNode", i == 1 and "west" or "east", {
        mesh = "cube.mesh", layout = "grid", count = 400, columns = 20, size = 480, position = { side * 284, 0, -170 }, copy_size = 17, copy_height = 22,
        order = "random", moves = "height", noise = 4.5, noise_size = 46, noise_speed = 0, sound = 0.7, material = "Matter/City Windows",
        color = i == 1 and { 1, 0.62, 0.9 } or { 0.62, 0.85, 1 }, second = i == 1 and { 1, 0.35, 0.75 } or { 0.3, 0.7, 1 }, gradient = "order",
    })
end

-- Cinq tours-écrans le long de l'avenue, chacune avec sa vidéo.
local towers = {
    { "stripes", -46, 40, 1.0, 9 }, { "kaleido", 46, -30, 1.25, 11 }, { "tunnel", -46, -120, 1.5, 13 }, { "liquid", 46, -210, 1.8, 15 }, { "lava", -46, -320, 2.1, 17 },
}
for i, t in ipairs(towers) do
    local video, x, z, tall, bar = table.unpack(t)
    city:add("TheoraClipNode", video .. " film", { filename = "resources/pack/video/" .. video .. ".ogg", beats = 16, screen = "diodes", screen_lines = 150, screen_strength = 0.7 })
    city:add("SceneObjectNode", video .. " tower", { mesh_file = "soft_box.mesh", position = { x, 38 * tall, z }, scale = { 3.6, 7.6 * tall, 3.6 }, picture_place = "model", screen = 0 })
    show:link(video .. " film.material_ready", video .. " tower.material_source")
    show:curve(video .. " tower.screen", { { bar, 0.02, "ease_out" }, { bar + 0.5, 2.2 }, { 45 + i * 0.75, 2.2, "smooth" }, { 46 + i * 0.75, 0.02 } })
end
city:add("LightNode", "moon", { light_type = "directional", direction = { 0.4, -0.7, 0.6 }, power = 0.5, diffuse = { 0.5, 0.6, 1 }, shadow = true })
city:add("LightRigNode", "sky_beams", { layout = "line", count = 8, position = { 0, 4, -430 }, size = 620, tilt = 178, fan = 30, sweep = 22, speed = 0.0625, spread = 0.6, angle = 5, reach = 620, power = 0, beam = 1.1, color = { 1, 0.3, 0.75 }, second = { 0.25, 0.7, 1 }, gradient = 1, lamp_size = 0 })
show:curve("sky_beams.power", { { 9, 0, "smooth" }, { 13, 6 }, { 44, 6, "smooth" }, { 47, 0 } })
show:curve("west.glow", { { 1, 0.2, "smooth" }, { 8, 1 }, { 46, 1, "smooth" }, { 51, 0.05 } })
show:curve("east.glow", { { 1, 0.2, "smooth" }, { 8, 1 }, { 47, 1, "smooth" }, { 52, 0.05 } })

city:add("ShotNode", "dawn", { kind = "travel", from = { 0, 12, 330 }, to = { 0, 34, 150 }, look = { 0, 46, -300 }, lens = 44, beats = 32, ease = "smooth" })
city:add("ShotNode", "roofs", { kind = "travel", from = { -190, 150, 220 }, to = { -40, 120, 60 }, look = { 30, 40, -160 }, lens = 50, beats = 16, ease = "smooth" })
city:add("ShotNode", "avenue", { kind = "travel", from = { 14, 96, 170 }, to = { -6, 64, -20 }, look = { 0, 56, -360 }, lens = 54, beats = 16, roll = 4 })
city:add("ShotNode", "descent", { kind = "travel", from = { 34, 250, 190 }, to = { 0, 30, 96 }, look = { 0, 52, -190 }, lens = 50, beats = 16, ease = "smooth" })
city:add("ShotNode", "farewell", { kind = "travel", from = { 0, 40, 120 }, to = { 0, 150, 360 }, look = { 0, 60, -500 }, lens = 44, beats = 32, ease = "smooth" })

-- ── La rue ── Un mur de téléviseurs, des postes empilés, l'eau sur le bitume.
local street = show:scene("street")
street:add("EnvironmentNode", "alley", { surroundings = "studio_neon", strength = 0.5, ambient = { 0.01, 0.006, 0.02 }, floor = "Wet Asphalt", floor_height = -30, floor_size = 700, floor_mirror = 1 })
street:add("FogNode", "steam", { fog_type = "exp2", color = { 0.09, 0.03, 0.12 }, density = 0.0016, ground = 0.004, ground_height = 9, patches = 1, dust = 1.4 })
street:add("TheoraClipNode", "wall film", { filename = "resources/pack/video/lava.ogg", beats = 8 })
street:add("SwarmNode", "tv_wall", { mesh = "curved_screen.mesh", layout = "wall", copy_turn = { -90, 0, 0 }, count = 160, columns = 16, size = 270, copy_size = 15.4, position = { 0, 46, -90 }, picture_place = "the swarm", screen = 1.6, order = "columns", moves = "lift", sound = 0.25, material = "Matter/Matte Black", color = { 1, 1, 1 } })
show:link("wall film.material_ready", "tv_wall.material_source")
local sets = {
    { "stripes", -74, -12, 10, 24 }, { "kaleido", -40, -14, 34, 10 }, { "city", 38, -14, 30, -12 }, { "tunnel", 76, -12, 6, -26 }, { "glitch", 104, 34, -34, -30 }, { "sunset_grid", -104, 34, -34, 30 },
}
for _, s in ipairs(sets) do
    local video, x, y, z, turn = table.unpack(s)
    street:add("TheoraClipNode", video .. " channel", { filename = "resources/pack/video/" .. video .. ".ogg", beats = 8, screen = "tube", screen_lines = 180 })
    street:add("SceneObjectNode", video .. " set", { mesh_file = "crt_tv.mesh", position = { x, y, z }, rotation = { 0, turn, 0 }, scale = { 3.4, 3.4, 3.4 }, picture_part = 4, screen = 1.8 })
    show:link(video .. " channel.material_ready", video .. " set.material_source")
end
street:add("TextNode", "sign", { text = "2084", font = "Orbitron", size = 46, depth = 0.12, position = { 0, 22, -40 }, material = "Matter/Neon Magenta", entrance = "type" })
show:curve("sign.appeared", { { 25, 0, "linear" }, { 26, 1 } })
show:drive("music.kick", "sign.glow", 1.6, 0.8)
street:add("LightRigNode", "tubes", { layout = "line", count = 6, position = { 0, 110, 30 }, size = 240, tilt = 0, angle = 30, softness = 0.7, reach = 300, power = 11, beam = 0.3, color = { 1, 0.2, 0.7 }, second = { 0.2, 0.7, 1 }, gradient = 1, chase = 0.6, chase_width = 0.5, speed = 0.5, spread = 1, lamp_size = 4 })
street:add("ShotNode", "crawl", { kind = "travel", from = { -120, -22, 90 }, to = { -30, -20, 118 }, look = { 0, 0, -10 }, lens = 50, beats = 16, punch_size = 0.05 })
street:add("ShotNode", "sign_shot", { kind = "travel", from = { 0, -8, 170 }, to = { 0, 6, 112 }, look = { 0, 14, -40 }, lens = 46, beats = 16, ease = "smooth", punch_size = 0.06 })
street:add("ShotNode", "slide", { kind = "travel", from = { 110, 4, 70 }, to = { -60, 24, 96 }, look = { 0, 14, -30 }, lens = 50, beats = 16, punch_size = 0.05 })
show:link("music.kick", "crawl.punch", "sign_shot.punch", "slide.punch")

-- ── La nuit ── Chaque immeuble montre un morceau de la même image : la ville entière est l'écran.
local night = show:scene("night")
night:add("EnvironmentNode", "dark", { surroundings = "studio_neon", strength = 0.12, ambient = { 0.004, 0.003, 0.01 }, floor = "Black Mirror", floor_height = -2, floor_size = 900, floor_mirror = 0.7 })
night:add("FogNode", "night_air", { fog_type = "exp2", color = { 0.03, 0.02, 0.07 }, density = 0.0009, dust = 1 })
night:add("TheoraClipNode", "broadcast", { filename = "resources/pack/video/kaleido.ogg", beats = 32 })
night:add("SwarmNode", "town", { mesh = "cube.mesh", layout = "grid", count = 3240, columns = 72, size = 520, copy_size = 6.2, copy_height = 8, order = "centre", moves = "height", noise = 1.4, noise_size = 40, noise_speed = 0.2, sound = 5, picture_place = "the swarm", screen = 1.5 })
show:link("broadcast.material_ready", "town.material_source")
night:add("LightRigNode", "corners", { layout = "circle", count = 12, position = { 0, 2, 0 }, size = 600, tilt = 172, angle = 5, reach = 600, power = 6, beam = 1, sweep = 18, speed = 0.125, spread = 1, color = { 0.4, 0.5, 1 }, second = { 1, 0.3, 0.8 }, gradient = 1, lamp_size = 0 })
night:add("ShotNode", "from_above", { kind = "crane", radius = 330, angle = 0, turn = 26, height = 420, height_end = 210, look = { 0, 0, 10 }, lens = 48, beats = 16, ease = "end slow", punch_size = 0.05 })
night:add("ShotNode", "skim", { kind = "travel", from = { -210, 84, 190 }, to = { 50, 84, 130 }, look = { 40, 6, -90 }, lens = 56, beats = 16, roll = -5, punch_size = 0.05 })
night:add("ShotNode", "wheel", { kind = "top", radius = 480, turn = 80, look = { 0, 0, 0 }, lens = 52, beats = 16, punch_size = 0.05 })
show:link("music.kick", "from_above.punch", "skim.punch", "wheel.punch")

show:section { "Lever", bars = 8, scene = "city", hue = 0.92, shots = { { "dawn" } } }
show:section { "Survol", bars = 12, scene = "city", hue = 0.78, shots = { { "roofs" }, { "avenue", bar = 5 }, { "descent", bar = 9 } } }
show:section { "Rue", bars = 12, scene = "street", hue = 0.88, transition = "flash", beats = 1, shots = { { "crawl" }, { "sign_shot", bar = 5 }, { "slide", bar = 9 } } }
show:section { "Nuit", bars = 12, scene = "night", hue = 0.66, transition = "flash", beats = 1, shots = { { "from_above" }, { "skim", bar = 5 }, { "wheel", bar = 9 } } }
show:section { "Horizon", bars = 8, scene = "city", hue = 0.05, transition = "crossfade", beats = 4, shots = { { "farewell" } } }

show:group("The city", "Two districts of 400 towers. Their windows are a material: Matter/City Windows.", { "west", "east", "sky", "smog", "sun", "sunset" })
show:group("Screen towers", "Link any video to a tower.", { "stripes film", "stripes tower", "kaleido film", "kaleido tower", "tunnel film", "tunnel tower", "liquid film", "liquid tower", "lava film", "lava tower" })
show:group("The street", "The wall is a swarm: one picture shared by 160 screens.", { "tv_wall", "wall film", "sign", "tubes", "alley" })
show:group("The night", "Change the video of 'broadcast': the whole town follows.", { "broadcast", "town", "corners", "dark" })
show:try("Choose another file in broadcast: the whole town shows it, tower by tower.", "broadcast", "town")
show:try("Type another word in the sign.", "sign")
show:try("Raise the sound of the two districts to 3: the roofs jump with the music.", "west", "east")

return show:document()
