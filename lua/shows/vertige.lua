-- vertige.lua — « Vertige », trance, 138 BPM, 68 mesures
--
-- Une bouche noire dans un mur blanc. On y tombe ; à la fin, la chute se rembobine et le mur nous rend.
--
--   mesures  1-8   Bord       le mur blanc, la bouche noire ; au fond, un anneau rouge à chaque coup
--            9-24  Chute      le tunnel accélère, les films descendent les parois, il se divise deux fois
--           25-36  Escaliers  coup d'arrêt : la lumière, et des escaliers dans tous les sens
--           37-52  Canyon     le sol se replie, le vol reprend entre deux falaises ; la nuit tombe au milieu
--           53-60  Sortie     tout repart à l'envers : les galeries se rejoignent
--           61-68  Mur        la chute se rembobine, et on ressort à reculons par la bouche
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Vertige", {
    music = "resources/pack/music/vertige.ogg", bpm = 138,
    about = "A black mouth in a white wall. You fall in, and the fall gives you back.",
    look = { exposure = 1.0, bloom = 0.4, bloom_radius = 0.6, vignette = 0.25, grain = 0.08, occlusion = 0.7, contrast = 1.12, saturation = 1.1 },
})
local RED, WHITE = { 1, 0.08, 0.03 }, { 1, 0.98, 0.95 }

show:add("MusicNode", "music", { kick_fall = 0.24 })

-- ── Le mur et la chute ── Un seul décor pour le début et la fin : on y entre, on en ressort.
local fall = show:scene("fall")
fall:add("EnvironmentNode", "daylight", { surroundings = "photo_studio", strength = 0.42, ambient = { 0.05, 0.05, 0.052 } })
-- Dehors, derrière les dalles qui se détachent : du blanc. Avant, il n'y a rien au bout du tunnel.
fall:add("GraphicNode", "outside", { shown = "background", shape = "disc", size = 0, color = WHITE, ground = WHITE })
fall:add("SceneObjectNode", "wall", { mesh_file = "round_opening.mesh", position = { 0, 0, 220 }, scale = { 11.7, 11.7, 11.7 } })
fall:add("LightNode", "sun", { light_type = "directional", direction = { 0.62, -0.62, -0.48 }, diffuse = WHITE, power = 1.5, reach = 1200 })
fall:add("TheoraClipNode", "film", { filename = "resources/pack/video/kaleido.ogg", quantize = "1" })
fall:add("TheoraClipNode", "second_film", { filename = "resources/pack/video/rings.ogg", quantize = "1" })
fall:add("TunnelNode", "throat", {
    section = "round", second_section = "hexagon", size = 110, ring = 36, length = 34, behind = 0, speed = 0, path = "chance", seed = 5, bend = 0, bend_length = 20,
    fork_every = 84, fork_by = "turns", material = "Matter/Matte Black", slabs = "one piece each", slabs_around = 12, gap = 0.06, cascade = 0.25, picture_order = "walls",
    recolor = 1, darks = { 0, 0, 0 }, lights = WHITE, color = RED, second = RED, joints = 0, runs = 0, screen = 0, ahead = 6,
})
show:link("film.material_ready", "throat.material_source")
show:link("second_film.material_ready", "throat.source_2")
fall:add("LightNode", "torch", { light_type = "point", diffuse = RED, power = 0, reach = 300 })
for _, axis in ipairs({ "x", "y", "z" }) do show:link("throat.ahead." .. axis, "torch.position." .. axis) end

