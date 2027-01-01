-- v390_panneaux_2_b.lua — défauts d'avant la 3.9 : panneau Liaisons, grille du morceau, effets posés sur un objet (FIX-2550 à 2599).

local T = require "tests.harness"

local NOTE_ON, NOTE_OFF, CC = 0x90, 0x80, 0xB0
local function midi(status, data1, data2, channel) dbg.midi_inject(channel or 1, status, data1, data2) end
local function reset() dbg.learn_clear(); dbg.new(); T.wait(4) end
local function add(kind, name) dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100); T.wait(2) end
--- Attend un geste pour cette entrée, puis le fait.
local function learn(node, port, status, number, value)
    dbg.learn_start(node, port); T.wait(2)
    midi(status, number, value); T.wait(3)
end

-- ── Liaisons ──────────────────────────────────────────────────────────────

local function soft()
    reset(); add("MathNode", "cible")
    dbg.performance_mode(true); T.wait(3)
    dbg.trigger_set_action(0, 0, "disable:cible"); dbg.trigger_momentary(0, 0, true)
    learn("performance", "pad1", NOTE_ON, 36, 30)
    T.check("FIX-2550 un pad frappé doucement s'allume", dbg.trigger_active(0, 0))
    midi(NOTE_OFF, 36, 0); T.wait(3)
    T.check("FIX-2551 et se relâche", not dbg.trigger_active(0, 0))
    dbg.trigger_momentary(0, 0, false); dbg.trigger_give(0, 0, ""); dbg.performance_mode(false); T.wait(3)

    dbg.set("cible", "enabled", 0); T.wait(3)
    learn("cible", "enabled", NOTE_ON, 40, 30)
    T.check("FIX-2552 une note douce allume un nœud", dbg.is_enabled("cible"))
    learn("cible", "a", NOTE_ON, 41, 64)
    T.near("FIX-2553 sur un nombre, la force compte", dbg.get("cible", "a"), 64 / 127, 0.001)

    -- Appui et relâchement dans la même image : l'entrée passe par 1, puis revient.
    add("TextureCycleNode", "images")
    learn("images", "next", NOTE_ON, 42, 100); midi(NOTE_OFF, 42, 0); T.wait(3)
    midi(NOTE_ON, 42, 100); midi(NOTE_OFF, 42, 0)
    T.check("FIX-2554 une note très courte est jouée, puis relâchée",
        T.wait_until(function() return dbg.get("images", "next") == 1 end, 10) and T.wait_until(function() return dbg.get("images", "next") == 0 end, 10))
end

local function single()
    reset(); add("MathNode", "cible")
    learn("cible", "a", CC, 1, 64)
    learn("cible", "a", CC, 2, 127)
    midi(CC, 1, 20); T.wait(3)
    T.near("FIX-2555 la nouvelle commande remplace l'ancienne", dbg.get("cible", "a"), 1, 0.001)
    midi(CC, 2, 0); T.wait(3)
    T.near("FIX-2556 et c'est elle qui conduit", dbg.get("cible", "a"), 0, 0.001)
end

local function waiting()
    reset(); add("MathNode", "cible")
    dbg.show_panel("Learn Panel", true); T.wait(3)
    dbg.learn_start("cible", "a"); T.wait(2)
    dbg.show_panel("Learn Panel", false); T.wait(3)
    T.check("FIX-2557 fermer le panneau arrête l'attente", not dbg.learn_pending())
    dbg.learn_start("cible", "a"); T.wait(2)
    dbg.rename("cible", "renomme"); T.wait(3)
    midi(CC, 3, 127); T.wait(3)
    T.near("FIX-2558 l'attente suit un nœud renommé", dbg.get("renomme", "a"), 1, 0.001)
    dbg.learn_start("renomme", "b"); T.wait(2)
    dbg.delete("renomme"); T.wait_until(function() return not T.exists("renomme") end, 100); T.wait(2)
    T.check("FIX-2559 elle s'arrête avec son nœud", not dbg.learn_pending())
    add("MathNode", "autre"); dbg.learn_start("autre", "a"); T.wait(2)
    dbg.new(); T.wait(4)
    T.check("FIX-2560 et avec le projet", not dbg.learn_pending())
    dbg.learn_clear()
end

-- ── La grille du morceau ──────────────────────────────────────────────────

