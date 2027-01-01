-- v360_gallery.lua — la galerie, la lecture plein écran, la vitrine, le spectacle écrit pour un morceau,
-- « How it's made » et la visite guidée (OBJ-360-601 à 606 et 617).

local T = require "tests.harness"

local SHOTS = os.getenv("BBFX_SHOTS")
local function shot(name)
    if not SHOTS then return end
    dbg.window_shot(SHOTS .. "/" .. name .. ".png")
    T.wait(3)
end

local function state() return dbg.gallery_state() end
local function has(list, wanted)
    for _, one in ipairs(list) do if one == wanted then return true end end
    return false
end

--- Lance un contenu et attend qu'il joue ; rend les secondes écoulées.
local function play(kind, key)
    local from = os.time()
    local clock = dbg.steady()
    dbg.gallery_play(kind, key)
    T.wait(2)
    local ok = T.wait_until(function() return not state().opening end, 2400)
    return ok, math.min(dbg.steady() - clock, os.difftime(os.time(), from) + 1)
end

local function leave()
    dbg.gallery_escape()
    T.wait(3)
end

local function node_errors()
    local bad = {}
    for _, name in ipairs(T.nodes()) do
        local why = dbg.node_error(name)
        if why ~= "" then table.insert(bad, name .. ": " .. why) end
    end
    return bad
end

--- La galerie ne lance que ce qu'elle a lu.
local function read()
    if state().read then return end
    dbg.gallery_open(true)
    T.wait_until(function() return state().read end, 600)
    dbg.gallery_open(false)
    T.wait(2)
end