-- Le jour ne reste qu'au bord : dedans, il n'y a que la lumière des parois.
show:curve("daylight.strength", { { 8.95, 0.42 }, { 9, 0.03 }, { 64.95, 0.03, "smooth" }, { 66, 0.42 } })
for _, axis in ipairs({ "r", "g", "b" }) do show:curve("daylight.ambient." .. axis, { { 8.95, 0.05 }, { 9, 0 }, { 64.95, 0, "smooth" }, { 66, 0.05 } }) end
show:curve("sun.power", { { 8.95, 1.5 }, { 9, 0 }, { 64.95, 0, "smooth" }, { 66, 1.5 } })
-- La chute accélère, s'arrête net ; à la fin, elle repart en sens inverse et se pose.
for _, axis in ipairs({ "r", "g", "b" }) do
    show:curve("outside.ground." .. axis, { { 15.95, 0 }, { 16, 1 }, { 64, 1 }, { 64.05, 0 } })
    -- De dehors, les films sont éteints : la bouche est noire.
    show:curve("throat.lights." .. axis, { { 8.95, 0 }, { 9, 0.97 }, { 64, 0.97, "smooth" }, { 65.5, 0 } })
end
show:curve("throat.speed", { { 1, 0 }, { 8.95, 0 }, { 9, 1.2 }, { 22, 2.8 }, { 24.95, 3 }, { 25, 0 }, { 60.95, 0 }, { 61, -2.6, "ease_out" }, { 65.5, 0 } })
show:curve("throat.bend", { { 9, 0, "smooth" }, { 12, 0.6 }, { 61, 0.6, "smooth" }, { 64.5, 0 } })
-- Les lignes rouges : une lueur tenue, plus un éclat à chaque coup. De dehors, il ne reste que l'éclat.
show:add("MathNode", "flash", { operation = "multiply" })
show:add("MathNode", "lines", { operation = "add" })
show:link("music.kick", "flash.a")
show:link("flash.out", "lines.a")
show:link("lines.out", "throat.joints")
show:curve("flash.b", { { 1, 3 }, { 7, 5 }, { 9, 1.4 }, { 17, 0.7 }, { 64, 0.7, "smooth" }, { 65.5, 4 } })
show:curve("lines.b", { { 8.95, 0 }, { 9, 1.8 }, { 24, 2 }, { 61, 2.4 }, { 64, 1.6, "smooth" }, { 65.5, 0 } })
show:curve("throat.screen", { { 8.95, 0 }, { 9, 0.7 }, { 17, 1.1 }, { 24.95, 1.6 }, { 61, 1.6 }, { 64, 0.9, "smooth" }, { 65.5, 0 } })
show:curve("throat.runs", { { 8.95, 0 }, { 9, 4 }, { 17, 2 }, { 64, 2 }, { 66, 0 } })
show:curve("throat.hits", { { 8.95, 0 }, { 9, 0.35 }, { 24, 0.4 }, { 60.95, 0.4 }, { 61, 0.2 }, { 64, 0.2 }, { 65, 0 } })
show:curve("throat.passage", { { 16.5, 0, "smooth" }, { 17.5, 1 }, { 60.95, 1 }, { 61, 1, "smooth" }, { 63, 0 } })
show:curve("throat.twist", { { 13, 0, "smooth" }, { 16, 0.03 }, { 21, 0.05 }, { 61, 0.05, "smooth" }, { 64, 0 } })
show:curve("throat.removed", { { 17, 0, "ease_in" }, { 24.95, 0.62 }, { 61, 0.62, "ease_out" }, { 64, 0 } })
show:curve("throat.behind", { { 8.95, 0 }, { 9, 2 }, { 64.4, 2 }, { 64.5, 0 } })
-- Rien ne dépasse du mur quand on en ressort : plus d'embranchement derrière nous.
show:curve("throat.fork_every", { { 1, 84, "step" }, { 64.4, 0, "step" } })
show:curve("torch.power", { { 8.95, 0 }, { 9, 5 }, { 17, 5 }, { 24, 3 }, { 61, 5 }, { 64, 5, "smooth" }, { 65.5, 0 } })
show:link("music.snare", "film.jump")
-- Chaque caisse claire mène le film ailleurs : une place par demi-mesure.
local places = {}
for i = 0, 31 do table.insert(places, { 9 + i / 2, (i * 5 % 13) / 13, "step" }) end
show:curve("film.jump_to", places)

