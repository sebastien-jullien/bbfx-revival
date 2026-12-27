-- v353_show.lua — l'image du public et l'enchaînement d'un set
--
-- Vue du Studio, mode Performance, sorties, captures et export montrent la même image, effets
-- compris. Le Set Editor enchaîne de vrais projets, avec leur tempo et leurs passages.
local T = require 'tests.harness'

local function light() return dbg.image_stats().mean end

--- Projet d'une seule image plein cadre, plus ou moins claire.
local function project(name, texture)
    dbg.new(); T.wait(4)
    dbg.create("FullscreenOverlayNode", "fond"); dbg.create("TextureCycleNode", "source"); T.wait(4)
    dbg.set_param("source", "textures", texture)
    dbg.link("source", "texture_ready", "fond", "material_source"); T.wait(10)
    local path = (T.tmp(name .. ".bbfx-project"):gsub("\\", "/"))
    T.check("préparation de " .. name, dbg.save(path))
    return path, light()
end

local function public_image()
    dbg.new(); T.wait(4)
    dbg.create("SceneObjectNode", "cube"); T.wait(2)
    dbg.set_param("cube", "mesh_file", "cube.mesh"); T.wait(8)
    local plain = dbg.image_stats()
    dbg.create("PostProcessNode", "effet"); T.wait(4)
    dbg.set_param("effet", "compositor", "Invert"); T.wait(8)
    local treated = dbg.image_stats()
    T.check("SHW-001 un effet d'image se voit dans la capture", math.abs(treated.mean - plain.mean) > 40,
        string.format("%.1f puis %.1f", plain.mean, treated.mean))
    local id = dbg.output_add(640, 360); T.wait(20)
    local out, shown = dbg.shown_images()
    -- Les effets se passent l'image entre deux tampons, tour à tour : la suivante est peut-être déjà dans l'autre.
    local function family(name) return (name:gsub("_P[io]ng$", "")) end
    T.check("SHW-002 les sorties reçoivent l'image traitée", family(out) == family(shown) and family(out) ~= out, out .. " / " .. shown)
    dbg.performance_mode(true); T.wait(10)
    out, shown = dbg.shown_images()
    T.check("SHW-003 le mode Performance aussi", out == shown and shown ~= "StudioRenderTexture", out .. " / " .. shown)
    T.near("SHW-004 et son image est la même", light(), treated.mean, 25)
    dbg.performance_mode(false); T.wait(6)
    dbg.ui_enable("effet", false); T.wait(6)
    out = dbg.shown_images()
    T.equal("SHW-005 l'effet éteint, l'image de la scène revient", out, "StudioRenderTexture")
    dbg.output_remove(id)
    T.wait(4)
end

local function segment(name, source, bars, transition, beats)
    return string.format('{"name":"%s","source":"%s","duration_bars":%d,"bpm":200,"transition":"%s","transition_beats":%d}',
        name, source, bars, transition, beats)
end

--- Attend le segment `n`, et rend la plus grande part d'image gardée et de noir vues en chemin.
local function reach(n, frames)
    local held, black, dim = 0, 0, 255
    T.wait_until(function()
        local now, _, _, h, b = dbg.set_state()
        held, black = math.max(held, h), math.max(black, b)
        if b > 0.8 then dim = math.min(dim, light()) end
        return now == n
    end, frames)
    return held, black, dim
end

local function set_list()
    dbg.set_stop()
    local bright, bright_mean = project("clair", "Water01.jpg")
    local dark, dark_mean = project("sombre", "MRAMOR6X6.jpg")
    T.check("SET-000 les deux projets se distinguent", math.abs(bright_mean - dark_mean) > 15,
        string.format("%.1f et %.1f", bright_mean, dark_mean))
    dbg.new(); T.wait(4)
    local list = '{"segments":[' .. table.concat({
        segment("un", bright, 2, "crossfade", 4), segment("deux", dark, 2, "fade_out", 4),
        segment("trois", bright, 2, "fade_in", 4), segment("quatre", dark, 1, "cut", 1) }, ",") .. "]}"
    T.check("SET-001 la liste se relit telle quelle", dbg.set_list(list) == dbg.set_list())

    dbg.set_play(); T.wait(8)
    local now, playing = dbg.set_state()
    T.check("SET-002 la lecture part du premier segment", now == 1 and playing)
    T.near("SET-003 son projet est ouvert", light(), bright_mean, 4)
    T.near("SET-004 au tempo du segment, pas à celui du projet", dbg.tempo(), 200, 0.01)

    reach(2, 900); T.wait(12)
    local _, _, _, held, black = dbg.set_state()
    T.check("SET-010 fondu enchaîné : l'ancienne image s'efface peu à peu", held > 0.05 and held < 1 and black == 0, held)
    local middle = light()
    T.check("SET-011 l'image est entre les deux", (middle - bright_mean) * (middle - dark_mean) < 0,
        string.format("%.1f, entre %.1f et %.1f", middle, bright_mean, dark_mean))
    T.wait_until(function() local _, _, _, h = dbg.set_state() return h == 0 end, 400)
    T.near("SET-012 puis la nouvelle scène est seule", light(), dark_mean, 4)

    local _, most, dim = reach(3, 900)
    T.check("SET-013 fondu au noir : l'image s'éteint avant de changer", most > 0.9 and dim < dark_mean * 0.4,
        string.format("noir %.2f, lumière %.1f", most, dim))
    T.wait(10)
    T.near("SET-014 la suivante arrive d'un coup", light(), bright_mean, 4)

    reach(4, 900); T.wait(10)
    _, _, _, held, black = dbg.set_state()
    T.check("SET-015 arrivée depuis le noir", black > 0.2 and held == 0, black)
    T.wait_until(function() return select(2, dbg.set_state()) == false end, 900)
    T.check("SET-016 la lecture s'arrête après le dernier", select(2, dbg.set_state()) == false)
    T.near("SET-017 et son image reste", light(), dark_mean, 4)

    dbg.set_play(); T.wait(10)
    dbg.set_step(1); T.wait(10)
    now, playing = dbg.set_state()
    T.check("SET-020 Next passe au segment suivant pendant la lecture", now == 2 and playing, now)
    T.near("SET-021 et l'ouvre", dbg.set_state() == 2 and dbg.tempo() or 0, 200, 0.01)
    dbg.panic_all()
    -- Guetté à chaque image : le passage suivant peut commencer peu après.
    T.check("SET-022 PANIC termine le passage en cours, le set continue", T.wait_until(function()
        _, playing, _, held, black = dbg.set_state()
        return playing and held == 0 and black == 0
    end, 8))
    dbg.timeline_paused(true); T.wait(4)
    local _, _, before = dbg.set_state(); T.wait(20)
    local _, _, after = dbg.set_state()
    T.near("SET-023 le set attend quand la lecture est en pause", after, before, 1e-6)
    dbg.timeline_paused(false); dbg.set_stop()
    dbg.set_list('{"segments":[]}')
    os.remove(bright); os.remove(dark)
end

return function()
    public_image()
    set_list()
    dbg.new(); T.wait(4)
end
