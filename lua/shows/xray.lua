-- xray.lua — « X-Ray Day », breakbeat, 140 BPM, 72 mesures
--
-- Hommage à BonneBalleFX 2006. La vidéo et les personnages d'origine reviennent, rejoués avec les
-- moyens d'aujourd'hui : image découpée, rayée et inversée sur chaque coup.
--
--   mesures  1-8   Écran d'époque  un vieux téléviseur dans le noir
--            9-24  Rupture         la vidéo sort de l'écran et se casse en milliers de cubes
--           25-40  Fanions         le tableau de 2006, refait en volume
--           41-56  Hachage         avant, arrière, tranches, au temps près
--           57-72  Double          2006 à gauche, 2026 à droite
--
-- Auteur : Sébastien Jullien

local show = require("show").new("X-Ray Day", {
    music = "resources/pack/music/xray.ogg", bpm = 140,
    about = "The 2006 film comes back: cut, scratched and reversed on every hit, then 2006 meets 2026.",
    look = { exposure = 1.05, bloom = 0.5, bloom_radius = 0.75, grade = "pellicule", mood_amount = 0.8, vignette = 0.5, grain = 0.3, contrast = 1.12 },
})
local FILM = "resources/video/bombe.ogg"

show:add("MusicNode", "music", { kick_fall = 0.16, snare_fall = 0.2 })

-- Les moments du film, en fraction de sa durée.
local PALMS, TITLE, FLASH, SKY, FIREBALL, STORM = 0.012, 0.106, 0.139, 0.16, 0.19, 0.286
local DOME, MUSHROOM, DAWN, ZEBRA, COLUMN = 0.455, 0.51, 0.705, 0.637, 0.86
--- Un saut de la vidéo par valeur, un tous les `every` temps à partir de la mesure `bar`.
local function cuts(video, bar, every, places)
    local to, go = {}, {}
    for i, place in ipairs(places) do
        local t = bar + (i - 1) * every / 4
        table.insert(to, { t, place, "step" })
        table.insert(go, { t, 1, "step" })
        table.insert(go, { t + 0.0625, 0, "step" })
    end
    show:curve(video .. ".jump_to", to)
    show:curve(video .. ".jump", go)
end

-- ── Le téléviseur ── Une pièce noire ; la seule lumière vient de l'image.
local room = show:scene("room")
room:add("EnvironmentNode", "den", { surroundings = "studio_rim", strength = 0.12, ambient = { 0.004, 0.004, 0.005 }, floor = "Polished Concrete", floor_height = -26, floor_size = 420, floor_mirror = 0.6 })
room:add("FogNode", "smoke", { fog_type = "exp2", color = { 0.02, 0.02, 0.018 }, density = 0.0016, dust = 1.2 })
room:add("TheoraClipNode", "reel", { filename = FILM, quantize = "none", screen = "tube", screen_lines = 220 })
room:add("SceneObjectNode", "television", { mesh_file = "crt_tv.mesh", scale = { 6, 6, 6 }, picture_part = 4, screen = 2 })
show:link("reel.material_ready", "television.material_source")
room:add("LightNode", "glow", { light_type = "point", position = { 0, 6, 62 }, power = 3, reach = 260 })
for _, c in ipairs({ "r", "g", "b" }) do show:link("reel.color." .. c, "glow.diffuse." .. c) end
room:add("LightNode", "lamp", { light_type = "spot", position = { -80, 120, -60 }, direction = { 0.6, -1, 0.45 }, power = 3, diffuse = { 0.7, 0.8, 1 }, angle = 30, softness = 0.6, beam = 0.25, reach = 320, shadow = true })
cuts("reel", 1, 16, { PALMS, TITLE })
room:add("ShotNode", "sofa", { kind = "travel", from = { 60, 12, 190 }, to = { 12, 4, 118 }, look = { 0, 0, 0 }, lens = 40, beats = 16, ease = "smooth", aperture = 0.25 })
room:add("ShotNode", "tube", { kind = "travel", from = { 6, 2, 96 }, to = { 0, 1, 50 }, look = { 0, 1, 0 }, lens = 40, beats = 16, ease = "start slow" })