fall:add("ShotNode", "edge", { kind = "travel", from = { 0, 0, 700 }, to = { 0, 0, 200 }, look = { 0, 0, -400 }, lens = 50, lens_end = 78, beats = 32, ease = "start slow", avoid = false })
fall:add("ShotNode", "plunge", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 96, lens_end = 66, beats = 16, ease = "end slow", punch_size = 0.10, shutter = 0.5, avoid = false })
fall:add("ShotNode", "leaning", { kind = "fixed", from = { 0, -18, 200 }, look = { 0, 6, 0 }, lens = 84, roll = 24, wobble = 0.25, punch_size = 0.10, shutter = 0.5, avoid = false })
fall:add("ShotNode", "parting", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 62, punch_size = 0.08, shutter = 0.4, avoid = false })
fall:add("ShotNode", "breaking", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 66, lens_end = 100, beats = 16, ease = "start slow", wobble = 0.3, punch_size = 0.12, shutter = 0.5, avoid = false })
fall:add("ShotNode", "rewind", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 100, lens_end = 70, beats = 16, ease = "end slow", punch_size = 0.10, shutter = 0.5, avoid = false })
fall:add("ShotNode", "given_back", { kind = "travel", from = { 0, 0, 200 }, to = { 0, 0, 700 }, look = { 0, 0, -400 }, lens = 70, lens_end = 50, beats = 14, ease = "end slow", avoid = false })
show:link("music.kick", "plunge.punch", "leaning.punch", "parting.punch", "breaking.punch", "rewind.punch")

-- ── Les escaliers ── Le silence, puis une marche par croche.
local steps = show:scene("steps")
steps:add("EnvironmentNode", "morning", { surroundings = "photo_studio", strength = 0.16, ambient = { 0.03, 0.03, 0.045 } })
steps:add("FogNode", "haze", { fog_type = "exp", color = { 0.97, 0.97, 0.98 }, density = 0.0009, dust = 0.5 })
steps:add("LightNode", "window", { light_type = "directional", direction = { 0.45, -0.75, -0.5 }, diffuse = { 1, 0.98, 0.95 }, power = 4, reach = 900 })
steps:add("WorldNode", "stairs", {
    world = "stairs", position = { 0, 0, 200 }, size = 110, speed = 0, form = 0.2, detail = 0.6, bend = 0.4, bend_length = 14, sight = 13, seed = 3, sound = 0,
    material = "Matter/White Ceramic", color = WHITE, second = { 0.86, 0.86, 0.88 }, mix = 1, lights = RED, shine = 0, runner = RED,
})
-- La musique revient par les marches : une ligne rouge s'allume sur chacune, à sa note.
show:curve("stairs.shine", { { 27, 0, "smooth" }, { 29, 5 }, { 33, 7 }, { 36.9, 10 } })
show:curve("stairs.sound", { { 27, 0, "smooth" }, { 29, 0.8 } })
show:curve("stairs.speed", { { 25.95, 0, "smooth" }, { 27, 0.5 }, { 33, 0.5, "ease_in" }, { 36.95, 2.4 }, { 37, 0 } })
show:curve("stairs.rotation.z", { { 28.5, 0, "smooth" }, { 29.5, 90 }, { 32.5, 90, "smooth" }, { 33.5, 180, "ease_in" }, { 36.95, 420 } })
show:curve("stairs.form", { { 33, 0.2, "ease_in" }, { 36.9, 0.9 } })
show:curve("window.power", { { 35, 4, "ease_in" }, { 36.5, 12 }, { 37, 12 } })
show:curve("morning.strength", { { 35, 0.16, "ease_in" }, { 36.5, 2 }, { 37, 2 } })
steps:add("ShotNode", "still", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 64, avoid = false })
steps:add("ShotNode", "upside", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 78, wobble = 0.15, avoid = false })
steps:add("ShotNode", "vertigo", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 44, lens_end = 100, beats = 14, ease = "start slow", avoid = false })

