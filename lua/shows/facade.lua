-- facade.lua — « Façade », mapping, 110 BPM, 56 mesures
--
-- Un bâtiment en volume sert de support. Chaque face reçoit son image, les arêtes s'allument, la
-- façade s'ouvre. Se regarde sur un seul écran ; se projette avec deux ou trois projecteurs.
--
--   mesures  1-8   Contours   la lumière cherche les arêtes
--            9-24  Briques    le mur se défait et se refait
--           25-40  Fenêtres   chaque fenêtre a son film
--           41-56  Ouverture  l'image déborde, le bâtiment devient lumière
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Façade", {
    music = "resources/pack/music/facade.ogg", bpm = 110,
    about = "A building as a screen: its edges light up, its wall crumbles and rebuilds, every window plays a film.",
    look = { exposure = 1.05, bloom = 0.55, bloom_radius = 0.75, grade = "nuit_froide", mood_amount = 0.35, vignette = 0.35, grain = 0.08, contrast = 1.12, saturation = 1.08 },
})

show:add("MusicNode", "music", { kick_fall = 0.2, snare_fall = 0.2 })
local K = 9.6                       -- demi-taille du bâtiment : 96 unités de large

--- Le bâtiment dans la rue, la nuit. `walls` : réglages du mur.
local function street(id, walls)
    local place = show:scene(id)
    place:add("EnvironmentNode", id .. " night", { surroundings = "city_river_night", strength = 0.16, ambient = { 0.004, 0.005, 0.009 }, floor = "Wet Asphalt", floor_height = -30, floor_size = 620, floor_mirror = 0.9 })
    place:add("FogNode", id .. " mist", { fog_type = "exp2", color = { 0.016, 0.02, 0.04 }, density = 0.0011, ground = 0.0016, ground_height = 9, dust = 1 })
    local settings = { mesh_file = "facade_walls.mesh", scale = { K, K, K } }
    for k, v in pairs(walls) do settings[k] = v end
    place:add("SceneObjectNode", id .. " wall", settings)
    return place
end

-- ── Contours ── Encadrements et corniches suivent la mélodie, un faisceau balaie la pierre.
local lines = street("lines", { material = "Matter/Polished Concrete" })
lines:add("SceneObjectNode", "stone frames", { mesh_file = "facade_frames.mesh", scale = { K, K, K }, material = "Matter/White Ceramic" })
-- Les arêtes sont dessinées perle après perle, puis une vague de lumière les parcourt.
lines:add("SwarmNode", "outline", { mesh = "bead.mesh", layout = "model", surface = "facade_frames.mesh", count = 5200, size = K * 10, copy_size = 0.62, position = { 0, 0, 1.4 }, order = "columns", moves = "size", sound = 0.7, wave = 1.3, wave_repeats = 1.5, wave_speed = 0.5,
    material = "Matter/Matte Black", color = { 0.3, 0.62, 1 }, second = { 1, 0.42, 0.62 }, gradient = "order", glow = 1.1, glow_moves = 4 })
show:curve("outline.appeared", { { 1, 0.08, "smooth" }, { 6, 1 } })
show:curve("outline.glow", { { 1, 1.6 }, { 6, 1.2, "smooth" }, { 9, 2.6 } })
lines:add("LightNode", "seeker", { light_type = "spot", position = { 0, 20, 130 }, direction = { -0.4, 0, -1 }, power = 10, diffuse = { 0.6, 0.8, 1 }, angle = 19, softness = 0.4, beam = 0.3, reach = 300, shadow = true })
show:curve("seeker.direction.x", { { 1, -0.42, "smooth" }, { 3, 0.4, "smooth" }, { 5, -0.3, "smooth" }, { 7, 0.3, "smooth" }, { 9, 0 } })
show:curve("seeker.direction.y", { { 1, -0.25, "smooth" }, { 4, 0.05, "smooth" }, { 7, -0.2 } })
lines:add("LightRigNode", "feet", { layout = "line", count = 9, position = { 0, -30, 26 }, size = 94, tilt = 160, angle = 14, reach = 130, power = 0, beam = 0.5, color = { 0.25, 0.55, 1 }, second = { 0.6, 0.35, 1 }, gradient = 1, chase = 0.8, chase_width = 0.35, speed = 0.5, spread = 1, lamp_size = 2 })
show:curve("feet.power", { { 3, 0, "smooth" }, { 6, 6 }, { 9, 8 } })
lines:add("ShotNode", "arrive", { kind = "travel", from = { -56, -18, 104 }, to = { 8, -8, 112 }, look = { 0, 2, 0 }, lens = 44, beats = 32, ease = "smooth" })