-- ── La rupture ── La même vidéo portée par trois mille cubes ; la grosse caisse les chasse, l'image tient bon.
local burst = show:scene("burst")
burst:add("EnvironmentNode", "black", { surroundings = "studio_rim", strength = 0.25, floor = "Black Mirror", floor_height = -58, floor_size = 520, floor_mirror = 0.9 })
burst:add("FogNode", "haze", { fog_type = "exp2", color = { 0.05, 0.03, 0.012 }, density = 0.0011, dust = 1.2 })
burst:add("TheoraClipNode", "blast", { filename = FILM, quantize = "none" })
burst:add("SwarmNode", "wall", { mesh = "cube.mesh", layout = "wall", second_layout = "sphere", count = 3456, columns = 72, size = 176, copy_size = 2.3, order = "random", moves = "lift", sound = 0.6,
    picture_place = "the swarm", screen = 1.7, material = "Matter/Matte Black" })
show:link("blast.material_ready", "wall.material_source")
cuts("blast", 9, 8, { FLASH, FIREBALL, SKY, STORM, DOME, MUSHROOM, FLASH, DAWN })
show:drive("music.kick", "wall.burst", 34)
show:curve("wall.passage", { { 17, 0, "smooth" }, { 18, 1 }, { 21, 1, "smooth" }, { 22, 0 } })
show:curve("wall.sound", { { 9, 0.6 }, { 13, 1.6 }, { 17, 1.2 }, { 24.75, 3 } })
burst:add("GpuParticleNode", "cinders", { count = 90000, birth = "box", birth_size = 200, life = 4, speed = 4, flow = 14, flow_size = 40, gravity = -6, grain = 0.2, trail = 0.03, look = "light", color = { 1, 0.7, 0.3 }, second = { 1, 0.25, 0.05 }, color_by = "age", glow = 1.8, opacity = 0.6 })
burst:add("LightRigNode", "arena", { layout = "line", count = 8, position = { 0, 92, -60 }, size = 260, tilt = -14, fan = 30, angle = 12, reach = 380, power = 7, beam = 0.8, sweep = 24, speed = 0.5, spread = 1, chase = 0.7, chase_width = 0.35, color = { 1, 0.62, 0.28 }, second = { 1, 0.9, 0.7 }, gradient = 1, lamp_size = 5 })
burst:add("ShotNode", "impact", { kind = "travel", from = { 0, 0, 92 }, to = { 0, 4, 172 }, look = { 0, 0, 0 }, lens = 50, beats = 16, ease = "end slow", shake_size = 1.6, punch_size = 0.08, shutter = 0.4 })
burst:add("ShotNode", "side", { kind = "orbit", radius = 170, angle = -58, turn = 46, height = 26, look = { 0, 0, 0 }, lens = 50, beats = 16, punch_size = 0.08 })
burst:add("ShotNode", "ball", { kind = "orbit", radius = 200, angle = 20, turn = -90, height = -20, height_end = 40, look = { 0, 0, 0 }, lens = 50, beats = 16, punch_size = 0.1 })
burst:add("ShotNode", "close", { kind = "travel", from = { -60, -26, 96 }, to = { 50, 18, 104 }, look = { 0, 0, 0 }, lens = 56, beats = 16, roll = 6, punch_size = 0.1, shutter = 0.4 })
show:link("music.kick", "impact.shake", "impact.punch", "side.punch", "ball.punch", "close.punch")

