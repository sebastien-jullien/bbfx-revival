-- gallery.lua — ce que la galerie ouvre : un contenu seul, ou un spectacle écrit pour votre morceau
--
--   require("gallery").compose { path = "…", title = "…", bpm = 128, first = 0.02, sections = { … } }
--   require("gallery").alone("scene", "steel_ocean", { path = "…", bpm = 126 })
--
-- Un morceau : `path`, `title`, `bpm`, `first` (secondes jusqu'au premier temps), `sections` = celles que l'analyse
-- a trouvées, { bar, bars, kind, energy } avec `bar` compté à partir de 0.
--
-- Auteur : Sébastien Jullien

local Show = require "show"
local Gallery = {}

local LOOK = { exposure = 1.1, bloom = 0.5, bloom_radius = 0.72, vignette = 0.35, grain = 0.1, occlusion = 0.7, contrast = 1.08 }

Gallery.strong = { "laser_nave", "film_descent", "mandala_machine", "steel_ocean", "black_and_white", "wormhole", "black_sun",
                 "crossroads", "liquid_chrome", "video_temple", "white_corridor", "fire_bull", "poster_machine", "living_cube" }
Gallery.calm = { "crystal_cave", "dune_sea", "gold_rain", "aurora_field", "stairwell", "marble_hall", "galaxy_moon",
               "fractal_canyon", "deep_shoal", "glass_knot", "oil_and_light", "night_city", "ghost_street", "ink_on_paper" }

--- Des sections de 4 à 16 mesures : trop courte, elle rejoint la précédente ; trop longue, elle se partage.
local function parts(sections)
    local joined = {}
    for _, s in ipairs(sections) do
        local last = joined[#joined]
        if last and (s.bars < 4 or last.bars < 4) then
            last.bars = last.bars + s.bars
            if s.energy > last.energy then last.kind, last.energy = s.kind, s.energy end
        else
            table.insert(joined, { bar = s.bar, bars = s.bars, kind = s.kind, energy = s.energy })
        end
    end
    local list = {}
    for _, s in ipairs(joined) do
        local pieces = math.max(1, math.ceil(s.bars / 16))
        local bar, left = s.bar, s.bars
        for i = 1, pieces do
            local bars = i == pieces and left or math.min(left, 16, math.ceil(left / (pieces - i + 1) / 4) * 4)
            if bars > 0 then table.insert(list, { bar = bar, bars = bars, kind = s.kind, energy = s.energy, piece = i }) end
            bar, left = bar + bars, left - bars
        end
    end
    return list
end

local NAMES = { intro = "Intro", build = "Build", drop = "Drop", verse = "Verse", ["break"] = "Break", outro = "Outro" }

--- Un spectacle entier pour ce morceau : jusqu'à six scènes, choisies et réglées selon son énergie. Le même morceau
--- donne toujours le même spectacle.
function Gallery.compose(track)
    local show = Show.new(track.title, {
        music = track.path, bpm = track.bpm, look = LOOK,
        about = "Written by BBFx for this track: its parts chose the scenes, its energy moves the controls.",
    })
    local list = parts(track.sections)
    if #list == 0 then list = { { bar = 0, bars = math.max(4, track.bars or 16), kind = "verse", energy = 0.7, piece = 1 } } end
    local loudest = 0.05
    for _, s in ipairs(list) do loudest = math.max(loudest, s.energy) end

    local seed = 0
    for i = 1, #track.title do seed = (seed * 31 + track.title:byte(i)) % 9973 end
    local stages, taken, seen, turn = {}, {}, {}, { [true] = 0, [false] = 0 }      -- `taken` : les scènes, dans l'ordre où elles arrivent
    local function scene(strong)
        local names = strong and Gallery.strong or Gallery.calm
        local place = turn[strong] % 3
        turn[strong] = turn[strong] + 1
        local name = names[(seed + place * 3) % #names + 1]
        if not stages[name] then stages[name] = show:include(name) table.insert(taken, name) end
        seen[name] = (seen[name] or 0) + 1
        return name, seen[name]
    end

    local curves, order = {}, {}
    local function move(place, bar, value, mode)
        if not curves[place] then curves[place] = {} table.insert(order, place) end
        table.insert(curves[place], { bar, math.max(0, math.min(1, value)), mode })
    end

    local count, before = {}, nil
    for i, s in ipairs(list) do
        local level = s.energy / loudest
        local strong = s.kind == "drop" or (s.kind ~= "break" and s.kind ~= "intro" and s.kind ~= "outro" and level > 0.72)
        local name, times = scene(strong)
        local first, last = s.bar + 1, s.bar + s.bars + 0.95
        count[s.kind] = (count[s.kind] or 0) + 1
        local title = (NAMES[s.kind] or s.kind) .. (count[s.kind] > 1 and " " .. count[s.kind] or "")
        local way, beats = "crossfade", 4
        if s.kind == "drop" and s.piece == 1 then way, beats = "flash", 1
        elseif strong then way, beats = (i % 2 == 0) and "zoom" or "wipe", 2 end
        show:section { title, bars = s.bars, scene = stages[name], hue = strong and 0.03 or 0.58, transition = i > 1 and way or nil, beats = i > 1 and beats or nil }

        local control = name .. "/controls."
        local rising = s.kind == "build" or s.kind == "intro"
        move(control .. "energy", first, rising and level * 0.35 or level * 0.9, "smooth")
        move(control .. "energy", last, level * (rising and 0.95 or 0.8), "step")
        move(control .. "density", first, 0.35 + 0.45 * level, "step")
        move(control .. "speed", first, 0.3 + 0.35 * level, "step")
        move(control .. "camera", first, times % 2 == 1 and 0.15 or 0.85, "smooth")
        move(control .. "camera", last, times % 2 == 1 and 0.85 or 0.2, "step")
        move(control .. "color", first, ((times - 1) % 4) / 3, "step")
        move(control .. "deform", first, s.kind == "build" and 0.1 or 0.35 * level, "smooth")
        move(control .. "deform", last, s.kind == "build" and 0.8 or 0.3 * level, "step")
        move(control .. "surprise", first, s.kind == "drop" and 0.55 or 0, "smooth")
        move(control .. "surprise", last, s.kind == "drop" and 0.25 or 0, "step")
        local light = 0.4 + 0.35 * level
        move(control .. "light", first, light, i == #list and "smooth" or "step")
        if i == #list then move(control .. "light", last, 0.05) end
        before = name
    end
    for _, place in ipairs(order) do show:curve(place, curves[place]) end

    local pads = {}
    for _, name in ipairs(taken) do table.insert(pads, { require("scenes." .. name).name, "scene:" .. stages[name] }) end
    table.sort(pads, function(a, b) return a[1] < b[1] end)
    for i, pad in ipairs(pads) do pad.hue = (i * 0.17) % 1 end
    show:pads(pads)
    for _, name in ipairs(taken) do
        local pack = require("scenes." .. name)
        local group = { stages[name], name .. "/controls" }
        for _, n in ipairs(pack.nodes) do
            if n.type == "ShotNode" or n.type == "CameraNode" then table.insert(group, name .. "/" .. n.name) end
        end
        show:group(pack.name, "Its eight controls follow the track. Redraw their lanes on the Timeline.", group)
    end
    local document = show:document()
    document.music.grid.first_beat_s = track.first or 0
    return document
end

--- Un contenu seul, prêt à jouer sur ce morceau : `kind` est "scene" ou "effect". `pack` : ce contenu, s'il est déjà lu.
function Gallery.alone(kind, key, track, pack)
    pack = pack or require((kind == "scene" and "scenes." or "presets.") .. key)
    local show = Show.new(pack.name, { music = track.path, bpm = track.bpm, about = pack.description, look = LOOK })
    local stage
    if kind == "scene" then
        stage = show:include(key, nil, pack)
    else
        local set = show:scene("stage")
        stage = set.id
        local light, picture = pack.category == "Light", pack.category == "Picture"
        if light or picture then     -- ces effets ont besoin de quelque chose à éclairer ou à transformer
            for i, mesh in ipairs({ "horse_head.mesh", "torus_knot.mesh", "lion_head.mesh" }) do
                set:add("SceneObjectNode", "piece " .. i, { mesh_file = mesh, position = { (i - 2) * 52, 0, 0 }, scale = { 4.4, 4.4, 4.4 },
                    material = picture and ({ "Matter/Gold", "Matter/Candy Blue", "Matter/Glossy Red" })[i] or nil })
                show:turn("piece " .. i .. ".rotation.y", 5)
            end
            set:add("EnvironmentNode", "room", { floor = picture and "Black Mirror" or "Wet Asphalt", floor_height = -24, strength = light and 0.15 or 0.7 })
        end
        show:include(key, set, pack)
        set:add("ShotNode", "view", { kind = "orbit", radius = 150, angle = -14, turn = 28, height = 0, height_end = 14, look = { 0, 0, 0 }, lens = 45, beats = 32, ease = "smooth", after = "back and forth" })
    end
    show:section { pack.name, bars = math.max(4, track.bars or 64), scene = stage }
    local document = show:document()
    document.music.grid.first_beat_s = track.first or 0
    return document
end

return Gallery
