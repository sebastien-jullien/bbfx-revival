-- v390_panneaux_3_a.lua — le graphe : notes et groupes qui suivent leur nœud, copier et coller, Suppr sur un lien (FIX-2600 à
-- FIX-2649). Les menus et le panneau Sorties sont essayés à la souris, dans l'étape `ui` (U-372 à U-375).

local T = require "tests.harness"

local function press(key, mods) dbg.press(key, mods or ""); T.wait(3) end
local function reset() dbg.new(); T.wait(4); dbg.timeline_paused(true); dbg.tempo(120) end
local function add(kind, name) dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100); T.wait(2) end
local function select(...) dbg.select_nodes(...); T.wait(4) end
local function gone(name) return T.wait_until(function() return not T.exists(name) end, 100) end
local function delete(name) dbg.ui_delete(name); gone(name); T.wait(2) end
local function back(...)
    dbg.undo()
    for _, name in ipairs { ... } do T.wait_until(function() return T.exists(name) end, 100) end
    T.wait(3)
end
--- Ce que le projet garde du graphe : groupes, notes, nœuds repliés.
local function notes() return dbg.state_json("/extra/nodeEditor") end
--- Les copies collées d'un nœud.
local function copies(name)
    local found = {}
    for _, one in ipairs((T.nodes())) do if one:find(name .. "_copy", 1, true) == 1 then found[#found + 1] = one end end
    return found
end
local function paste() press("V", "ctrl"); T.wait(3) end

local function followed()
    reset()
    add("LFONode", "a"); add("LFONode", "b"); add("LFONode", "c")
    select("a", "b"); dbg.group("Duo"); dbg.comment("a", "note de a"); dbg.collapse("a", true); T.wait(2)
    local before = notes()
    delete("a")
    T.equal("FIX-2600 la note part avec son nœud", dbg.get_comment("a"), "")
    T.check("FIX-2601 son repli aussi", not dbg.is_collapsed("a"))
    back("a")
    T.equal("FIX-2602 l'annulation rend note, repli et place dans le groupe", notes(), before)
    delete("a"); delete("b")
    T.equal("FIX-2603 un groupe sans nœud n'existe plus", #dbg.list_groups(), 0)
    back("b"); back("a")
    T.equal("FIX-2604 deux annulations le rendent tel qu'il était", notes(), before)
    delete("a"); add("LFONode", "a")
    T.equal("FIX-2605 un nœud neuf du même nom arrive sans la note", dbg.get_comment("a"), "")
    dbg.comment("a", "note de a"); dbg.comment("b", "note de b")
    dbg.delete("a"); gone("a"); T.wait(2)           -- retiré par un script : sa note reste, personne ne l'a annulée
    dbg.rename("b", "a"); T.wait(3)
    T.equal("FIX-2606 un nœud renommé garde sa note, pas celle du disparu", dbg.get_comment("a"), "note de b")
end

local function clock()
    reset()
    add("MathNode", "calcul"); dbg.link("time", "total", "calcul", "a"); T.wait(4)
    select("time", "calcul"); press("C", "ctrl"); dbg.tempo(140); T.wait(2); paste()
    local copy = copies("calcul")[1]
    T.check("FIX-2607 le nœud est collé", copy)
    T.near("FIX-2608 coller l'horloge ne remet pas l'ancien tempo", dbg.tempo(), 140, 0.01)
    T.equal("FIX-2609 la copie est reliée à l'horloge", T.link_count("time", "total", copy or "", "a"), 1)
end

local function sound()
    reset()
    add("AudioAnalyzerNode", "analyse"); add("BeatDetectorNode", "battement"); T.wait(4)
    T.equal("FIX-2610 le détecteur écoute l'analyse", T.link_count("analyse", "audio", "battement", "audio"), 1)
    local function check(first, count)
        local ear, beat = copies("analyse")[1] or "", copies("battement")[1] or ""
        T.equal(first .. " deux nœuds de plus, pas davantage", #T.nodes(), count + 2)
        local heard = {}
        for _, link in ipairs(dbg.graph_links()) do
            local from, to = link:match("^(.-) %-> (.+)$")
            if to == beat .. ".audio" then heard[#heard + 1] = from end
        end
        T.equal(first .. " la copie du détecteur n'écoute que la copie de l'analyse", table.concat(heard, " "), ear .. ".audio")
    end
    local count = #T.nodes()
    select("analyse", "battement"); press("C", "ctrl"); paste()
    check("FIX-2611", count)
    for _, name in ipairs { copies("analyse")[1], copies("battement")[1], "analyse", "battement" } do delete(name) end
    count = #T.nodes()
    paste()
    check("FIX-2612 originaux supprimés :", count)
end

local function twenty()
    reset()
    add("MathNode", "calcul"); T.wait(4)
    select("calcul"); press("C", "ctrl")
    for _ = 1, 20 do paste() end
    T.wait(6)
    local low, high = math.huge, -math.huge
    for _, name in ipairs(copies("calcul")) do
        local known, x = dbg.node_pos(name)
        if known then low, high = math.min(low, x), math.max(high, x) end
    end
    T.equal("FIX-2613 vingt collages, vingt copies", #copies("calcul"), 20)
    T.check("FIX-2614 toutes près les unes des autres", high - low <= 300, high - low)
end

local function closed()
    reset()
    add("SceneObjectNode", "objet"); T.wait(4)
    dbg.show_panel("Node Editor", false); T.wait(3)
    T.reopen("graphe_ferme"); dbg.show_panel("Node Editor", false); T.wait(4)
    select("objet"); press("C", "ctrl"); paste()
    local pasted = copies("objet")[1]
    T.check("FIX-2615 graphe fermé, Ctrl+C puis Ctrl+V copie", pasted)
    select("objet"); press("D", "ctrl"); T.wait(2)
    local copy = dbg.selected()
    T.check("FIX-2616 après Ctrl+D, la copie est choisie", copy ~= "objet" and copy ~= "" and T.exists(copy), copy)
    press("Delete"); T.wait(4)
    T.check("FIX-2617 Suppr retire la copie, pas l'original", T.exists("objet") and not T.exists(copy), table.concat((T.nodes()), " "))
    dbg.show_panel("Node Editor", true)
    local known, x, y
    T.wait_until(function() known, x, y = dbg.node_pos(pasted or ""); return known and (x ~= 0 or y ~= 0) end, 120)
    T.check("FIX-2618 rouvert, le graphe montre la copie à une vraie place", known and math.abs(x) < 1e5 and math.abs(y) < 1e5, tostring(x) .. " " .. tostring(y))
end

local function linked()
    reset()
    add("LFONode", "lfo"); add("MathNode", "calcul"); dbg.link("lfo", "out", "calcul", "a"); T.wait(4)
    dbg.seek(0); T.wait(2); press("M"); dbg.seek(8); T.wait(2); press("M")
    dbg.focus_panel("Inspector"); press("Left", "ctrl"); press("Right", "ctrl")         -- le second repère est choisi
    dbg.clear_selection(); dbg.focus_panel("Node Editor"); T.wait(3)
    T.check("FIX-2619 un lien se choisit", dbg.select_link("lfo", "out", "calcul", "a")); T.wait(2)
    local cues = dbg.ui_state().cues
    press("Delete")
    T.equal("FIX-2620 Suppr sur un lien ne touche pas au repère choisi dans la timeline", dbg.ui_state().cues, cues)
    dbg.clear_selection(); dbg.focus_panel("Timeline"); T.wait(3); press("Delete")
    T.equal("FIX-2621 dans la timeline, il le retire", dbg.ui_state().cues, cues - 1)
end

return T.parts({
    { "Notes et groupes", followed },
    { "Horloge copiée", clock },
    { "Chaîne audio copiée", sound },
    { "Vingt collages", twenty },
    { "Graphe fermé", closed },
    { "Suppr sur un lien", linked },
})
