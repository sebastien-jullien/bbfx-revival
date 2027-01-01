-- lumiere.lua — « Lumière », néo-soul et électro, 98 BPM, 88 mesures
--
-- Un seul plateau, accroché dès la première mesure, mais dans le noir. La lumière le découvre, un étage après l'autre,
-- puis elle s'en va comme elle est venue : par un filament.
--
--   mesures  1-8   Filament   un trait de points s'allume derrière un guitariste assis, puis un second
--            9-16  Seul       les deux panneaux jouent la guitare : le pouce à gauche, les doigts à droite
--           17-32  Trio       à chacun sa lumière : la batterie sur un sol de dalles, la basse devant quatre cordes
--           33-48  Colonnes   six panneaux suspendus versent leur colonne, une marche plus bas à chaque mesure
--           49-56  Losanges   un losange par accord ; quelqu'un passe toujours devant
--           57-64  Montée     une ligne de tubes de plus à chaque mesure, vers le haut ; puis le noir, et un seul rayon
--           65-80  Plein feu  tout le plateau d'un coup ; le blanc franc ne vient qu'une fois
--           81-88  Braise     tout rougit et meurt ; il reste le premier trait
--
-- Les trous écrits dans la musique sont des noirs : la caméra change de place pendant ce temps, jamais pendant la lumière.
-- Univers : 1 panneaux de la guitare ; 2 à 6 dalles ; 7 cordes ; 8 à 10 colonnes ; 11 à 18 losanges ; 19 à 25 tubes ;
-- 26 et 27 lyres ; 28 blinders et lampes du fond.
--
-- Auteur : Sébastien Jullien

local Show = require("show")
local show = Show.new("Lumière", {
    music = "resources/pack/music/lumiere.ogg", bpm = 98,
    about = "One stage, hung in the dark. The light uncovers it a floor at a time, then leaves as it came: by a filament.",
    look = { exposure = 1.0, bloom = 0.4, bloom_radius = 0.6, vignette = 0.28, grain = 0.06, contrast = 1.06 },
})
local M = 20                                    -- unités par mètre
local AMBER, STEEL, WARM = { 1, 0.5, 0.16 }, { 0.52, 0.75, 1 }, { 1, 0.72, 0.42 }

show:add("MusicNode", "music", { kick_fall = 0.22, snare_fall = 0.25 })
show:knobs({ { "Light", 1 }, { "Haze", 0.5 }, { "Beams", 1 }, { "Punch", 0.3 }, { "Surprise", 0 } })
local stage = show:scene("stage")

-- ── La partition des lampes ──
-- Chaque entrée a sa suite de gestes ; un geste nouveau coupe celui d'avant. Les durées se comptent en temps.
local gestures, order = {}, {}
local function gesture(place, bar, beat, points)
    if not gestures[place] then
        gestures[place] = {}
        table.insert(order, place)
    end
    local list, one = gestures[place], { at = Show.at(bar, beat), points = points }
    for i, other in ipairs(list) do if other.at == one.at then list[i] = one return end end       -- le dernier écrit l'emporte
    table.insert(list, one)
end
--- Un coup : plein d'un seul coup, tenu, puis il retombe à `rest`.
local function hit(place, bar, beat, force, hold, fall, rest)
    gesture(place, bar, beat, { { 0, force }, { hold, force, "ease_out" }, { hold + fall, rest or 0 } })