-- ── Les fanions ── En 2006, deux images se relayaient derrière un masque de fanions. Les voici en toile :
-- chaque fanion porte un morceau du film, et la rangée se retourne quand la musique le demande.
local fair = show:scene("fair")
fair:add("EnvironmentNode", "plain", { surroundings = "venice_sunset", strength = 0.55, background = 0.9, background_blur = 0.12, rotation = 150, floor = "Wet Asphalt", floor_height = -62, floor_size = 900, floor_mirror = 0.8 })
fair:add("FogNode", "evening", { fog_type = "exp2", color = { 0.3, 0.16, 0.09 }, density = 0.0005, dust = 0.6 })
fair:add("TheoraClipNode", "film a", { filename = FILM, quantize = "none" })
fair:add("TheoraClipNode", "film b", { filename = "resources/pack/video/stripes.ogg", beats = 16 })
for i, row in ipairs({ { 0, "film a", 0 }, { -34, "film b", 11 }, { -120, "film a", -40 }, { -160, "film b", -29 } }) do
    local z, film, x = table.unpack(row)
    local id = "flags " .. i
    fair:add("SwarmNode", id, { mesh = "pennant.mesh", layout = "wall", count = 48, columns = 12, size = 264, copy_size = 27, position = { x, 4 + i * 6, z },
        order = "columns", moves = "lift", wave = 0.16, wave_repeats = 1.5, wave_speed = 0.5, noise = 0.1, noise_size = 40, sound = 0.2, spin_offset = 0.25,
        picture_place = "the swarm", screen = 0.8 })
    show:link(film .. ".material_ready", id .. ".material_source")
    show:curve(id .. ".spin", { { 25, 0 }, { 28, 0, "smooth" }, { 29, 1 }, { 32, 1, "smooth" }, { 33, 2 }, { 36, 2, "smooth" }, { 37, 3 }, { 40, 3, "smooth" }, { 41, 4 } })
end
cuts("film a", 25, 8, { PALMS, FIREBALL, TITLE, STORM, MUSHROOM, ZEBRA, DOME, COLUMN })
fair:add("LightNode", "sunset", { light_type = "directional", direction = { -0.5, -0.45, -0.7 }, power = 1.4, diffuse = { 1, 0.66, 0.4 }, shadow = true })
fair:add("ShotNode", "walk", { kind = "travel", from = { -70, -30, 150 }, to = { 30, -6, 118 }, look = { 0, 8, -30 }, lens = 50, beats = 32, ease = "smooth", punch_size = 0.04 })
fair:add("ShotNode", "between", { kind = "travel", from = { 96, 30, 96 }, to = { -70, 2, 70 }, look = { -10, 10, -60 }, lens = 56, beats = 32, roll = 5, punch_size = 0.04 })
show:link("music.kick", "walk.punch", "between.punch")

-- ── Le hachage ── Trois écrans courbes et un visage de 2006 ; la caisse claire renverse le film.
local chop = show:scene("chop")
chop:add("EnvironmentNode", "booth", { surroundings = "studio_rim", strength = 0.3, floor = "Black Mirror", floor_height = -48, floor_size = 420, floor_mirror = 1 })
chop:add("FogNode", "booth air", { fog_type = "exp2", color = { 0.02, 0.022, 0.03 }, density = 0.0012, dust = 0.5 })
chop:add("TheoraClipNode", "scratch", { filename = FILM, quantize = "none", screen = "diodes", screen_lines = 144, screen_strength = 0.8 })
for i, x in ipairs({ -92, 0, 92 }) do
    local id = "screen " .. i
    chop:add("SceneObjectNode", id, { mesh_file = "curved_screen.mesh", picture_part = 2, position = { x, 8, x == 0 and -58 or -30 }, rotation = { 0, x == 0 and 0 or (x < 0 and 38 or -38), 0 }, scale = { 9, 9, 9 }, screen = 2 })
    show:link("scratch.material_ready", id .. ".material_source")
