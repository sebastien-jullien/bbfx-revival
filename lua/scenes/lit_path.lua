-- L'allée de lumière : un homme marche sur un sol de dalles, seules celles sous ses pas s'allument, et le mur du fond épelle
-- LUMIERE avec lui. Au retour, les mêmes lettres, prises dans l'autre sens, écrivent EREIMUL.
-- Univers 1 à 6 : les 96 dalles S du sol, neuf par alimentation. Univers 11 à 19 : les dix-huit panneaux du mur.
local M = 20                                    -- un mètre
local STEP, HALF, TURN = 0.69, 0.315, 16        -- mètres d'un pas, d'une pose à l'autre ; pas d'un aller
local st, stage = require("show").stage("Lit Path", { about = "A man walks on a floor of light: only the tiles under his steps shine, and the wall spells a word as he goes by", colors = { "ocean", "copper", "blood", "violet" }, start = { light = 0.6 } })

stage:add("EnvironmentNode", "dark", { surroundings = "studio_softbox", strength = 0.02, ambient = { 0.002, 0.002, 0.002 }, floor = "Black Mirror", floor_height = 0, floor_size = 700, floor_gloss = 0.5, floor_mirror = 0.55 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0011, color = { 0.002, 0.0016, 0.0012 }, dust = 0.7 })

-- ── Le marcheur : un temps, un pas. Trois poses par pas, posées là où le pied tient au sol. ──
stage:add("LFONode", "steps", { waveform = 3, beat_sync = 1, frequency = 1 / (2 * TURN), amplitude = TURN, offset = TURN, phase = 0.25 })      -- de 0 à 32 pas, sans à-coup quand l'allure change ; il part du huitième, le mot déjà commencé
local function calc(name, how, a, b)
    stage:add("MathNode", name, { operation = how, a = type(a) == "number" and a or 0, b = type(b) == "number" and b or 0 })
    if type(a) == "string" then st:link(a, name .. ".a") end
    if type(b) == "string" then st:link(b, name .. ".b") end
    return name .. ".out"
end
local leg = calc("leg", 4, "steps.out", TURN)                           -- pas faits depuis le bout de l'allée
local part = calc("part of step", 4, leg, 1)
local thirds = calc("thirds", 2, part, 3)
local pose = calc("pose", 1, thirds, calc("rest of third", 4, thirds, 1))       -- 0, 1 ou 2
local whole = calc("whole steps", 1, leg, part)
local gone = calc("distance", 0, calc("steps walked", 2, whole, STEP * M), calc("inside the step", 2, pose, HALF * M))
stage:add("MapperNode", "way", { in_min = 0, in_max = TURN, out_min = 1, out_max = -1 })        -- l'aller, puis le retour
st:link(calc("which way", 1, "steps.out", leg), "way.in")
local place = calc("place", 2, calc("from the middle", 1, gone, TURN * STEP * M / 2), "way.out")
local facing = calc("facing", 2, "way.out", 90)
stage:add("MapperNode", "foot", { in_min = 0, in_max = 1, out_min = M, out_max = -M })          -- l'autre pied : la même pose, en miroir
st:link(calc("odd step", 4, whole, 2), "foot.in")
for i = 1, 3 do
    local man = "man " .. i
    stage:add("SceneObjectNode", man, { mesh_file = "stage_walker_" .. i .. ".mesh", position = { 0, 0.5, 0 }, scale = { M, M, M } })
    st:link(place, man .. ".position.x")
    st:link(facing, man .. ".rotation.y")
    st:link("foot.out", man .. ".scale.x")
    stage:add("MapperNode", "sees " .. man, { in_min = 0.25, in_max = 0.75, out_min = 1, out_max = 0 })
    st:link(calc("far from " .. man, 8, calc("less " .. man, 1, pose, i - 1)), "sees " .. man .. ".in")
    st:link("sees " .. man .. ".out", man .. ".visible")
end

