-- v390_panneaux_4_c.lua — défauts d'avant la 3.9 corrigés dans le mode Performance, la partition, les prises, le plan des
-- surfaces, les plugins et la liste des objets (FIX-2767 à FIX-2799).

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.toast_clear() end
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
--- Attend que ce texte soit dessiné quelque part.
local function shown(text)
    return T.wait_until(function() dbg.read_text(); T.frames(3); return dbg.shown_text():find(text, 1, true) ~= nil end, 300)
end
--- Une valeur de la première zone du plan ; rien s'il n'y en a pas.
local function zone(key)
    local path = T.tmp("plan.json")
    write(path, dbg.surface_json())
    local there, value = pcall(dbg.json_get, path, "/zones/0/" .. key)
    os.remove(path)
    return there and tonumber(value) or nil
end

-- ── Mode Performance ──────────────────────────────────────────────────────

local function held()
    reset()
    add("MathNode", "cible")
    dbg.performance_mode(true); T.wait(4)
    dbg.trigger_page(0)
    dbg.trigger_set_action(0, 0, "disable:cible"); dbg.trigger_momentary(0, 0, true)
    dbg.midi_learn_trigger(0); T.wait(1)
    dbg.midi_inject(1, 0x90, 36, 100)
    T.check("FIX-2767 un pad tenu au MIDI s'allume", T.wait_until(function() return dbg.trigger_active(0, 0) and not dbg.is_enabled("cible") end, 100))
    dbg.performance_mode(false); T.wait(4)
    dbg.midi_inject(1, 0x80, 36, 0)
    T.check("FIX-2768 il se relâche aussi hors du mode Performance", T.wait_until(function() return not dbg.trigger_active(0, 0) and dbg.is_enabled("cible") end, 100))
    dbg.trigger_momentary(0, 0, false)
end

local function levels()
    reset()
    add("AudioAnalyzerNode", "ana")
    dbg.performance_mode(true); T.wait(4)
    --- La barre la plus haute pendant un son de cette hauteur, 0 si aucune ne monte.
    local function tallest(hertz)
        for _ = 1, 8 do dbg.audio_feed(0.3, hertz); T.wait(1) end
        local bars, best = dbg.level_bars(), 1
        for i = 2, 5 do if bars[i] > bars[best] then best = i end end
        return bars[best] > 0 and best or 0
    end
    T.equal("FIX-2769 un son très grave lève la première barre", tallest(40), 1)
    T.equal("FIX-2770 un son très aigu lève la dernière", tallest(14000), 5)
    dbg.delete("ana")
    T.check("FIX-2771 sans nœud d'analyse, les barres retombent", T.wait_until(function()
        for _, level in ipairs(dbg.level_bars()) do if level ~= 0 then return false end end
        return true
    end, 100))
    dbg.performance_mode(false); T.wait(2)
end

-- ── Partition ─────────────────────────────────────────────────────────────

local function dropped()
    reset()
    dbg.timeline_paused(true)
    dbg.show_panel("Timeline", true)
    dbg.score_edit("insert", 0, 0, 4, "Une")
    dbg.score_edit("insert", 0, 8, 4, "Deux"); T.wait(2)
    dbg.timeline_view(0, 12); T.wait(6)          -- la place d'une section est celle du dernier dessin
    T.wait_until(function() return dbg.section_point("Une", 0.5) end, 100)
    local x, y = dbg.section_point("Une", 0.5)
    local function bar() for _, s in ipairs(dbg.score_json().sections) do if s.name == "Une" then return s.bar end end end
    local depth, before = dbg.undo_depth(), bar()
    dbg.mouse(x, y, false); T.wait(3)
    dbg.mouse(x, y, true); T.wait(3)
    for i = 1, 8 do dbg.mouse(x + 12 * i, y, true); T.wait(1) end
    T.check("FIX-2772 la section suit la souris", bar() ~= before, bar())
    dbg.show_panel("Timeline", false)
    T.check("FIX-2773 la timeline fermée la rend à sa place", T.wait_until(function() return bar() == before end, 100), bar())
    dbg.mouse(x, y, false); T.wait(2)
    dbg.show_panel("Timeline", true); T.wait(4)
    T.equal("FIX-2774 rouverte, rien n'est resté accroché", bar(), before)
    T.equal("FIX-2775 et rien n'est à annuler", dbg.undo_depth(), depth)
end

-- ── Prises ────────────────────────────────────────────────────────────────

