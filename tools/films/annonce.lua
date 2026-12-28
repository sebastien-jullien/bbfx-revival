-- annonce.lua — les plans de la bande-annonce : un projet par plan
--
-- Chaque scène livrée est jouée seule sur la version longue d'« Ignition », aux mesures où la bande-annonce la montre :
-- elle réagit donc à la musique qu'on y entend. Les huit commandes et la caméra sont tenues par une main imaginaire, sur
-- la Timeline. `annonce.py` lance ce fichier dans le Studio, puis exporte chaque projet :
--   BBFX_FILMS_DIR=<dossier> BBFX_FILMS_MUSIC=<morceau.ogg> bbfx-studio.exe tools/films/annonce.lua
--
-- Auteur : Sébastien Jullien

local Show = require("show")
local FOLDER = os.getenv("BBFX_FILMS_DIR") or error("BBFX_FILMS_DIR: the folder of the projects")
local MUSIC, BPM = os.getenv("BBFX_FILMS_MUSIC") or error("BBFX_FILMS_MUSIC: the long version of Ignition"), 128
local LOOK = { exposure = 1.1, bloom = 0.5, bloom_radius = 0.72, grade = "neutre", vignette = 0.35, grain = 0.1, occlusion = 0.7, contrast = 1.08 }
local WARM = 2      -- mesures jouées avant le plan : à la coupe, tout bouge déjà

-- Un plan : { nom, première mesure, mesures, commandes, caméra }. Une commande est une valeur, { au début du plan, à la
-- fin } ou { each = { une par mesure } }. La caméra, choisie parmi douze essayées pour chaque scène, tourne (`radius`, `height`, `angle`, `turn`) ou
-- traverse (`from`, `to`). Couleur : 0, 1/3, 2/3 et 1 sont les quatre palettes de la scène. `warm` : un élan plus long,
-- pour des grains qui vivent longtemps. Deux plans d'une même scène se distinguent par ce qui suit le tiret dans leur nom.
local USUAL = { energy = 1, speed = 0.7, density = 0.9, color = 0, light = 0.9, deform = 0.6, surprise = 0.9, camera = 0.5 }
local SECOND, THIRD, FOURTH = 1 / 3, 2 / 3, 1
local SCENES = {
    { "steel_ocean", 21, 2, {}, { radius = { 112, 76 }, height = { 82, 66 }, angle = -15, turn = 30 } },
    { "black_sun", 23, 2, { color = SECOND, deform = 0.8 }, { radius = { 142, 84 }, height = { 40, 8 }, angle = 76, turn = 32 } },
    { "clockwork", 25, 2, { color = SECOND }, { radius = { 165, 104 }, height = { 24, 0 }, angle = -10, turn = 28 } },
    { "wormhole", 27, 2, { speed = 1 }, { from = { 10, 6, 34 }, to = { -12, -8, -14 } } },
    { "crystal_cave", 29, 2, { color = FOURTH }, { from = { 18, 6, 125 }, to = { -16, 0, -20 }, roll = 30 } },
    { "fractal_garden", 31, 2, { color = THIRD }, { radius = { 104, 60 }, height = { 14, 14 }, angle = 74, turn = 32 } },
    { "television_wall", 33, 2, {}, { radius = { 142, 98 }, height = { 6, -10 }, angle = -28, turn = 36 } },
    { "video_temple", 35, 2, { color = FOURTH }, { radius = { 120, 76 }, height = { 12, 8 }, angle = -22, turn = 28 } },
    { "windy_flags", 37, 2, { color = SECOND }, { radius = { 122, 76 }, height = { 18, 26 }, angle = -28, turn = 32 } },
    { "night_city", 39, 2, { color = THIRD, surprise = 0.4 }, { radius = { 118, 118 }, height = { 105, 105 }, angle = 74, turn = 32 } },
    { "fire_bull", 41, 2, { deform = 0.25, light = 0.6 }, { radius = { 108, 72 }, height = { -2, -12 }, angle = -98, turn = 36 } },
    { "liquid_chrome", 43, 2, { deform = 0.9 }, { radius = { 152, 110 }, height = { 36, 6 }, angle = -14, turn = 32 } },
    { "laser_nave", 45, 2, { density = 1, color = SECOND }, { radius = { 150, 98 }, height = { 12, 17 }, angle = -10, turn = 16 } },
    { "galaxy_moon", 47, 2, { density = 1, light = 1, speed = 0.3, deform = 0.3, surprise = 0 }, { radius = { 246, 178 }, height = { 40, 10 }, angle = 2, turn = 16 }, warm = 8 },
    { "marble_hall", 49, 4, { energy = 0.6, deform = 0.2, color = SECOND }, { radius = { 122, 80 }, height = { 0, 16 }, angle = -44, turn = 40 } },
    { "glass_knot", 53, 2, { energy = 0.6, color = SECOND }, { radius = { 124, 98 }, height = { 14, -4 }, angle = 78, turn = 14 } },
    { "aurora_field", 55, 2, { energy = 0.7, density = 0.8, color = FOURTH }, { radius = { 165, 130 }, height = { 40, 22 }, angle = 18, turn = 24 } },
    { "deep_shoal", 57, 4, { color = { each = { 0, THIRD, FOURTH, SECOND } }, speed = { 0.4, 1 } }, { radius = { 128, 50 }, height = { 46, 6 }, angle = -24, turn = 110 } },
    { "gold_rain", 61, 2, { deform = 0.15, density = 0.6 }, { radius = { 116, 76 }, height = { 0, -4 }, angle = -108, turn = 38 } },
    { "mandala_machine", 63, 2, { color = THIRD }, { radius = { 110, 96 }, height = { 10, 10 }, angle = -12, turn = 24 } },
}

