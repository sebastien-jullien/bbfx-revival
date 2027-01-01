-- v390_welcome.lua — l'accueil de qui vient avec ses lampes : la galerie, les modèles de lumière, leur guide, et la lumière posée
-- sur la partition (LUM-1000 à 1029).
-- BBFX_SHOTS : dossier où garder les captures du parcours, à regarder. Rien n'est envoyé : aucun boîtier n'a d'adresse.

local T = require "tests.harness"

local light = dbg.light
local SHOTS = os.getenv("BBFX_SHOTS")
local RIGS = { "light_elidy_wall", "light_small_concert", "light_tubes" }

local function state() return dbg.gallery_state() end
local function has(list, wanted) for _, one in ipairs(list) do if one == wanted then return true end end return false end
local function shot(name)
    if not SHOTS then return end
    T.wait(8)
    dbg.window_shot(SHOTS .. "/" .. dbg.language() .. "_" .. name .. ".png")
    T.wait(4)
end
local function read()
    dbg.gallery_open(true)
    T.wait_until(function() return state().read end, 1200)
    T.wait(3)
end
--- Les deux langues, et retour à celle d'avant.
local function in_both(action)
    local before = dbg.language()
    for _, code in ipairs { "en", "fr" } do
        dbg.language(code) T.wait(3)
        local ok, err = pcall(action, code)
        if not ok then dbg.language(before) error(err, 0) end
    end
    dbg.language(before) T.wait(3)
end
local function open(name)
    dbg.open_template(name)
    T.wait_until(function() return state().guide ~= nil end, 200)
    T.ready(10)
end
--- Toutes les pages du guide ouvert, lues l'une après l'autre.
local function pages()
    local all = {}
    for page = 1, state().guide.pages do
        all[page] = state().guide
        if page < all[page].pages then dbg.guide_turn(1) T.wait(6) end
    end
    return all
end

