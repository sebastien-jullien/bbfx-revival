-- v353_shortcuts.lua — raccourcis clavier : tous répondent, quel que soit le panneau qui a le clavier
local T = require 'tests.harness'

local PANELS = { "Viewport", "Node Editor", "Inspector", "Timeline", "Console", "Scene Hierarchy", "Presets", "Effect Rack" }
local TOGGLES = {   -- raccourci, touche, modificateurs, fenêtre
    { "F2", nil, "Console" }, { "F3", nil, "Inspector" }, { "F4", nil, "Timeline" }, { "F6", nil, "Presets" },
    { "F7", nil, "Node Editor" }, { "F8", nil, "Scene Hierarchy" }, { "F9", nil, "Effect Rack" },
    { "O", "ctrl+shift", "Output Manager" }, { "S", "ctrl+shift", "Surface Editor" },
    { "M", "ctrl+shift", "Master View" }, { "X", "ctrl+shift", "Plugin Manager##v35" }, { "E", "ctrl+shift", "Plugin Errors##pmgr_err" },
    { "C", "ctrl+shift", "Community Browser##v35" }, { "G", "ctrl+shift", "Gamepad##gp_panel" }, { "A", "ctrl+shift", "Asset Browser" },
    { "L", "ctrl+shift", "Learn Bindings" },
}

local function press(key, mods, place) dbg.press(key, mods or "", place); T.wait(3) end
local function count(prefix)
    local n = 0
    for _, name in ipairs(T.nodes()) do if name:find(prefix, 1, true) == 1 then n = n + 1 end end
    return n
end
local function eye() local s = dbg.ui_state(); return s.eye_x, s.eye_y, s.eye_z end
local function moved(x, y, z)
    local a, b, c = eye()
    return math.abs(a - x) + math.abs(b - y) + math.abs(c - z) > 0.5
end
local function select(...) dbg.select_nodes(...); T.wait(4) end

local function scene()
    dbg.new(); T.wait(4)
    dbg.timeline_paused(true)
    dbg.create("SceneObjectNode", "objet"); dbg.create("LFONode", "lfo"); dbg.create("MathNode", "calcul"); T.wait(6)
end

