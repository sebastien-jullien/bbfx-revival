-- v390_panneaux_4_b.lua — défauts d'avant la 3.9 corrigés dans le mode Performance : accords, fondu, état de repos, noms qui
-- changent, plan des surfaces (FIX-2733 à FIX-2766).

local T = require "tests.harness"

local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(6); dbg.set("time", "bpm", 120); dbg.toast_clear() end
local function add(kind, name)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    T.wait(2)
end
local function a() return dbg.get("m", "a") end
local function b() return dbg.get("m", "b") end
--- Un réglage fait à la main, que l'état de repos retient.
local function edit(port, value) dbg.ui_set("m", port, value); T.wait(5) end

-- ── Pads et accords ───────────────────────────────────────────────────────

local function replayed()
    reset(); add("MathNode", "m")
    dbg.trigger_set_action(0, 0, "set_param:m.b=9"); dbg.trigger_momentary(0, 0, true)
    dbg.performance_mode(true); T.wait(4)
    dbg.trigger_fire(0, 0); T.wait(10)       -- le même appel qu'une prise rejouée
    T.check("FIX-2733 un pad tenu par une prise ne s'éteint pas seul", dbg.trigger_active(0, 0) and b() == 9, b())
    dbg.trigger_fire(0, 0); T.wait(3)
    T.check("FIX-2734 et s'éteint quand elle le lâche", not dbg.trigger_active(0, 0) and b() == 0, b())
    dbg.performance_mode(false); T.wait(3)
end

local function chords()
    reset(); add("MathNode", "m")
    edit("a", 5); dbg.chord_capture("essai un")
    edit("a", 0); edit("b", 7); dbg.chord_capture("essai deux")
    edit("b", 0)
    dbg.trigger_action("chord:essai un"); T.wait(2); dbg.trigger_action("chord:essai deux"); T.wait(2)
    T.check("FIX-2735 le second accord prend la main", a() == 0 and b() == 7, a() .. " " .. b())
    dbg.trigger_action("chord:essai deux"); T.wait(2)
    T.check("FIX-2736 éteint, il rend la main au premier, encore allumé", dbg.chord_active("essai un") and a() == 5 and b() == 0, a() .. " " .. b())
    dbg.trigger_action("chord:essai un"); T.wait(2)
    T.check("FIX-2737 le dernier éteint, tout est au repos", a() == 0 and b() == 0, a() .. " " .. b())
end

-- ── Battements joués dans une boucle ──────────────────────────────────────

local function looped()
    reset(); add("MathNode", "m"); add("MathNode", "autre")
    dbg.crossfade_capture("A"); dbg.crossfade_capture("B"); dbg.crossfade_set(0); T.wait(3)
    dbg.loop_region(0, 4); dbg.seek(3); T.wait(2)
    dbg.crossfade_auto(8)
    T.check("FIX-2738 un fondu plus long que la boucle arrive au bout", T.wait_until(function() return dbg.crossfade_pos() > 0.99 end, 900), dbg.crossfade_pos())
    dbg.trigger_set_macro(0, 1, { "wait:6", "disable:autre" }); dbg.trigger_fire(0, 1)
    T.check("FIX-2739 une attente plus longue que la boucle aussi", T.wait_until(function() return dbg.get("autre", "enabled") == 0 end, 900))
    reset()
end

-- ── État de repos ─────────────────────────────────────────────────────────