return T.parts {
    { "La galerie et le menu", function()
        dbg.new() T.wait(3)
        read()
        shot("galerie_1")
        local s = state()
        T.check("LUM-1000 les modèles sont lus, aucun abîmé", #s.templates >= 23 and #s.broken == 0, #s.templates .. " modèles ; " .. table.concat(s.broken, " ; "))
        local plain, seen = {}, {}
        for _, key in ipairs(s.templates) do
            local one = dbg.gallery_describe("template", key)
            if one.title == key or one.title:find("_") or seen[one.title] or one.about == "" then plain[#plain + 1] = key .. " : " .. one.title end
            seen[one.title] = true
        end
        T.equal("LUM-1001 chacun a un titre qui se lit, à lui seul, et une phrase", table.concat(plain, ", "), "")
        in_both(function(code)
            local found = dbg.gallery_find("elidy")
            T.check("LUM-1002 « elidy » trouve le modèle et ses deux effets, " .. code, has(found, "ELIDY Wall") and has(found, "ELIDY Floor") and has(found, "ELIDY Sun"), table.concat(found, ", "))
        end)
        dbg.gallery_page(4)
        shot("galerie_4")
        dbg.gallery_open(false) T.wait(2)
        T.check("LUM-1003 un modèle a son aperçu animé", (function()
            for _, name in ipairs(RIGS) do if not T.shipped("resources/pack/thumbs/" .. name .. ".jpg") then return false end end
            return true
        end)())
    end },

    { "Le guide de chaque modèle", function()
        for _, name in ipairs(RIGS) do
            dbg.new() T.wait(3)
            dbg.show_panel("Lights", false)
            open(name)
            local s = state()
            T.check("LUM-1004 " .. name .. " : le guide s'ouvre, et le projet joue", s.guide and s.guide.page == 1 and not dbg.timeline_paused(), s.guide and s.guide.title)
            if not s.guide then return end
            T.check("LUM-1005 " .. name .. " : la barre de titre dit son nom", dbg.window_title():find(s.guide.title, 1, true) ~= nil, dbg.window_title())
            T.check("LUM-1006 " .. name .. " : le panneau Lumières attend sa page", not dbg.panel_visible("Lights"))
            local document = dofile("lua/templates/" .. name .. ".lua")
            in_both(function(code)
                dbg.show_panel("Lights", false)
                open(name)
                local all, opened, empty, unknown = {}, true, {}, {}
                for page = 1, state().guide.pages do
                    local one = state().guide
                    all[page] = one
                    if one.panel:find("^Lights") and not dbg.panel_visible("Lights") then opened = false end
                    if one.title == "" or one.text == "" then empty[#empty + 1] = page end
                    -- Un bouton cité par la page porte vraiment ce nom à l'écran.
                    local source = document.guide[page - 1]
                    for _, label in ipairs { "Look for boxes", "Use it", "Add a box", "Send to the lamps", "Choose their box", "Change the model", "Patch sheet", "Locate", "Boxes", "Rig" } do
                        if source and source.text:find(label, 1, true) and not one.text:find(dbg.tr(label), 1, true) then unknown[#unknown + 1] = label end
                    end
                    if code == "fr" and source and (one.text == source.text or one.title == source.title) then unknown[#unknown + 1] = "page " .. page .. " en anglais" end
                    shot(name .. "_" .. page)
                    if page < one.pages then dbg.guide_turn(1) T.wait(6) end
                end
                T.check("LUM-1007 " .. name .. ", " .. code .. " : toutes ses consignes, puis ses groupes et ses essais", #document.guide >= 3 and #all == 1 + #document.guide + #document.extra.nodeEditor.groups + #document.tries and #empty == 0, #all .. " pages, vides : " .. table.concat(empty, ", "))
                T.check("LUM-1008 " .. name .. ", " .. code .. " : la page des boîtiers ouvre le panneau Lumières", opened and all[3].panel == "Lights/Boxes")
                T.check("LUM-1018 " .. name .. ", " .. code .. " : ses branchements lus, le guide referme le panneau qu'il a ouvert", not dbg.panel_visible("Lights"))
                T.equal("LUM-1009 " .. name .. ", " .. code .. " : elle nomme les boutons comme l'écran", table.concat(unknown, ", "), "")
            end)
            dbg.show_panel("Lights", false)
        end
    end },

    { "Les consignes disent les vrais réglages", function()
        dbg.new() T.wait(3)
        open("light_elidy_wall")
        local all = pages()
        local set = all[2].text
        T.check("LUM-1011 la deuxième page règle le PSX9", set:find("PSX9", 1, true) and set:find("1x Big/Wall", 1, true) and set:find("225", 1, true), set)
        local universe = light.rig().universes[1]
        T.check("LUM-1012 l'univers Art-Net dit est celui que le modèle envoie", tonumber(set:match("Artnet%.Universe: (%d+)")) == universe.remote, set:match("Artnet%.Universe: %d+"))
        -- Les adresses de l'installation : une par panneau, comme la feuille de patch les écrit.
        local first, second = set:match("DMX%.Addr: (%d+) .-(%d+) for the one")
        local sheet = light.sheet()
        T.check("LUM-1013 les deux adresses dites sont celles des deux panneaux", first and sheet:find("\n1,[^,]*," .. first .. ",225,") and sheet:find("\n1,[^,]*," .. second .. ",450,"), tostring(first) .. ", " .. tostring(second) .. "\n" .. sheet)
        dbg.set_param("panels", "count", "4") T.wait(6)
        local line = light.patch().lines[1]
        T.check("LUM-1014 quatre panneaux : l'univers 2, comme l'essai le dit", line.last_universe == 2 and all[#all].text:find("universe 2", 1, true) and all[#all].text:find("Artnet.Universe 1", 1, true), all[#all].text)
        dbg.guide_turn(-20) T.wait(4)
        shot("elidy_quatre")
    end },

    { "Le guide part avec son projet", function()
        open("light_tubes")
        T.check("LUM-1015 ouvert", state().guide ~= nil)
        dbg.new() T.wait(4)
        T.check("LUM-1015 un projet neuf : plus de guide", state().guide == nil)
        dbg.open_template("techno") T.wait(12) T.ready(4)
        T.check("LUM-1016 un modèle sans consigne s'ouvre sans guide", state().guide == nil and #T.nodes() > 1)
        dbg.gallery_open(true) T.wait(3)
        dbg.gallery_explain("template", "light_tubes") T.wait(3)
        T.wait_until(function() return state().guide ~= nil end, 200)
        T.check("LUM-1017 la carte de la galerie l'ouvre de même", state().guide and state().guide.title == "Tube Installation" and not state().shown)
        dbg.new() T.wait(4)
    end },

    { "Par de vrais clics", function()
        dbg.run_ui_tests("ui_welcome")
        T.wait(2)
        local r = {}
        T.wait_until(function() r = dbg.ui_tests_result() return r.done end, 12000)
        T.check("LUM-1010 et LUM-1020 la recherche, le guide et la partition, à la souris", r.done and r.tested == 2 and #r.failed == 0, tostring(r.tested) .. " ; " .. table.concat(r.failed or {}, " ; "))
    end },

    { "La lumière d'une section", function()
        dbg.new() T.wait(3)
        light.store_look("Plein") light.store_look("Bas")
        bbfx.score.write({ { name = "Verse", bars = 4 }, { name = "Chorus", bars = 4 } }, { { "look:Plein", section = "Verse", bar = 2 }, { "blackout:on", section = "Chorus", bar = 1 } })
        T.wait(3)
        dbg.score_edit("duplicate", 1) T.wait(3)
        local cues, own = dbg.score_json().cues, 0
        for _, cue in ipairs(cues) do if cue.section == "Verse 2" and cue.action == "look:Plein" and cue.beat == 4 then own = own + 1 end end
        T.check("LUM-1021 une section copiée garde ses états", #cues == 3 and own == 1, dbg.score_text())
        dbg.undo() T.wait(3)
        T.equal("LUM-1022 Ctrl+Z retire la copie et les siens", #dbg.score_json().cues, 2)
        light.rename_look("Plein", "Feu") T.wait(2)
        T.check("LUM-1023 un état renommé l'est aussi sur la partition", dbg.score_text():find("look:Feu", 1, true) ~= nil, dbg.score_text())
        dbg.new() T.wait(3)
    end },
}