-- ── Le canyon ── De jour, puis de nuit : les mêmes falaises, éteintes, montrent leurs veines.
local gorge = show:scene("gorge")
gorge:add("EnvironmentNode", "evening", { surroundings = "venice_sunset", strength = 0.3, ambient = { 0.05, 0.045, 0.05 }, background = 0.5, background_blur = 0.6 })
gorge:add("FogNode", "dust", { fog_type = "exp", color = { 0.62, 0.34, 0.22 }, density = 0.0008, dust = 0.8 })
gorge:add("LightNode", "low_sun", { light_type = "directional", direction = { 0.5, -0.5, -0.65 }, diffuse = { 1, 0.74, 0.5 }, power = 7, reach = 900 })
gorge:add("WorldNode", "cliffs", {
    world = "canyon", position = { 0, 0, 200 }, size = 90, speed = 1, bend = 0.7, bend_length = 10, sight = 13, form = 0, detail = 0.65, sound = 0.6,
    material = "BBFx/PlainMatter", color = { 0.98, 0.52, 0.3 }, second = { 0.42, 0.06, 0.05 }, mix = 0.7, lights = { 0.7, 0.88, 1 }, shine = 0.2, runner = RED, runs = 0,
})
show:curve("cliffs.form", { { 37, 0, "smooth" }, { 40, 0.75 }, { 45, 0.3, "smooth" }, { 52, 1 } })
show:curve("cliffs.speed", { { 37, 0.9 }, { 41, 1.6 }, { 44.95, 1.8 }, { 45, 1.2 }, { 50, 1.5 }, { 52, 1.4 } })
show:curve("cliffs.shine", { { 44.95, 0.2 }, { 45, 5 }, { 52, 8 } })
show:curve("cliffs.runs", { { 44.95, 0 }, { 45, 3 } })
show:curve("cliffs.hits", { { 40.95, 0 }, { 41, 0.35 }, { 50, 0.5 }, { 52, 0.35 } })
show:curve("cliffs.rotation.z", { { 48.95, 0, "smooth" }, { 52.9, 180 } })
show:curve("low_sun.power", { { 44.95, 7 }, { 45, 0 } })
show:curve("evening.strength", { { 44.95, 0.3 }, { 45, 0.04 } })
show:curve("evening.background", { { 44.95, 0.5 }, { 45, 0.01 } })
for _, one in ipairs({ { "r", 0.05 }, { "g", 0.045 }, { "b", 0.05 } }) do show:curve("evening.ambient." .. one[1], { { 44.95, one[2] }, { 45, 0 } }) end
for _, one in ipairs({ { "r", 0.62 }, { "g", 0.34 }, { "b", 0.22 } }) do show:curve("dust.color." .. one[1], { { 44.95, one[2] }, { 45, one[1] == "r" and 0.012 or 0 } }) end
gorge:add("ShotNode", "folding", { kind = "fixed", from = { 0, 6, 200 }, look = { 0, -10, 0 }, lens = 84, lens_end = 64, beats = 16, punch_size = 0.07, shutter = 0.3, avoid = false })
gorge:add("ShotNode", "banking", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 66, roll = -28, wobble = 0.3, punch_size = 0.08, shutter = 0.3, avoid = false })
gorge:add("ShotNode", "night", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 72, wobble = 0.2, punch_size = 0.10, shutter = 0.35, avoid = false })
gorge:add("ShotNode", "turning", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 72, lens_end = 98, beats = 16, ease = "start slow", punch_size = 0.10, shutter = 0.4, avoid = false })
show:link("music.kick", "folding.punch", "banking.punch", "night.punch", "turning.punch")

-- ── Les galeries ── Blanches, et à l'envers : chacune revient se fondre dans la nôtre.
local maze = show:scene("maze")
maze:add("EnvironmentNode", "studio", { surroundings = "photo_studio", strength = 0.4, ambient = { 0.3, 0.3, 0.31 } })
maze:add("FogNode", "white", { fog_type = "exp", density = 0.0011, color = { 0.95, 0.95, 0.96 } })
-- Trois peintures à plat, tirées au hasard dalle par dalle ; le blanc sort deux fois plus souvent.
for _, one in ipairs({ { "paint_white", WHITE }, { "paint_red", { 0.95, 0.03, 0.02 } }, { "paint_black", { 0.02, 0.02, 0.02 } } }) do
    local name, paint = one[1], one[2]
    maze:add("GraphicNode", name, { shown = "nowhere", format = "square", shape = "disc", size = 0, ground = paint, color = paint, fineness = 256 })
