-- v390_desk.lua — le pupitre de lumière : gestes, looks, partition, pads, OSC, prises, export, projet, accord, parc et panneau
-- (LUM-1100 à 1205, LUM-930 à 969 : les défauts relevés à la relecture, LUM-970 à 999 : ceux du panneau).
-- BBFX_SHOTS : dossier où garder les captures du panneau, dans les deux langues, à regarder.
--
-- Rien ne part ailleurs que vers 127.0.0.1, sur un port à part : `dbg.light.routes` refuse toute autre adresse, et l'envoi aussi.
-- BBFX_STUDIO : le programme de l'essai à un second Studio.

local T = require "tests.harness"

local light = dbg.light
local shots = os.getenv("BBFX_SHOTS")
local PROJECT = T.tmp("pupitre.bbfx-project")
dbg.dmx.reach("local")
if dbg.dmx.port() == 6454 then dbg.dmx.port(47710) end

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(name, values, kind)
    dbg.create(kind or "FixtureNode", name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(2)
end
--- Un projet neuf avec deux groupes d'appareils, quatre et deux.
local function fresh(empty)
    dbg.replay()
    dbg.timeline_paused(true)
    dbg.new()
    T.wait(4)
    light.routes {}
    if empty then return end
    add("Face", { count = 4 })
    add("Contre", { count = 2 })
end
local function sum(universe)
    local total = 0
    for _, v in ipairs(light.shown(universe or 1)) do total = total + v end
    return total
end
--- Laisse passer deux images : l'une calcule, l'autre montre.
local function settle() T.frames(3) end
local function state()
    local d = light.desk()
    return string.format("maître %.2f noir %s gel %s éclat %s", d.master, d.blackout, d.frozen, d.flash)
end
local function shot(name)
    if not shots then return end
    T.wait(6)
    dbg.window_shot(shots .. "/pupitre_" .. name .. ".png")
    T.wait(4)
end
local function has(list, wanted)
    for _, one in ipairs(list) do if one == wanted then return true end end
    return false
end
--- Un vrai export de deux temps, relu en entier. `during` : ce que quelqu'un fait pendant ce temps.
local function film(during)
    local folder, all = T.tmp("pupitre_film"), {}
    T.remove_folder(folder)
    T.check("LUM-942 l'export commence", dbg.export_part { target = folder, width = 160, height = 90, fps = 30, from = 8, to = 10 }, dbg.export_error())
    T.wait_until(function() return dbg.export_frames() > 3 end, 600)
    if during then during() end
    T.wait_until(function() return not dbg.exporting() end, 3000) T.wait(3)
    for i = 1, 30 do
        local file = io.open(string.format("%s/frame_%06d.png", folder, i), "rb")
        if file then all[#all + 1] = file:read("a") file:close() end
    end
    T.remove_folder(folder)
    return table.concat(all), #all
end
local function where(list, name) for _, one in ipairs(list) do if one.name == name then return one end end end

--- Une archive sans compression, comme un fichier MVR.
local function box(files)
    local function crc(text)
        local sum = 0xFFFFFFFF
        for i = 1, #text do
            sum = sum ~ text:byte(i)
            for _ = 1, 8 do sum = sum & 1 == 1 and sum >> 1 ~ 0xEDB88320 or sum >> 1 end
        end
        return ~sum & 0xFFFFFFFF
    end
    local body, list, at = {}, {}, 0
    for _, one in ipairs(files) do
        local fixed = string.pack("<I2I2I2I2I2I4I4I4I2I2", 20, 0, 0, 0, 0x5C21, crc(one[2]), #one[2], #one[2], #one[1], 0)
        body[#body + 1] = "PK\3\4" .. fixed .. one[1] .. one[2]
        list[#list + 1] = "PK\1\2" .. string.pack("<I2", 20) .. fixed .. string.pack("<I2I2I2I4I4", 0, 0, 0, 0, at) .. one[1]
        at = at + #body[#body]
    end
    local index = table.concat(list)
    return table.concat(body) .. index .. "PK\5\6" .. string.pack("<I2I2I2I2I4I4I2", 0, 0, #files, #files, #index, at, 0)
end

return T.parts {
    { "Les gestes", function()
        fresh()
        T.equal("LUM-1100 un projet neuf : tout ouvert, rien d'envoyé", state() .. tostring(light.desk().sending), "maître 1.00 noir false gel false éclat falsefalse")
        T.near("LUM-1101 quatre éclats par seconde d'office", light.desk().limit, 4, 0)
        light.play("blackout")
        T.check("LUM-1102 noir, puis retour", light.desk().blackout and light.play("blackout") and not light.desk().blackout)
        light.play("blackout:on") light.play("blackout:on")
        T.check("LUM-1103 un ordre écrit en entier ne bascule pas", light.desk().blackout)
        light.play("blackout:off") light.play("freeze") light.play("master:0.4")
        T.equal("LUM-1104 gel et maître", state(), "maître 0.40 noir false gel true éclat false")
        light.play("master:7")
        T.near("LUM-1105 le maître ne dépasse pas le plein", light.desk().master, 1, 0)
        T.check("LUM-1106 un geste illisible est refusé et ne change rien",
            not light.play("master:fort") and not light.play("look:absent") and not light.play("autre") and light.desk().master == 1)
        light.play("freeze:off") light.play("flash:2")
        T.check("LUM-1107 un éclat de deux temps commence", light.desk().flash)
        T.check("LUM-1108 et finit de lui-même, même en pause", T.wait_until(function() return not light.desk().flash end, 400))
        light.play("flash:on") T.wait(30)
        T.check("LUM-1109 tenu, il dure", light.desk().flash and light.play("flash:off") and not light.desk().flash)
        T.check("LUM-1110 bbfx.light écrit les mêmes gestes", bbfx.light("blackout:on") and light.desk().blackout and bbfx.light("blackout:off") and not bbfx.light("rien"))
    end },

    { "Ce que reçoivent les lampes", function()
        fresh()
        set("Face", { dimmer = 1 }) set("Contre", { dimmer = 1 })
        settle()
        local full = sum()
        T.check("LUM-1112 les lampes ont des valeurs", full > 0, full)
        light.play("blackout:on") settle()
        T.check("LUM-1113 le noir baisse les canaux", sum() < full, sum() .. " sur " .. full)
        for _, name in ipairs { "Face", "Contre" } do T.equal("LUM-1113 et n'allume plus aucun faisceau : " .. name, #light.output(name).beams, 0) end
        light.play("blackout:off") light.play("master:0.5") settle()
        local half = sum()
        T.check("LUM-1114 à demi, moins qu'en plein et plus que rien", half < full and half > 0, half .. " sur " .. full)
        light.play("master:1")
        set("Face", { dimmer = 0 }) set("Contre", { dimmer = 0 }) settle()
        local off = sum()
        light.play("flash:on") settle()
        T.check("LUM-1115 l'éclat allume même un gradateur à zéro", sum() > off, sum() .. " contre " .. off)
        light.play("flash:off")
    end },

    { "Les looks", function()
        fresh()
        set("Face", { dimmer = 1, ["color.r"] = 1, ["color.g"] = 0, ["color.b"] = 0 }) settle()
        light.store_look("Rouge")
        set("Face", { dimmer = 0.2, ["color.r"] = 0, ["color.b"] = 1 }) settle()
        light.store_look("Bleu")
        T.equal("LUM-1120 deux looks", table.concat(light.looks(), ","), "Rouge,Bleu")
        T.equal("LUM-1121 le dernier gardé est celui qui joue", light.look(), "Bleu")
        light.play("look:Rouge@0") settle()
        T.near("LUM-1122 rappelé d'un coup", dbg.get("Face", "dimmer"), 1, 1e-4)
        light.play("look:Bleu@4")
        local seen = {}
        T.check("LUM-1123 en fondu", T.wait_until(function() seen[#seen + 1] = dbg.get("Face", "dimmer") return math.abs(seen[#seen] - 0.2) < 1e-3 end, 600))
        local worst = 0
        for i = 2, #seen do worst = math.max(worst, seen[i] - seen[i - 1]) end
        T.check("LUM-1124 sans à-coup ni retour", worst < 1e-4 and #seen > 10, worst)
        light.rename_look("Bleu", "Nuit")
        T.check("LUM-1125 renommé", has(light.looks(), "Nuit") and light.look() == "Nuit")
        light.rename_look("Nuit", "Rouge")
        T.check("LUM-1126 un nom pris est refusé", has(light.looks(), "Nuit"))
        light.remove_look("Rouge")
        T.equal("LUM-1127 retiré", table.concat(light.looks(), ","), "Nuit")
        dbg.undo() T.wait(2)
        T.equal("LUM-1128 Ctrl+Z le rend", table.concat(light.looks(), ","), "Rouge,Nuit")
        dbg.rename("Face", "Avant") T.wait(3)
        light.play("look:Rouge@0") settle()
        T.near("LUM-1129 un nœud renommé reste dans ses looks", dbg.get("Avant", "dimmer"), 1, 1e-4)
        T.check("LUM-1130 un look a sa vignette", light.rig().lookPictures and #light.rig().lookPictures.Rouge == 6)
    end },

    { "Deux temps, quatre temps", timed = true, function()
        fresh()
        local function lasts(id, order, done, beats)
            local from = dbg.steady()
            light.play(order)
            T.wait_until(done, 600)
            T.timed(id, math.abs(dbg.steady() - from - beats * 60 / dbg.tempo()) < 0.3, dbg.steady() - from)
        end
        lasts("LUM-1108 un éclat dure ses deux temps", "flash:2", function() return not light.desk().flash end, 2)
        set("Face", { dimmer = 0.2 }) settle() light.store_look("Bas")
        set("Face", { dimmer = 1 }) settle()
        lasts("LUM-1123 un fondu, ses quatre temps", "look:Bas@4", function() return math.abs(dbg.get("Face", "dimmer") - 0.2) < 1e-3 end, 4)
    end },

    { "Dans la partition", function()
        fresh()
        set("Face", { dimmer = 1 }) light.store_look("Plein")
        set("Face", { dimmer = 0.1 }) light.store_look("Bas")
        bbfx.score.write({ { name = "Intro", bars = 4 }, { name = "Drop", bars = 4 } }, {
            { "look:Bas@0", section = "Intro", bar = 1 }, { "blackout:on", section = "Intro", bar = 4 },
            { "blackout:off", section = "Drop", bar = 1 }, { "look:Plein@0", section = "Drop", bar = 1 }, { "flash:1", section = "Drop", bar = 3 },
        })
        T.wait(3)
        local function at(beat) dbg.seek(beat) T.wait(4) return light.desk(), dbg.get("Face", "dimmer") end
        local d, level = at(2)
        T.check("LUM-1135 au début : le look de l'intro", not d.blackout and math.abs(level - 0.1) < 1e-3, level)
        T.check("LUM-1136 à la quatrième mesure : le noir", at(13).blackout)
        d, level = at(18)
        T.check("LUM-1137 au drop : la lumière revient, plein feu", not d.blackout and math.abs(level - 1) < 1e-3, level)
        T.check("LUM-1138 revenir en arrière remet le noir", at(14).blackout)
        dbg.seek(14) dbg.timeline_paused(false)
        T.wait_until(function() return dbg.show_state().beat > 16.4 end, 600)
        T.check("LUM-1139 joué, le noir se lève à son temps", not light.desk().blackout)
        dbg.timeline_paused(true) T.wait(2)
        T.near("LUM-1140 et le look suit", dbg.get("Face", "dimmer"), 1, 1e-3)
        dbg.timeline_paused(false) dbg.seek(23.5)
        local lit = T.wait_until(function() return light.desk().flash end, 200)
        T.check("LUM-1141 l'éclat part à son temps", lit and dbg.show_state().beat >= 24, dbg.show_state().beat)
        T.wait_until(function() return dbg.show_state().beat > 25.3 end, 400)
        T.check("LUM-1142 et s'éteint un temps après", not light.desk().flash)
        dbg.timeline_paused(true)
        bbfx.score.write({ { name = "Seule", bars = 4 } }, {}) T.wait(2)
        light.play("blackout:on") dbg.seek(1) T.wait(3)
        T.check("LUM-1143 un noir fait à la main reste quand la partition n'en écrit pas", light.desk().blackout)
    end },

    { "Les pads", function()
        fresh()
        set("Face", { dimmer = 1 }) light.store_look("Plein")
        set("Face", { dimmer = 0 }) light.store_look("Vide")
        dbg.trigger_set_action(0, 0, "blackout") dbg.trigger_set_action(0, 1, "look:Plein@0") dbg.trigger_set_action(0, 2, "look:Vide@0")
        dbg.trigger_set_action(0, 3, "freeze")
        T.wait(2)
        dbg.trigger_fire(0, 0) T.wait(2)
        T.check("LUM-1145 le pad fait le noir et s'allume", light.desk().blackout and dbg.trigger_active(0, 0))
        light.play("blackout:off", true) T.wait(2)
        T.check("LUM-1146 levé d'ailleurs, le pad s'éteint", not dbg.trigger_active(0, 0))
        dbg.trigger_fire(0, 1) T.wait(2)
        T.check("LUM-1147 un pad rappelle un look", math.abs(dbg.get("Face", "dimmer") - 1) < 1e-3 and dbg.trigger_active(0, 1) and not dbg.trigger_active(0, 2))
        dbg.trigger_fire(0, 2) T.wait(2)
        T.check("LUM-1148 un seul pad de look est allumé", not dbg.trigger_active(0, 1) and dbg.trigger_active(0, 2))
        dbg.trigger_fire(0, 3) dbg.trigger_fire(0, 0) T.wait(2)
        T.check("LUM-1149 gel et noir ensemble", light.desk().frozen and light.desk().blackout)
        dbg.panic_all() T.wait(3)
        T.check("LUM-1150 PANIC ALL : le noir, sans gel ni éclat", light.desk().blackout and not light.desk().frozen and not light.desk().flash, state())
        dbg.undo() T.wait(3)
        T.check("LUM-1151 Ctrl+Z rend le pupitre d'avant", light.desk().frozen, state())
        light.play("blackout:off", true) light.play("freeze:off", true)
        dbg.press("B", "ctrl+shift") T.wait(3)
        T.check("LUM-1152 Ctrl+Maj+B fait le noir", light.desk().blackout, state())
        dbg.press("B", "ctrl+shift") T.wait(3)
        T.check("LUM-1153 et le lève", not light.desk().blackout, state())
    end },

    { "Par l'OSC", function()
        fresh()
        set("Face", { dimmer = 1 }) light.store_look("Plein feu")
        set("Face", { dimmer = 0 }) settle()
        add("osc", { port = 9147 }, "OscInputNode")
        T.wait(10)
        local to = "127.0.0.1:9147"
        local function told(check) return T.wait_until(check, 120) end
        bbfx.osc.send(to, "/bbfx/light/master", 0.25)
        T.check("LUM-1155 le maître", told(function() return math.abs(light.desk().master - 0.25) < 1e-4 end), state())
        bbfx.osc.send(to, "/bbfx/light/blackout", 1.0)
        T.check("LUM-1156 le noir par un bouton tenu", told(function() return light.desk().blackout end))
        bbfx.osc.send(to, "/bbfx/light/blackout", 0.0)
        T.check("LUM-1157 relâché, il se lève", told(function() return not light.desk().blackout end))
        bbfx.osc.send(to, "/bbfx/light/freeze")
        T.check("LUM-1158 sans valeur, l'inverse", told(function() return light.desk().frozen end))
        bbfx.osc.send(to, "/bbfx/light/look/Plein feu@0", 1.0)
        T.check("LUM-1159 un look par son nom", told(function() return dbg.get("Face", "dimmer") > 0.99 end))
    end },

    { "Dans une prise", function()
        fresh()
        local file = T.tmp("pupitre.bbfx-session")
        set("Face", { dimmer = 1 }) light.store_look("Plein")
        set("Face", { dimmer = 0 }) light.store_look("Vide") settle()
        light.play("master:0.8")
        dbg.seek(0) dbg.timeline_paused(false) T.wait(3)
        T.check("LUM-1160 la prise commence", dbg.take_record(file))
        T.wait(30) light.play("look:Plein@0", true) T.wait(30) light.play("blackout", true) T.wait(30) light.play("blackout", true)
        light.play("master:0.5", true) T.wait(30)
        dbg.take_finish() dbg.timeline_paused(true) T.wait(2)
        local input, text = assert(io.open(file, "r")), nil
        text = input:read("a") input:close()
        T.check("LUM-1161 les gestes y sont, écrits en entier", text:find('"look:Plein@0"', 1, true) and text:find('"blackout:on"', 1, true) and text:find('"blackout:off"', 1, true)
            and text:find('"master:0.5"', 1, true) and text:find('"lights"', 1, true))
        light.play("master:0.1") light.play("look:Plein@0") light.play("freeze:on") T.wait(2)
        dbg.take_play(file) T.wait(2)
        T.check("LUM-1162 rejouée, elle remet le pupitre de son départ", math.abs(light.desk().master - 0.8) < 1e-3 and not light.desk().frozen and light.look() == "Vide", state() .. " " .. light.look())
        local dark, lit
        T.wait_until(function()
            dark = dark or light.desk().blackout
            lit = lit or (dark and not light.desk().blackout)
            return not dbg.take_state().playing
        end, 900)
        T.check("LUM-1163 puis refait les gestes", dark and lit and light.look() == "Plein" and math.abs(light.desk().master - 0.5) < 1e-3, state() .. " " .. light.look())
        os.remove(file)
    end },

    { "Pendant un export", function()
        fresh()
        set("Face", { dimmer = 1 }) light.store_look("Plein")
        set("Face", { dimmer = 0.3 }) settle()
        bbfx.score.write({ { name = "Seule", bars = 4 } }, { { "look:Plein@1", section = "Seule", bar = 1 } }) T.wait(2)
        dbg.seek(8) T.wait(2)
        set("Face", { dimmer = 0.3 })
        light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
        light.allow(true)
        local sent = dbg.dmx.packets()
        T.check("LUM-1164 avant l'export, l'envoi marche", T.wait_until(function() return dbg.dmx.packets() > sent + 5 end, 200), dbg.dmx.packets() - sent)
        light.play("blackout:on") light.play("master:0.6") T.wait(2)
        local folder = T.tmp("pupitre_images")
        T.remove_folder(folder)
        T.check("LUM-1165 l'export commence", dbg.export_start(folder, 160, 90, 30, 20), dbg.export_error())
        T.wait_until(function() return dbg.export_frames() > 5 end, 600)
        T.check("LUM-1166 le pupitre y est neutre", not light.desk().blackout and light.desk().master == 1, state())
        -- Les derniers noirs partent dans la première demi-seconde.
        local from, whole = dbg.steady(), 0
        T.wait_until(function() return dbg.steady() - from > 0.6 or not dbg.exporting() end, 3000)
        sent, from = dbg.dmx.packets(), dbg.steady()
        T.wait_until(function() whole = dbg.steady() - from return whole > 1 or not dbg.exporting() end, 3000)
        T.check("LUM-1167 et rien ne part vers les lampes, sur le câble non plus", whole > 0.3 and dbg.dmx.packets() == sent and not light.desk().reach, string.format("%d paquets en %.1f s", dbg.dmx.packets() - sent, whole))
        dbg.export_stop()
        T.wait_until(function() return not dbg.exporting() end, 1200) T.wait(3)
        T.check("LUM-1168 puis il redevient comme avant", light.desk().blackout and math.abs(light.desk().master - 0.6) < 1e-3, state())
        T.near("LUM-1169 les appareils aussi", dbg.get("Face", "dimmer"), 0.3, 1e-3)
        light.allow(false)
        T.remove_folder(folder)
    end },

    { "Tenu, à durée, éteint", function()
        fresh()
        bbfx.score.write({ { name = "Seule", bars = 8 } }, { { "flash:1", section = "Seule", bar = 1 } }) T.wait(2)
        dbg.seek(9) T.wait(3)
        dbg.panic_all() T.wait(3) dbg.undo() T.frames(60)
        T.check("LUM-930 un éclat fini avant qu'on se place ne revient pas par PANIC ALL puis Ctrl+Z", not light.desk().flash and not light.desk().blackout, state())
        light.play("flash:on") T.wait(2) dbg.panic_all() T.wait(3) dbg.undo() T.wait(3)
        T.check("LUM-931 un éclat tenu non plus : sa touche est lâchée depuis", not light.desk().flash and not light.desk().blackout, state())
        light.play("flash:on")
        T.check("LUM-932 « flash:abc » est refusé et n'éteint pas un éclat tenu", not light.play("flash:abc") and not light.play("blackout:abc") and light.desk().flash and not light.desk().blackout, state())
        light.play("flash:off")
    end },

    { "Des pads tenus", timed = true, function()
        fresh()
        set("Face", { dimmer = 1 }) light.store_look("Bleu")
        set("Face", { dimmer = 0 }) settle()
        for i, action in ipairs { "flash", "blackout", "look:Bleu" } do dbg.trigger_set_action(0, i - 1, action) dbg.trigger_momentary(0, i - 1, true) end
        dbg.performance_mode(true) T.wait(6)
        light.play("flash:16") T.wait(6)
        T.check("LUM-933 l'éclat de la partition n'est pas éteint par le pad qui le montre", light.desk().flash and dbg.trigger_active(0, 0), state())
        light.play("flash:off") light.play("blackout:on", true) T.wait(6)
        T.check("LUM-934 ni le noir demandé d'ailleurs", light.desk().blackout and dbg.trigger_active(0, 1), state())
        dbg.hold_key("2", true) T.wait(4) dbg.hold_key("2", false) T.wait(4)
        T.check("LUM-935 même en appuyant sur ce pad, puis en le lâchant", light.desk().blackout, state())
        light.play("blackout:off", true) T.wait(3)
        dbg.hold_key("2", true) T.wait(4)
        local dark = light.desk().blackout
        dbg.hold_key("2", false) T.wait(4)
        T.check("LUM-936 le noir fait par ce pad dure tant qu'on le tient", dark and not light.desk().blackout, state())
        local from = dbg.steady()
        light.play("look:Bleu@4")
        T.wait_until(function() return dbg.get("Face", "dimmer") > 0.999 end, 900)
        T.timed("LUM-937 un look appelé d'ailleurs ne repart pas de zéro à chaque image", math.abs(dbg.steady() - from - 4 * 60 / dbg.tempo()) < 0.4, dbg.steady() - from)
        dbg.performance_mode(false) T.wait(4)
    end },

    { "Un noir fait à la main", function()
        fresh()
        local file = T.tmp("macro.bbfx-session")
        dbg.trigger_set_macro(0, 5, { "blackout:on" })
        dbg.seek(0) dbg.timeline_paused(false) T.wait(3)
        dbg.take_record(file) T.wait(10) dbg.trigger_fire(0, 5) T.wait(10)
        dbg.take_finish() dbg.timeline_paused(true) T.wait(2)
        local input = assert(io.open(file, "r"))
        local text = input:read("a") input:close() os.remove(file)
        T.check("LUM-938 le noir d'une macro s'enregistre et part aux autres PC, comme celui d'un pad", light.desk().blackout and text:find('"blackout:on"', 1, true), text:sub(1, 200))
        light.play("blackout:off", true)
        bbfx.score.write({ { name = "Seule", bars = 8 } }, { { "blackout:off", section = "Seule", bar = 1 }, { "blackout:off", section = "Seule", bar = 3 } }) T.wait(2)
        light.play("blackout:on", true) dbg.seek(1) T.wait(3)
        T.check("LUM-939 se placer dans le morceau ne le lève pas", light.desk().blackout)
        dbg.seek(7) dbg.timeline_paused(false)
        T.wait_until(function() return dbg.show_state().beat > 8.6 end, 600)
        T.check("LUM-939 le jouer non plus", light.desk().blackout)
        dbg.timeline_paused(true) light.play("blackout:off", true)
        T.check("LUM-940 une personne le lève", not light.desk().blackout)
        light.play("blackout:on") light.play("blackout:off")
        T.check("LUM-940 la partition lève celui qu'elle a fait", not light.desk().blackout)
    end },

    { "Un nom qui se lit comme une durée", function()
        fresh()
        set("Face", { dimmer = 0.6 }) light.store_look("Bleu")
        light.rename_look("Bleu", "Drop@2")
        T.equal("LUM-941 « Drop@2 » est refusé", table.concat(light.looks(), ","), "Bleu")
        dbg.save(PROJECT) T.wait(2)
        dbg.json_set(PROJECT, "/rig/looks/0/name", '"Drop@2"')
        dbg.load(PROJECT) T.wait(6)
        set("Face", { dimmer = 0 })
        T.check("LUM-941 dans un projet qui en contient un, il se rappelle", light.play("look:Drop@2") and light.look() == "Drop@2" and light.play("look:Drop@2@0"), light.look())
        settle()
        T.near("LUM-941 avec sa lumière", dbg.get("Face", "dimmer"), 0.6, 1e-3)
        os.remove(PROJECT)
    end },

    { "Ce qui ne passe pas dans un film", function()
        fresh()
        add("vue", {}, "CameraNode") dbg.editor_camera(false)
        set("Face", { dimmer = 1 }) set("Contre", { dimmer = 0 }) settle()
        dbg.seek(8) T.wait(2)
        local lit = film()
        set("Face", { dimmer = 0 }) settle()
        local plain, count = film()
        T.check("LUM-942 le film montre ses lampes", count == 30 and lit ~= plain, count)
        light.desk { located = "Face" } T.wait(3)
        T.check("LUM-943 un appareil repéré n'y est pas", film() == plain)
        T.equal("LUM-943 et le repérage revient après", light.desk().located, "Face")
        light.desk { located = "" }
        T.check("LUM-944 un noir demandé pendant l'export ne touche pas au film", film(function() light.play("blackout", true) light.play("master:0.4", true) end) == plain)
        T.check("LUM-944 mais il est là à la fin, avec le maître", light.desk().blackout and math.abs(light.desk().master - 0.4) < 1e-3, state())
        light.play("blackout:off", true) light.play("master:1", true)
        light.play("flash:on", true) film()
        T.check("LUM-945 un éclat tenu au départ ne revient pas à la fin", not light.desk().flash, state())
        dbg.editor_camera(true)
    end },

    { "Dans le projet", function()
        fresh(true)
        dbg.save(PROJECT)
        T.check("LUM-1170 sans lumière, le projet n'a pas de clé de plus", dbg.json_get(PROJECT, "/rig") == nil)
        fresh()
        set("Face", { dimmer = 0.7 }) light.store_look("Garde") settle()
        light.desk { limit = 12 }
        dbg.save(PROJECT) T.wait(2)
        T.check("LUM-1171 looks et limite sont écrits", dbg.json_get(PROJECT, "/rig/looks/0/name") == '"Garde"' and tonumber(dbg.json_get(PROJECT, "/rig/flashLimit")) == 12, dbg.json_get(PROJECT, "/rig"))
        light.play("blackout:on") light.play("master:0.2")
        dbg.new() T.wait(4)
        T.equal("LUM-1172 un projet neuf repart du pupitre neutre, sans look", state() .. #light.looks(), "maître 1.00 noir false gel false éclat false0")
        dbg.load(PROJECT) T.wait(6)
        T.equal("LUM-1173 rouvert, il a ses looks", table.concat(light.looks(), ","), "Garde")
        T.check("LUM-1174 leur vignette revient", light.rig().lookPictures and #light.rig().lookPictures.Garde == 6)
        T.near("LUM-1175 une limite plus haute attend l'accord de ce PC", light.desk().limit, 4, 0)
        light.play("look:Garde@0") settle()
        T.near("LUM-1176 et le look se rappelle", dbg.get("Face", "dimmer"), 0.7, 1e-3)
        dbg.json_set(PROJECT, "/rig/looks", '"abîmé"') dbg.json_set(PROJECT, "/rig/universes", "3")
        dbg.load(PROJECT) T.wait(6)
        T.check("LUM-1177 une clé abîmée n'empêche pas d'ouvrir", T.exists("Face") and #light.looks() == 0)
        fresh()
        light.store_look("Garde") dbg.save(PROJECT) T.wait(2)
        dbg.json_set(PROJECT, "/rig/fade", '"x"') dbg.json_set(PROJECT, "/rig/universes", "[3]") dbg.json_set(PROJECT, "/rig/flashLimit", "[]") dbg.json_set(PROJECT, "/rig/demain", '{"a":1}')
        dbg.load(PROJECT) T.wait(6)
        T.equal("LUM-959 une partie abîmée ne fait pas perdre les looks", table.concat(light.looks(), ","), "Garde")
        dbg.save(PROJECT) T.wait(2)
        T.equal("LUM-960 une clé que cette version ne connaît pas reste dans le projet", (dbg.json_get(PROJECT, "/rig/demain") or ""):gsub("%s", ""), '{"a":1}')
    end },

    { "L'accord", function()
        fresh()
        light.routes {}
        light.press_send() T.wait(3)
        T.check("LUM-1180 sans boîtier, rien ne part et le panneau s'ouvre", not light.desk().sending and not light.consent().asking and dbg.panel_visible("Lights"))
        T.check("LUM-1181 un essai ne peut viser que ce PC", not pcall(light.routes, { { universe = 1, address = "192.168.1.10" } }))
        light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 } }
        dbg.save(PROJECT) T.wait(2)
        light.press_send() T.wait(3)
        T.check("LUM-1182 la première fois, BBFx demande", light.consent().asking and not light.desk().sending)
        dbg.press("Escape") T.wait(3)
        light.allow(true) T.wait(2)
        T.check("LUM-1183 accordé, l'envoi commence", light.desk().sending)
        light.press_send() T.wait(2)
        T.check("LUM-1184 un clic l'arrête", not light.desk().sending)
        light.press_send() T.wait(2)
        T.check("LUM-1185 un autre le reprend sans question", light.desk().sending and not light.consent().asking)
        dbg.save(PROJECT)
        dbg.new() T.wait(4)
        T.check("LUM-1186 changer de projet l'éteint", not light.desk().sending and not light.consent().agreed)
        dbg.load(PROJECT) T.wait(6)
        T.check("LUM-1187 le projet rouvert est connu, mais n'envoie pas de lui-même", light.consent().agreed and not light.desk().sending)
        dbg.json_set(PROJECT, "/venu", '"ailleurs"')
        dbg.load(PROJECT) T.wait(6)
        T.check("LUM-1188 changé ailleurs, il redemande", not light.consent().agreed)
        light.routes {}
        os.remove(PROJECT)
    end },

    { "Ce qui arrive vraiment", function()
        fresh()
        local on, off = dbg.tr("Lamps on"), dbg.tr("Lamps off")
        local function lost(universe) return (dbg.tr("Universes that go to no box: {}"):gsub("{}", tostring(universe))) end
        light.received("artnet", 40)            -- quelqu'un écoute
        set("Contre", { universe = 2, channel = 1 })
        light.routes { { universe = 1, address = "127.0.0.1", remote = 40 }, { universe = 2, address = "127.0.0.1:0", remote = 41 } }
        T.equal("LUM-946 sans envoi : coupé", light.consent().text, off)
        light.allow(true)
        T.wait_until(function() return light.consent().why ~= "" end, 200)
        T.check("LUM-946 un boîtier sur deux répond : l'envoi se dit en marche, et le défaut aussi", light.consent().text == on and light.consent().reaching and light.consent().why == dbg.tr("This is not a network address"),
            light.consent().text .. " / " .. light.consent().why)
        light.routes { { universe = 1, address = "127.0.0.1", remote = 40 }, { universe = 2, address = "127.0.0.1:0", remote = 41, enabled = false } }
        T.check("LUM-947 la ligne fautive décochée, son erreur s'en va : cet univers n'a plus de boîtier", T.wait_until(function() return light.consent().why == lost(2) end, 300), light.consent().why)
        set("Contre", { universe = 3 })
        T.check("LUM-948 un univers sans boîtier se dit", T.wait_until(function() return light.consent().why == lost(3) end, 600), light.consent().why)
        light.routes { { universe = 1, address = "127.0.0.1", remote = 40 }, { universe = 3, address = "127.0.0.1", remote = 42 } }
        T.check("LUM-948 et disparaît avec sa ligne", T.wait_until(function() return light.consent().why == "" end, 300), light.consent().why)
        T.check("LUM-949 un boîtier d'un autre réseau se reconnaît", not light.near("2.239.10.20", { { "192.168.1.5", "255.255.255.0" }, { "10.0.0.4", "255.0.0.0" } })
            and light.near("2.239.10.20", { { "192.168.1.5", "255.255.255.0" }, { "2.0.0.1", "255.0.0.0" } }) and not light.near("2.239.10.20", { { "2.0.0.1", "0.0.0.0" } }))
        light.allow(false)
    end },

    { "Un boîtier que la question n'a pas montré", function()
        fresh()
        light.received("artnet", 40) light.received("artnet", 43)
        light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
        light.allow(true) T.wait(10)
        T.check("LUM-950 le boîtier connu reçoit", T.wait_until(function() return light.received("artnet", 40) ~= nil end, 200))
        add("console", { dest_ip = "127.0.0.2", universe = 43 }, "ArtnetOutputNode") dbg.set("console", "ch1", 1)
        T.check("LUM-950 un nœud en nomme un autre : la question revient", T.wait_until(function() return light.consent().asking end, 200))
        T.wait(40)
        T.check("LUM-950 rien n'y part, et le premier continue", light.received("artnet", 43) == nil and light.desk().sending)
        light.decline() T.wait(3) dbg.press("Escape") T.wait(20)
        T.check("LUM-951 refusé, il ne reçoit rien, le reste continue et la question ne revient pas", not light.consent().asking and light.desk().sending and light.received("artnet", 43) == nil
            and light.consent().why:find("127.0.0.2", 1, true), light.consent().why)
        light.press_send() T.wait(3) light.press_send() T.wait(3)
        T.check("LUM-952 l'envoi coupé puis relancé, elle est posée de nouveau", light.consent().asking and not light.desk().sending)
        light.allow(true)
        T.check("LUM-952 un oui, et il reçoit", T.wait_until(function() local page = light.received("artnet", 43) return page and page[1] == 255 end, 300))
        dbg.press("Escape") T.wait(3)
        light.allow(false)
    end },

    { "La question", function()
        fresh()
        light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
        for _, live in ipairs { false, true } do
            dbg.performance_mode(live) T.wait(5)
            light.press_send() T.wait(4)
            local asked = light.consent().asking and dbg.popup_open()
            dbg.press("Escape") T.wait(4)
            T.check("LUM-956 Échap la referme" .. (live and ", en mode Performance aussi" or ""), asked and not light.consent().asking and not dbg.popup_open() and not light.desk().sending)
        end
        dbg.performance_mode(false) T.wait(5)
        light.press_send() T.wait(4)
        dbg.new() T.wait(5)
        T.check("LUM-953 elle ne survit pas au changement de projet", not light.consent().asking and not dbg.popup_open())

        -- L'accord d'un projet ne s'use pas parce qu'un autre s'enregistre souvent.
        local other = T.tmp("pupitre_autre.bbfx-project")
        fresh() light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
        dbg.save(other) light.allow(true) dbg.save(other) T.wait(2)
        fresh() light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
        light.allow(true)
        for i = 1, 210 do set("Face", { dimmer = i / 210 }) dbg.save(PROJECT) if i % 10 == 0 then T.wait(1) end end
        dbg.new() T.wait(4) dbg.load(other) T.wait(6)
        T.check("LUM-954 après 210 enregistrements d'un autre projet, celui-ci est encore connu", light.consent().agreed)
        os.remove(other) os.remove(PROJECT)

        -- Un contenu livré n'est le projet de personne.
        for title, open in pairs { ["un modèle"] = function() dbg.open_template("light_small_concert") T.wait(14) T.ready(4) end,
                                   ["une démonstration"] = function() dbg.load("lua/demos/projects/demo_studio_base.bbfx-project") T.wait(14) T.ready(4) end } do
            fresh(true) open()
            light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
            local before = light.consent().agreed
            light.allow(true) T.wait(3)
            fresh(true) open()
            T.check("LUM-955 l'accord donné sur " .. title .. " ne vaut pas pour le projet suivant", not before and not light.consent().agreed and not light.desk().sending)
            light.routes { { universe = 1, address = "127.0.0.1", remote = 40 } }
            light.press_send() T.wait(4)
            T.check("LUM-955 " .. title .. " : la question est posée", light.consent().asking and not light.desk().sending)
            dbg.press("Escape") T.wait(4)
        end
        fresh(true)
    end },

    { "Sans l'accord d'une personne", function()
        -- Un second Studio, lancé comme par l'utilisateur : son réseau n'est pas bridé, mais aucun boîtier n'y est nommé.
        local folder, script, result = T.tmp("pupitre_studio"), T.tmp("pupitre_studio.lua"), T.tmp("pupitre_studio.txt")
        T.make_folder(folder .. "/settings")
        local file = assert(io.open(folder .. "/settings/settings.json", "wb"))
        file:write('{"lightRoutes":[3,{"universe":"deux"},{"universe":2,"protocol":"artnet","address":"127.0.0.1","enabled":false}],"showName":"Scene Nord"}') file:close()
        file = assert(io.open(script, "wb"))
        file:write(string.format([[
            local images = 0
            dbg.each_frame(function()
                images = images + 1
                if images ~= 20 then return end
                local reach, routes = dbg.dmx.reach(), dbg.light.routes()
                local allowed, pressed = pcall(dbg.light.allow, true), pcall(dbg.light.press_send)
                local out = assert(io.open(%q, "wb"))
                out:write(string.format("%%s %%s %%s %%s %%d %%d", reach, allowed, pressed, dbg.light.desk().sending, #routes, routes[1] and routes[1].universe or 0)) out:close()
                dbg.quit(0)
            end)]], result)) file:close()
        os.remove(result)
        local program = os.getenv("BBFX_STUDIO") or (T.linux and "bbfx-studio" or "bbfx-studio.exe")
        local slash = function(path) return T.linux and path or (path:gsub("/", "\\")) end
        local given = T.linux and string.format('env -u BBFX_DMX BBFX_USER_DIR="%s" BBFX_COMMAND_PORT=33579 ./', folder)
            or string.format('set "BBFX_DMX=" && set "BBFX_USER_DIR=%s" && set "BBFX_COMMAND_PORT=33579" && .\\', slash(folder))
        T.shell(given .. program .. ' "' .. script .. '" > "' .. slash(folder) .. (T.linux and "/" or "\\") .. 'sortie.txt" 2>&1')
        local input = io.open(result, "rb")
        local said = input and input:read("a") or "rien"
        if input then input:close() end
        T.check("LUM-957 un script ne peut ni donner l'accord ni presser le bouton", said:find("^all false false false ") ~= nil, said)
        T.check("LUM-958 une ligne abîmée des réglages ne fait perdre qu'elle", said:find(" 1 2$") ~= nil and dbg.json_get(folder .. "/settings/settings.json", "/showName") == '"Scene Nord"', said)
        os.remove(script) os.remove(result)
    end },

    { "Un fichier et une fenêtre", function()
        fresh()
        light.routes { { universe = 1, protocol = "artnet", address = "" } } T.wait(2)
        local sheet = light.sheet()
        dbg.dmx.routes { { universe = 1, protocol = "sacn", address = "" } }
        T.check("LUM-961 la feuille ne dit « sACN » que pour un univers qui part en sACN", not sheet:find("sACN", 1, true) and light.sheet():find("sACN", 1, true), sheet)
        light.routes {}

        -- Une fiche sans nom de mode, au nom écrit en majuscules, posée sur la fenêtre d'un BBFx en français.
        local path = T.tmp("MODESTE.GDTF")
        local channels = {}
        for i, does in ipairs { "Dimmer", "ColorAdd_R", "ColorAdd_G", "ColorAdd_B" } do
            channels[i] = string.format('<DMXChannel DMXBreak="1" Geometry="Beam" Offset="%d"><LogicalChannel Attribute="%s"><ChannelFunction Attribute="%s" Name="F" DMXFrom="0/1" Default="0/1" PhysicalFrom="0" PhysicalTo="1"/></LogicalChannel></DMXChannel>', i, does, does)
        end
        local file = assert(io.open(path, "wb"))
        file:write(box { { "description.xml", '<?xml version="1.0" encoding="UTF-8"?><GDTF DataVersion="1.2"><FixtureType Name="Modeste" LongName="Modeste" Manufacturer="Essai Regie"><Wheels/><Models/>'
            .. '<Geometries><Geometry Name="Base"><Beam Name="Beam" BeamAngle="20" BeamRadius="0.06" LuminousFlux="3000" LampType="LED" BeamType="Wash"/></Geometry></Geometries>'
            .. '<DMXModes><DMXMode Name="" Geometry="Base"><DMXChannels>' .. table.concat(channels) .. "</DMXChannels></DMXMode></DMXModes></FixtureType></GDTF>" } })
        file:close()
        dbg.language("fr") T.wait(3)
        dbg.drop_file(path)
        local found
        T.wait_until(function() found = light.library("essai regie modeste")[1] return found ~= nil end, 300)
        local profile = found and light.profile(found.id)
        dbg.language("en") dbg.press("Escape") T.wait(4)
        T.check("LUM-962 un fichier .GDTF en majuscules s'importe", found ~= nil)
        T.equal("LUM-962 son mode sans nom s'écrit en anglais dans la fiche", profile and profile.modes[1].name, "4 channels")
        os.remove(path)

        light.show_tab("rig") T.wait(4)
        light.desk { located = "Face" } T.wait(4)
        local here = light.desk().located
        dbg.show_panel("Lights", false) T.wait(4)
        T.check("LUM-963 le repérage s'arrête avec la fenêtre", here == "Face" and light.desk().located == "", here .. " puis " .. light.desk().located)
        dbg.performance_mode(true) T.wait(4) dbg.show_panel("Lights", true) T.wait(4)
        local shown = dbg.panel_visible("Lights")
        dbg.performance_mode(false) T.wait(4) dbg.performance_mode(true) T.wait(6)
        T.check("LUM-963 le mode Performance s'ouvre sans la fenêtre Lights", shown and not dbg.panel_visible("Lights"))
        dbg.performance_mode(false) T.wait(4)
    end },

    { "Le parc et sa feuille", function()
        fresh()
        local patch = light.patch()
        T.equal("LUM-1190 deux lignes, six lampes", #patch.lines .. "/" .. patch.lamps, "2/6")
        local face, back = where(patch.lines, "Face"), where(patch.lines, "Contre")
        T.check("LUM-1191 les adresses se suivent sans conflit", face.automatic and back.automatic and #face.rivals == 0 and #back.rivals == 0
            and (back.channel == face.last_channel + 1 or face.channel == back.last_channel + 1), face.channel .. "-" .. face.last_channel .. " " .. back.channel .. "-" .. back.last_channel)
        set("Face", { channel = 10 }) set("Contre", { channel = 12 }) T.wait(3)
        patch = light.patch()
        T.check("LUM-1192 deux groupes sur les mêmes canaux se dénoncent", has(where(patch.lines, "Face").rivals, "Contre") and has(where(patch.lines, "Contre").rivals, "Face"))
        light.number(3) T.wait(3)
        patch = light.patch()
        T.check("LUM-1193 numérotés à la suite depuis l'univers 3", #where(patch.lines, "Face").rivals == 0 and patch.universes[1] == 3 and #patch.universes == 1)
        dbg.undo() T.wait(3)
        T.equal("LUM-1194 d'un seul Ctrl+Z", where(light.patch().lines, "Face").channel .. "/" .. where(light.patch().lines, "Contre").channel, "10/12")
        light.automatic() T.wait(3) light.keep_addresses() T.wait(3)
        patch = light.patch()
        T.check("LUM-1195 garder les adresses ne les change pas", not where(patch.lines, "Face").automatic and where(patch.lines, "Face").channel + where(patch.lines, "Contre").channel == face.channel + back.channel)
        local sheet, lines = light.sheet(";"), 0
        for _ in sheet:gmatch("\n") do lines = lines + 1 end
        T.check("LUM-1196 la feuille : un titre, puis une ligne par lampe", sheet:sub(1, 3) == "\239\187\191" and lines >= 7, lines .. "\n" .. sheet)
    end },

    { "Une installation reçue", function()
        fresh(true)
        local sharpy = assert(bbfx.fixtures.get("clay-paky/sharpy"))
        local wide, placed, rows = sharpy.modes[1].footprint, {}, {}
        -- Trois lyres à un mètre l'une de l'autre, adresses à la suite, puis une seule, tournée, sans adresse.
        for i = 1, 3 do
            placed[i] = string.format('<Fixture name="Pont %d"><Matrix>{1,0,0}{0,1,0}{0,0,1}{%d,-3000,6000}</Matrix><GDTFSpec>Clay Paky@Sharpy@r1.gdtf</GDTFSpec><Addresses><Address break="0">%d</Address></Addresses></Fixture>',
                i, (i - 2) * 1000, 512 + 21 + (i - 1) * wide)
        end
        placed[4] = '<Fixture name="Seule"><Matrix>{0,1,0}{-1,0,0}{0,0,1}{0,2000,1000}</Matrix><GDTFSpec>Clay Paky@Sharpy@r1.gdtf</GDTFSpec></Fixture>'
        local path = T.tmp("salle.mvr")
        local file = assert(io.open(path, "wb"))
        file:write(box { { "GeneralSceneDescription.xml", '<GeneralSceneDescription verMajor="1" verMinor="5"><Scene><Layers><Layer name="L"><ChildList>' .. table.concat(placed) .. "</ChildList></Layer></Layers></Scene></GeneralSceneDescription>" } })
        file:close()
        T.equal("LUM-1200 le fichier se lit", light.import(path), "")
        T.wait(6) shot("installation")
        dbg.press("Escape") T.wait(4)
        T.equal("LUM-1201 quatre lampes en deux groupes", light.place_rig(), 2)
        T.wait(6)
        for _, line in ipairs(light.patch().lines) do rows[#rows + 1] = string.format("%s %d %d.%d", line.name, line.count, line.universe, line.channel) end
        table.sort(rows)
        T.check("LUM-1202 la rangée garde ses adresses", rows[1] == "Pont 3 2.21" and (rows[2] or ""):find("^Seule 1 ") ~= nil, table.concat(rows, " ; "))
        local cells = light.cells("Pont")
        T.check("LUM-1203 et ses places, à l'échelle de la scène", #cells == 3 and math.abs(cells[1].x + 20) < 0.6 and math.abs(cells[2].x) < 0.6 and math.abs(cells[3].x - 20) < 0.6,
            #cells .. " : " .. cells[1].x .. " " .. cells[#cells].x)
        dbg.undo() T.wait(4)
        T.equal("LUM-1204 un seul Ctrl+Z retire tout", #light.patch().lines, 0)
        T.check("LUM-1205 un fichier illisible le dit", light.import(T.tmp("absent.mvr")) ~= "")
        os.remove(path)
    end },

    { "Le panneau", function()
        fresh()
        add("Panneaux", { profile = "ereimul/elidy-s", count = 6 })
        set("Face", { dimmer = 1, ["color.g"] = 0.4, ["color.b"] = 0.1 }) set("Contre", { dimmer = 0.6, ["color.r"] = 0.1, ["color.g"] = 0.2 }) settle()
        light.store_look("Ambre") light.store_look("Attaque")
        light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 }, { universe = 2, protocol = "sacn", address = "127.0.0.1", remote = 2, enabled = false } }
        for _, language in ipairs { "en", "fr" } do
            dbg.language(language)
            for _, tab in ipairs { "rig", "map", "boxes", "library" } do
                light.show_tab(tab) T.wait(6)
                T.check("LUM-1197 onglet " .. tab .. " en " .. language .. " sans erreur", #dbg.frame_errors() == 0 and dbg.panel_visible("Lights"), dbg.frame_errors()[1])
                shot(tab .. "_" .. language)
            end
            dbg.press("Escape") T.wait(4)
            dbg.performance_mode(true) T.wait(6)
            T.check("LUM-1198 le pupitre dans le mode Performance en " .. language, #dbg.frame_errors() == 0, dbg.frame_errors()[1])
            local drawn = {}
            for _, one in ipairs(dbg.perf_layout()) do drawn[one.name] = one.x1 - one.x0 > 8 and one.y1 - one.y0 > 8 end
            T.check("LUM-1198 il montre ses commandes et les looks gardés", drawn.master and drawn.blackout and drawn.freeze and drawn.flash and drawn.keep_look and drawn.look)
            shot("performance_" .. language)
            dbg.performance_mode(false) T.wait(4)
        end
        dbg.language("en")
        light.routes {}
        fresh(true)
    end },

    { "Une rangée numérotée de droite à gauche", function()
        fresh(true)
        local sharpy = assert(bbfx.fixtures.get("clay-paky/sharpy"))
        local wide, placed = sharpy.modes[1].footprint, {}
        for i = 1, 4 do
            placed[i] = string.format('<Fixture name="Pont %d"><Matrix>{1,0,0}{0,1,0}{0,0,1}{%d,-3000,6000}</Matrix><GDTFSpec>Clay Paky@Sharpy@r1.gdtf</GDTFSpec><Addresses><Address break="0">%d</Address></Addresses></Fixture>',
                i, (4 - i) * 1000, 512 + 21 + (i - 1) * wide)
        end
        local path = T.tmp("rangee.mvr")
        local file = assert(io.open(path, "wb"))
        file:write(box { { "GeneralSceneDescription.xml", '<GeneralSceneDescription verMajor="1" verMinor="5"><Scene><Layers><Layer name="L"><ChildList>' .. table.concat(placed) .. "</ChildList></Layer></Layers></Scene></GeneralSceneDescription>" } })
        file:close()
        T.equal("LUM-970 le fichier se lit", light.import(path), "")
        T.wait(4) dbg.press("Escape") T.wait(4)
        T.equal("LUM-970 quatre lampes de droite à gauche font un seul groupe", light.place_rig(), 1)
        T.wait(6)
        local line = light.patch().lines[1]
        T.check("LUM-971 qui garde ses adresses", line and line.count == 4 and line.universe == 2 and line.channel == 21, line and string.format("%s %d %d.%d", line.name, line.count, line.universe, line.channel))
        local cells = line and light.cells(line.name) or {}
        T.check("LUM-972 et ses places : la première lampe à droite, les autres à un mètre", #cells == 4 and math.abs(cells[1].x - cells[4].x - 60) < 0.6 and math.abs(cells[2].x - cells[3].x - 20) < 0.6,
            #cells == 4 and string.format("%.1f %.1f %.1f %.1f", cells[1].x, cells[2].x, cells[3].x, cells[4].x) or #cells)
        os.remove(path)
        -- Le même écart, écrit à la main, en ligne et en colonne : les places se retournent, les lampes regardent toujours en bas.
        add("Ligne", { count = 3, spacing = 2 })
        local straight = light.cells("Ligne")
        dbg.set("Ligne", "spacing", -2) T.wait(3)
        local turned = light.cells("Ligne")
        T.check("LUM-973 un écart négatif retourne la rangée", math.abs(straight[1].x + 40) < 0.1 and math.abs(turned[1].x - 40) < 0.1 and math.abs(turned[3].x + 40) < 0.1, straight[1].x .. " " .. turned[1].x)
        fresh(true)
    end },

    { "Le panneau se lit", function()
        --- Une phrase dans la langue de l'interface, remplie, d'un trait : un texte coupé sur deux lignes se retrouve.
        local function phrase(english, ...)
            local text = dbg.tr(english)
            for _, value in ipairs { ... } do text = text:gsub("{}", (tostring(value):gsub("%%", "%%%%")), 1) end
            return (text:gsub("%s+", " "))
        end
        local function reads(id, text, wanted)
            wanted = wanted ~= false
            if not wanted then T.wait(30) end           -- la liste se relit plusieurs fois par seconde, pas à chaque image
            local all, there
            T.wait_until(function()
                dbg.read_text() T.frames(3)
                all = dbg.shown_text():gsub("%s+", " ")
                there = all:find(text, 1, true) ~= nil
                return there == wanted
            end, 120)
            local table_at = all:find("| " .. dbg.tr("Name") .. " |", 1, true) or 1
            T.check(id .. " (" .. dbg.tr("Name") .. ")", there == wanted, text .. " ; à l'écran : " .. all:sub(table_at, table_at + 400))
        end
        for _, language in ipairs { "en", "fr" } do
            dbg.language(language)
            fresh()
            set("Contre", { universe = 3, channel = 1 })
            light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 }, { universe = 3, protocol = "artnet", address = "", remote = 2 } }
            light.show_tab("map") T.wait(6)
            reads("LUM-974 envoi coupé, la carte dit que rien ne part", phrase("Nothing leaves: sending is off"))
            light.show_tab("boxes") T.wait(6)
            local third = phrase("Universe {}", 3)
            reads("LUM-975 une ligne sans adresse se dit à remplir", phrase("{} goes to no box: fill in its line below", third))
            reads("LUM-975 un univers bien servi n'est pas nommé", phrase("{} goes to no box", phrase("Universe {}", 1)), false)
            light.show_tab("rig") T.wait(6)
            reads("LUM-976 un appareil que BBFx conduit ne parle pas de console", " " .. phrase("desk") .. " ", false)
            set("Face", { source = "network" }) T.wait(4)
            reads("LUM-976 celui qu'une console conduit le dit", " " .. phrase("desk") .. " ")
            local spots = light.profile("bbfx/spot-head").modes
            add("Lyres", { profile = "bbfx/spot-head", mode = spots[1].name }) T.wait(4)
            local mode = dbg.choice_name("FixtureNode", spots[1].name)
            reads("LUM-977 le mode porte son nom dans la langue de l'interface", mode)
        end
        dbg.language("fr") T.wait(4)
        -- Une fiche livrée se présente dans la langue de l'interface, d'où vient sa mesure comprise.
        local missing = {}
        for _, entry in ipairs(light.library()) do
            local profile = not entry.own and light.profile(entry.id)
            local source = profile and profile.source or ""
            -- « GDTF », « Open Fixture Library (MIT) » sans auteur : des noms propres.
            if source:find(" ") and source ~= "Open Fixture Library (MIT)" and light.source_text(source) == source then missing[#missing + 1] = entry.id end
        end
        T.check("LUM-978 l'origine de chaque appareil livré est traduite", #missing == 0, #missing .. " : " .. table.concat(missing, " "):sub(1, 200))
        T.equal("LUM-978 avec ses auteurs", light.source_text("QLC+ (Apache 2.0), by Ann, Bob; converted for BBFx"), (dbg.tr("QLC+ (Apache 2.0), by {}; converted for BBFx"):gsub("{}", "Ann, Bob")))
        dbg.language("en")
        light.routes {}
        fresh(true)
    end },

    { "Cinq cents boîtiers", timed = true, function()
        fresh(true)
        light.show_tab("boxes") T.wait(60)
        local function cost()
            dbg.perf_clear() T.wait(90)
            return dbg.perf_report().cpu.median
        end
        local empty, routes = cost(), {}
        for i = 1, 500 do routes[i] = { universe = i, protocol = "artnet", address = "127.0.0.1", remote = i - 1, enabled = false } end
        light.routes(routes) T.wait(30)
        local full = cost()
        T.timed("LUM-979 cinq cents lignes coûtent moins de quatre millisecondes par image", full - empty < 4.0 * T.unhurried, string.format("%.2f ms puis %.2f ms", empty, full))
        light.routes {}
        fresh(true)
    end },
}