--- Tempo, premier temps, énergie et parties de la carte, en un texte.
local function map()
    local at = bbfx.music.getMap()
    local parts = {}
    for _, part in ipairs(at.sections) do parts[#parts + 1] = part.kind .. part.bar .. "+" .. part.bars end
    for _, level in ipairs(at.energy) do parts[#parts + 1] = string.format("%.3f", level) end
    return string.format("%.4f %.4f %s ", at.bpm, at.first_beat_s, tostring(at.corrected)) .. table.concat(parts, " ")
end

local function grid()
    dbg.new(); T.wait(4)
    dbg.timeline_paused(true)
    dbg.music_load("resources/pack/music/regie.ogg")
    T.wait_until(function() return dbg.music_info().analyzed end, 1800); T.wait(3)
    local heard, info, depth = map(), dbg.music_info(), dbg.undo_depth()
    for beat = 0, 15 do dbg.music_tap(1 + beat * 60 / 100); T.wait(1) end
    T.near("FIX-2561 seize coups réguliers donnent le tempo", dbg.music_info().bpm, 100, 0.01)
    T.equal("FIX-2566 en un seul geste", dbg.undo_depth(), depth + 1)
    dbg.undo(); T.wait(3)
    T.equal("FIX-2562 annuler rend la carte de l'analyse, énergie et parties comprises", map(), heard)
    T.equal("FIX-2567 et l'historique d'avant", dbg.undo_depth(), depth)
    dbg.redo(); T.wait(3)
    T.near("FIX-2563 rétablir remet la correction", dbg.music_info().bpm, 100, 0.01)
    dbg.undo(); T.wait(3)

    bbfx.music.setGrid(info.bpm, info.first_beat); T.wait(2)
    local corrected = map()
    for _ = 1, 10 do bbfx.music.setGrid(info.bpm / 2, info.first_beat); bbfx.music.setGrid(info.bpm, info.first_beat) end
    T.wait(2)
    T.equal("FIX-2564 moitié puis double, dix fois : rien ne se perd", map(), corrected)

    depth = dbg.undo_depth()
    for beat = 0, 5 do dbg.music_tap(40 + beat * 60 / 500); T.wait(1) end
    T.equal("FIX-2568 un tempo impossible ne laisse pas de geste vide", dbg.undo_depth(), depth)

    dbg.show_panel("Timeline", true); dbg.focus_panel("Timeline"); T.wait(3)
    dbg.press("="); T.wait(3)
    T.check("FIX-2565 le tempo réglé depuis la timeline", math.abs(dbg.music_info().bpm - info.bpm) > 0.5, dbg.music_info().bpm)
    dbg.undo(); T.wait(3)
    T.equal("FIX-2573 s'annule de même", map(), corrected)
    dbg.new(); T.wait(4)
end

-- ── Effets d'un objet ─────────────────────────────────────────────────────

--- Les effets reliés à cet objet, dans l'ordre de leurs liens.
local function worn(object)
    local list, start = {}, object .. ".entity -> "
    for _, link in ipairs(dbg.links()) do
        if link:sub(1, #start) == start then list[#list + 1] = link:sub(#start + 1):match("^(.*)%.entity$") end
    end
    return list
end

local function elsewhere()
    reset()
    add("SceneObjectNode", "objet"); dbg.scene_make("Ville", { "objet" }); T.wait(6)
    add("SceneObjectNode", "vague"); dbg.scene_make("Mer", { "vague" }); T.wait(6)
    dbg.scene_show("Mer", 0); T.wait_until(function() return dbg.scene_mix().to == "Mer" end, 200)
    dbg.content_add("PerlinFxNode", "", "objet")
    T.wait_until(function() return #worn("objet") > 0 end, 100)
    local effect = worn("objet")[1]
    T.check("FIX-2569 un effet posé sur l'objet d'une autre scène lui est relié", effect ~= nil)
    local there = false
    for _, name in ipairs(dbg.scene_list()["Ville"].nodes) do there = there or name == effect end
    T.check("FIX-2570 et vit dans la scène de l'objet", there, tostring(effect))
end

local function order()
    reset()
    add("SceneObjectNode", "objet"); add("PerlinFxNode", "un"); add("TextureNode", "deux"); add("MaterialNode", "trois")
    for _, effect in ipairs { "un", "deux", "trois" } do dbg.link("objet", "entity", effect, "entity") end
    T.wait_until(function() return #worn("objet") == 3 end, 100)
    dbg.fx_reorder("objet", { "trois", "un", "deux" }); T.wait(4)
    T.equal("FIX-2571 les effets se rangent", table.concat(worn("objet"), " "), "trois un deux")
    dbg.undo(); T.wait(4)
    T.equal("FIX-2572 et annuler rend l'ordre d'avant", table.concat(worn("objet"), " "), "un deux trois")
end

return T.parts({
    { "Notes douces et courtes", soft },
    { "Une commande par entrée", single },
    { "Attente d'un geste", waiting },
    { "Grille du morceau", grid },
    { "Effet dans une autre scène", elsewhere },
    { "Ordre des effets", order },
})