end
maze:add("TunnelNode", "gallery", {
    section = "square", second_section = "hexagon", size = 120, ring = 42, length = 34, speed = -5, path = "coaster", bend = 0.35, bend_length = 20, fork_every = 24, fork_by = "turns",
    material = "Matter/White Ceramic", slabs = "a picture of its own", slabs_around = 8, slabs_along = 1, gap = 0.05, picture_order = "chance", screen = 0.6, color = RED, second = RED, joints = 0, runs = 0, ahead = 4,
})
show:link("paint_white.texture_ready", "gallery.material_source")
show:link("paint_red.texture_ready", "gallery.source_2")
show:link("paint_white.texture_ready", "gallery.source_3")
show:link("paint_black.texture_ready", "gallery.source_4")
show:curve("gallery.speed", { { 53, -1.6 }, { 57, -1.9 }, { 60.9, -2.3 } })
show:curve("gallery.passage", { { 56.5, 0, "smooth" }, { 57.5, 1 } })
show:curve("gallery.twist", { { 57, 0, "smooth" }, { 60, 0.05 } })
maze:add("LightNode", "ceiling", { light_type = "point", diffuse = WHITE, power = 2.4, reach = 420 })
for _, axis in ipairs({ "x", "y", "z" }) do show:link("gallery.ahead." .. axis, "ceiling.position." .. axis) end

maze:add("ShotNode", "joining", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 76, punch_size = 0.10, shutter = 0.4, avoid = false })
maze:add("ShotNode", "whirling", { kind = "fixed", from = { 0, 0, 200 }, look = { 0, 0, 0 }, lens = 70, lens_end = 96, beats = 16, ease = "start slow", roll = 20, punch_size = 0.10, shutter = 0.5, avoid = false })
show:link("music.kick", "joining.punch", "whirling.punch")

-- ── La partition ──
show:section { "Bord", bars = 8, scene = "fall", hue = 0.0, shots = { { "edge" } } }
show:section { "Chute", bars = 16, scene = "fall", hue = 0.98, transition = "flash", beats = 1,
    shots = { { "plunge" }, { "leaning", bar = 5 }, { "parting", bar = 9 }, { "breaking", bar = 13 } } }
show:section { "Escaliers", bars = 12, scene = "steps", hue = 0.12, shots = { { "still" }, { "upside", bar = 5 }, { "vertigo", bar = 9 } } }
show:section { "Canyon", bars = 16, scene = "gorge", hue = 0.05, transition = "flash", beats = 2,
    shots = { { "folding" }, { "banking", bar = 5 }, { "night", bar = 9 }, { "turning", bar = 13 } } }
show:section { "Sortie", bars = 8, scene = "maze", hue = 0.55, transition = "flash", beats = 1, shots = { { "joining" }, { "whirling", bar = 5 } } }
show:section { "Mur", bars = 8, scene = "fall", hue = 0.0, transition = "flash", beats = 1, shots = { { "rewind" }, { "given_back", bar = 5 } } }

show:group("The wall and the fall", "A wall with a round opening, and the tunnel behind it. Its speed is written on the Timeline: below 0, everything runs backwards.", { "wall", "throat", "film", "second_film", "outside", "torch" })
show:group("The stairs", "Stairs with no up and no down. They stand still for one bar, then the whole place turns.", { "stairs", "morning", "window", "haze" })
show:group("The canyon", "The same cliffs by day and by night. Try 'detail'.", { "cliffs", "evening", "low_sun", "dust" })
show:group("The galleries", "White galleries that come back together: the tunnel runs backwards through its own divisions.", { "gallery", "ceiling", "studio", "white" })
show:try("Choose your own films for the walls: the two video nodes at the start.", "film", "second_film")
show:try("Take the two colors off the tunnel (Two colors at 0): the films come back in their own colors.", "throat")
show:try("Set the world of the stairs to arches, towers or caves: the silence falls on another place.", "stairs")

return show:document()