-- ── Le sol : trois rangs de trente-deux dalles, affleurant le plancher. ──
stage:add("FixtureNode", "path", { profile = "ereimul/elidy-s", mode = "Pixel Engine", count = 96, layout = "grid", columns = 32, facing = "up", spacing = 0.3, position = { 0, -4.3, 0 }, universe = 1, channel = 1, shadow = true, air = 1 })
stage:add("LightPatternNode", "footprint", { pattern = "discs", plane = "top", level = 2, amount = 0, speed = 0, size = 0.8, tail = 0.3 })
st:link(place, "footprint.center.x")
st:link("footprint.light", "path.light")

-- ── Le mur : six panneaux sur trois, un mot en points. ──
stage:add("FixtureNode", "wall", { profile = "ereimul/elidy-wall", mode = "Pixel Engine", count = 18, layout = "wall", columns = 6, facing = "front", spacing = 0.9, row_spacing = 0.9, position = { 0, 32, -66 }, universe = 11, channel = 1, afterglow = 0.5, air = 0.12 })
stage:add("TextNode", "word", { shown = "nowhere", words = "LUMIERE;EREIMUL", beats = 0, font = "SpaceGrotesk.ttf", spacing = 0.12, flat = true })
st:link(calc("which word", 3, "which way.out", TURN), "word.word")
stage:add("PictureLightsNode", "letters", { projection = "front", fit = "contain", takes = "brightness", level = 1.6, scale = 1.35, shift = { 0, -0.2 } })
st:link("word.texture_ready", "letters.picture")
st:link("letters.light", "wall.light")
-- Les lettres paraissent quand il passe devant, de gauche à droite, puis de droite à gauche.
stage:add("MapperNode", "read", { in_min = 3.6 * M, in_max = 8 * M, out_min = 0, out_max = 1 })
st:link(gone, "read.in")
stage:add("LightPatternNode", "spelled", { pattern = "fill", direction = "width", speed = 0, tail = 0.1 })
st:link("read.out", "spelled.amount")
stage:add("LightPatternNode", "spelled back", { pattern = "fill", direction = "width", speed = 0, tail = 0.1, invert = true })
st:link(calc("still dark", 1, 1, "read.out"), "spelled back.amount")
st:link(calc("going", 7, "way.out", 0), "spelled.enabled")
st:link(calc("coming back", 7, calc("other way", 2, "way.out", -1), 0), "spelled back.enabled")
st:link("spelled.light", "wall.light")
st:link("spelled back.light", "wall.light")
stage:add("TrussNode", "gate", { shape = "arch", length = 6.2, height = 3.5, finish = "black", position = { 0, 0, -72 } })

-- ── Dans une fosse, derrière le mur : la seule couleur. Elle traverse les dalles ajourées et découpe le marcheur. ──
stage:add("FixtureNode", "glow", { profile = "bbfx/wash-head", count = 9, layout = "line", facing = "up", spacing = 1.05, position = { 0, -34, -100 }, universe = 21, channel = 1, tilt = -3, zoom = 0.9, frost = 1, air = 2.4 })
st:tint("colors.main", "glow.color")

stage:add("ShotNode", "camera", { kind = "orbit", beats = 64, angle = -26, turn = 52, after = "back and forth", ease = "smooth", look = { 0, 33, -20 }, lens = 40, punch_size = 0.03 })
st:drive("controls.camera", "camera.radius", -80, 182)
st:drive("controls.camera", "camera.height", -30, 18)
st:drive("controls.camera", "camera.height_end", -30, 18)
st:hit("music.kick", "controls.energy", "camera.punch", 1.2)
st:drive("controls.speed", "steps.frequency", 1 / TURN)
st:drive("controls.density", "path.afterglow", 2.4, 0.1)
st:drive("controls.density", "path.air", 1.8, 0.1)              -- la traîne se voit aussi dans la brume
st:swell("controls.light", "wall.dimmer", 0.95, 0.05, "music.kick", "controls.energy", 0.5)
st:drive("controls.light", "path.dimmer", 0.9, 0.1)
st:drive("controls.light", "glow.dimmer")
st:drive("controls.deform", "footprint.size", 1.65, 0.35)
st:hit("music.snare", "controls.surprise", "letters.shift.y", 0.4)
return st:pack("Scenes", { "light", "panels", "walk", "word", "haze" })