end
chop:add("SceneObjectNode", "mask", { mesh_file = "athene.mesh", position = { 0, -2, 6 }, scale = { 0.95, 0.95, 0.95 }, material = "Matter/White Ceramic" })
chop:add("DeformNode", "slices", { kind = "slices", amount = 0.02, detail = 14, hits = 0.3, sound = 0.12, speed = 0.5 })
show:link("mask.entity", "slices.entity")
show:turn("mask.rotation.y", 11.25)
cuts("scratch", 41, 4, { TITLE, FIREBALL, TITLE, DOME, MUSHROOM, FLASH, STORM, ZEBRA, TITLE, DAWN, FIREBALL, COLUMN, DOME, TITLE, FLASH, ZEBRA })
show:link("music.snare", "scratch.reverse")
show:curve("scratch.repeat", { { 44, 1, "step" }, { 45, 0, "step" }, { 48, 1, "step" }, { 49, 0, "step" }, { 52, 1, "step" }, { 53, 0, "step" }, { 55, 1, "step" }, { 57, 0, "step" } })
show:curve("scratch.repeat_beats", { { 44, 0.5, "step" }, { 48, 0.25, "step" }, { 52, 0.5, "step" }, { 55, 0.25, "step" }, { 56, 0.125, "step" } })
chop:add("LightRigNode", "strobe", { layout = "line", count = 6, position = { 0, 84, 20 }, size = 200, tilt = 12, angle = 22, reach = 280, power = 1, beam = 0.16, color = { 0.7, 0.82, 1 }, second = { 1, 1, 1 }, gradient = 1, lamp_size = 5 })
show:drive("music.snare", "strobe.power", 8, 1.6)
chop:add("PostProcessNode", "tear", { compositor = "Glitch", intensity = 0, block_size = 26, color_shift = 0.4, speed = 8 })
show:drive("music.snare", "tear.intensity", 0.28)
chop:add("ShotNode", "booth_wide", { kind = "travel", from = { 0, -14, 150 }, to = { 0, 6, 112 }, look = { 0, 2, -20 }, lens = 54, beats = 16, punch_size = 0.06 })
chop:add("ShotNode", "booth_face", { kind = "orbit", radius = 84, angle = -34, turn = 68, height = -8, height_end = 14, look = { 0, 0, 0 }, lens = 48, beats = 16, punch_size = 0.07 })
chop:add("ShotNode", "booth_low", { kind = "travel", from = { -72, -40, 96 }, to = { 66, -34, 90 }, look = { 0, 6, -20 }, lens = 58, beats = 16, roll = -6, punch_size = 0.07 })
show:link("music.kick", "booth_wide.punch", "booth_face.punch", "booth_low.punch")

-- ── Le double ── Le même visage, il y a vingt ans et aujourd'hui.
local both = show:scene("both")
both:add("EnvironmentNode", "now", { surroundings = "burning_sky", strength = 0.5, floor = "Black Mirror", floor_height = -42, floor_size = 480, floor_mirror = 1 })
both:add("FogNode", "now air", { fog_type = "exp2", color = { 0.05, 0.028, 0.02 }, density = 0.001, dust = 1.2 })
both:add("TheoraClipNode", "then film", { filename = FILM, quantize = "none", screen = "tube", screen_lines = 160 })
both:add("TheoraClipNode", "now film", { filename = FILM, quantize = "none" })
both:add("SceneObjectNode", "then screen", { mesh_file = "bbfx_plane.mesh", position = { -62, 14, -46 }, rotation = { 90, 0, 0 }, scale = { 104, 1, 75 }, screen = 0.9 })
show:link("then film.material_ready", "then screen.material_source")
both:add("SwarmNode", "now wall", { mesh = "cube.mesh", layout = "wall", count = 2400, columns = 60, size = 118, copy_size = 1.85, position = { 64, 14, -52 }, order = "centre", moves = "lift", sound = 1.4, picture_place = "the swarm", screen = 1.9, material = "Matter/Matte Black" })
show:link("now film.material_ready", "now wall.material_source")
cuts("then film", 57, 8, { TITLE, FIREBALL, DOME, MUSHROOM, TITLE, STORM, DAWN, FLASH })
cuts("now film", 57, 8, { TITLE, FIREBALL, DOME, MUSHROOM, TITLE, STORM, DAWN, FLASH })
show:drive("music.kick", "now wall.burst", 16)
both:add("SceneObjectNode", "then head", { mesh_file = "ogrehead.mesh", position = { -40, -8, 16 }, scale = { 1.05, 1.05, 1.05 } })
both:add("SceneObjectNode", "now head", { mesh_file = "ogrehead.mesh", position = { 40, -8, 16 }, scale = { 1.05, 1.05, 1.05 }, material = "Matter/Gold" })
show:turn("then head.rotation.y", 11.25)
show:turn("now head.rotation.y", -11.25)
both:add("SceneObjectNode", "border", { mesh_file = "soft_box.mesh", position = { 0, 6, 0 }, scale = { 0.1, 14, 0.1 }, material = "Matter/Neon Cyan" })
both:add("TextNode", "then year", { text = "2006", font = "Anton", size = 13, depth = 0.05, position = { -40, 27, 20 }, material = "Matter/White Ceramic", glow = 1.8 })
both:add("TextNode", "now year", { text = "2026", font = "Anton", size = 13, depth = 0.25, position = { 40, 27, 20 }, material = "Matter/Neon Cyan" })
show:drive("music.kick", "now year.glow", 1.4, 0.8)
both:add("LightNode", "then light", { light_type = "point", position = { -36, 26, 80 }, power = 5, diffuse = { 1, 0.96, 0.88 }, reach = 130 })
both:add("LightNode", "now key", { light_type = "spot", position = { 110, 90, 70 }, direction = { -0.7, -1, -0.7 }, power = 8, diffuse = { 1, 0.72, 0.42 }, angle = 30, softness = 0.5, beam = 0.14, reach = 360, shadow = true })
both:add("LightNode", "now rim", { light_type = "point", position = { 86, 26, -26 }, power = 4, diffuse = { 0.3, 0.7, 1 }, reach = 140 })
both:add("GpuParticleNode", "now sparks", { count = 70000, birth = "ring", birth_size = 62, position = { 40, -34, 16 }, life = 2.4, speed = 16, flow = 10, flow_size = 24, gravity = -14, grain = 0.18, trail = 0.04, look = "light", color = { 1, 0.75, 0.35 }, second = { 1, 0.2, 0.04 }, color_by = "age", glow = 2.4, opacity = 0.8 })
both:add("ShotNode", "duel", { kind = "travel", from = { 0, 4, 168 }, to = { 0, 4, 146 }, look = { 0, 4, 0 }, lens = 48, beats = 32, ease = "smooth", punch_size = 0.03 })
both:add("ShotNode", "duel_near", { kind = "travel", from = { 0, -22, 124 }, to = { 0, 2, 132 }, look = { 0, 4, 0 }, lens = 52, beats = 16, punch_size = 0.04 })
both:add("ShotNode", "duel_end", { kind = "travel", from = { 0, 4, 134 }, to = { 0, 8, 190 }, look = { 0, 6, 0 }, lens = 48, beats = 16, ease = "smooth", punch_size = 0.04 })
show:link("music.kick", "duel.punch", "duel_near.punch", "duel_end.punch")