local function rest()
    reset(); add("MathNode", "m")
    for _, name in ipairs(dbg.wheel()) do dbg.wheel_remove(name) end
    dbg.wheel_add("perlin_pulse")
    local before = #T.nodes()
    dbg.wheel_fire(0)
    T.wait_until(function() return #T.nodes() > before end); T.wait(4)
    dbg.undo(); T.wait_until(function() return #T.nodes() == before end); T.wait(3)
    edit("a", 4); dbg.panic_all(); T.wait(4)
    T.near("FIX-2740 le preset de la roue annulé, le repos suit encore la scène", a(), 4)

    reset(); add("MathNode", "m")
    local path = tmp("fondu.bbfx-project")
    dbg.crossfade_capture("A"); dbg.crossfade_capture("B"); dbg.crossfade_set(0); T.wait(3)
    dbg.save(path); dbg.load(path); T.wait_until(function() return T.exists("m") end); T.wait(8)
    edit("a", 4)
    dbg.performance_mode(true); T.wait(4)
    dbg.live_set("m", "a", 9); T.wait(2); dbg.panic_all(); T.wait(4)
    T.near("FIX-2741 un projet ouvert avec le fondu coché aussi", a(), 4)
    dbg.performance_mode(false); T.wait(3)
    os.remove(path)
end

local function laid()
    reset(); add("SceneObjectNode", "objet")
    dbg.select("objet"); T.wait(2)
    dbg.crossfade_preset("B", "hue_cycle")
    local shift
    T.wait_until(function()
        for _, name in ipairs(T.nodes()) do if dbg.node_type(name) == "ColorShiftNode" then shift = name end end
        return shift ~= nil
    end)
    T.wait(4)
    T.check("FIX-2742 un preset d'un côté du fondu se pose sur l'objet choisi", shift ~= nil and T.link_count("objet", "entity", shift, "entity") == 1, shift)
    reset()
end

-- ── Prendre la scène, sans zone ───────────────────────────────────────────

local function bare()
    reset(); add("SceneObjectNode", "objet")
    local function away(u, v) return math.abs(u.x - v.x) + math.abs(u.y - v.y) + math.abs(u.z - v.z) end
    dbg.move_view(0, 20, 160, 0, -5); T.wait(3)
    local taken = dbg.view_now()
    dbg.scene_capture("Verse"); T.wait(2)
    T.check("FIX-2744 sans zone, la scène prise est gardée", dbg.chord_has_scene("Verse"))
    dbg.move_view(180, 90, -60, 110, -25); T.wait(3)
    dbg.trigger_action("chord:Verse"); T.wait(4)
    T.check("FIX-2745 et l'accord rend la caméra", away(taken, dbg.view_now()) < 0.1, away(taken, dbg.view_now()))
    dbg.trigger_action("chord:Verse"); T.wait(4)
    local path = tmp("camera.bbfx-project")
    dbg.save(path); dbg.load(path); T.wait_until(function() return T.exists("objet") end); T.wait(6)
    T.check("FIX-2746 rouvert, le projet l'a toujours", dbg.chord_has_scene("Verse"))
    os.remove(path)
end

--- La caméra retenue est celle d'une scène : l'accord ne déplace pas celle d'une autre.
local function apart()
    reset(); add("SceneObjectNode", "objet"); add("SceneObjectNode", "ailleurs")
    local function away(u, v) return math.abs(u.x - v.x) + math.abs(u.y - v.y) + math.abs(u.z - v.z) end
    dbg.scene_make("Un", { "objet" }); T.wait(6); dbg.scene_make("Deux", { "ailleurs" }); T.wait(6)
    dbg.scene_show("Un", 0); T.wait(20)
    dbg.move_view(0, 20, 160, 0, -5); T.wait(3)
    local taken = dbg.view_now()
    dbg.scene_capture("Verse"); T.wait(2)
    dbg.move_view(180, 90, -60, 110, -25); T.wait(3)
    local one = dbg.view_now()
    dbg.scene_show("Deux", 0); T.wait(20)
    dbg.move_view(-40, 30, 220, 0, -5); T.wait(3)
    local two = dbg.view_now()
    dbg.trigger_action("chord:Verse"); T.wait(4)
    T.check("FIX-2757 l'accord d'une scène ne touche pas la caméra d'une autre", away(two, dbg.view_now()) < 0.1, away(two, dbg.view_now()))
    dbg.scene_show("Un", 0); T.wait(20)
    T.check("FIX-2758 il rappelle celle de la sienne", away(taken, dbg.view_now()) < 0.1, away(taken, dbg.view_now()))
    dbg.trigger_action("chord:Verse"); T.wait(4)
    T.check("FIX-2759 et la rend, une fois éteint", away(one, dbg.view_now()) < 0.1, away(one, dbg.view_now()))
end

-- ── Noms qui changent ─────────────────────────────────────────────────────

local function renamedSection()
    reset(); add("MathNode", "m")
    dbg.score_edit("insert", 0, 0, 4, "Premier"); dbg.score_edit("insert", 0, 8, 4, "Second"); T.wait(2)
    dbg.trigger_set_action(0, 0, "section:Second"); dbg.trigger_set_macro(0, 1, { "section:Second" })
    local function goes(slot) dbg.seek(0); T.wait(3); dbg.trigger_fire(0, slot); return T.wait_until(function() return dbg.get("time", "beat") >= 32 end, 400) end
    dbg.score_edit("rename", 2, 0, 0, "Final"); T.wait(2)
    T.check("FIX-2747 une section renommée, son pad y mène encore", goes(0))
    T.check("FIX-2748 une macro aussi", goes(1))
    dbg.undo(); T.wait(2)
    T.check("FIX-2749 le nom d'avant rendu, le pad le suit", goes(0))
end

local function renamedChord()
    reset(); add("MathNode", "m")
    local path = tmp("accords.bbfx-project")
    dbg.save(path); dbg.json_set(path, "/chords", '[{"name":"Intro","startBeat":0,"endBeat":4,"hue":0.1}]')
    dbg.load(path); T.wait_until(function() return T.exists("m") end); T.wait(6)
    dbg.trigger_set_macro(0, 1, { "chord:Intro" })
    dbg.trigger_fire(0, 0); T.wait(3)
    T.check("FIX-2750 l'accord est allumé", dbg.chord_active("Intro"))
    dbg.rename_chord("Intro", "Nef"); T.wait(3)
    T.check("FIX-2751 renommé, il le reste, et son pad porte son nom", dbg.chord_active("Nef") and dbg.trigger_active(0, 0) and dbg.trigger_label(0, 0) == "Nef", dbg.trigger_label(0, 0))
    dbg.trigger_fire(0, 0); T.wait(3)
    T.check("FIX-2752 un appui l'éteint", not dbg.chord_active("Nef"))
    dbg.trigger_fire(0, 1)
    T.check("FIX-2753 la macro l'allume", T.wait_until(function() return dbg.chord_active("Nef") end, 120))
    dbg.undo(); T.wait(3)
    T.check("FIX-2754 annulé, tout redit l'ancien nom", dbg.chord_active("Intro") and not dbg.chord_active("Nef") and dbg.trigger_label(0, 0) == "Intro", dbg.trigger_label(0, 0))
    os.remove(path); reset()
end

-- ── Plan des surfaces ─────────────────────────────────────────────────────

local function fresh()
    reset()
    dbg.surface_width(12); dbg.surface_picture("facade.png"); dbg.zone_add("mur", 0, 0, 1, 1); T.wait(2)
    dbg.new(); T.wait(4)
    T.near("FIX-2755 un nouveau projet reprend la taille d'office du plan", dbg.surface_width(), 10)
    local plan = dbg.surface_json()
    T.check("FIX-2756 sans l'image de fond ni les zones d'avant", not plan:find("facade", 1, true) and not plan:find('"mur"', 1, true), plan:sub(1, 200))
end

return T.parts({
    { "Pad rejoué", replayed },
    { "Accords allumés ensemble", chords },
    { "Attentes dans une boucle", looped },
    { "État de repos", rest },
    { "Preset d'un côté du fondu", laid },
    { "Scène prise sans zone", bare },
    { "Scène prise, une autre à l'image", apart },
    { "Section renommée", renamedSection },
    { "Accord renommé", renamedChord },
    { "Nouveau plan", fresh },
})
