-- v390_panneaux_4_a.lua — défauts d'avant la 3.9 corrigés dans le mode Performance, le set et le plan des surfaces
-- (FIX-2700 à FIX-2732).

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.timeline_paused(false); dbg.toast_clear() end
local function add(kind, name)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    T.wait(2)
end
--- Le message est affiché : on cherche le plus long morceau fixe de sa traduction.
local function said(english)
    local best = ""
    for piece in (dbg.tr(english) .. "{}"):gmatch("(.-){}") do if #piece > #best then best = piece end end
    return dbg.toast_showing(best)
end
local function lit(slot) return dbg.trigger_active(0, slot) end
local function lights(slot, on) return T.wait_until(function() return lit(slot) == on end, 600) end

-- ── Macros ────────────────────────────────────────────────────────────────

local function macros()
    reset()
    add("MathNode", "autre")
    local errors = #dbg.frame_errors()
    dbg.trigger_set_macro(0, 1, { "wait:", "wait:quatre", "disable:autre" })
    dbg.trigger_fire(0, 1)
    T.check("FIX-2700 une attente sans nombre n'arrête pas la macro", T.wait_until(function() return not dbg.macro_running() end))
    T.equal("FIX-2701 la ligne suivante est jouée", dbg.get("autre", "enabled"), 0)
    T.equal("FIX-2702 sans une seule image perdue", #dbg.frame_errors(), errors)
    T.check("FIX-2703 et le message dit quelle ligne", said("Macro: '{}' is not a number of beats"))

    dbg.trigger_set_macro(0, 2, { "wait:1", "enable:autre" })
    dbg.timeline_paused(true); T.wait(2)
    dbg.trigger_fire(0, 2); T.wait(40)
    T.check("FIX-2704 en pause, l'attente ne passe pas", dbg.macro_running() and dbg.get("autre", "enabled") == 0)
    dbg.timeline_paused(false)
    T.check("FIX-2705 elle passe en lecture", T.wait_until(function() return dbg.get("autre", "enabled") == 1 end))
end

local function chordPad()
    reset()
    add("MathNode", "autre")
    dbg.trigger_set_macro(0, 0, { "enable:autre" })
    dbg.trigger_fire(0, 0); T.wait(4)
    dbg.trigger_fire(0, 0); T.wait(4)
    T.check("FIX-2706 une macro sur un pad d'accord laisse l'accord tranquille", not dbg.chord_active("Intro"))
    dbg.trigger_set_macro(0, 1, { "wait:64", "disable:autre" })
    dbg.trigger_fire(0, 1); T.wait(4)
    dbg.trigger_fire(0, 1); T.wait(4)
    T.check("FIX-2707 le second appui arrête la macro", not dbg.macro_running())
end

-- ── Pads qui montrent un état ─────────────────────────────────────────────

local function scenes()
    reset()
    for _, name in ipairs { "Nave", "Ville" } do
        add("SceneObjectNode", "objet_" .. name)
        dbg.scene_make(name, { "objet_" .. name }); T.wait(6)
    end
    dbg.trigger_give(0, 0, "scene:Nave"); dbg.trigger_give(0, 1, "scene:Ville")
    local function goes(slot, name)
        dbg.trigger_fire(0, slot)
        return T.wait_until(function() return dbg.scene_mix().to == name end, 600)
    end
    T.check("FIX-2708 le premier pad montre sa scène", goes(0, "Nave"))
    T.check("FIX-2709 le second la sienne", goes(1, "Ville"))
    T.check("FIX-2710 un seul appui ramène la première", goes(0, "Nave"))
    T.check("FIX-2711 seul le pad de la scène montrée est allumé", lights(0, true) and lights(1, false))
end

local function parts()
    reset()
    dbg.score_edit("insert", 0, 0, 4, "Un"); dbg.score_edit("insert", 0, 4, 4, "Deux"); T.wait(2)
    dbg.trigger_give(0, 0, "section:Deux")
    dbg.seek(0); T.wait(4)
    dbg.trigger_fire(0, 0)
    T.check("FIX-2712 le pad d'une section la lance", T.wait_until(function() return dbg.score_section() == "Deux" end, 600))
    T.check("FIX-2713 et s'allume avec elle", lights(0, true))
    dbg.seek(0)
    T.check("FIX-2714 il s'éteint quand une autre joue", lights(0, false))
end

local function chords()
    reset()
    dbg.trigger_action("chord:Verse")
    T.check("FIX-2715 un accord lancé d'ailleurs allume son pad", lights(1, true))
    dbg.trigger_fire(0, 1); T.wait(3)
    T.check("FIX-2716 l'appui suivant l'éteint", not dbg.chord_active("Verse") and not lit(1))
end

local function given()
    reset()
    add("MathNode", "calcul"); dbg.set("calcul", "a", 1); T.wait(2)
    dbg.trigger_give(0, 0, "set_param:calcul.a=3")
    dbg.trigger_fire(0, 0); T.wait(3)
    T.near("FIX-2717 le pad pose sa valeur", dbg.get("calcul", "a"), 3, 0.001)
    dbg.trigger_give(0, 0, ""); T.wait(3)
    T.near("FIX-2718 l'effacer rend la valeur d'avant", dbg.get("calcul", "a"), 1, 0.001)
    dbg.trigger_give(0, 0, "disable:calcul")
    dbg.trigger_fire(0, 0); T.wait(3)
    T.equal("FIX-2719 le premier appui lance la nouvelle action", dbg.get("calcul", "enabled"), 0)
    dbg.trigger_fire(0, 0); T.wait(3)

    dbg.trigger_set_macro(0, 0, { "disable:calcul" })
    dbg.trigger_give(0, 0, "chord:Drop")
    dbg.trigger_fire(0, 0); T.wait(3)
    T.check("FIX-2720 une autre action remplace la macro", dbg.chord_active("Drop") and dbg.get("calcul", "enabled") == 1)
end

-- ── Set ───────────────────────────────────────────────────────────────────

local function segments(notes) return '{"version":1,"segments":[{"name":"Essai","notes":"' .. (notes or "") .. '"}]}' end

local function sets()
    reset()
    local before = dbg.set_list()
    dbg.set_list('{"segments":[]}')
    dbg.show_panel("Set Editor", true); T.wait(4)

    local kept, broken = tmp("set_abime.json"), '{"segments":[{"na'
    os.remove(kept .. ".damaged")
    write(kept, broken)
    dbg.set_keep(kept)
    T.check("FIX-2721 un set illisible est dit", said("The set kept from last time could not be read. The file is still there: {}"))
    dbg.set_list(segments())
    T.check("FIX-2722 la liste suivante est gardée", T.wait_until(function() return (read(kept) or ""):find("Essai", 1, true) ~= nil end))
    T.equal("FIX-2723 et l'ancien texte est resté à côté", read(kept .. ".damaged"), broken)

    local long, file = ("é"):rep(600), tmp("set_long.json")
    dbg.set_list(segments(long))
    T.check("FIX-2724 600 lettres accentuées s'enregistrent", dbg.set_save(file) and (read(file) or ""):find(long, 1, true) ~= nil)
    T.check("FIX-2725 un dossier absent est refusé", not dbg.set_save(tmp("dossier_absent") .. "/set.json"))

    dbg.toast_clear()
    dbg.set_list('{"segments":[]}')
    dbg.set_keep(tmp("dossier_absent") .. "/set.json")
    dbg.set_list(segments())
    T.check("FIX-2726 une copie impossible est dite", T.wait_until(function() return said("The set could not be kept: {}") end))
    dbg.toast_clear(); T.wait(10)
    T.check("FIX-2727 une seule fois", not said("The set could not be kept: {}"))

    dbg.set_keep(); dbg.set_list(before); T.wait(4)
    dbg.show_panel("Set Editor", false)
    for _, path in ipairs { kept, kept .. ".damaged", file } do os.remove(path) end
end

-- ── Plan des surfaces ─────────────────────────────────────────────────────

local function plan()
    reset()
    local empty = dbg.surface_json()
    dbg.surface_add(0.1, 0.1, 0.4, 0.4); T.wait(2)
    local one = dbg.surface_json()
    dbg.undo(); T.wait(2)
    T.check("FIX-2728 ajouter une zone s'annule", one ~= empty and dbg.surface_json() == empty)
    dbg.redo(); T.wait(2)
    T.equal("FIX-2729 et se rétablit", dbg.surface_json(), one)
    local id = tonumber(one:match('"id":(%d+)'))
    local out = dbg.output_add(320, 180); T.wait(4)
    dbg.zone_assign(id, out); T.wait(2)
    local linked = dbg.surface_json()
    dbg.surface_reset(); T.wait(2)
    local none = dbg.zone_output(id)
    dbg.undo(); T.wait(2)
    T.check("FIX-2730 tout réinitialiser s'annule, sorties comprises", none == -2 and dbg.zone_output(id) == out and dbg.surface_json() == linked)
    dbg.surface_background("mur.png"); dbg.undo(); T.wait(2)
    T.equal("FIX-2731 l'image de fond aussi", dbg.surface_json(), linked)
    dbg.output_remove(out); T.wait(4)
end

local function limits()
    reset()
    dbg.surface_add(0.1, 0.1, 0.4, 0.4); T.wait(2)
    local path = tmp("plan_enorme.bbfx-project")
    dbg.save(path); T.wait(4)
    local text = assert(read(path))
    text = text:gsub('("canvasWidth"%s*:%s*)[%d%.e%+]+', "%11e9"):gsub('("height"%s*:%s*)0%.4%d*(.-"width"%s*:%s*)0%.4%d*', "%10.4%250.0")
    write(path, text)
    dbg.load(path); T.wait(20); T.ready(10)
    dbg.show_panel("Surface Editor", true); T.wait(5)
    local now = dbg.surface_json()
    T.check("FIX-2732 un plan énorme et une zone trop large sont ramenés à leurs bornes", dbg.surface_width() == 100 and now:find('"width":1.0', 1, true) ~= nil, now)
    dbg.show_panel("Surface Editor", false)
    os.remove(path)
end

return T.parts({
    { "Macros", macros },
    { "Macro sur un pad d'accord", chordPad },
    { "Pads de scène", scenes },
    { "Pads de section", parts },
    { "Pads d'accord", chords },
    { "Changer l'action d'un pad", given },
    { "Set gardé", sets },
    { "Plan annulable", plan },
    { "Plan aux bornes", limits },
})
