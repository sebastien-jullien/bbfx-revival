-- v360_matrix.lua — chaque effet, chaque scène et chaque section de chaque show, l'un après l'autre
-- (OBJ-360-530, 531, 533, 540 à 542, 616, 811).
--
-- BBFX_SHOTS : dossier où garder une image de chaque contenu.
-- BBFX_CONTENT : les seuls effets et scènes à contrôler, « ink_drops,ink_on_paper » ; BBFX_TRACK : 1, 2 ou 3, le morceau joué.

local T = require "tests.harness"

local SHOTS = os.getenv("BBFX_SHOTS")
local TRACKS = { "resources/pack/music/ignition.ogg", "resources/pack/music/nuee.ogg", "resources/pack/music/organique.ogg" }
local COMMANDS = { "Energy", "Speed", "Density", "Color", "Camera", "Light", "Deform", "Surprise" }

local ONLY, TRACK = os.getenv("BBFX_CONTENT"), tonumber(os.getenv("BBFX_TRACK") or "")
local function asked(key) return not ONLY or ("," .. ONLY .. ","):find("," .. key .. ",", 1, true) end
local function track_of(i) return TRACKS[TRACK or i % #TRACKS + 1] end

local function node_errors()
    local bad = {}
    for _, name in ipairs(T.nodes()) do
        local why = dbg.node_error(name)
        if why ~= "" then table.insert(bad, name .. ": " .. why) end
    end
    return table.concat(bad, " ; ")
end

local function keep(name)
    if not SHOTS then return end
    dbg.screenshot(SHOTS .. "/" .. name .. ".png")
    T.wait(2)
end

--- Les coups de musique mal montés : un coup multiplie sa commande, une somme additionne. Sans quoi une commande à 0 n'éteint rien.
local function wrong_hits()
    local bad = {}
    for _, name in ipairs(T.nodes()) do
        local wanted = name:find("hit [^ ]+ ") and { "operation", "multiply" } or name:find("sum [^ ]+ ") and { "mode", "sum" }
        local feeder = name:find("^x ") or name:find("_x ")         -- un nœud d'échelle porte le nom de ce qu'il alimente
        if wanted and not feeder and dbg.get_param(name, wanted[1]) ~= wanted[2] then table.insert(bad, name) end
    end
    return table.concat(bad, ", ")
end

--- Les commandes d'un contenu posé : { nom, valeur }, dans l'ordre.
local function commands(node)
    local list = {}
    for _, param in ipairs(dbg.param_defs(node)) do
        if param.name == "knobs" then
            for name in (dbg.get_param(node, "knobs") or ""):gmatch("([^=;]+)=") do table.insert(list, (name:gsub("^%s+", ""))) end
        end
    end
    return list
end

--- Ce que le contenu posé demande et que le graphe n'a pas : une commande reliée à une entrée qui n'existe pas ne ferait rien, sans un mot.
local function refused()
    local bad = {}
    for id = 1, 600 do
        local info = dbg.preset_info(id)
        for _, problem in ipairs(info and info.problems or {}) do table.insert(bad, problem) end
    end
    return table.concat(bad, " ; ")
end

local function contents()
    dbg.gallery_open(true)
    T.wait_until(function() return dbg.gallery_state().read end, 600)
    local state = dbg.gallery_state()
    dbg.gallery_open(false)
    return state
end

local function open_stage(track)
    dbg.new()
    T.wait(6)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.music_load(track)
    T.wait(2)           -- le morceau s'ouvre entre deux images
    dbg.music_wait()
    T.wait(2)
end

--- La même partie, rejouée à l'identique depuis le battement 94 : `times` images réduites, une toutes les `every` images.
local function replay(name, every, times)
    times = times or 4
    dbg.replay(94)
    local shots = {}
    for i = 1, times do
        T.wait(every or 10)
        shots[i] = dbg.image_stats()
        if i == times and name then keep(name) end
    end
    dbg.replay()
    return shots
end

--- La différence la plus forte entre deux images réduites : des clartés de 0 à 255. Deux passages identiques en donnent 0 ou 1.
local function gap(a, b)
    local most = 0
    for i = 1, #a do most = math.max(most, math.abs(a[i] - b[i])) end
    return most
end

local function widest(a, b)
    local most = 0
    for i = 1, #a do most = math.max(most, gap(a[i].thumb, b[i].thumb)) end
    return most
end

return T.parts({
    { "Presets rangés", function()
        dbg.new()
        dbg.performance_mode(false)
        dbg.show_panel("Preset Browser", true)
        T.wait_until(function() return dbg.preset_groups() ~= nil end, 600)
        local groups = dbg.preset_groups() or {}
        T.equal("MTX-001 quatre-vingt-trois effets", groups.Effects, 83)
        T.equal("MTX-002 cinquante scènes", groups.Scenes, 50)
        T.check("MTX-003 les anciens presets sont tous là, à part", (groups.Classics or 0) >= 99, groups.Classics)
        dbg.preset_search("laser")
        T.wait(4)
        if SHOTS then dbg.window_shot(SHOTS .. "/navigateur_de_presets.png") T.wait(3) end
        dbg.preset_search("")
    end },
    { "Familles", function()
        local families, wanted = {}, { Tunnels = 4, Worlds = 3, Fluids = 4, ["Point Clouds"] = 3, ["Live Camera"] = 2, Graphic = 4, Light = 21 }
        for _, family in ipairs({ "Swarms", "Particles", "Video", "Sculpted Shapes", "Ribbons and Text", "Deformations", "Picture" }) do wanted[family] = 6 end
        for _, key in ipairs(contents().effects) do
            local family = dbg.gallery_describe("effect", key).family
            families[family] = (families[family] or 0) + 1
        end
        local count = 0
        for family, effects in pairs(families) do
            count = count + 1
            T.equal("MTX-014 famille « " .. family .. " »", effects, wanted[family])
        end
        T.equal("MTX-015 quatorze familles", count, 14)
    end },
    { "Effets", shared = true, function()
        for i, key in ipairs(contents().effects) do if asked(key) and T.mine() then
            open_stage(track_of(i))
            -- Une image ou une lumière agit sur ce qui est déjà là : trois objets l'attendent.
            for place, mesh in ipairs({ "horse_head.mesh", "torus_knot.mesh", "lion_head.mesh" }) do
                local name = "sujet" .. place
                dbg.create_with_param("SceneObjectNode", name, "mesh_file", mesh)
                T.wait(1)
                dbg.set(name, "position.x", (place - 2) * 52)
                dbg.set(name, "position.z", -30)
            end
            dbg.preset(key)
            T.wait(12)
            T.ready()
            local knobs = commands(key .. "_controls")
            T.check("MTX-010 " .. key .. " : trois à six réglages", #knobs >= 3 and #knobs <= 6, #knobs)
            local heard, again = replay("effet_" .. key, 4, 12), replay(nil, 4, 12)     -- assez serré pour ne manquer aucun coup
            local after = heard[12]
            T.equal("MTX-011 " .. key .. " : sans erreur", node_errors(), "")
            T.equal("MTX-018 " .. key .. " : tous ses liens existent", refused(), "")
            T.equal("MTX-017 " .. key .. " : ses coups de musique suivent leur commande", wrong_hits(), "")
            T.check("MTX-012 " .. key .. " : se voit", after.busy > 0.005, string.format("%.3f", after.busy))
            T.check("MTX-016 " .. key .. " : la même partie rend la même image", widest(heard, again) <= 1, widest(heard, again))
            bbfx.music.unload()         -- le même passage, au même tempo, sans le son
            T.wait(2)
            local silent = replay(nil, 4, 12)
            T.check("MTX-013 " .. key .. " : réagit à la musique", widest(heard, silent) >= 6, widest(heard, silent))
        end end
    end },
    { "Scènes", shared = true, function()
        for i, key in ipairs(contents().scenes) do if asked(key) and T.mine() then
            open_stage(track_of(i))
            dbg.preset(key)
            T.wait(14)
            T.ready()
            local controls = key .. "_controls"
            T.equal("MTX-020 " .. key .. " : les huit mêmes commandes", table.concat(commands(controls), " "), table.concat(COMMANDS, " "))
            dbg.seek(96)
            dbg.music_play()
            T.wait(40)
            T.equal("MTX-021 " .. key .. " : sans erreur", node_errors(), "")
            T.equal("MTX-027 " .. key .. " : tous ses liens existent", refused(), "")
            T.equal("MTX-026 " .. key .. " : ses coups de musique suivent leur commande", wrong_hits(), "")
            local first = dbg.image_stats()
            T.check("MTX-022 " .. key .. " : se voit", first.busy > 0.02, string.format("%.3f", first.busy))
            dbg.music_pause()
            local once, twice = replay(), replay()
            T.check("MTX-025 " .. key .. " : la même partie rend la même image", widest(once, twice) <= 1, widest(once, twice))
            -- Quatre jeux de couleurs, bien différents deux à deux.
            local looks = {}
            for set = 0, 3 do
                dbg.set(controls, "color", set / 3)
                T.wait(8)
                looks[set + 1] = replay(string.format("scene_%s_%d", key, set + 1), 20)
            end
            local nearest = 255
            for a = 1, 3 do for b = a + 1, 4 do nearest = math.min(nearest, widest(looks[a], looks[b])) end end
            T.check("MTX-023 " .. key .. " : quatre variantes de couleur", nearest >= 10, nearest)
            -- Chaque commande change l'image.
            for _, command in ipairs(COMMANDS) do
                local port = command:lower()
                if port ~= "color" then
                    local every = (port == "speed" or port == "deform") and 24 or 10      -- un mouvement se juge sur la durée
                    dbg.set(controls, port, 0)
                    local low = replay(nil, every)
                    dbg.set(controls, port, 1)
                    local high = replay(nil, every)
                    dbg.set(controls, port, port == "surprise" and 0 or 0.5)
                    T.check("MTX-024 " .. key .. " : « " .. command .. " » se voit", widest(low, high) >= 12, widest(low, high))
                end
            end
        end end
    end },
    { "Shows", shared = true, function()
        for _, key in ipairs(contents().shows) do if T.mine() then
            dbg.show_open(key, false)
            T.wait(20)
            T.wait_until(function() return dbg.music_info().ready end, 900)
            dbg.performance_mode(true)
            T.equal("MTX-030 " .. key .. " : sans erreur à l'ouverture", node_errors(), "")
            T.equal("MTX-034 " .. key .. " : ses coups de musique suivent leur commande", wrong_hits(), "")
            T.equal("MTX-035 " .. key .. " : tous ses liens et réglages existent", table.concat(dbg.load_problems(), " ; "), "")
            local sections = dbg.score_json().sections or {}
            T.check("MTX-031 " .. key .. " : sa partition", #sections >= 4 or key == "regie", #sections)
            for _, section in ipairs(sections) do
                dbg.seek((section.bar + section.bars / 2) * 4)
                dbg.music_play()
                T.wait(24)
                local picture = dbg.image_stats()
                keep(string.format("show_%s_%03d", key, section.bar))
                dbg.music_pause()
                T.check(string.format("MTX-032 %s, « %s » : se voit", key, section.name), picture.busy > 0.01, string.format("%.3f", picture.busy))
                local wrong = node_errors()
                if wrong ~= "" then T.check(string.format("MTX-033 %s, « %s » : sans erreur", key, section.name), false, wrong) end
            end
        end end
        dbg.new()
        T.wait(6)
    end },
})
