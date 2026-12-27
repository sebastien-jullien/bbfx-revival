-- v360_matrix.lua — chaque effet, chaque scène et chaque section de chaque show, l'un après l'autre
-- (OBJ-360-530, 531, 533, 540 à 542, 616, 811).
--
-- BBFX_SHOTS : dossier où garder une image de chaque contenu.

local T = require "tests.harness"

local SHOTS = os.getenv("BBFX_SHOTS")
local TRACKS = { "resources/pack/music/ignition.ogg", "resources/pack/music/nuee.ogg", "resources/pack/music/organique.ogg" }
local COMMANDS = { "Energy", "Speed", "Density", "Color", "Camera", "Light", "Deform", "Surprise" }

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
    dbg.music_wait()
    T.wait(4)
end

--- La différence la plus forte entre deux images réduites.
local function gap(a, b)
    local most = 0
    for i = 1, #a do most = math.max(most, math.abs(a[i] - b[i])) end
    return most
end

return T.parts({
    { "Presets rangés", function()
        dbg.new()
        dbg.performance_mode(false)
        dbg.show_panel("Preset Browser", true)
        T.wait_until(function() return dbg.preset_groups() ~= nil end, 600)
        local groups = dbg.preset_groups() or {}
        T.equal("MTX-001 quarante-huit effets", groups.Effects, 48)
        T.equal("MTX-002 vingt scènes", groups.Scenes, 20)
        T.check("MTX-003 les anciens presets sont tous là, à part", (groups.Classics or 0) >= 99, groups.Classics)
        dbg.preset_search("laser")
        T.wait(4)
        if SHOTS then dbg.window_shot(SHOTS .. "/navigateur_de_presets.png") T.wait(3) end
        dbg.preset_search("")
    end },
    { "Effets", function()
        local families = {}
        for i, key in ipairs(contents().effects) do
            local about = dbg.gallery_describe("effect", key)
            families[about.family] = (families[about.family] or 0) + 1
            open_stage(TRACKS[i % #TRACKS + 1])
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
            local knobs = commands(key .. "_controls")
            T.check("MTX-010 " .. key .. " : trois à six réglages", #knobs >= 3 and #knobs <= 6, #knobs)
            dbg.seek(96)
            dbg.music_play()
            T.wait(30)
            local before = dbg.image_stats()
            T.wait(40)
            local after = dbg.image_stats()
            keep("effet_" .. key)
            dbg.music_pause()
            T.equal("MTX-011 " .. key .. " : sans erreur", node_errors(), "")
            T.check("MTX-012 " .. key .. " : se voit", after.busy > 0.005, string.format("%.3f", after.busy))
            T.check("MTX-013 " .. key .. " : bouge avec la musique", gap(before.thumb, after.thumb) > 0.008, string.format("%.3f", gap(before.thumb, after.thumb)))
        end
        local count = 0
        for family, effects in pairs(families) do
            count = count + 1
            T.equal("MTX-014 famille « " .. family .. " »", effects, 6)
        end
        T.equal("MTX-015 huit familles", count, 8)
    end },
    { "Scènes", function()
        for i, key in ipairs(contents().scenes) do
            open_stage(TRACKS[i % #TRACKS + 1])
            dbg.preset(key)
            T.wait(14)
            local controls = key .. "_controls"
            T.equal("MTX-020 " .. key .. " : les huit mêmes commandes", table.concat(commands(controls), " "), table.concat(COMMANDS, " "))
            dbg.seek(96)
            dbg.music_play()
            T.wait(40)
            T.equal("MTX-021 " .. key .. " : sans erreur", node_errors(), "")
            local first = dbg.image_stats()
            T.check("MTX-022 " .. key .. " : se voit", first.busy > 0.02, string.format("%.3f", first.busy))
            dbg.music_pause()
            -- Quatre jeux de couleurs, bien différents deux à deux.
            local looks = {}
            for set = 0, 3 do
                dbg.set(controls, "color", set / 3)
                T.wait(8)
                looks[set + 1] = dbg.image_stats().thumb
                keep(string.format("scene_%s_%d", key, set + 1))
            end
            local nearest = 1
            for a = 1, 3 do for b = a + 1, 4 do nearest = math.min(nearest, gap(looks[a], looks[b])) end end
            T.check("MTX-023 " .. key .. " : quatre variantes de couleur", nearest > 0.02, string.format("%.3f", nearest))
            -- Chaque commande change l'image.
            for _, command in ipairs(COMMANDS) do
                local port = command:lower()
                if port ~= "color" then
                    dbg.set(controls, port, 0)
                    dbg.seek(96)
                    dbg.music_play()
                    T.wait(16)
                    local low = dbg.image_stats().thumb
                    dbg.music_pause()
                    dbg.set(controls, port, 1)
                    dbg.seek(96)
                    dbg.music_play()
                    T.wait(16)
                    local high = dbg.image_stats().thumb
                    dbg.music_pause()
                    dbg.set(controls, port, port == "surprise" and 0 or 0.5)
                    T.check("MTX-024 " .. key .. " : « " .. command .. " » se voit", gap(low, high) > 0.01, string.format("%.3f", gap(low, high)))
                end
            end
        end
    end },
    { "Shows", function()
        for _, key in ipairs(contents().shows) do
            dbg.show_open(key, false)
            T.wait(20)
            T.wait_until(function() return dbg.music_info().ready end, 900)
            dbg.performance_mode(true)
            T.equal("MTX-030 " .. key .. " : sans erreur à l'ouverture", node_errors(), "")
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
        end
        dbg.new()
        T.wait(6)
    end },
})