-- ── Briques ── Le mur est un essaim de briques ; la caisse claire le descelle.
local bricks = show:scene("bricks")
bricks:add("EnvironmentNode", "brick night", { surroundings = "city_river_night", strength = 0.2, ambient = { 0.004, 0.005, 0.009 }, floor = "Wet Asphalt", floor_height = -30, floor_size = 620, floor_mirror = 0.9 })
bricks:add("FogNode", "brick mist", { fog_type = "exp2", color = { 0.03, 0.018, 0.02 }, density = 0.0011, dust = 1.1 })
bricks:add("SceneObjectNode", "brick frames", { mesh_file = "facade_frames.mesh", scale = { K, K, K }, material = "Matter/White Ceramic" })
bricks:add("TheoraClipNode", "brick film", { filename = "resources/pack/video/lava.ogg", beats = 16 })
bricks:add("SwarmNode", "brickwork", { mesh = "brick.mesh", layout = "wall", count = 1800, columns = 50, size = 100, copy_size = 2.02, copy_height = 0.8, position = { 0, 0, 5 }, order = "random", moves = "lift", sound = 0.5,
    picture_place = "the swarm", screen = 0.35, material = "Matter/Polished Concrete", color = { 1, 0.86, 0.76 } })
show:link("brick film.material_ready", "brickwork.material_source")
show:drive("music.snare", "brickwork.burst", 16)
show:curve("brickwork.sound", { { 9, 0.15 }, { 13, 0.8 }, { 17, 1.2 }, { 21, 2.2 }, { 24.75, 3.5 } })
show:curve("brickwork.screen", { { 9, 0.12 }, { 16, 0.7 }, { 17, 1.6 }, { 25, 2.2 } })
show:curve("brickwork.appeared", { { 9, 0, "linear" }, { 11, 1 }, { 23, 1, "ease_in" }, { 25, 0 } })
bricks:add("LightNode", "side light", { light_type = "spot", position = { -110, 50, 90 }, direction = { 1, -0.5, -0.75 }, power = 9, diffuse = { 1, 0.66, 0.42 }, angle = 40, softness = 0.5, beam = 0.12, reach = 380, shadow = true })
bricks:add("LightNode", "side cold", { light_type = "point", position = { 90, 30, 60 }, power = 3, diffuse = { 0.35, 0.55, 1 }, reach = 260 })
bricks:add("ShotNode", "brick_front", { kind = "travel", from = { 0, -14, 104 }, to = { 0, -4, 122 }, look = { 0, 0, 0 }, lens = 46, beats = 16, punch_size = 0.03 })
bricks:add("ShotNode", "brick_side", { kind = "orbit", radius = 108, angle = -56, turn = 34, height = -6, height_end = 14, look = { 0, 0, 0 }, lens = 46, beats = 16, punch_size = 0.03 })
bricks:add("ShotNode", "brick_up", { kind = "travel", from = { 34, -26, 70 }, to = { -30, -24, 78 }, look = { 0, 12, 0 }, lens = 56, beats = 16, punch_size = 0.04 })
show:link("music.kick", "brick_front.punch", "brick_side.punch", "brick_up.punch")

-- ── Fenêtres ── Une vidéo par étage, une autre sur la pierre.
local windows = street("windows", { picture_place = "projected", picture_size = 104, screen = 0.16 })
windows:add("TheoraClipNode", "stone film", { filename = "resources/pack/video/clouds.ogg", beats = 32 })
show:link("stone film.material_ready", "windows wall.material_source")
windows:add("SceneObjectNode", "windows frames", { mesh_file = "facade_frames.mesh", scale = { K, K, K }, material = "Matter/White Ceramic" })
windows:add("TheoraClipNode", "window film", { filename = "resources/pack/video/tunnel.ogg", beats = 8 })
windows:add("SceneObjectNode", "panes", { mesh_file = "facade_windows.mesh", scale = { K, K, K }, picture_place = "model", screen = 1 })
show:link("window film.material_ready", "panes.material_source")
show:drive("music.kick", "panes.screen", 1.1, 0.7)
show:curve("windows wall.screen", { { 25, 0.05, "smooth" }, { 29, 0.4 }, { 33, 0.6 }, { 41, 1.1 } })
windows:add("LightRigNode", "roof", { layout = "line", count = 7, position = { 0, 34, 14 }, size = 90, tilt = 172, fan = 26, angle = 7, reach = 420, power = 6, beam = 0.9, sweep = 24, speed = 0.25, spread = 0.7, color = { 0.4, 0.7, 1 }, second = { 1, 0.45, 0.6 }, gradient = 1, lamp_size = 2 })
windows:add("ShotNode", "win_wide", { kind = "travel", from = { 60, -18, 122 }, to = { 8, -10, 112 }, look = { 0, 4, 0 }, lens = 44, beats = 16, ease = "smooth", punch_size = 0.03 })
windows:add("ShotNode", "win_climb", { kind = "travel", from = { -26, -22, 74 }, to = { -10, 18, 78 }, look = { 6, 8, 0 }, lens = 50, beats = 16, punch_size = 0.03 })
windows:add("ShotNode", "win_side", { kind = "orbit", radius = 104, angle = 52, turn = -40, height = -10, height_end = 10, look = { 0, 2, 0 }, lens = 46, beats = 16, punch_size = 0.03 })
show:link("music.kick", "win_wide.punch", "win_climb.punch", "win_side.punch")