end
--- D'une valeur à une autre.
local function glide(place, bar, beat, from, to, beats, pace) gesture(place, bar, beat, { { 0, from, pace or "smooth" }, { beats, to } }) end
local function set(place, bar, beat, value) gesture(place, bar, beat, { { 0, value } }) end
--- Écrit les courbes.
local function play()
    for _, place in ipairs(order) do
        local list, points = gestures[place], {}
        table.sort(list, function(a, b) return a.at < b.at end)
        if list[1].at > 1 then       -- une lampe est éteinte jusqu'à son premier geste ; le reste dit son départ
            assert(place:find("%.dimmer$"), place .. " n'a pas de valeur à la mesure 1")
            points[1] = { 1, 0, "step" }
        end
        for i, one in ipairs(list) do
            local limit = list[i + 1] and list[i + 1].at - 0.0005 or math.huge
            for k, p in ipairs(one.points) do
                local time = one.at + p[1] / 4
                if time >= limit then       -- coupé en route : la valeur atteinte à cet instant
                    local q = one.points[k - 1]
                    local start = one.at + q[1] / 4
                    local part = (limit - start) / (time - start)
                    if q[3] == "ease_out" then part = 1 - (1 - part) * (1 - part) elseif q[3] == "smooth" then part = part * part * (3 - 2 * part) end
                    table.insert(points, { limit, q[2] + (p[2] - q[2]) * part, "step" })
                    break
                end
                table.insert(points, { time, p[2], k == #one.points and "step" or p[3] or "linear" })
            end
        end
        show:curve(place, points)
    end
end

-- ── La salle et le plateau ──
stage:add("EnvironmentNode", "room", { surroundings = "studio_softbox", strength = 0.006, ambient = { 0.0016, 0.0013, 0.0012 }, floor = "Black Mirror", floor_height = 0, floor_size = 800, floor_mirror = 0.8, floor_gloss = 0.6 })
stage:add("FogNode", "haze", { fog_type = "exp", density = 0.0011, color = { 0.0015, 0.0012, 0.001 }, dust = 1.2 })
show:drive("controls.haze", "haze.density", 0.0014, 0.0004)
show:drive("controls.haze", "haze.dust", 1.6, 0.4)          -- ce que l'air montre des faisceaux
local function thing(name, mesh, x, y, z, turn, scale)
    stage:add("SceneObjectNode", name, { mesh_file = "stage_" .. mesh .. ".mesh", position = { x, y, z }, rotation = { 0, turn or 0, 0 }, scale = scale or { M, M, M } })
end
-- Au début, un miroir noir sous les musiciens. Le plancher et la salle se découvrent dans le noir de la mesure 40.
thing("deck", "floor", 0, 0, 0, 0, { 30, M, 26 })
thing("guitarist", "seated_guitarist", -75, 0, 10, 8)
thing("guitar amp", "amp", -136, 0, -24, 24)
stage:add("SceneObjectNode", "plinth", { mesh_file = "cube_1m.mesh", position = { 0, 4, -62 }, scale = { 60, 8, 62 }, material = "Matter/Matte Black" })
thing("drums", "drums", 0, 9.3, -60)
thing("drummer", "drummer", 0, 9.3, -60)
thing("bassist", "guitarist", 75, 0, 6, -14)
thing("bass amp", "amp", 128, 0, -24, -20)
-- Quatre silhouettes, chacune en deux rangées, un peu de travers.
local TALL = { 41, 38, 36, 33 }
local crowd = {}
for i = 1, 4 do
    crowd[i] = "crowd " .. i
    stage:add("SwarmNode", crowd[i], { mesh = "stage_spectator_" .. i .. ".mesh", layout = "grid", count = 28, columns = 14, size = 330, copy_size = TALL[i], variety = 0.1, sound = 0, appeared = 0, position = { i * 9 - 22, TALL[i] / 2 - 12.4, 160 + i * 11 }, copy_turn = { 0, 171 + i * 4, 0 }, material = "Matter/Matte Black", moves = "lift", order = "random", shadow = false })
end

-- ── Le pont, les mâts, les suspentes ──
local ROOF = 8.4 * M
stage:add("TrussNode", "roof", { shape = "grid", section = "triangle", length = 15, depth = 8, inner = 2, finish = "black", shadow = false, position = { 0, ROOF, -45 } })
for i, at in ipairs({ { -150, 35 }, { 150, 35 }, { -150, -125 }, { 150, -125 } }) do
    stage:add("TrussNode", "mast " .. i, { shape = "mast", section = "triangle", height = 9, finish = "black", shadow = false, position = { at[1], -12.4, at[2] } })
end
local function wire(name, x, low, high, z)
    stage:add("SceneObjectNode", name, { mesh_file = "cube.mesh", material = "Stage/Steel", position = { x, (low + high) / 2, z }, scale = { 0.008, (high - low) / 100, 0.008 } })
end

-- ── Les lampes, dans l'ordre où elles se découvrent ──
local lit = {}                                  -- tous les appareils que les couches communes tiennent
local function lamps(name, settings, light)
    settings.dimmer = 0
    stage:add("FixtureNode", name, settings)
    table.insert(lit, name)
    return name
end
-- Deux ELIDY Big sur leur lyre, derrière le guitariste et tournés vers lui : ils le découpent.
lamps("left panel", { profile = "ereimul/elidy-big", count = 1, facing = "up", position = { -107, 8, -32 }, rotation = { 0, 34, 0 }, tilt = 82, universe = 1, channel = 1, afterglow = 0.35, shadow = true })
lamps("right panel", { profile = "ereimul/elidy-big", count = 1, facing = "up", position = { -43, 8, -32 }, rotation = { 0, -34, 0 }, tilt = 82, universe = 1, channel = 226, afterglow = 0.35, shadow = true })
-- Neuf ELIDY Wall couchés sous la batterie ; leur face affleure le socle. Ce qui n'est pas sous un fût monte autour du batteur.
lamps("tiles", { profile = "ereimul/elidy-wall", count = 9, layout = "grid", columns = 3, spacing = 0, facing = "up", position = { 0, 8.3, -62 }, universe = 2, channel = 1, afterglow = 0.2, air = 1.4, shadow = true })
-- Quatre cordes derrière le bassiste : trois ELIDY Strip 15 bout à bout dans la profondeur, une lame de lumière vue par la tranche.
local strings = {}
for i = 1, 4 do
    strings[i] = "string " .. i
    lamps(strings[i], { profile = "ereimul/elidy-strip-15", count = 3, facing = "up", spacing = 0.92, position = { 75 + (i - 2.5) * 11, 0.6, -46 }, rotation = { 0, 90, 0 }, universe = 7, channel = i * 45 - 44, afterglow = 0.3, air = 4 })
end
-- Et une lyre large dans son dos, qui le découpe ; vue de face, il la cache.
lamps("bass light", { profile = "bbfx/wash-head", count = 1, facing = "up", position = { 96, 0, -48 }, rotation = { 0, -21, 0 }, tilt = 74, zoom = 0.3, air = 1.3, color = AMBER, shadow = true, universe = 28, channel = 401 })
-- Six ELIDY Big suspendus à plat ; un moteur par panneau.
local COLUMNS, hung = { { -125, 22 }, { -75, 10 }, { -25, -16 }, { 25, -16 }, { 75, 8 }, { 125, 22 } }, {}
for i, at in ipairs(COLUMNS) do
    hung[i] = "column " .. i
    lamps(hung[i], { profile = "ereimul/elidy-big", mode = "Pixel Engine", count = 1, facing = "down", position = { at[1], 130, at[2] }, universe = 7 + (i + 1) // 2, channel = i % 2 == 1 and 1 or 226, afterglow = 0.25, air = 3, shadow = i == 2 or i == 5 })
    stage:add("SceneObjectNode", "chain " .. i, { mesh_file = "cube.mesh", material = "Stage/Steel", position = { at[1], 232, at[2] }, scale = { 0.008, 2, 0.008 } })
end
-- Quatre losanges de quatre ELIDY Big, face à la salle.
local DIAMONDS, diamonds = { { -105, 66 }, { -35, 84 }, { 35, 78 }, { 105, 66 } }, {}
for i, at in ipairs(DIAMONDS) do
    diamonds[i] = "diamond " .. i
    lamps(diamonds[i], { profile = "ereimul/elidy-big", mode = "Pixel Engine", count = 4, layout = "wall", columns = 2, facing = "front", spacing = 1.0, row_spacing = 1.0, position = { at[1], at[2], -112 }, rotation = { 0, 0, 45 }, universe = 9 + i * 2, channel = 1, afterglow = 0.2, air = 0.5 })
    wire("diamond wire " .. i, at[1], at[2], ROOF, -117)
end
-- Sept lignes de cinq tubes, du plancher au pont : une par mesure de la Montée.
local rows = {}
for i = 1, 7 do
    rows[i] = "row " .. i
    lamps(rows[i], { profile = "bbfx/tube-2m", count = 5, facing = "front", spacing = 2.5, position = { 0, 14 + (i - 1) * 21.5, -94 }, color = STEEL, universe = 18 + i, channel = 1, afterglow = 0.15, air = 1.2 })
end
for i, x in ipairs({ -105, -42, 42, 105 }) do wire("tube wire " .. i, x, 0, ROOF, -95.5) end
-- Dix lyres au pont du fond, huit au sol derrière les losanges, et les deux qui ouvrent le Plein feu.
lamps("top beams", { profile = "bbfx/beam-head", count = 10, spacing = 1.4, facing = "down", position = { 0, ROOF - 8, -124 }, tilt = 30, zoom = 0.06, air = 1.3, color = STEEL, figure = "wave", figure_size = 14, spread = 1, order = "mirror", speed = 0.125, universe = 26, channel = 1 })
lamps("low beams", { profile = "bbfx/beam-head", count = 8, spacing = 1.7, facing = "up", position = { 0, -12, -126 }, tilt = 16, zoom = 0.06, air = 1.3, color = WARM, figure = "sweep", figure_size = 20, spread = 0.5, order = "mirror", speed = 0.125, universe = 27, channel = 1 })
lamps("first ray", { profile = "bbfx/beam-head", count = 1, facing = "up", position = { -16, -12, -122 }, tilt = 16, zoom = 0, air = 2.2, color = STEEL, universe = 27, channel = 201 })
lamps("second ray", { profile = "bbfx/beam-head", count = 1, facing = "up", position = { 16, -12, -122 }, tilt = 5, zoom = 0, air = 2.2, color = STEEL, universe = 27, channel = 221 })
-- Le blanc franc, une seule fois.
lamps("blinders", { profile = "bbfx/blinder-2", count = 6, spacing = 2.2, facing = "front", position = { 0, ROOF - 8, 38 }, tilt = -18, universe = 28, channel = 1 })
-- Une lueur basse au fond, et la salle, vue depuis la batterie.
lamps("glow", { profile = "bbfx/wash-head", count = 5, spacing = 3.8, facing = "up", position = { 0, -64, -170 }, tilt = -4, zoom = 1, frost = 1, air = 3, color = AMBER, universe = 28, channel = 101 })
lamps("house", { profile = "bbfx/wash-head", count = 5, spacing = 3, facing = "front", position = { 0, 44, 330 }, rotation = { 0, 180, 0 }, tilt = 4, zoom = 0.9, frost = 1, air = 2, color = AMBER, universe = 28, channel = 251 })

-- ── Les dessins ──
-- Le trait du début s'élargit jusqu'à couvrir le panneau, puis le disque prend sa place ; à la fin, il redevient un trait.
stage:add("LightPatternNode", "filament", { pattern = "bars", plane = "each", number = 1, size = 0.07, tail = 0, speed = 0 })
stage:add("LightPatternNode", "sun", { pattern = "discs", plane = "each", number = 1, size = 2, tail = 0.45, amount = 0, speed = 0 })
show:link("filament.light", "left panel.light", "right panel.light")
show:link("sun.light", "left panel.light", "right panel.light")
-- Les dalles : un disque, que chaque coup élargit.
stage:add("LightPatternNode", "pool", { pattern = "discs", plane = "top", number = 1, size = 2, tail = 0.5, amount = 0, speed = 0 })
show:link("pool.light", "tiles.light")
-- Des colonnes rondes.
stage:add("LightPatternNode", "round", { pattern = "discs", plane = "each", number = 1, size = 1.2, tail = 0.35, amount = 0, speed = 0 })
for _, name in ipairs(hung) do show:link("round.light", name .. ".light") end
-- Au Plein feu, une onde remonte les lignes de tubes, comme la Montée.
stage:add("LightPatternNode", "climb", { pattern = "run", direction = "height", grain = "fixture", number = 1, size = 1, tail = 0.6, speed = 0.25 })
for _, name in ipairs(rows) do show:link("climb.light", name .. ".light") end
stage:add("LightPatternNode", "chase", { pattern = "run", direction = "one after the other", grain = "fixture", order = "outward", number = 1, size = 0.5, tail = 0.5, speed = 0.25 })
show:link("chase.light", "top beams.light", "low beams.light")
-- La moitié gauche, la moitié droite, puis tout : les trois coups qui ferment le Trio, la Montée et le Plein feu.
stage:add("LightPatternNode", "side", { pattern = "run", direction = "width", number = 1, size = 1, tail = 0, speed = 0, phase = 0 })
-- Le gradateur général, et l'éclat.
stage:add("LightGroupNode", "master", { dimmer = 1 })
stage:add("LightGroupNode", "rays", { dimmer = 1 })
for _, name in ipairs(lit) do
    if name ~= "blinders" and name ~= "glow" and name ~= "house" and not name:find("ray$") then show:link("side.light", name .. ".light") end
    show:link("master.light", name .. ".light")
end
show:link("rays.light", "top beams.light", "low beams.light", "first ray.light", "second ray.light")
show:drive("controls.light", "master.dimmer")
show:drive("controls.beams", "rays.dimmer")
show:hit("music.snare", "controls.surprise", "master.flash", 1)

-- ── 1-8, Filament ──
local L, R = "left panel.dimmer", "right panel.dimmer"
-- Entre deux phrases, une braise tient : l'image n'est jamais tout à fait noire avant la mesure 8.
hit(L, 1, 1, 0.9, 2, 4, 0.3)
hit(R, 2, 3, 0.85, 1.5, 3.5, 0.25)
hit(L, 3, 1, 0.95, 2, 4, 0.3)
hit(R, 4, 3, 0.9, 1.5, 3, 0.25)
hit(L, 5, 1, 0.95, 1.3, 1.4, 0.25)
gesture(R, 5, 2.5, { { 0, 0.95 }, { 0.8, 0.95, "ease_out" }, { 1.5, 0.35 }, { 5.5, 0.2 } })       -- la troisième note manque : la braise seule
hit(L, 7, 1, 0.95, 1.3, 1.4, 0.3)
hit(R, 7, 2.5, 0.95, 1, 0.5, 0.3)
hit(L, 7, 4, 1, 0.6, 2.2)
hit(R, 7, 4, 1, 0.6, 2.2)
set("side.size", 1, 1, 1)
set("side.phase", 1, 1, 0)
set("sun.size", 1, 1, 2)
set("pool.size", 1, 1, 1)
set("climb.size", 1, 1, 1)
set("filament.size", 1, 1, 0.07)
set("filament.size", 5, 1, 0.2)
glide("filament.size", 7, 1, 0.34, 0.6, 7)

-- ── 9-16, Seul ── Le pouce sur chaque temps, les doigts entre les temps.
set("filament.size", 9, 1, 2)
glide("sun.size", 9, 1, 0.55, 0.8, 24)
local function guitar(first, last, thumb, fingers)
    for bar = first, last do
        for beat = 1, 4 do hit(L, bar, beat, thumb * (beat % 2 == 1 and 1 or 0.7), 0.15, 0.85, thumb * 0.3) end
        for _, beat in ipairs(bar == 12 and { 2 } or bar % 2 == 1 and { 1, 2.5, 4 } or { 4, 4.5 }) do hit(R, bar, beat, fingers, 0.3, 1.6, fingers * 0.12) end
    end
end
guitar(9, 15, 0.7, 0.85)
hit(L, 16, 1, 0.1, 0, 0.1)
hit(R, 16, 1, 0.1, 0, 0.1)
-- Quatre coups de baguettes, quatre cordes qui se lèvent.
for beat = 1, 4 do set(strings[beat] .. ".dimmer", 16, beat, 0.75) end

-- ── 17-32, Trio ──
set("sun.size", 17, 1, 0.8)
--- Une mesure de batterie : la grosse caisse ouvre un petit disque, la caisse claire tout le sol.
local function drums(bar, low, high)
    for _, k in ipairs({ { 1, 1 }, { 2.5, 0.7 }, { 3, 1 } }) do
        hit("tiles.dimmer", bar, k[1], low * k[2], 0.1, 0.8, low * 0.4)
        glide("pool.size", bar, k[1], 0.8, 0.55, 0.8)
    end
    for _, beat in ipairs({ 2, 4 }) do
        hit("tiles.dimmer", bar, beat, high, 0.12, 0.85, low * 0.4)
        glide("pool.size", bar, beat, 1.9, 0.75, 0.9)
    end
end
--- La basse : une corde par note.
local TUNE = { { 1, 3, 2 }, { 1, 2, 4 }, { 2, 4, 3 }, { 1, 3, 4 } }
local function bass(bar, force, more)
    local tune = TUNE[(bar - 1) % 4 + 1]
    for i, beat in ipairs({ 1, 2.5, 4 }) do
        hit(strings[tune[i]] .. ".dimmer", bar, beat, force, 0.7, 1.8, 0.12)
        hit("bass light.dimmer", bar, beat, force * 0.7, 0.2, 1.2, force * 0.2)
    end
    if more then hit(strings[tune[1] % 4 + 1] .. ".dimmer", bar, 3, force * 0.6, 0.3, 1.2, 0.12) end
end
for bar = 17, 23 do
    drums(bar, 0.55, 0.9)
    bass(bar, 0.9)
end
guitar(17, 23, 0.5, 0.75)
-- Un coup, un trou ; la caisse claire relance.
hit("tiles.dimmer", 24, 1, 1, 0.3, 0.6)
for _, name in ipairs(strings) do hit(name .. ".dimmer", 24, 1, 1, 0.3, 0.6) end
hit("bass light.dimmer", 24, 1, 0.8, 0.3, 0.6)
hit(L, 24, 1, 1, 0.3, 0.6)
hit(R, 24, 1, 1, 0.3, 0.6)
hit("tiles.dimmer", 24, 4.5, 0.6, 0.1, 0.15)
hit("tiles.dimmer", 24, 4.8, 0.9, 0.1, 0.1)
glide("glow.dimmer", 17, 1, 0.1, 0.55, 6)
set("glow.dimmer", 24, 1, 0)
glide("glow.dimmer", 25, 1, 0.3, 0.7, 8)
set("sun.size", 25, 1, 1)
for bar = 25, 31 do
    drums(bar, 0.6, 1)
    bass(bar, 1, true)
end
guitar(25, 31, 0.65, 0.9)
set("glow.dimmer", 32, 1, 0)
--- Trois coups : à gauche, à droite, partout ; du noir entre eux.
local function three(bar, force, places)
    for k, beat in ipairs({ 1, 2.5, 4 }) do
        set("side.size", bar, beat, k == 3 and 1 or 0.5)
        set("side.phase", bar, beat, k == 1 and 0.5 or 0)
        for _, place in ipairs(places) do hit(place .. ".dimmer", bar, beat, force, 0.3, 0.42) end
    end
end
three(32, 1, { "left panel", "right panel", "tiles", "bass light", table.unpack(strings) })

-- ── 33-48, Colonnes ──
--- Les moteurs : à cette mesure, chaque panneau est à cette hauteur (en mètres), d'un coup dans le noir ou en `beats` temps.
local now = {}
local function motors(bar, beat, heights, beats)
    for i, name in ipairs(hung) do
        local y, before = (heights[i] + 0.55) * M, now[i]
        glide(name .. ".position.y", bar, beat, beats and before or y, y, beats or 0.1)
        glide("chain " .. i .. ".position.y", bar, beat, (beats and before or y) + 101, y + 101, beats or 0.1)
        now[i] = y
    end
end
motors(1, 1, { 6.2, 5.75, 5.3, 4.85, 4.4, 3.95 })
for i = 1, 6 do hit(hung[i] .. ".dimmer", 32 + i, 1, 1, 1.5, 2.5, 0.28) end
motors(38, 3, { 4.0, 4.0, 4.0, 4.0, 4.0, 4.0 }, 2)
for i = 1, 6 do
    hit(hung[i] .. ".dimmer", 39, 1, 1, 2, 2, 0.6)
    hit(hung[i] .. ".dimmer", 40, 1, 1, 0.35, 0.6)
end
hit("tiles.dimmer", 40, 1, 0.8, 0.3, 0.6)
-- Dans le noir : le plancher, la salle, et les panneaux en voûte.
set("room.floor_height", 1, 1, 0)
set("room.floor_height", 40, 3, -12.4)
set("room.floor_size", 1, 1, 800)               -- la salle est noire : seul ce qui touche le plancher se dessine
set("room.floor_size", 40, 3, 380)
set("room.floor_mirror", 1, 1, 0.8)
set("room.floor_mirror", 40, 3, 0)
set("deck.enabled", 1, 1, 0)
set("deck.enabled", 40, 3, 1)
motors(40, 3, { 4.3, 4.9, 5.5, 5.5, 4.9, 4.3 })
for bar = 41, 47 do
    local together = bar >= 45
    for k, beat in ipairs({ 1, 2.5, 4 }) do
        for i = 1, 6 do
            local mine = together or math.abs(i - 3.5) == 3.5 - k
            if mine then hit(hung[i] .. ".dimmer", bar, beat, together and 0.95 or 1, 0.25, 1.1, 0.32) end
        end
    end
    hit("tiles.dimmer", bar, 1, 0.45, 0.1, 1, 0.1)
    hit("tiles.dimmer", bar, 3, 0.9, 0.15, 1.2, 0.1)
    bass(bar, 0.6)
end
glide("glow.dimmer", 41, 1, 0, 0.2, 8)
set("glow.dimmer", 48, 1, 0)
for i = 1, 6 do hit(hung[i] .. ".dimmer", 48, 1, 1, 0.4, 0.6) end
for _, name in ipairs(strings) do hit(name .. ".dimmer", 48, 1, 0.8, 0.3, 0.5) end
hit("bass light.dimmer", 48, 1, 0.5, 0.3, 0.5)
hit("tiles.dimmer", 48, 1, 1, 0.3, 0.6)
motors(48, 3, { 6.6, 6.6, 6.6, 6.6, 6.6, 6.6 })

-- Ce qui ne sert pas n'est ni vu ni calculé ; tout arrive et repart dans un noir écrit. Des mesures par deux : arrivée, départ.
local function needed(names, ...)
    local bars = { ... }
    for _, name in ipairs(names) do
        set(name .. ".enabled", 1, 1, bars[1] == 1 and 1 or 0)
        for k, bar in ipairs(bars) do if bar > 1 then set(name .. ".enabled", bar, k % 2 == 1 and 3 or 4, k % 2) end end
    end
end
needed({ "left panel", "right panel" }, 1, 48, 82)
needed({ "bass light", table.unpack(strings) }, 15, 48)
needed({ "tiles" }, 15, 64, 72, 77)
needed(hung, 32, 82)
for _, name in ipairs(crowd) do
    set(name .. ".appeared", 1, 1, 0)           -- là dès l'ouverture, pour que le modèle soit lu, mais sans personne
    set(name .. ".enabled", 1, 1, 1)
    set(name .. ".enabled", 1, 3, 0)
    set(name .. ".enabled", 48, 1, 1)
    set(name .. ".appeared", 48, 3, 1)
    set(name .. ".enabled", 82, 4, 0)
end
needed(diamonds, 48, 82)
needed(rows, 56, 72, 76, 82)                    -- mesures 73 à 76, la caméra est devant eux
needed({ "top beams", "low beams", "blinders" }, 64, 82)

-- ── 49-56, Losanges ── Un accord, un losange, et toujours une silhouette devant ; il tremble en croches, sa crête sur le temps.
for k, chord in ipairs({ { 49, 1, 1 }, { 51, 3, 0.9 }, { 53, 4, 0.8 }, { 55, 2, 0.45 } }) do
    local place, points = diamonds[chord[2]] .. ".dimmer", {}
    for beat = 0, 5 do
        local now = chord[3] * (1 - beat * 0.09)
        table.insert(points, { beat, now, "smooth" })
        table.insert(points, { beat + 0.5, now * 0.6, "smooth" })
    end
    table.insert(points, { 5.9, chord[3] * 0.4, "linear" })
    table.insert(points, { 6, 0 })
    gesture(place, chord[1], 1, points)
end
for _, name in ipairs(diamonds) do glide(name .. ".dimmer", 56, 3, 0, 0.3, 1.9) end

-- ── 57-64, Montée ──
for _, name in ipairs(diamonds) do set(name .. ".dimmer", 57, 1, 0) end
set("climb.level", 1, 1, 0)                     -- l'onde attend le Plein feu
for step = 1, 6 do
    for bar = 56 + step, 62 do
        local new = bar == 56 + step
        for _, k in ipairs({ { 1, 1 }, { 2.5, 0.85 }, { 4, 0.92 } }) do
            hit(rows[step] .. ".dimmer", bar, k[1], (new and 1 or 0.75) * k[2], 0.2, 1.2, new and 0.7 or 0.5)
        end
    end
end
glide("glow.dimmer", 57, 1, 0.12, 0.4, 24)
set("glow.dimmer", 63, 1, 0)
three(63, 0.9, rows)
for _, name in ipairs(rows) do hit(name .. ".dimmer", 63, 4, 0.9, 0.75, 0.24) end
-- Le noir ; un rayon, puis un second plus haut.
set("first ray.dimmer", 64, 4, 1)
set("second ray.dimmer", 64, 4.5, 1)
set("first ray.dimmer", 65, 1, 0)
set("second ray.dimmer", 65, 1, 0)
motors(64, 1, { 4.6, 5.3, 6.0, 6.0, 5.3, 4.6 })

-- ── 65-80, Plein feu ──
set("climb.level", 65, 1, 1)
glide("climb.size", 65, 3, 1, 0.35, 4)
set("climb.tail", 1, 1, 0.6)
glide("climb.tail", 65, 3, 0.6, 0.2, 4)
hit("blinders.dimmer", 65, 1, 1, 0.6, 2.2)
for _, name in ipairs(diamonds) do hit(name .. ".dimmer", 65, 1, 1, 0.4, 0.6, 0.3) end
for bar = 65, 79 do
    local low = bar >= 73 and bar <= 76                     -- vus de la batterie, les panneaux se retiennent
    for _, beat in ipairs({ 1, 2.5, 4 }) do
        for _, name in ipairs(hung) do hit(name .. ".dimmer", bar, beat, low and 0.6 or 0.9, 0.25, 1.1, low and 0.15 or 0.35) end
    end
    for _, beat in ipairs({ 2, 4 }) do
        for _, name in ipairs(diamonds) do hit(name .. ".dimmer", bar, beat, low and 0.35 or 0.7, 0.15, 1.5, low and 0.05 or 0.16) end
    end
    if low then drums(bar, 0.5, 0.9) end
end
set("tiles.dimmer", 77, 1, 0)
for _, name in ipairs(rows) do set(name .. ".dimmer", 65, 1, 0.75) end
glide("top beams.dimmer", 65, 1, 1, 0.85, 8)
glide("low beams.dimmer", 65, 1, 1, 0.85, 8)
-- Un souffle noir, puis les faisceaux se lèvent vers la salle.
local all = { "top beams", "low beams" }
for _, list in ipairs({ hung, diamonds, rows }) do for _, name in ipairs(list) do table.insert(all, name) end end
for _, name in ipairs(all) do set(name .. ".dimmer", 72, 4.5, 0) end
set("top beams.dimmer", 73, 1, 0.95)
set("low beams.dimmer", 73, 1, 0.95)
for i, name in ipairs(diamonds) do                          -- au dernier refrain, seuls les deux du milieu éclairent l'air
    set(name .. ".air", 1, 1, 0.5)
    if i == 1 or i == 4 then
        set(name .. ".air", 77, 1, 0)
        set(name .. ".air", 80, 1, 0.5)
    end
end
set("house.dimmer", 73, 1, 0.55)
set("house.dimmer", 77, 1, 0)
for _, name in ipairs(rows) do
    set(name .. ".dimmer", 77, 1, 0.8)
end
set("top beams.tilt", 1, 1, 30)
glide("top beams.tilt", 73, 1, 30, 82, 14)
glide("top beams.tilt", 77, 1, 24, 52, 12)
set("low beams.tilt", 1, 1, 16)
glide("low beams.tilt", 73, 1, 16, 64, 14)
glide("low beams.tilt", 77, 1, 20, 34, 12)
set("top beams.fan", 1, 1, 30)
glide("top beams.fan", 77, 1, 30, 110, 12)
set("low beams.fan", 1, 1, 60)
glide("low beams.fan", 77, 1, 60, 130, 12)
three(80, 0.7, all)

-- ── 81-88, Braise ── Tout s'éteint en six temps, en rougissant ; il reste les deux traits, puis un seul.
for _, name in ipairs(all) do
    local force = name:find("beams") and 0.6 or 1
    gesture(name .. ".dimmer", 81, 1, { { 0, force }, { 0.5, force * 0.85, "ease_out" }, { 6, 0 } })
end
set("climb.level", 81, 1, 0)
for _, place in ipairs({ "top beams", "low beams", table.unpack(rows) }) do
    local from = place == "low beams" and WARM or STEEL
    for k, axis in ipairs({ "r", "g", "b" }) do
        set(place .. ".color." .. axis, 1, 1, from[k])
        set(place .. ".color." .. axis, 81, 1, ({ 1, 0.07, 0.01 })[k])
    end
end
for k, axis in ipairs({ "r", "g", "b" }) do                 -- la lueur du fond passe de l'ambre à l'acier avec les tubes
    set("glow.color." .. axis, 1, 1, AMBER[k])
    set("glow.color." .. axis, 48, 3, STEEL[k])
end
set("room.floor_height", 82, 4, 0)
set("room.floor_size", 82, 4, 800)
set("room.floor_mirror", 82, 4, 0.8)
set("deck.enabled", 82, 4, 0)
glide("filament.size", 83, 1, 0.34, 0.2, 8)
set("filament.size", 85, 1, 0.2)
set("filament.size", 87, 1, 0.07)
set("sun.size", 83, 1, 2)
hit(R, 83, 1, 0.85, 1.2, 1.6, 0.3)
hit(L, 83, 2.5, 0.8, 1, 2, 0.3)
hit(R, 85, 1, 0.7, 1.2, 1.6, 0.25)
hit(L, 85, 2.5, 0.65, 1, 0.5, 0.3)
hit(L, 85, 4, 0.5, 1, 2, 0.2)
hit(R, 85, 4, 0.5, 1, 2)
hit(L, 87, 1, 0.9, 2, 6)

play()

-- ── Les plans ──
local function shot(name, settings)
    settings.avoid = false
    settings.punch_size = 0.05
    stage:add("ShotNode", name, settings)
end
shot("first light", { kind = "travel", from = { -66, 30, 124 }, to = { -80, 25, 96 }, look = { -75, 23, -10 }, lens = 32, beats = 32, ease = "smooth", aperture = 0.15 })
shot("thumb", { kind = "travel", from = { -4, 19, 98 }, to = { -18, 23, 90 }, look = { -78, 23, 4 }, lens = 30, beats = 16, ease = "even", aperture = 0.2 })
shot("fingers", { kind = "travel", from = { -146, 24, 96 }, to = { -132, 19, 100 }, look = { -72, 23, 4 }, lens = 30, beats = 12, ease = "even", aperture = 0.2 })
shot("count in", { kind = "travel", from = { 70, 12, 96 }, to = { 72, 13, 92 }, look = { 72, 40, -30 }, lens = 40, beats = 4, ease = "even" })
shot("trio", { kind = "travel", from = { -30, 22, 204 }, to = { 18, 28, 190 }, look = { 0, 32, -20 }, lens = 36, beats = 32, ease = "even" })
shot("four strings", { kind = "travel", from = { 40, 13, 88 }, to = { 60, 15, 82 }, look = { 76, 34, -14 }, lens = 38, beats = 16, ease = "even", aperture = 0.15 })
shot("over the guitar", { kind = "travel", from = { -128, 20, 74 }, to = { -106, 24, 78 }, look = { -20, 24, -44 }, lens = 38, beats = 16, ease = "even" })
shot("columns", { kind = "travel", from = { -16, 22, 290 }, to = { 10, 30, 250 }, look = { 0, 58, 0 }, lens = 40, beats = 24, ease = "smooth" })
shot("down the row", { kind = "travel", from = { -176, 16, 86 }, to = { -160, 14, 90 }, look = { 6, 44, -18 }, lens = 40, beats = 8, ease = "smooth" })
shot("among them", { kind = "orbit", radius = 170, angle = 34, turn = -44, height = 12, height_end = -14, look = { 0, 44, -6 }, lens = 46, beats = 16, ease = "even" })
shot("behind the drums", { kind = "travel", from = { 54, 34, -96 }, to = { 34, 38, -98 }, look = { -14, 34, 30 }, lens = 48, beats = 16, ease = "even" })
shot("diamond, guitar", { kind = "travel", from = { -52, 7, 74 }, to = { -56, 7, 70 }, look = { -96, 50, -100 }, lens = 42, beats = 8, ease = "even" })
shot("diamond, drums", { kind = "travel", from = { -37, 5, -14 }, to = { -33, 5, -18 }, look = { 22, 54, -112 }, lens = 30, beats = 8, ease = "even" })
shot("diamond, bass", { kind = "travel", from = { 54, 13, 74 }, to = { 58, 13, 70 }, look = { 98, 54, -100 }, lens = 42, beats = 8, ease = "even" })
shot("hands", { kind = "travel", from = { -32, 13, 272 }, to = { -26, 14, 266 }, look = { -33, 64, -112 }, lens = 28, beats = 8, ease = "even" })
shot("climbing", { kind = "travel", from = { -20, 9, 40 }, to = { 0, 50, 132 }, look = { 0, 22, -94 }, lens = 38, beats = 28, ease = "smooth" })
show:curve("climbing.look.y", { { 57, 22, "smooth" }, { 63, 76 } })
shot("full stage", { kind = "travel", from = { 0, 25, 260 }, to = { 0, 29, 290 }, look = { 0, 78, -40 }, lens = 46, beats = 16, ease = "end slow" })
shot("from the side", { kind = "travel", from = { -190, 36, 190 }, to = { -140, 60, 220 }, look = { 16, 66, -50 }, lens = 44, beats = 16, ease = "even" })
shot("from the drums", { kind = "travel", from = { 42, 27, -87 }, to = { 32, 30, -88 }, look = { -6, 52, 160 }, lens = 54, beats = 16, ease = "even" })
shot("last chorus", { kind = "crane", radius = 330, angle = 12, turn = -24, height = -14, height_end = -46, look = { 0, 70, -40 }, lens = 44, beats = 16, ease = "smooth" })
shot("last light", { kind = "travel", from = { -80, 25, 96 }, to = { -66, 34, 172 }, look = { -75, 23, -10 }, lens = 32, beats = 24, ease = "smooth", aperture = 0.15 })
for _, name in ipairs({ "columns", "among them", "full stage", "from the side", "last chorus" }) do show:hit("music.kick", "controls.punch", name .. ".punch", 1.4) end

-- ── La partition ── Un changement de plan tombe toujours dans un noir écrit, ou sur un premier temps.
show:section { "Filament", bars = 8, scene = "stage", hue = 0.09, shots = { { "first light" } } }
show:section { "Seul", bars = 8, scene = "stage", hue = 0.1, shots = { { "thumb" }, { "fingers", bar = 5 }, { "count in", bar = 8 } } }
show:section { "Trio", bars = 16, scene = "stage", hue = 0.07, shots = { { "trio" }, { "four strings", bar = 5 }, { "over the guitar", bar = 9 }, { "trio", bar = 13 } } }
show:section { "Colonnes", bars = 16, scene = "stage", hue = 0.11, shots = { { "columns" }, { "down the row", bar = 7 }, { "among them", bar = 9 }, { "behind the drums", bar = 13 } } }
show:section { "Losanges", bars = 8, scene = "stage", hue = 0.05, shots = { { "diamond, guitar" }, { "diamond, drums", bar = 3 }, { "diamond, bass", bar = 5 }, { "hands", bar = 7 } } }
show:section { "Montée", bars = 8, scene = "stage", hue = 0.6, shots = { { "climbing" } } }
show:section { "Plein feu", bars = 16, scene = "stage", hue = 0.13, shots = { { "full stage" }, { "from the side", bar = 5 }, { "from the drums", bar = 9 }, { "last chorus", bar = 13 } } }
show:section { "Braise", bars = 8, scene = "stage", hue = 0.0, shots = { { "full stage" }, { "last light", bar = 3 } } }

show:pads({
    { "Trio", "shot:trio", hue = 0.07 }, { "Guitar", "shot:thumb", hue = 0.09 }, { "Bass", "shot:four strings", hue = 0.1 }, { "Drums", "shot:over the guitar", hue = 0.08 },
    { "Columns", "shot:columns", hue = 0.12 }, { "Among them", "shot:among them", hue = 0.12 }, { "Hands", "shot:hands", hue = 0.05 }, { "Lines", "shot:climbing", hue = 0.6 },
    { "Full stage", "shot:full stage", hue = 0.13 }, { "Side", "shot:from the side", hue = 0.13 }, { "Crowd", "shot:from the drums", hue = 0.55 }, { "Chorus", "shot:last chorus", hue = 0.13 },
    { "Flash", "flash:1", hue = 0.15 }, { "Freeze", "freeze", hue = 0.5 }, { "Blackout", "blackout", hue = 0 },
})

show:group("The first line", "A line one point wide on two panels. It widens to the whole panel, then comes back at the end. Its width is on the Timeline.", { "filament", "sun", "left panel", "right panel" })
show:group("The trio", "Everyone has a light: two panels for the guitar, nine tiles under the drums, four lines of bars for the four strings of the bass. A low glow lies behind them.", { "tiles", "pool", "bass light", "glow", table.unpack(strings) })
show:group("The columns", "Six panels hang flat above the band. Each one has a motor: its height is on the Timeline, and moves in the dark.", { "round", table.unpack(hung) })
show:group("The diamonds", "Four panels each, turned an eighth of a turn. One for each chord.", diamonds)
show:group("The lines", "Seven lines of tubes: one more for each bar of the rise.", { "climb", table.unpack(rows) })
show:group("Everything", "Twenty-five moving heads and six blinders. Most of them wait for bar 65.", { "chase", "top beams", "low beams", "first ray", "second ray", "blinders", "house" })
show:group("The desk", "Left half, right half, everything: the same layer reaches every lamp. The fader Light comes after it.", { "side", "master", "rays" })
show:try("Choose another pattern for the sun of the guitar: checks, clouds or drawing.", "sun")
show:try("Give the tubes another color: their seven lines are together.", "row 1", "row 2", "row 3", "row 4")
show:try("Replace the panels of the columns with bbfx/wash-head: the same motors, another light.", "column 1", "column 2")
show:try("Open the panel Lights: universes 1 to 28 are ready for the real lamps, with the addresses of their manuals.", "left panel", "right panel")
return show:document()
