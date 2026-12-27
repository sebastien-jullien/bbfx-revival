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
    -- Avant le nom, quatre scènes reviennent sous d'autres couleurs, deux temps chacune.
    { "steel_ocean-2", 85, 1, { color = SECOND }, { radius = { 84, 68 }, height = { 72, 64 }, angle = 100, turn = 24 } },
    { "laser_nave-2", 85, 1, { density = 1, color = FOURTH }, { radius = { 106, 88 }, height = { 17, 17 }, angle = 4, turn = 14 } },
    { "wormhole-2", 86, 1, { speed = 1, color = SECOND }, { from = { 14, 8, 24 }, to = { -10, -6, -10 } } },
    { "crystal_cave-2", 86, 1, {}, { from = { -20, -4, 90 }, to = { 14, 4, 20 }, roll = -20 } },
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

--- Le nom : des milliers d'éclats se rassemblent, deviennent des lettres pleines, et le dernier coup les fait repartir.
local function finale()
    local FIRST, LAST_HIT = 87, 93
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
plan_shot("revival", finale())
local file = assert(io.open(FOLDER .. "/plan.json", "wb"))
file:write(bbfx.json.encode(plan))
file:close()
print("[annonce] " .. #plan .. " projets")
dbg.quit(0)