-- Chaque essai part de l'état laissé par le précédent, et le remet comme il était.
local GESTURES = {
    { "Espace", function()
        press("Space"); local on = not dbg.timeline_paused(); press("Space"); return on and dbg.timeline_paused() end },
    { "+ et Ctrl+-", function()
        local b = dbg.tempo(); press("="); local up = dbg.tempo(); press("Keypad -", "ctrl"); local down = dbg.tempo()
        dbg.tempo(b); T.wait(2); return up == b + 1 and down == b - 4 end },
    { "M et Ctrl+Z, Ctrl+Y", function()
        local n = dbg.ui_state().cues; press("M"); local one = dbg.ui_state().cues; press("Z", "ctrl"); local none = dbg.ui_state().cues
        press("Y", "ctrl"); local again = dbg.ui_state().cues; press("Z", "ctrl")
        return one == n + 1 and none == n and again == n + 1 end },
    { "L", function() local l = dbg.ui_state().loop; press("L"); local on = dbg.ui_state().loop; press("L"); return on ~= l and dbg.ui_state().loop == l end },
    { "Ctrl+D", function() select("objet"); press("D", "ctrl"); local n = count("objet"); press("Z", "ctrl"); return n == 2 and count("objet") == 1 end },
    { "Ctrl+C, Ctrl+V", function()
        select("lfo"); press("C", "ctrl"); press("V", "ctrl"); local n = count("lfo"); press("Z", "ctrl"); return n == 2 and count("lfo") == 1 end },
    { "Suppr", function()
        select("objet"); press("Delete"); local gone = count("objet"); press("Z", "ctrl"); T.wait(4); return gone == 0 and count("objet") == 1 end },
    { "Ctrl+G", function()
        select("lfo", "calcul"); local n = dbg.ui_state().groups; press("G", "ctrl"); local one = dbg.ui_state().groups; press("Z", "ctrl")
        return one == n + 1 and dbg.ui_state().groups == n end },
    { "Ctrl+L", function()
        select("lfo", "calcul"); local n = #dbg.graph_links(); press("L", "ctrl"); local one = #dbg.graph_links(); press("Z", "ctrl")
        return one == n + 1 and #dbg.graph_links() == n end },
    { "H", function() select("objet"); press("H"); local hidden = not dbg.node_visible("objet"); press("H"); return hidden and dbg.node_visible("objet") end },
    { "F, Origine", function()
        select("objet"); press("Home"); local x, y, z = eye(); press("F"); local near = moved(x, y, z); press("Home"); return near and not moved(x, y, z) end },
    { "Pavé 1, 3, 7", function()
        local bad = false
        for _, k in ipairs { "1", "3", "7" } do
            for _, mods in ipairs { "", "ctrl" } do
                press("Home"); local x, y, z = eye(); press("Keypad " .. k, mods); T.wait(40)
                bad = bad or not moved(x, y, z)
            end
        end
        press("Home"); return not bad end },
    { "G, R, S, Échap", function()
        select("objet")
        for _, k in ipairs { "G", "R", "S" } do
            press(k); if not dbg.ui_state().gizmo_keyboard then return false end
            press("X"); press("Escape"); if dbg.ui_state().gizmo_keyboard then return false end
        end
        return true end },
    { "A, E, T", function()
        press("A"); local a = dbg.ui_state().tool; press("E"); local e = dbg.ui_state().tool; press("T"); local t = dbg.ui_state().tool; press("A")
        return a ~= e and e ~= t and a ~= t end },
    { "Ctrl+Espace", function() press("Space", "ctrl"); local open = dbg.popup_open(); press("Escape"); return open and not dbg.popup_open() end },
    { "Ctrl+Maj+P", function() press("P", "ctrl+shift"); local open = dbg.popup_open(); press("Escape"); T.wait(2); return open and not dbg.popup_open() end },
    { "F1", function() press("F1"); local open = dbg.panel_visible("Documentation"); dbg.show_panel("Documentation", false); T.wait(2); return open end },
    { "Ctrl+,", function() press(",", "ctrl"); local open = dbg.popup_open() or dbg.panel_visible("Settings"); press("Escape"); return open end },
    { "Ctrl+E", function() press("E", "ctrl"); local open = dbg.popup_open(); press("Escape"); return open and not dbg.popup_open() end },
}

local function each_panel()
    scene()
    for _, entry in ipairs(TOGGLES) do
        if entry[1]:sub(1, 1) == "F" and not dbg.panel_visible(entry[3]) then press(entry[1]) end
    end
    for _, panel in ipairs(PANELS) do
        local failed = {}
        T.check("RAC-001 le panneau " .. panel .. " est là", dbg.focus_panel(panel))
        for _, gesture in ipairs(GESTURES) do
            dbg.focus_panel(panel); T.wait(1)
            if not gesture[2]() then table.insert(failed, gesture[1]) end
        end
        for _, entry in ipairs(TOGGLES) do
            dbg.focus_panel(panel); T.wait(1)
            local before = dbg.panel_visible(entry[3])
            press(entry[1], entry[2]); local flipped = dbg.panel_visible(entry[3]) ~= before
            press(entry[1], entry[2]); local back = dbg.panel_visible(entry[3]) == before
            if not (flipped and back) then table.insert(failed, (entry[2] and "Ctrl+Maj+" or "") .. entry[1]) end
        end
        T.check("RAC-002 tous les raccourcis depuis " .. panel, #failed == 0, table.concat(failed, " ; "))
    end
    T.graph_is_sound("RAC-003 graphe sain")
end

-- ── Repères, images clés : la timeline répond quand elle a le clavier ───────
local function timeline()
    scene()
    dbg.seek(0); T.wait(2)
    press("M"); dbg.seek(8); T.wait(2); press("M"); T.wait(1)
    dbg.focus_panel("Inspector"); press("Left", "ctrl"); T.wait(2)
    T.near("RAC-010 Ctrl+gauche va au repère précédent", dbg.playhead(), 0, 0.05)
    press("Right", "ctrl"); T.wait(2)
    T.near("RAC-011 Ctrl+droite au suivant", dbg.playhead(), 8, 0.05)
    dbg.clear_selection(); dbg.focus_panel("Timeline"); T.wait(2)
    local cues = dbg.ui_state().cues
    press("Delete")
    T.equal("RAC-012 Suppr retire le repère choisi", dbg.ui_state().cues, cues - 1)
    T.equal("RAC-013 et aucun nœud", count("objet") + count("lfo") + count("calcul"), 3)

    dbg.keyframe("lfo", "amplitude", 1.2, 1.0); dbg.keyframe("lfo", "amplitude", 2.7, 0.5); T.wait(2)
    local function beats() return table.concat(dbg.keyframe_beats("lfo", "amplitude"), " ") end
    local before = beats()
    select("objet"); dbg.focus_panel("Timeline"); dbg.select_keyframe("lfo", "amplitude", 0); T.wait(2)
    press("C", "ctrl"); press("V", "ctrl")
    T.equal("RAC-014 Ctrl+C, Ctrl+V copie l'image clé à la tête de lecture", #dbg.keyframe_beats("lfo", "amplitude"), 3)
    T.equal("RAC-015 aucun nœud collé", count("objet"), 1)
    press("Z", "ctrl"); T.equal("RAC-016 d'un seul Ctrl+Z", beats(), before)
    dbg.focus_panel("Timeline"); dbg.select_keyframe("lfo", "amplitude", 0); T.wait(1)
    press("Delete")
    T.equal("RAC-017 Suppr retire l'image clé, pas le nœud choisi", #dbg.keyframe_beats("lfo", "amplitude") * 10 + count("objet"), 11)
    press("Z", "ctrl")
    dbg.focus_panel("Timeline"); T.wait(1); press("Q", "ctrl")
    T.check("RAC-018 Ctrl+Q ouvre le calage, sans fermer le Studio", dbg.popup_open() and dbg.is_running() and not dbg.asking_to_leave())
    press("Escape")
    dbg.focus_panel("Inspector"); T.wait(1); press("Delete"); T.wait(3)
    T.equal("RAC-019 depuis un autre panneau, Suppr vise le nœud choisi", count("objet"), 0)
    press("Z", "ctrl"); T.wait(3)
end

-- ── Clavier français : les chiffres se lisent à leur place ──────────────────
local function azerty()
    scene()
    press("&", "ctrl", "1"); T.check("RAC-020 Ctrl+& enregistre la vue 1", dbg.bookmark_set(0))
    press("ç", "ctrl", "9"); T.check("RAC-021 Ctrl+ç la vue 9", dbg.bookmark_set(8))
    dbg.toast_clear(); press("&", "ctrl+shift", "1")
    T.check("RAC-022 Ctrl+Maj+& : PANIC ALL", dbg.toast_showing("PANIC ALL"))
    dbg.performance_mode(true); T.wait(4)
    local keys, dead = { "&", "é", "\"", "'", "(", "-", "è", "_", "ç", "A", "Z", "E", "R", "T" }, {}
    local places = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "Q", "W", "E", "R", "T" }
    local bpm = dbg.tempo()
    for i, key in ipairs(keys) do
        dbg.trigger_set_action(0, i - 1, "chord:essai" .. i)
        press(key, "", places[i])
        if not dbg.trigger_active(0, i - 1) then table.insert(dead, places[i]) end
    end
    T.check("RAC-023 les pads 1 à 14 répondent en AZERTY", #dead == 0, table.concat(dead, " "))
    T.equal("RAC-024 sans changer le tempo", dbg.tempo(), bpm)
    dbg.trigger_page_add(); T.wait(2); press("Tab")
    T.equal("RAC-025 Tab passe à la page suivante", dbg.ui_state().trigger_page, 1)
    local before = #T.nodes()
    press("Delete"); press("D", "ctrl"); T.wait(2)
    T.equal("RAC-026 Suppr et Ctrl+D ne touchent pas au graphe en plein spectacle", #T.nodes(), before)
    dbg.panic_all(); T.wait(3)
    press("F5"); T.equal("RAC-027 F5 quitte le mode", dbg.performance_mode(), false)

    -- Alt Gr arrive comme Ctrl+Alt : il sert à écrire « @ » ou « ] », pas à commander.
    local nodes, cues = #T.nodes(), dbg.ui_state().cues
    select("objet")
    for _, k in ipairs { "D", "G", "V", "M", "Delete" } do press(k, "ctrl+alt") end
    T.check("RAC-028 Alt Gr ne déclenche rien", #T.nodes() == nodes and dbg.ui_state().cues == cues)
end

-- ── Une touche attribuée à un effet ─────────────────────────────────────────
local function bound_key()
    scene()
    dbg.bind_key("lfo", "K"); T.wait(1)
    dbg.focus_panel("Inspector"); press("K")
    T.equal("RAC-030 la touche attribuée éteint l'effet, panneau quelconque", dbg.is_enabled("lfo"), false)
    press("K"); T.equal("RAC-031 et le rallume", dbg.is_enabled("lfo"), true)
    press("Z", "ctrl"); T.equal("RAC-032 un appui joué n'entre pas dans l'historique", dbg.is_enabled("lfo"), true)
end

-- ── Choisir dans un panneau choisit partout ─────────────────────────────────
local function shared_selection()
    scene()
    select("lfo"); press("H")
    dbg.select("objet"); T.wait(4)
    T.equal("RAC-040 l'éditeur suit le choix fait ailleurs", table.concat(dbg.selection(), " "), "objet")
    T.check("RAC-041 les poignées aussi", dbg.ui_state().gizmo_target)
    select("calcul")
    T.equal("RAC-042 un nœud sans objet retire les poignées", dbg.ui_state().gizmo_target, false)
    press("Escape")
    T.equal("RAC-043 Échap ne laisse rien de choisi", #dbg.selection(), 0)
    local n = #T.nodes(); press("Delete")
    T.equal("RAC-044 Suppr sans choix ne supprime rien", #T.nodes(), n)
end

return function()
    each_panel()
    timeline()
    azerty()
    bound_key()
    shared_selection()
    T.clear()
end