--- Un réglage tenu, mené d'une valeur à l'autre pendant le plan, ou changé à chaque mesure.
local function hold(show, place, value, bar, bars)
    if type(value) == "table" and value.each then
        local points = { { 1, value.each[1], "step" } }
        for i = 2, #value.each do table.insert(points, { bar + i - 1, value.each[i], "step" }) end
        return show:curve(place, points)
    end
    if type(value) == "number" then value = { value, value } end
    show:curve(place, { { 1, value[1] }, { bar, value[1] }, { bar + bars, value[2] } })
end

--- La caméra de la scène suit le plan ; la commande « Camera » ne la conduit plus, mais elle garde ses à-coups.
local function film(show, place, view, bar, bars, warm)
    local free, kept = { radius = true, height = true, height_end = true, lens = true }, {}
    for _, link in ipairs(show.links) do
        if not (link.to_node == place and free[link.to_port]) then table.insert(kept, link) end
    end
    show.links = kept
    -- Elle part avec l'élan et finit une mesure après le plan, à la même allure : le plan n'en montre que le milieu.
    local all = warm + bars + 1
    local function at(from, to, k) return from + (to - from) * k / bars end
    for _, node in ipairs(show.nodes) do
        if node.id == place then
            local settings = {}
            for key, value in pairs(node.settings) do settings[key] = value end
            settings.beats, settings.ease, settings.after = all * 4, "even", "stay"
            if view.from then
                settings.kind, settings.roll, settings.from, settings.to = "travel", view.roll or 0, {}, {}
                for i = 1, 3 do
                    settings.from[i] = at(view.from[i], view.to[i], -warm)
                    settings.to[i] = at(view.from[i], view.to[i], bars + 1)
                end
            else
                settings.kind, settings.angle, settings.turn = "orbit", view.angle - view.turn * warm / bars, view.turn * all / bars
            end
            node.settings = settings
        end
    end
    if view.radius then
        hold(show, place .. ".radius", view.radius, bar, bars)
        hold(show, place .. ".height", view.height, bar, bars)
        hold(show, place .. ".height_end", view.height, bar, bars)
    end
end

local function scene(line)
    local id, bar, bars, hand, view = table.unpack(line)
    local name, warm = id:match("^[%l_]+"), line.warm or WARM
    local show = Show.new(name, { music = MUSIC, bpm = BPM, look = LOOK, about = "A shot of the trailer" })
    show:add("MusicNode", "music", {})
    local stage = show:include(name)
    for knob, value in pairs(USUAL) do hold(show, name .. "/controls." .. knob, hand[knob] or value, bar, bars) end
    film(show, name .. "/camera", view, bar, bars, warm)
    show:section { "before", bars = bar - warm - 1, scene = stage }
    show:section { name, bars = warm + bars + 1, scene = stage, shots = { { name .. "/camera" } } }
    return show, bar, bars, warm
end