show:section { "Écran d'époque", bars = 8, scene = "room", hue = 0.12, shots = { { "sofa" }, { "tube", bar = 5 } } }
show:section { "Rupture", bars = 16, scene = "burst", hue = 0.07, transition = "flash", beats = 1, shots = { { "impact" }, { "side", bar = 5 }, { "ball", bar = 9 }, { "close", bar = 13 } } }
show:section { "Fanions", bars = 16, scene = "fair", hue = 0.04, transition = "wipe", beats = 2, shots = { { "walk" }, { "between", bar = 9 } } }
show:section { "Hachage", bars = 16, scene = "chop", hue = 0.6, transition = "glitch", beats = 2, shots = { { "booth_wide" }, { "booth_face", bar = 5 }, { "booth_low", bar = 9 }, { "booth_face", bar = 13 } } }
show:section { "Double", bars = 16, scene = "both", hue = 0.5, transition = "flash", beats = 1, shots = { { "duel" }, { "duel_near", bar = 9 }, { "duel_end", bar = 13 } } }

show:group("The television", "The light in the room is the average color of the film.", { "reel", "television", "glow", "den" })
show:group("The break", "One picture shared by 3456 cubes; the kick throws them, the film goes on.", { "blast", "wall", "cinders", "arena" })
show:group("The flags", "Two films relay on four rows of flags, like the 2006 board.", { "film a", "film b", "flags 1", "flags 2", "flags 3", "flags 4" })
show:group("The chop", "Snare: the film runs backwards. The repeats are written on the Timeline.", { "scratch", "mask", "slices", "strobe", "tear" })
show:group("Then and now", "The same head and the same film: untouched on the left, relit on the right.", { "then head", "now head", "then screen", "now wall", "border" })
show:try("Choose another film in the reel: the light of the room follows its colors.", "reel", "glow")
show:try("Set the second layout of the wall to tunnel: the picture folds around the camera.", "wall", "blast")
show:try("Choose Matter/Clear Glass, then Matter/Chrome, for the new head.", "now head")

return show:document()