local function takes()
    reset()
    local path = dbg.user_folder("recordings") .. "/essai_panneaux_4_c.bbfx-session"
    local rows = {}
    for i = 0, 7 do rows[#rows + 1] = string.format('{"t":%.1f,"b":%.1f,"sound":"%s"}', 0.1 + i * 0.3, 0.2 + i * 0.6, ("0"):rep(64)) end
    write(path, '{"bbfx_session":2,"version":"3.9.0","beat":0,"bpm":120,"playing":true,"values":[],"heard":[],"faders":[0,0,0,0,0,0,0,0],'
        .. '"pads":[],"chords":[],"crossfading":false,"crossfader":0,"scene":"","shot":"","shotBeat":0}\n' .. table.concat(rows, "\n") .. '\n{"t":2.8,"b":5.6,"end":true}\n')
    dbg.show_panel("Timeline", true); T.wait(4)
    dbg.push_item("Timeline", "Takes")
    T.check("FIX-2776 le menu des prises montre la prise", shown("essai_panneaux_4_c"))
    T.check("FIX-2777 sa durée arrive ensuite, sans compter le son entendu comme un geste", shown("0:02, 0 gest"))
    dbg.press("Escape"); T.wait(3)
    os.remove(path)
end

-- ── Plan des surfaces ─────────────────────────────────────────────────────

local function plan()
    reset()
    dbg.show_panel("Surface Editor", true); dbg.focus_panel("Surface Editor"); T.wait(6)
    dbg.surface_add(0.25, 0.25, 0.5, 0.5); T.wait(4)
    local left, top, wide, high = dbg.surface_plan()
    -- Le bord haut, saisi cinq pixels à côté de son milieu.
    local x, y = left + wide * 0.5 + 5, top + high * 0.25 + 3
    dbg.mouse(x, y, false); T.wait(25); dbg.mouse(x, y, true); T.wait(2)
    for i = 1, 8 do dbg.mouse(x, y - high * 0.1 * i / 8, true); T.wait(1) end
    dbg.mouse(x, y - high * 0.1, false); T.wait(3)
    T.check("FIX-2778 le bord haut se saisit à cinq pixels de son milieu", (zone("y") or 1) < 0.2 and zone("height") > 0.55, zone("y"))
    T.near("FIX-2779 et le bas ne bouge pas", (zone("y") or -1) + (zone("height") or 0), 0.75, 0.01)

    reset()
    dbg.show_panel("Surface Editor", true); dbg.focus_panel("Surface Editor"); T.wait(6)
    left, top, wide, high = dbg.surface_plan()
    x, y = left + wide * 0.25, top + high * 0.25
    dbg.mouse(x, y, false); T.wait(25); dbg.mouse(x, y, true, 1); T.wait(2); dbg.mouse(x, y, false, 1); T.wait(4)
    local size = dbg.font_size()
    dbg.mouse(x + size * 2, y + size, false); T.wait(3); dbg.mouse(x + size * 2, y + size, true); T.wait(2); dbg.mouse(x + size * 2, y + size, false); T.wait(4)
    T.near("FIX-2780 « Ajouter une zone ici » la pose où l'on a cliqué", (zone("x") or -1) + (zone("width") or 0) / 2, 0.25, 0.02)
    T.near("FIX-2781 en hauteur aussi", (zone("y") or -1) + (zone("height") or 0) / 2, 0.25, 0.02)
    dbg.show_panel("Surface Editor", false)
end

local function picture()
    reset()
    dbg.show_panel("Surface Editor", true); dbg.focus_panel("Surface Editor"); T.wait(4)
    dbg.surface_picture(T.tmp("absente.png"))
    T.check("FIX-2782 une image de fond illisible est dite", T.wait_until(function() return said("This background image could not be read: {}") end, 100))
    dbg.toast_clear(); T.wait(20)
    T.check("FIX-2783 une seule fois", not said("This background image could not be read: {}"))
    dbg.surface_picture(""); T.wait(3)
    dbg.show_panel("Surface Editor", false)
end

-- ── Liste des objets et erreurs de plugins ────────────────────────────────

local function list()
    reset()
    add("GraphicNode", "graphisme")
    dbg.show_panel("Scene Hierarchy", true); dbg.focus_panel("Scene Hierarchy")
    T.check("FIX-2784 un graphisme a son signe dans la liste", shown("[G]"))
    T.check("FIX-2785 et plus de point d'interrogation", not dbg.shown_text():find("[?]", 1, true))
    local depth = dbg.undo_depth()
    T.check("FIX-2786 le cadenas verrouille", dbg.ui_lock("graphisme", true))
    T.equal("FIX-2787 en un geste", dbg.undo_depth(), depth + 1)
    dbg.undo(); T.wait(2)
    T.check("FIX-2788 que Ctrl+Z annule", not dbg.ui_lock("graphisme"))
    dbg.redo(); T.wait(2)
    T.check("FIX-2789 et que Ctrl+Y refait", dbg.ui_lock("graphisme"))
end

local function errors()
    reset()
    bbfx.ui.registerPanel("Essai d'erreur", function() error("panne voulue") end); T.wait(6)
    bbfx.ui.unregisterPanel("Essai d'erreur"); bbfx.ui._unregisterAllForPlugin("")
    dbg.show_panel("Plugin Errors", true); T.wait(4)
    dbg.focus_panel("Plugin Errors##pmgr_err"); T.wait(2)
    T.check("FIX-2790 la gravité d'une erreur est dans la langue de l'interface", shown("[" .. dbg.tr("Error") .. "]"))
    dbg.show_panel("Plugin Errors", false)
end

return T.parts({
    { "Pad tenu au MIDI", held },
    { "Barres de niveau", levels },
    { "Section glissée", dropped },
    { "Menu des prises", takes },
    { "Zones du plan", plan },
    { "Image de fond", picture },
    { "Liste des objets", list },
    { "Erreurs de plugins", errors },
})