--- Ajoute un nœud à une scène reprise de la bibliothèque.
local function add_to(show, stage, kind, id, settings)
    show:add(kind, id, settings)
    show.nodes[#show.nodes].scene, show.known[id] = stage, stage
end

-- ── Il y en a pour tous les goûts ── Seize effets seuls en scène, deux temps chacun : { nom, commandes, caméra }. `angle` : celui du
-- milieu du plan.
local EFFECTS = {
    { "sliced_head", { shift = 0, slices = 0.3 }, { radius = 88, angle = -50, turn = 60 } },
    { "double_helix", {}, { radius = 96, angle = 20, turn = 60, roll = 24 } },
    { "sea_urchin", {}, { radius = 92, angle = 0, turn = 50 } },
    { "laser_fan", {}, { radius = 120, angle = 10, turn = 40, height = 14 } },
    { "two_faces", {}, { radius = 98, angle = -30, turn = 50 } },
    { "crystal_storm", {}, { radius = 110, angle = 0, turn = 70 } },
    { "video_sphere", {}, { radius = 92, angle = 30, turn = -60 } },
    { "spiral_galaxy", {}, { radius = 110, angle = 0, turn = 60, height = 60 } },
    { "breathing_coral", {}, { radius = 110, angle = 0, turn = 60 } },
    { "neon_corridor", {}, { radius = 70, angle = 0, turn = 0, height = 0 } },
    { "golden_maze", {}, { radius = 92, angle = 0, turn = 70 } },
    { "concert_rig", {}, { radius = 170, angle = 20, turn = -40, height = -10 } },
    { "light_ribbons", {}, { radius = 110, angle = 0, turn = 60 } },
    { "mercury_drops", {}, { radius = 92, angle = -40, turn = 60 } },
    { "hologram", {}, { radius = 96, angle = -30, turn = 60 } },
    { "silk_knot", {}, { radius = 60, angle = -24, turn = 60 } },
}
local EFFECTS_BAR = 81

local function effect(line, rank)
    local id, hand, view = table.unpack(line)
    local bar, from = EFFECTS_BAR + (rank - 1) // 2, (rank - 1) % 2 * 2      -- sa mesure, et le temps de cette mesure où il se montre
    local show = Show.new(id, { music = MUSIC, bpm = BPM, look = LOOK, about = "An effect of the trailer" })
    show:add("MusicNode", "music", { kick_fall = 0.2 })
    local set = show:scene("set")
    set:add("EnvironmentNode", "studio", { surroundings = "studio_rim", strength = 0.6, ambient = { 0.01, 0.01, 0.014 }, floor = "Black Mirror", floor_height = -50, floor_size = 700, floor_mirror = 0.9 })
    set:add("LightNode", "key", { light_type = "spot", position = { -90, 130, 150 }, direction = { 0.6, -0.86, -1 }, power = 12, diffuse = { 1, 0.94, 0.86 }, angle = 40, softness = 0.6, beam = 0.04, reach = 520 })
    set:add("LightNode", "back", { light_type = "point", position = { 110, 60, -90 }, power = 7, diffuse = { 0.4, 0.6, 1 }, reach = 420 })
    show:include(id, set)
    for knob, value in pairs(hand) do show:curve(id .. "/controls." .. knob, { { 1, value } }) end
    set:add("ShotNode", "view", { kind = "orbit", radius = view.radius, angle = view.angle - view.turn * (1 + (from + 1) / 4), turn = view.turn, height = view.height or 6, height_end = view.height or 6, roll = view.roll or 0, lens = 44, beats = 4, after = "go on", punch_size = 0.12 })
    show:link("music.kick", "view.punch")
    show:section { "before", bars = bar - 2, scene = "set" }
    show:section { id, bars = 4, scene = "set", shots = { { "view" } } }
    return show, bar, 1, 1
end

-- ── Libre et gratuit ── La ville, sous un autre regard et une autre image tous les deux temps, comme sous les doigts.
local TRIGGER_BAR, LOOK_BARS = 89, 1 / 2
local FROM_ABOVE, CORNER, OTHER_CORNER, STREET, AROUND = 1, 2, 3, 4, 5
local TRIGGERS = {      -- { regard, palette, effet, réglages }
    { FROM_ABOVE, 0 }, { CORNER, 0 }, { STREET, THIRD, "Comic", { levels = 5, dot_size = 9, paper = 0.1 } }, { CORNER, THIRD, "Pixelate", { pixel_size = 32 } },
    { FROM_ABOVE, SECOND, "EdgeDetect" }, { AROUND, SECOND, "Posterize", { levels = 3 } }, { FROM_ABOVE, FOURTH, "Kaleidoscope", { segments = 8 } }, { OTHER_CORNER, SECOND },
    { STREET, SECOND, "OilPaint", { radius = 8 } }, { AROUND, FOURTH, "Glass", { distortion = 9 } }, { OTHER_CORNER, THIRD, "GridWarp", { bulge = 0.8, twist = 0.4 } }, { FROM_ABOVE, 0, "FeedbackZoom", { zoom = 2.4 } },
    { STREET, 0, "VHS", { tracking = 3, color_bleed = 3 } }, { CORNER, FOURTH, "RadialBlur", { intensity = 45 } }, { FROM_ABOVE, THIRD, "Invert" }, { AROUND, 0, "Glitch", { intensity = 0.9, block_size = 90 } },
}

local function trigger()
    local show = Show.new("Trigger", { music = MUSIC, bpm = BPM, look = LOOK, about = "The city of the trailer, another picture every two beats" })
    show:add("MusicNode", "music", {})
    local stage = show:include("night_city")
    for knob, value in pairs({ energy = 1, speed = 0.7, density = 0.9, light = 0.9, deform = 0.7, surprise = 0.4 }) do show:curve("night_city/controls." .. knob, { { 1, value } }) end
    show:curve("night_city/smog.density", { { 1, 0.00012 } })
    show:curve("night_city/smog.ground", { { 1, 0.0008 } })
    local shots, colors = {}, { { 1, 0, "step" } }
    for i, line in ipairs(TRIGGERS) do
        local look, color, kind, settings = table.unpack(line)
        local bar, id = TRIGGER_BAR + (i - 1) * LOOK_BARS, "look " .. i
        local side = i % 2 == 0 and 1 or -1
        local view = ({
            { kind = "top", radius = { 800, 700 }, angle = i * 20, turn = 34 * side, lens = 44 },
            { kind = "travel", from = { 2060, 1780, 2180 }, to = { 2290, 1780, 1950 }, look = { 0, 30, 0 }, lens = 10.4, lens_end = 9.2 },
            { kind = "travel", from = { -2140, 1300, 2260 }, to = { -2370, 1300, 2030 }, look = { 0, 30, 0 }, lens = 10.4, lens_end = 9.2 },
            { kind = "travel", from = { 0, 14, 236 }, to = { 0, 20, 204 }, look = { 0, 60, -200 }, lens = 62 },
            { kind = "orbit", radius = 330, angle = i * 70, turn = 42 * side, height = 180, height_end = 150, look = { 0, 40, 0 }, lens = 50 },
        })[look]
        view.beats, view.ease, view.after, view.avoid = 4 * LOOK_BARS, "even", "stay", false
        local far, near = view.radius, nil
        if type(far) == "table" then far, near = table.unpack(far) end      -- la vue de haut descend vers les toits
        view.radius = far
        add_to(show, stage, "ShotNode", id, view)
        if near then show:curve(id .. ".radius", { { 1, far }, { bar, far }, { bar + LOOK_BARS, near } }) end
        table.insert(shots, { id, bar = 1 + (i - 1) * LOOK_BARS })
        table.insert(colors, { bar, color, "step" })
        if kind then
            local effect_id = "image " .. i
            local all = { compositor = kind }
            for key, value in pairs(settings or {}) do all[key] = value end
            add_to(show, stage, "PostProcessNode", effect_id, all)
            show:curve(effect_id .. ".enabled", { { 1, 0, "step" }, { bar, 1, "step" }, { bar + LOOK_BARS, 0, "step" } })
        end
    end
    show:curve("night_city/controls.color", colors)
    show:section { "before", bars = TRIGGER_BAR - 1, scene = stage }
    show:section { "trigger", bars = #TRIGGERS * LOOK_BARS, scene = stage, shots = shots }
    return show, TRIGGER_BAR, #TRIGGERS * LOOK_BARS, WARM
end

-- ── Fais-toi plaisir ── Le buste en caractères verts ; puis il éclate et tout se fige : plus rien ne bouge que la caméra. Elle en
-- fait le tour, puis passe d'un regard à l'autre, de plus en plus vite, et revient au premier : c'est un écran du mur.
-- Rien n'est arrêté pour autant : chaque réglage est simplement tenu, et rien dans cette scène n'écoute la musique.
local CODE_BAR, STILL_BAR, PARADE_BAR, WALL_BAR, NAME_BAR = 97, 101, 103, 113, 127
local HERO = { radius = 124, height = 8, lens = 40, angle = -16 } -- la caméra de l'arrêt : le premier écran du mur la reprend
local ROUND = 4                                                   -- mesures d'un tour complet, pour les écrans
local SHOWN = 0.6                                                 -- un écran montre cette part, au milieu, de l'image filmée pour lui

-- Les six regards des écrans, chacun filmé sur un tour complet, dans une image carrée. Le premier y voit plus large : son milieu
-- est exactement ce que montre la caméra de l'arrêt.
local LOOKS = {
    { "eyes", radius = HERO.radius, height = HERO.height, lens = math.deg(2 * math.atan(math.tan(math.rad(HERO.lens / 2)) * 16 / 9)) },
    { "near", radius = 78, height = 16, look = { 0, 9, 0 }, lens = 52 },
    { "letters", radius = 92, height = -3, look = { 0, 11, 0 }, lens = 52, code = true },
    { "below", radius = 92, height = -40, look = { 0, 6, 0 }, lens = 62 },
    { "above", radius = 88, height = 58, look = { 0, 12, 0 }, lens = 50 },
    { "face", radius = 58, height = 4, look = { 0, 20, 0 }, lens = 48 },
}
local EYES, NEAR, LETTERS, BELOW, ABOVE, FACE = 1, 2, 3, 4, 5, 6

--- Le défilé : { regard, angle, temps où il commence, durée }, de quatre temps à un huitième (`parade_cuts`, dans tools/music). Les vues
--- lentes montrent le visage ; les rapides font tourner la statue sur elle-même, et la dernière finit là où la première attend.
local PARADE = {}
do
    local slow = {      -- { durée, puis les vues : regard, angle }
        { 4, { NEAR, -62 }, { ABOVE, 4 } },
        { 2, { LETTERS, 38 }, { FACE, -44 }, { BELOW, -20 }, { EYES, 52 } },
        { 1, { NEAR, 16 }, { LETTERS, -58 }, { ABOVE, -46 }, { FACE, 12 }, { BELOW, 46 }, { LETTERS, -12 }, { NEAR, -84 }, { ABOVE, 50 } },
    }
    local fast = {      -- { durée, degrés jusqu'à la vue suivante, regards }
        { 1 / 2, 50, { FACE, EYES, NEAR, BELOW, LETTERS, ABOVE, FACE, NEAR, EYES, BELOW, LETTERS, ABOVE } },
        { 1 / 4, 32, { NEAR, NEAR, NEAR, NEAR, BELOW, BELOW, BELOW, BELOW, FACE, FACE, FACE, FACE, ABOVE, ABOVE, ABOVE, ABOVE } },
        { 1 / 8, 34, {} },
    }
    for i = 1, 32 do fast[3][3][i] = ({ NEAR, FACE, NEAR, EYES })[(i - 1) // 8 + 1] end
    local beat, angle = 0, 0
    for _, step in ipairs(slow) do
        for i = 2, #step do
            table.insert(PARADE, { step[i][1], step[i][2], beat, step[1] })
            beat = beat + step[1]
        end
    end
    local first = #PARADE + 1
    for _, step in ipairs(fast) do
        for _, kind in ipairs(step[3]) do
            table.insert(PARADE, { kind, angle, beat, step[1] })
            beat, angle = beat + step[1], angle + step[2]
        end
    end
    for i = first, #PARADE do PARADE[i][2] = (PARADE[i][2] - angle + HERO.angle - 45) % 360 end
end

--- `angles` : la même scène, figée d'un bout à l'autre, et un tour de caméra par regard, pour les écrans du mur.
local function matrix(angles)
    local show = Show.new("Matrix", { music = MUSIC, bpm = BPM, look = { exposure = 1.15, bloom = 0.5, bloom_radius = 0.7, grade = "neutre", vignette = angles and 0 or 0.4, grain = 0.1, occlusion = 0.6, contrast = 1.1 }, about = "The frozen moment of the trailer" })
    local core = show:scene("core")
    local hit, rest = STILL_BAR - 1 / 32, STILL_BAR + 3 / 8       -- un rien avant l'arrêt : au premier temps, les éclats sont déjà en l'air
    local function change(place, before, after, way)
        if angles then return show:curve(place, { { 1, after } }) end
        show:curve(place, way == "step" and { { 1, before, "step" }, { hit, after, "step" } } or { { 1, before }, { hit, before, "ease_out" }, { rest, after } })
    end
    core:add("EnvironmentNode", "void", { surroundings = "studio_rim", strength = 0.7, ambient = { 0.004, 0.012, 0.007 }, floor = "Black Mirror", floor_height = -46, floor_size = 900, floor_mirror = 0.9 })
    core:add("FogNode", "haze", { fog_type = "exp2", color = { 0.01, 0.05, 0.028 }, density = 0.0016, dust = 0 })
    core:add("SceneObjectNode", "bust", { mesh_file = "marble_bust.mesh", scale = { 8, 8, 8 } })
    core:add("DeformNode", "shatter", { kind = "shatter", detail = 9, speed = 0, hits = 0, sound = 0 })
    show:link("bust.entity", "shatter.entity")
    change("shatter.amount", 0, 0.1)
    -- Les éclats de marbre et les gouttes restent en l'air ; la pluie de caractères, elle, s'arrête avec le code.
    core:add("SwarmNode", "chips", { mesh = "brick.mesh", layout = "model", surface = "marble_bust.mesh", count = 1500, size = 80, copy_size = 1.7, variety = 1, moves = "size", order = "random", material = "Matter/White Ceramic", spin_offset = 4 })
    change("chips.burst", 0, 50)
    change("chips.appeared", 0, 1, "step")
    core:add("SwarmNode", "drops", { mesh = "bead.mesh", layout = "cloud", count = 1800, size = 420, copy_size = 0.9, variety = 1, moves = "size", order = "random", material = "Matter/White Ceramic", color = { 0.55, 1, 0.7 }, glow = 2.4 })
    change("drops.appeared", 0, 1, "step")
    core:add("SwarmNode", "rain", { mesh = "cube.mesh", layout = "cloud", count = 5200, size = 420, copy_size = 0.34, copy_height = 9, variety = 0.6, moves = "size", order = "random", material = "Matter/Neon Green", color = { 0.2, 1, 0.45 }, second = { 0.75, 1, 0.85 }, gradient = "order", glow = 2 })
    change("rain.appeared", 1, 0, "step")
    if not angles then show:curve("rain.position.y", { { 1, 150 }, { CODE_BAR - 1, 150 }, { hit, -150 } }) end
    core:add("LightNode", "green key", { light_type = "spot", position = { -80, 110, 120 }, direction = { 0.66, -0.86, -1 }, diffuse = { 0.3, 1, 0.5 }, angle = 40, softness = 0.6, beam = 0.03, reach = 480 })
    core:add("LightNode", "green back", { light_type = "point", position = { 110, 60, -120 }, power = 5, diffuse = { 0.2, 1, 0.45 }, reach = 420 })
    core:add("LightNode", "white key", { light_type = "spot", position = { -80, 110, 120 }, direction = { 0.66, -0.86, -1 }, diffuse = { 0.92, 1, 0.94 }, angle = 40, softness = 0.6, beam = 0.03, reach = 480 })
    change("green key.power", 16, 2, "step")
    change("white key.power", 0, 7.5, "step")
    core:add("PostProcessNode", "code", { compositor = "ASCII", brightness = 1.6, char_size = 20 })
    local function look(id, settings)
        settings.kind, settings.avoid, settings.look = "orbit", false, settings.look or { 0, 0, 0 }
        settings.height_end, settings.beats, settings.ease = settings.height_end or settings.height, settings.beats or 4, settings.ease or "even"
        core:add("ShotNode", id, settings)
    end
    if angles then
        local rounds, coded = {}, { { 1, 0, "step" } }
        for i, line in ipairs(LOOKS) do
            local bar = 1 + (i - 1) * ROUND
            look(line[1], { radius = line.radius, height = line.height, look = line.look, lens = line.lens, angle = HERO.angle, turn = 360, beats = ROUND * 4, after = "go on" })
            table.insert(rounds, { line[1], bar = bar })
            table.insert(coded, { bar, line.code and 1 or 0, "step" })
        end
        show:curve("code.enabled", coded)
        show:section { "angles", bars = #LOOKS * ROUND, scene = "core", shots = rounds }
        return show
    end
    -- Des caractères de plus en plus fins, un cran tous les deux temps ; puis des chiffres quand un regard du défilé en veut.
    local sizes, coded, shots = { { 1, 34, "step" } }, { { 1, 1, "step" }, { STILL_BAR, 0, "step" } }, {}
    for i, size in ipairs({ 34, 30, 26, 22, 18, 15, 12, 10 }) do table.insert(sizes, { CODE_BAR + (i - 1) / 2, size, "step" }) end
    table.insert(sizes, { STILL_BAR, 24, "step" })
    look("front", { radius = 78, angle = -22, turn = 26, height = 6, height_end = 10, look = { 0, 10, 0 }, lens = 40 })
    look("side", { radius = 98, angle = 84, turn = -34, height = 4, lens = 42 })
    look("under", { radius = 84, angle = -60, turn = 34, height = -30, height_end = -36, look = { 0, 8, 0 }, lens = 48 })
    look("whole", { radius = 120, angle = 14, turn = -30, height = 12, height_end = 8, lens = 40 })
    show:curve("whole.radius", { { 1, 118 }, { STILL_BAR - 1, 118 }, { STILL_BAR, 136 } })
    look("around", { radius = HERO.radius, angle = HERO.angle, turn = 360, height = HERO.height, lens = HERO.lens, beats = 8, ease = "smooth" })
    local first = 1 + (PARADE_BAR - STILL_BAR)
    for i, view in ipairs(PARADE) do
        local line, angle, beat, held = LOOKS[view[1]], view[2], view[3], view[4]
        local bar, id = PARADE_BAR + beat / 4, "view " .. i
        look(id, { radius = line.radius, height = line.height, look = line.look, lens = math.deg(2 * math.atan(SHOWN * math.tan(math.rad(line.lens / 2)))), angle = angle, turn = 12, beats = 1, after = "go on" })
        table.insert(shots, { id, bar = first + beat / 4 })
        if line.code then
            table.insert(coded, { bar, 1, "step" })
            table.insert(coded, { bar + held / 4, 0, "step" })
        end
    end
    look("again", { radius = HERO.radius, angle = HERO.angle - 45, turn = 45, height = HERO.height, lens = HERO.lens, beats = 2, after = "go on" })
    table.insert(shots, 1, { "around" })
    table.insert(shots, { "again", bar = first + 38 / 4 })
    show:curve("code.enabled", coded)
    show:curve("code.char_size", sizes)
    show:section { "before", bars = CODE_BAR - 1, scene = "core" }
    show:section { "code", bars = 4, scene = "core", shots = { { "front" }, { "side", bar = 2 }, { "under", bar = 3 }, { "whole", bar = 4 } } }
    show:section { "still", bars = WALL_BAR - STILL_BAR + 1, scene = "core", shots = shots }
    return show
end

--- Le mur : la caméra recule, l'arrêt n'était qu'un écran parmi cent trente-cinq. Elle le survole, s'en approche, s'en éloigne ; puis
--- la vague le traverse et il éclate. `ecrans.py` a fait les deux vidéos : tous les angles sur une seule image, un par écran, et
--- celui du milieu en grand.
local COLUMNS, ROWS, PITCH = 15, 9, 16
local function wall()
    local show = Show.new("Wall", { music = MUSIC, bpm = BPM, look = { exposure = 1.1, bloom = 0.4, bloom_radius = 0.7, grade = "neutre", vignette = 0.45, grain = 0.12, occlusion = 0.4, contrast = 1.08 }, about = "The wall of screens of the trailer" })
    show:add("MusicNode", "music", { kick_fall = 0.35 })
    local room = show:scene("room")
    local size = PITCH * 0.95
    local green = { 0.78, 1, 0.84 }
    local function at(beat) return WALL_BAR + beat / 4 end
    local WAVE, BLAST, OVER = at(40), at(50), NAME_BAR
    room:add("EnvironmentNode", "dark", { surroundings = "studio_rim", strength = 0.3, ambient = { 0.004, 0.01, 0.006 } })
    room:add("TheoraClipNode", "angles", { filename = FOLDER .. "/angles.ogg", loop = true })
    room:add("TheoraClipNode", "first", { filename = FOLDER .. "/first.ogg", loop = true })
    room:add("SwarmNode", "screens", { mesh = "curved_screen.mesh", layout = "wall", copy_turn = { -90, 0, 0 }, count = COLUMNS * ROWS, columns = COLUMNS, size = PITCH * (COLUMNS - 1), copy_size = size, copy_height = size, picture_place = "the swarm", material = "Matter/Matte Black", color = green, second = green, order = "centre", moves = "lift", wave_repeats = 1.5, wave_speed = 0.5, screen = 1 })
    show:link("angles.material_ready", "screens.material_source")
    show:drive("music.kick", "screens.screen", 0.45, 0.75)
    -- L'écran du milieu a sa propre vidéo, nette de tout près ; de loin, celui du mur prend sa place.
    room:add("SceneObjectNode", "middle", { mesh_file = "curved_screen.mesh", position = { 0, 0, 0.12 }, scale = { size / 10, size / 6.94, size / 10 }, picture_part = 2, screen = 1 })
    show:link("first.material_ready", "middle.material_source")
    show:curve("middle.visible", { { 1, 1, "step" }, { at(8), 0, "step" } })
    -- Un relief léger pendant le survol. Puis la vague part du milieu et grandit, et le mur éclate : elle retombe aussitôt, sinon un
    -- écran qu'elle pousse vers la caméra cache l'explosion.
    show:curve("screens.wave", { { 1, 0 }, { at(8), 0, "smooth" }, { at(14), 1.2 }, { WAVE, 1.2, "ease_in" }, { BLAST, 10, "ease_out" }, { BLAST + 1 / 8, 0.5 }, { OVER, 0.5 } })
    show:curve("screens.burst", { { 1, 0 }, { BLAST, 0, "ease_out" }, { OVER, 230 } })
    show:curve("screens.spin_offset", { { 1, 0 }, { BLAST, 0, "ease_out" }, { OVER, 1.6 } })
    room:add("PostProcessNode", "ripple", { compositor = "HeatDistort", amplitude = 0, frequency = 7, speed = 2 })
    show:curve("ripple.enabled", { { 1, 0, "step" }, { WAVE, 1, "step" } })
    show:curve("ripple.amplitude", { { 1, 0 }, { WAVE, 0, "smooth" }, { BLAST, 0.45 }, { OVER, 0.15 } })
    -- Les éclats de verre de l'explosion : ceux que le nom rassemblera.
    room:add("SwarmNode", "glass", { mesh = "cube.mesh", layout = "cloud", count = 9000, size = 90, copy_size = 1.5, variety = 1, moves = "size", order = "random", material = "Matter/White Ceramic", color = { 0.7, 1, 0.8 }, second = { 0.2, 1, 0.5 }, gradient = "order", glow = 2, spin = 0.2, spin_offset = 4, position = { 0, 0, -30 } })
    show:curve("glass.appeared", { { 1, 0, "step" }, { BLAST, 1, "step" } })
    show:curve("glass.burst", { { 1, 0 }, { BLAST, 0, "ease_out" }, { OVER, 260 } })
    room:add("LightNode", "blast", { light_type = "point", position = { 0, 0, 40 }, power = 0, diffuse = { 0.6, 1, 0.75 }, reach = 520 })
    show:curve("blast.power", { { 1, 0, "step" }, { BLAST, 40, "ease_out" }, { OVER, 6 } })
    -- Le bouquet : une gerbe sur chaque temps, de plus en plus près, aux couleurs du nom. tools/music frappe avec elles.
    local ORANGE, CYAN, GOLD = { { 1, 0.6, 0.16 }, { 1, 0.3, 0.05 } }, { { 0.75, 1, 0.98 }, { 0.12, 0.85, 0.8 } }, { { 1, 0.95, 0.8 }, { 1, 0.75, 0.3 } }
    for i, shower in ipairs({ { 52, -62, 26, -90, ORANGE }, { 53, 64, -14, -80, CYAN }, { 54, 26, 40, -70, GOLD }, { 54.5, -48, -30, -60, CYAN }, { 55, 0, 4, -50, ORANGE } }) do
        local beat, x, y, z, colors = table.unpack(shower)
        local id, first = "shower " .. i, at(beat)
        room:add("SwarmNode", id, { mesh = "bead.mesh", layout = "sphere", count = 4200, size = 8, copy_size = 1.1, variety = 1, moves = "size", order = "random", material = "Matter/White Ceramic", color = colors[1], second = colors[2], gradient = "order", glow = 5, position = { x, y, z } })
        show:curve(id .. ".appeared", { { 1, 0, "step" }, { first, 1, "step" } })
        show:curve(id .. ".burst", { { 1, 0 }, { first, 0, "ease_out" }, { first + 1, 130 } })
        show:curve(id .. ".position.y", { { 1, y }, { first, y, "ease_in" }, { first + 1, y - 34 } })
        room:add("LightNode", id .. " light", { light_type = "point", position = { x, y, z + 30 }, power = 0, diffuse = colors[2], reach = 300 })
        show:curve(id .. " light.power", { { 1, 0, "step" }, { first, 26, "ease_out" }, { first + 3 / 8, 0 } })
    end
    local function view(id, settings)
        settings.kind, settings.avoid, settings.ease = settings.kind or "travel", false, settings.ease or "smooth"
        room:add("ShotNode", id, settings)
    end
    view("back", { from = { 0, 0, 10.9 }, to = { 0, 0, 232 }, look = { 0, 0, 0 }, lens = 40, beats = 12 })
    view("along", { from = { -128, -24, 66 }, to = { 4, 6, 44 }, look = { 10, 4, 0 }, lens = 46, beats = 10, blend = 4, ease = "even" })
    show:curve("along.look.x", { { 1, -62 }, { at(11), -62, "smooth" }, { at(21), 36 } })      -- le regard suit la caméra : le mur remplit l'image
    view("close", { from = { 40, 14, 84 }, to = { 64, 32, 42 }, look = { 64, 32, 0 }, lens = 44, beats = 7, blend = 3 })
    view("under", { from = { 64, 20, 40 }, to = { -96, -78, 118 }, look = { 0, 4, 0 }, lens = 52, beats = 9, blend = 2, roll = 0 })
    view("across", { kind = "orbit", radius = 214, angle = -52, turn = 52, height = -30, height_end = 6, look = { 0, 0, 0 }, lens = 42, beats = 12, blend = 4 })
    view("through", { from = { 0, 0, 214 }, to = { 0, 0, 84 }, look = { 0, 0, -60 }, lens = 46, beats = 6.5, ease = "smooth", blend = 0.5, shake_size = 2.2 })
    show:curve("through.shake", { { 1, 0, "step" }, { BLAST, 1, "step" }, { BLAST + 1 / 16, 0, "step" } })
    show:section { "before", bars = WALL_BAR - 1, scene = "room" }
    show:section { "wall", bars = NAME_BAR - WALL_BAR + 1, scene = "room", shots = { { "back" }, { "along", bar = 1 + 11 / 4 }, { "close", bar = 1 + 20 / 4 }, { "under", bar = 1 + 27 / 4 }, { "across", bar = 1 + 35 / 4 }, { "through", bar = 1 + 49.5 / 4 } } }
    return show
end

--- Le nom : des milliers d'éclats se rassemblent, deviennent des lettres pleines, et le dernier coup les fait repartir.
local function finale()
    local FIRST, LAST_HIT = NAME_BAR, NAME_BAR + 6
    local show = Show.new("Revival", { music = MUSIC, bpm = BPM, look = { exposure = 1.1, bloom = 0.6, bloom_radius = 0.75, grade = "neutre", vignette = 0.4, grain = 0.1, contrast = 1.08 }, about = "The name of the trailer" })
    show:add("MusicNode", "music", { kick_fall = 0.2, snare_fall = 0.2 })
    local forge = show:scene("forge")
    forge:add("EnvironmentNode", "anvil", { surroundings = "studio_rim", strength = 0.5, ambient = { 0.01, 0.004, 0.002 }, floor = "Black Mirror", floor_height = -60, floor_size = 700, floor_mirror = 1 })
    forge:add("FogNode", "smoke", { fog_type = "exp2", color = { 0.06, 0.028, 0.016 }, density = 0.001, ground = 0.003, ground_height = 14, dust = 1.2 })
    -- Le mot, sa largeur, sa hauteur, celle d'une capitale, l'instant où il est formé, sa matière, ses teintes.
    local WORDS = {
        { "bbfx", "BBFx", 138, 34, 62, FIRST + 1.5, "Matter/White Ceramic", { 1, 0.6, 0.16 }, { 1, 0.3, 0.05 } },
        { "revival", "REVIVAL", 176, -29, 46, FIRST + 2, "Matter/Neon Cyan", { 0.75, 1, 0.98 }, { 0.12, 0.85, 0.8 } },
    }
    for _, w in ipairs(WORDS) do
        local id, words, size, high, capital, done, material, color, second = table.unpack(w)
        forge:add("SwarmNode", id, { mesh = "cube.mesh", layout = "cloud", second_layout = "text", words = words, count = 9000, size = size, copy_size = 1.5, variety = 0.3, order = "columns", moves = "size",
            material = "Matter/Brushed Steel", color = color, second = second, gradient = "order", glow = 3, spin = 0, sound = 0, position = { 0, high, 0 } })
        show:curve(id .. ".passage", { { done - 1.25, 0, "smooth" }, { done, 1 } })
        show:curve(id .. ".burst", { { FIRST - 0.1, 170 }, { done - 0.75, 120, "smooth" }, { done, 0 }, { LAST_HIT, 0, "ease_out" }, { LAST_HIT + 1, 210 } })
        show:curve(id .. ".copy_size", { { done, 1.5, "smooth" }, { done + 0.12, 0.01, "step" }, { LAST_HIT, 1.3, "smooth" }, { LAST_HIT + 1, 0.5 } })
        forge:add("TextNode", id .. " letters", { text = words, font = "Anton", size = capital, depth = 0.22, spacing = 0.08, position = { 0, high, 0 }, material = material, appeared = 0 })
        show:curve(id .. " letters.appeared", { { done - 0.03, 0, "step" }, { done - 0.02, 1, "step" } })
        show:drive("music.kick", id .. " letters.glow", 0.4, 0.45)
        forge:add("GpuParticleNode", id .. " sparks", { count = 110000, birth = "shape", shape = "text", words = words, shape_size = size, position = { 0, high, 4 }, life = 1.6, speed = 5, flow = 14, flow_size = 26, gravity = 24,
            blow_force = 100, drag = 0.8, grain = 0.2, trail = 0.05, look = "light", color_by = "age", color = color, second = second, glow = 3, opacity = 1 })
        show:curve(id .. " sparks.opacity", { { done - 0.4, 0, "smooth" }, { done, 0.9 }, { done + 1.5, 0.35 } })
        show:link("music.kick", id .. " sparks.blow")
    end
    forge:add("LightRigNode", "wings", { layout = "line", count = 12, position = { 0, 112, -80 }, size = 300, tilt = -24, fan = 40, angle = 14, reach = 460, power = 8, color = { 1, 0.5, 0.16 }, second = { 0.2, 0.95, 0.9 }, gradient = 1,
        sweep = 14, speed = 0.25, spread = 1, chase = 0.5, chase_width = 0.4, beam = 1, lamp_size = 6 })
    forge:add("LightNode", "heat", { light_type = "point", position = { 0, 132, 90 }, power = 14, diffuse = { 1, 0.42, 0.12 }, reach = 340 })
    show:drive("music.kick", "heat.power", 18, 6)
    -- « BBFx » est en céramique : ce sont ces deux lampes qui le rendent orange.
    for i, side in ipairs({ -1, 1 }) do
        forge:add("LightNode", "face " .. i, { light_type = "point", position = { side * 190, 70, 230 }, power = 7, diffuse = { 1, 0.3, 0.03 }, reach = 700 })
        show:drive("music.kick", "face " .. i .. ".power", 7, 9)
    end
    forge:add("ShotNode", "name", { kind = "travel", from = { -50, 14, 196 }, to = { 6, 4, 224 }, look = { 0, -8, 0 }, lens = 48, beats = 40, ease = "end slow", punch_size = 0.07, shutter = 0.4 })
    show:link("music.kick", "name.punch")
    show:section { "before", bars = FIRST - WARM - 1, scene = "forge" }
    show:section { "name", bars = LAST_HIT + 2 - (FIRST - WARM), scene = "forge", shots = { { "name" } } }
    return show, FIRST, LAST_HIT + 2 - FIRST, WARM
end

local function write(id, show)
    local file = assert(io.open(FOLDER .. "/" .. id .. ".bbfx-project", "wb"))
    file:write(bbfx.json.encode(show:document()))
    file:close()
end

local plan = {}
local function plan_shot(id, show, bar, bars, warm)
    write(id, show)
    table.insert(plan, { id = id, bar = bar, bars = bars, warm = warm })
end
for _, line in ipairs(SCENES) do plan_shot(line[1], scene(line)) end
for rank, line in ipairs(EFFECTS) do plan_shot(line[1], effect(line, rank)) end
plan_shot("trigger", trigger())
plan_shot("matrix", matrix(), CODE_BAR, WALL_BAR - CODE_BAR, WARM)
plan_shot("angles", matrix(true), 1, #LOOKS * ROUND, 0)
-- Ce que `ecrans.py` range sur le mur : les vues du défilé, dans leur ordre, chacune avec son retard sur le premier écran, en tours.
plan[#plan].views = {}
for i, view in ipairs(PARADE) do plan[#plan].views[i] = { look = view[1] - 1, late = (view[2] - HERO.angle) / 360 % 1 } end
plan_shot("wall", wall(), WALL_BAR, NAME_BAR - WALL_BAR, 1)
plan_shot("revival", finale())
local file = assert(io.open(FOLDER .. "/plan.json", "wb"))
file:write(bbfx.json.encode(plan))
file:close()
print("[annonce] " .. #plan .. " projets")
dbg.quit(0)