return T.parts({
    { "Contenu", function()
        dbg.gallery_open(true)
        T.wait_until(function() return state().read end, 600)
        local s = state()
        T.check("GAL-001 la galerie s'ouvre et lit ses contenus", s.shown and s.read)
        T.equal("GAL-002 onze shows", #s.shows, 11)
        T.equal("GAL-003 cinquante scènes", #s.scenes, 50)
        T.equal("GAL-004 quatre-vingt-trois effets", #s.effects, 83)
        T.equal("GAL-005 dix exemples techniques", #s.examples, 10)
        T.equal("GAL-008 vingt-trois modèles de projet", #s.templates, 23)
        T.equal("GAL-006 aucun contenu abîmé", table.concat(s.broken, " ; "), "")
        local seen, twice = {}, {}
        for _, kind in ipairs { "shows", "scenes", "effects", "examples", "templates" } do
            for _, key in ipairs(s[kind]) do
                if seen[key] then table.insert(twice, key) end
                seen[key] = true
            end
        end
        T.equal("GAL-007 pas deux contenus du même nom", table.concat(twice, ", "), "")
        for page = 1, 5 do
            dbg.gallery_page(page)
            T.wait(12)
            T.equal("GAL-010 page " .. page, state().page, page)
            shot("galerie_" .. page)
        end
        dbg.gallery_page(1)
        T.check("GAL-012 les vignettes se chargent", T.wait_until(function() return state().page == 1 and state().previews >= 4 end, 1200), state().previews)
        T.wait(30)
        T.equal("GAL-013 chaque vignette montre son fichier, la scène 3D ne s'y dessine pas", table.concat(dbg.gallery_spoiled(), ", "), "")
        dbg.gallery_open(false)
        T.wait(2)
        T.check("GAL-011 la galerie se ferme", not state().shown)
    end },

    { "Un clic, un show", timed = true, function()
        read()
        local ok, seconds = play("show", "ignition")
        local s = state()
        T.check("GAL-020 Ignition joue", ok and s.staged and s.bare and s.error == "", s.error)
        T.timed("GAL-021 en moins de trois secondes", seconds < 3, string.format("%.1f s", seconds))
        T.check("GAL-022 la musique avance", (function()
            local before = dbg.music_position()
            T.wait(20)
            return dbg.music_position() > before
        end)())
        T.equal("GAL-023 aucun nœud en erreur", table.concat(node_errors(), " ; "), "")
        T.wait(30)
        shot("show_plein_ecran")
        dbg.gallery_controls()
        T.wait(10)
        T.check("GAL-024 F5 montre les commandes", not state().bare and state().staged)
        shot("show_commandes")
        dbg.gallery_controls()
        T.wait(3)
        leave()
        s = state()
        T.check("GAL-025 Échap revient à la galerie", s.shown and not s.staged)
        T.check("GAL-026 et la musique s'arrête", dbg.timeline_paused())
    end },

    { "Un effet, une scène, seuls", function()
        read()
        local ok = play("effect", "crystal_storm")
        T.check("GAL-030 un effet s'essaie seul", ok and state().staged and state().error == "", state().error)
        T.wait(40)
        T.check("GAL-031 et se voit", dbg.image_stats().busy > 0.02, dbg.image_stats().busy)
        shot("effet_seul")
        leave()
        ok = play("scene", "deep_shoal")
        T.check("GAL-032 une scène s'essaie seule", ok and state().staged and state().error == "", state().error)
        T.wait(40)
        T.equal("GAL-033 aucun nœud en erreur", table.concat(node_errors(), " ; "), "")
        shot("scene_seule")
        leave()
    end },

    { "Ajouter au projet", function()
        read()
        dbg.new()
        T.wait(4)
        dbg.gallery_add("scene", "steel_ocean")
        T.wait(12)
        T.check("GAL-040 une scène s'ajoute au projet", T.exists("steel_ocean_stage"))
        T.check("GAL-041 et la galerie s'efface", not state().shown)

        -- Quitter un projet modifié demande quoi en faire : la galerie attend la réponse.
        dbg.gallery_play("show", "ignition")
        T.wait(4)
        T.check("GAL-042 un projet modifié n'est pas quitté sans question", dbg.asking_to_leave() and not state().staged)
        dbg.press("Escape")
        T.wait(3)
        T.check("GAL-043 Échap garde le projet", not dbg.asking_to_leave() and T.exists("steel_ocean_stage"))
        dbg.new()
        T.wait(4)
    end },

    { "Comment c'est fait", function()
        read()
        for _, key in ipairs(state().shows) do
            dbg.gallery_explain("show", key)
            T.wait(20)
            local s = state()
            T.check("GAL-050 " .. key .. " : le guide s'ouvre", s.guide ~= nil and s.guide.pages >= 7, s.guide and s.guide.pages)
            T.check("GAL-051 " .. key .. " : la partition ou les commandes", key == "regie" or dbg.score_list() > 0)
            if s.guide then
                for page = 2, s.guide.pages do
                    dbg.guide_turn(1)
                    T.wait(6)
                    if page <= 4 or page == s.guide.pages then shot("comment_" .. key .. "_" .. page) end
                end
                T.equal("GAL-052 " .. key .. " : toutes les pages se tournent", state().guide.page, s.guide.pages)
            end
        end

        dbg.new()
        T.wait(4)
    end },

    { "Visite guidée", function()     -- chaque étape se fait toute seule et se reconnaît
        read()
        dbg.gallery_tour()
        T.wait(10)
        local pages = state().guide and state().guide.pages or 0
        T.equal("GAL-060 la visite a sept étapes", pages, 7)
        for page = 1, 5 do
            T.wait(4)
            T.check("GAL-061 étape " .. page .. " pas encore faite", not state().guide.done)
            dbg.guide_do()
            -- La page se tourne d'elle-même peu après « Done ».
            T.check("GAL-062 étape " .. page .. " faite", T.wait_until(function() return state().guide.done or state().guide.page > page end, 2400))
            T.wait(20)
            shot("visite_" .. page)
            if state().guide.page == page then dbg.guide_turn(1) end
            T.wait(3)
        end
        T.equal("GAL-063 étape 6 : l'export", state().guide.page, 6)
        dbg.guide_do()
        T.wait(8)
        shot("visite_6")
        dbg.press("Escape")
        T.wait(4)

        dbg.new()
        T.wait(4)
    end },

    { "Mets ta musique", function()
        read()
        do      -- toutes les scènes que la composition peut choisir, sans les jouer
            local Gallery, chosen, wrong = require "gallery", {}, {}
            for i = 1, 40 do
                local sections = {}
                for k = 0, 11 do sections[k + 1] = { bar = k * 8, bars = 8, kind = k % 2 == 0 and "drop" or "break", energy = k % 2 == 0 and 1 or 0.2 } end
                local ok, made = pcall(Gallery.compose, { path = "resources/pack/music/neon.ogg", title = "track " .. i, bpm = 120, sections = sections })
                if ok then for _, n in ipairs(made.graph.nodes) do local name = n.id:match("^([%w_]+)/controls$") if name then chosen[name] = true end end
                else wrong[#wrong + 1] = tostring(made):match("[^\n]*") end
            end
            local missing = {}
            for _, list in ipairs { Gallery.strong, Gallery.calm } do for _, name in ipairs(list) do if not chosen[name] then missing[#missing + 1] = name end end end
            T.equal("GAL-073 chaque scène choisie se compose", table.concat(wrong, " ; "), "")
            T.equal("GAL-073 toutes les scènes y passent", table.concat(missing, ", "), "")
        end
        for _, track in ipairs { "neon", "cathedrale", "nuee" } do
            dbg.gallery_compose("resources/pack/music/" .. track .. ".ogg")
            T.wait(3)
            local done = T.wait_until(function() return state().staged and not state().opening end, 6000)
            T.check("GAL-070 " .. track .. " : un spectacle est écrit et joué", done and state().error == "", state().error)
            local sections = dbg.score_list()
            T.check("GAL-071 " .. track .. " : il suit la structure du morceau", sections >= 4, sections)
            T.equal("GAL-072 " .. track .. " : aucun nœud en erreur", table.concat(node_errors(), " ; "), "")
            T.wait(60)
            shot("compose_" .. track)
            leave()
        end
    end },

    { "Vitrine", function()
        read()
        dbg.gallery_showcase()
        T.wait(2)
        T.check("GAL-080 la vitrine démarre", T.wait_until(function() return not state().opening end, 2400) and state().showcase)
        local first = state().title
        dbg.press("Right")
        T.wait(4)
        T.check("GAL-081 flèche droite : le show suivant", T.wait_until(function() return not state().opening end, 2400) and state().title ~= first, state().title)
        dbg.press("Left")
        T.wait(4)
        T.wait_until(function() return not state().opening end, 2400)
        T.equal("GAL-082 flèche gauche : le précédent", state().title, first)
        dbg.press("Escape")
        T.wait(4)
        T.check("GAL-083 Échap arrête la vitrine", state().shown and not state().showcase and not state().staged)
        dbg.gallery_open(false)
        T.wait(2)
    end },

    { "La fin d'un show", function()     -- elle ne compte plus pour ce qu'on choisit ensuite
        read()
        local function beat() return dbg.get("time", "beat") end
        local function to_the_end() dbg.seek(5000) T.wait(6) end
        play("show", "ignition")
        to_the_end()
        T.check("GAL-090 un show fini rend la galerie", state().shown and not state().staged)
        for _, one in ipairs { { "show", "lumiere" }, { "scene", "steel_ocean" } } do
            local opened = play(one[1], one[2])
            T.wait(30)
            T.check("GAL-091 après lui, " .. one[2] .. " s'ouvre et joue", opened and state().staged and not state().shown and beat() < 1000, state().title .. ", temps " .. beat())
            if one[1] == "show" then to_the_end() end
        end
        leave()

        dbg.gallery_showcase()
        T.wait(2)
        T.wait_until(function() return not state().opening end, 2400)
        local first = state().title
        to_the_end()
        T.check("GAL-092 en vitrine, la fin d'un show ouvre le suivant", T.wait_until(function() return state().title ~= first and not state().opening end, 1800) and state().staged and beat() < 1000, state().title .. ", temps " .. beat())
        local second = state().title
        T.wait(60)
        T.equal("GAL-093 et il reste là", state().title, second)
        dbg.press("Escape")
        T.wait(4)
        dbg.gallery_open(false)
        T.wait(2)
    end },
})