-- ── Ouverture ── Tout le bâtiment est une image ; il se déplie en milliers de carreaux et se referme.
local open = show:scene("open")
open:add("EnvironmentNode", "open night", { surroundings = "city_river_night", strength = 0.1, ambient = { 0.004, 0.005, 0.009 }, floor = "Black Mirror", floor_height = -30, floor_size = 620, floor_mirror = 1 })
open:add("FogNode", "open mist", { fog_type = "exp2", color = { 0.02, 0.02, 0.045 }, density = 0.001, dust = 1.2 })
open:add("TheoraClipNode", "open film", { filename = "resources/pack/video/kaleido.ogg", beats = 16 })
open:add("SwarmNode", "skin", { mesh = "cube.mesh", layout = "model", surface = "facade.mesh", second_layout = "sphere", count = 12000, size = 104, copy_size = 1.15, order = "centre", moves = "size", sound = 0.6, picture_place = "the swarm", screen = 1.8, material = "Matter/Matte Black" })
show:link("open film.material_ready", "skin.material_source")
show:curve("skin.passage", { { 44, 0, "smooth" }, { 46, 1 }, { 48, 1, "smooth" }, { 49.5, 0 }, { 54.5, 0, "ease_in" }, { 57, 1 } })
show:drive("music.kick", "skin.burst", 12)
show:curve("skin.spin", { { 44, 0, "smooth" }, { 49.5, 2 } })
open:add("GpuParticleNode", "confetti", { count = 120000, birth = "box", birth_size = 130, life = 5, speed = 5, flow = 12, flow_size = 40, gravity = 5, grain = 0.22, trail = 0.02, look = "light", color = { 0.45, 0.7, 1 }, second = { 1, 0.45, 0.7 }, color_by = "chance", glow = 1.2, opacity = 0.45 })
open:add("LightRigNode", "sky rig", { layout = "circle", count = 12, position = { 0, -28, 0 }, size = 210, tilt = 168, angle = 8, reach = 420, power = 7, beam = 0.8, sweep = 26, speed = 0.25, spread = 1, color = { 0.35, 0.6, 1 }, second = { 1, 0.4, 0.7 }, gradient = 1, lamp_size = 0 })
open:add("ShotNode", "open_front", { kind = "travel", from = { 0, 0, 118 }, to = { 0, 6, 178 }, look = { 0, 4, 0 }, lens = 46, beats = 16, punch_size = 0.05 })
open:add("ShotNode", "open_turn", { kind = "orbit", radius = 160, angle = -40, turn = 90, height = -10, height_end = 36, look = { 0, 4, 0 }, lens = 48, beats = 16, punch_size = 0.05 })
open:add("ShotNode", "open_last", { kind = "travel", from = { 0, -20, 130 }, to = { 0, 20, 220 }, look = { 0, 6, 0 }, lens = 46, beats = 16, ease = "smooth", punch_size = 0.04 })
show:link("music.kick", "open_front.punch", "open_turn.punch", "open_last.punch")

show:section { "Contours", bars = 8, scene = "lines", hue = 0.6, shots = { { "arrive" } } }
show:section { "Briques", bars = 16, scene = "bricks", hue = 0.05, transition = "crossfade", beats = 2, shots = { { "brick_front" }, { "brick_side", bar = 5 }, { "brick_up", bar = 9 }, { "brick_front", bar = 13 } } }
show:section { "Fenêtres", bars = 16, scene = "windows", hue = 0.55, transition = "flash", beats = 1, shots = { { "win_wide" }, { "win_climb", bar = 5 }, { "win_side", bar = 9 }, { "win_wide", bar = 13 } } }
show:section { "Ouverture", bars = 16, scene = "open", hue = 0.85, transition = "flash", beats = 1, shots = { { "open_front" }, { "open_turn", bar = 5 }, { "open_front", bar = 9 }, { "open_last", bar = 13 } } }

show:group("Outlines", "5200 beads sit on the frames of the building. Appeared draws them one after the other.", { "outline", "stone frames", "lines wall", "seeker", "feet" })
show:group("Bricks", "The wall is a swarm of 1800 bricks; the snare loosens it.", { "brick film", "brickwork", "brick frames", "side light" })
show:group("Windows", "One film for the stone, one for the panes. Link others.", { "stone film", "windows wall", "window film", "panes", "roof" })
show:group("The opening", "The building unfolds. To project it, open the Outputs panel and link each output to its projector.", { "open film", "skin", "confetti", "sky rig" })
show:try("Change the mesh of the outline to crystal.mesh and its copy size to 3: the building is drawn with crystals.", "outline")
show:try("Choose another file for the brick film: the whole wall wears it, brick by brick.", "brick film", "brickwork")
show:try("Set the second layout of the skin to helix or ring: the building unfolds into something else.", "skin")

return show:document()
