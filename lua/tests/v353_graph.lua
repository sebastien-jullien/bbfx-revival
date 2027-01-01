-- v353_graph.lua — un calcul par nœud et par image, timeline (EPIC-249, 251)

local T = require "tests.harness"

local count = dbg.update_count

local function seek(beat) bbfx.RootTimeNode.instance():seekToBeat(beat) end

--- Clic gauche au point d'un battement de la timeline.
local function click_beat(beat)
    local x, y = dbg.timeline_point(beat)
    dbg.mouse(x, y, false); T.wait(2)
    dbg.mouse(x, y, true); T.wait(1)
    dbg.mouse(x, y, false); T.wait(1)
end

--- Scène vide, horloge en marche.
local function reset()
    dbg.new(); T.wait(4)
    dbg.set("time", "bpm", 120)
end

local function math_nodes(...)
    for _, name in ipairs({ ... }) do dbg.create("MathNode", name) end
    T.wait(4)
end

--- Nombre de calculs de chaque nœud pendant `frames` images.
local function counted(names, frames)
    local before, out = {}, {}
    for _, n in ipairs(names) do before[n] = count(n) end
    T.frames(frames)
    for _, n in ipairs(names) do out[n] = count(n) - before[n] end
    return out
end

local function once_per_frame()
    reset()
    math_nodes("seul", "haut", "gauche", "droite", "bas", "c1", "c2", "c3")
    dbg.link("time", "total", "haut", "a")
    dbg.link("haut", "out", "gauche", "a"); dbg.link("haut", "out", "droite", "a")
    dbg.link("gauche", "out", "bas", "a"); dbg.link("droite", "out", "bas", "b")
    dbg.link("time", "beat", "c1", "a"); dbg.link("c1", "out", "c2", "a"); dbg.link("c1", "out", "c2", "b")
    dbg.link("c2", "out", "c3", "a"); dbg.link("time", "dt", "c3", "b")
    dbg.link("time", "total", "seul", "a")      -- un nœud dont rien ne change se repose
    T.wait(3)
    local names = { "seul", "haut", "gauche", "droite", "bas", "c1", "c2", "c3" }
    for name, n in pairs(counted(names, 50)) do T.equal("GRA-001 " .. name .. " : un calcul par image", n, 50) end

    -- Dans la même image, le bas du losange voit déjà les deux branches à jour.
    dbg.set("gauche", "b", 1); dbg.set("droite", "b", 2); T.wait(2)
    T.near("GRA-002 la valeur traverse tout le graphe en une image",
        dbg.get("bas", "out"), 2 * dbg.get("haut", "out") + 3, 1e-3)

    -- Un nœud inactif ne se calcule plus, un lien peut le rallumer.
    dbg.create("MathNode", "interrupteur"); T.wait(3)
    dbg.set("interrupteur", "a", 0); dbg.link("interrupteur", "out", "seul", "enabled"); T.wait(3)
    T.equal("GRA-003 nœud éteint par un lien", counted({ "seul" }, 10).seul, 0)
    dbg.set("interrupteur", "a", 1); T.wait(3)
    T.equal("GRA-004 rallumé par le même lien", counted({ "seul" }, 10).seul, 10)
end

local function loops()
    reset()
    math_nodes("x", "y")
    dbg.set("x", "b", 1)                    -- x = y + 1, y = x : un pas par image
    dbg.link("x", "out", "y", "a"); dbg.link("y", "out", "x", "a")
    T.wait(3)
    local start = dbg.get("y", "out")
    T.frames(40)
    T.equal("GRA-010 une boucle avance d'un pas par image", dbg.get("y", "out") - start, 40)
    T.equal("GRA-011 et ne recalcule rien deux fois", counted({ "x", "y" }, 20).x, 20)
    dbg.create("MathNode", "soi"); T.wait(3)
    dbg.set("soi", "b", 2); dbg.link("soi", "out", "soi", "a"); T.wait(2)
    start = dbg.get("soi", "out"); T.wait(10)
    T.equal("GRA-012 nœud relié à lui-même", dbg.get("soi", "out") - start, 20)
    T.graph_is_sound("GRA-013 graphe sain")
end

local function cost_and_order()
    reset()
    local names = {}
    for i = 1, 100 do names[i] = "n" .. i; dbg.create("MathNode", names[i]) end
    T.wait(4)
    dbg.link("time", "total", "n1", "a")
    for i = 2, 100 do
        dbg.link(names[i - 1], "out", names[i], "a")
        dbg.link(names[math.max(1, i - 2)], "out", names[i], "b")
    end
    T.wait(5)
    local worst, sum = 0, 0
    for _ = 1, 60 do T.wait(1); local ms = dbg.graph_ms(); sum = sum + ms; worst = math.max(worst, ms) end
    -- Les nœuds internes du banc comptent aussi : la moyenne reste bien en dessous.
    T.check("GRA-020 100 nœuds à deux liens : moins de 1 ms", sum / 60 < (dbg.debug_build and 10 or 1), sum / 60)
    T.equal("GRA-021 un seul calcul malgré 2^98 chemins", counted({ "n100" }, 20).n100, 20)

    local builds = dbg.graph_builds()
    dbg.set("n5", "b", 3); T.wait(20)
    T.equal("GRA-022 l'ordre n'est pas refait sans changement", dbg.graph_builds(), builds)
    dbg.create("MathNode", "tard"); T.wait(4)
    T.check("GRA-023 il l'est quand un nœud arrive", dbg.graph_builds() > builds)

    local function places()
        local at = {}
        for i, n in ipairs(dbg.graph_order()) do at[n] = i end
        return at
    end
    local at, right = places(), true
    for i = 2, 100 do right = right and at[names[i - 1]] < at[names[i]] end
    T.check("GRA-024 chaque nœud passe après ses sources", right)

    -- Le même graphe, monté dans un autre sens, donne le même ordre.
    local function build(list)
        reset()
        for _, n in ipairs(list) do dbg.create("MathNode", n) end
        T.wait(4)
        dbg.link("p", "out", "q", "a"); dbg.link("q", "out", "r", "a"); dbg.link("r", "out", "q", "b"); dbg.link("s", "out", "r", "b")
        T.wait(2)
        local order = {}
        for _, n in ipairs(dbg.graph_order()) do if #n == 1 then table.insert(order, n) end end
        return table.concat(order)
    end
    local first = build({ "p", "q", "r", "s" })
    T.equal("GRA-025 ordre indépendant de la création, boucle comprise", build({ "s", "r", "q", "p" }), first)

    reset()
    for i = 1, 500 do dbg.create("MathNode", "m" .. i) end
    T.wait(6)
    for i = 2, 500 do dbg.link("m" .. (i - 1), "out", "m" .. i, "a") end
    T.wait(2)
    local clock = dbg.steady()
    dbg.clear(); T.wait(1)
    T.check("GRA-026 500 nœuds supprimés en moins d'une seconde", dbg.steady() - clock < (dbg.debug_build and 5 or 1), dbg.steady() - clock)
    T.wait(3)
    T.equal("GRA-027 il n'en reste aucun", #T.nodes(), 0)
end

local function outside_values()
    reset()
    math_nodes("calc")
    dbg.set("calc", "b", 10)
    dbg.set("calc", "a", 5); T.wait(1)
    T.near("GRA-030 une valeur écrite est vue à l'image suivante", dbg.get("calc", "out"), 15, 1e-4)

    -- Le déclencheur au temps ne vaut 1 que pendant une image : trois compteurs reliés le voient une fois.
    dbg.create("BeatTriggerNode", "tic")
    for i = 1, 3 do dbg.create("AccumulatorNode", "total" .. i) end
    T.wait(4)
    dbg.link("time", "beat", "tic", "beat")
    for i = 1, 3 do dbg.link("tic", "trigger", "total" .. i, "delta") end
    dbg.set("time", "bpm", 240)
    T.wait(2)
    local before = {}
    for i = 1, 3 do before[i] = dbg.get("total" .. i, "sum") end
    -- Une impulsion par image où un temps commence, même si cette image, trop longue, en contient deux.
    -- Au moins quatre-vingt-dix images, et trois temps : ils prennent plus d'images quand le PC va vite.
    local beat, beats, frames = math.floor(dbg.get("time", "beat")), 0, 0
    while frames < 90 or (beats < 3 and frames < 3000) do
        frames = frames + 1
        T.wait(1)
        local now = math.floor(dbg.get("time", "beat"))
        if now > beat then beats = beats + 1 end
        beat = now
    end
    for i = 1, 3 do
        T.equal("GRA-031 impulsion vue une fois par le compteur " .. i, dbg.get("total" .. i, "sum") - before[i], beats)
    end
    T.check("GRA-032 des battements ont eu lieu", beats >= 3, beats)
end

--- Fréquence mesurée entre le premier et le dernier passage par zéro, sur vingt secondes.
--- Une image de plus de 100 ms (PC surchargé) ralentit exprès les animations : le temps compté
--- est la somme des durées d'image données aux nœuds.
local function pace()
    reset()
    dbg.create("LFONode", "onde"); dbg.create("LFONode", "liee"); dbg.create("RampNode", "rampe"); dbg.create("BeatTriggerNode", "tic")
    T.wait(4)
    dbg.set("onde", "frequency", 1); dbg.set("liee", "frequency", 1)
    dbg.unlink("time", "dt", "onde", "dt")
    -- Plus de liens vers un nœud ne l'accélère pas.
    dbg.link("time", "total", "liee", "offset"); dbg.link("time", "beatFrac", "liee", "phase")
    dbg.unlink("time", "total", "liee", "offset"); dbg.unlink("time", "beatFrac", "liee", "phase"); dbg.set("liee", "offset", 0); dbg.set("liee", "phase", 0)
    dbg.set("rampe", "rate", 1); dbg.set("rampe", "target", 1000)
    T.wait(3)
    local seen, elapsed, ramp, start
    local steady = T.sampled("GRA-042 vingt secondes d'animation durent vingt secondes", 0.0999, function()
        local last, longest = {}, 0
        seen, elapsed, ramp, start = { onde = {}, liee = {} }, 0, dbg.get("rampe", "out"), dbg.get("time", "total")
        while elapsed < 20 do
            T.wait(1)
            elapsed, longest = elapsed + dbg.get("time", "dt"), math.max(longest, dbg.get("time", "dt"))
            for name, crossings in pairs(seen) do
                local v = dbg.get(name, "out")
                if last[name] and last[name] < 0 and v >= 0 then table.insert(crossings, elapsed) end
                last[name] = v
            end
        end
        return longest
    end)
    for name, crossings in pairs(seen) do
        local hz = #crossings > 1 and (#crossings - 1) / (crossings[#crossings] - crossings[1]) or 0
        T.near("GRA-040 " .. name .. " à 1 Hz", hz, 1, 0.02)
    end
    T.near("GRA-041 une rampe d'une unité par seconde", (dbg.get("rampe", "out") - ramp) / elapsed, 1, 0.02)
    if steady then T.near("GRA-042 vingt secondes d'animation durent vingt secondes", dbg.get("time", "total") - start, elapsed, 0.2) end
end

local function pause()
    reset()
    dbg.create("LFONode", "onde"); T.wait(4)
    dbg.set("onde", "frequency", 0.5)
    dbg.timeline_paused(true); T.wait(2)
    local beat, value = dbg.get("time", "beat"), dbg.get("onde", "out")
    T.wait(20)
    T.equal("GRA-050 en pause le battement ne bouge pas", dbg.get("time", "beat"), beat)
    T.check("GRA-051 les animations continuent", dbg.get("onde", "out") ~= value)
    local before = dbg.steady()
    T.wait(1)
    dbg.timeline_paused(false); T.wait(1)
    local jump, most = dbg.get("time", "beat") - beat, (dbg.steady() - before) * 2 + 0.05   -- deux images, à 120 battements par minute
    T.check("GRA-052 la reprise ne saute pas", jump >= 0 and jump <= most, string.format("%.3f battement, au plus %.3f", jump, most))
end

-- ── Timeline ──────────────────────────────────────────────────────────────

--- Scène avec un accord et des actions, ouverte depuis un projet.
local function timeline_scene(chords, actions)
    reset()
    math_nodes("calc")
    local path = T.tmp("timeline.bbfx-project")
    dbg.save(path)
    dbg.json_set(path, "/chords", bbfx.json.encode(chords))
    dbg.json_set(path, "/automation/triggerEvents", bbfx.json.encode(actions))
    dbg.load(path); T.wait(6)
    os.remove(path)
end

local function reach(beat) return T.wait_until(function() return dbg.get("time", "beat") >= beat end, 4000) end

local function timeline()
    timeline_scene(
        { { name = "Refrain", startBeat = 24, endBeat = 32, hue = 0.3, transitionBeats = 4,
            snapshot = { { node = "calc", port = "a", value = 8 } } },
          { name = "Coupe", startBeat = 40, endBeat = 44, hue = 0.6, transitionBeats = 0,
            snapshot = { { node = "calc", port = "a", value = 3 } } } },
        { { beat = 2, action = "disable:calc" }, { beat = 3, action = "enable:calc" }, { beat = 4, action = "chord:Couplet" },
          { beat = 5, action = "preset:perlin_pulse" }, { beat = 6, action = "chord_jump:Coupe" }, { beat = 50, action = "chord:Refrain" } })
    dbg.set("time", "bpm", 240)
    seek(0); T.wait(2)
    reach(2.1)
    T.equal("TML-001 disable: éteint le nœud", dbg.get("calc", "enabled"), 0)
    reach(3.1)
    T.equal("TML-002 enable: le rallume", dbg.get("calc", "enabled"), 1)
    T.check("TML-003 accord inactif avant son temps", not dbg.chord_active("Couplet"))
    reach(4.1)
    T.check("TML-004 chord: active l'accord", dbg.chord_active("Couplet"))
    reach(5.1); T.wait(8)
    T.check("TML-005 preset: charge le preset", T.exists("perlin_pulse_fx"))
    reach(6.05)
    T.check("TML-006 chord_jump: va au début de l'accord", dbg.get("time", "beat") >= 40, dbg.get("time", "beat"))
    T.wait(1)
    T.near("TML-007 un accord sans fondu pose ses valeurs", dbg.get("calc", "a"), 3, 1e-4)

    -- Fondu de 4 temps depuis 0.
    dbg.set("time", "bpm", 120)
    seek(23.5); T.wait(1); dbg.set("calc", "a", 0)
    local off = 0
    reach(24.02)
    while dbg.get("time", "beat") < 27.9 do
        local beat = dbg.get("time", "beat")
        off = math.max(off, math.abs(dbg.get("calc", "a") - (beat - 24) * 2))
        T.wait(1)
    end
    T.check("TML-010 le fondu suit le nombre de temps réglé", off < 0.02, off)
    reach(28.05)
    T.near("TML-011 il arrive à la valeur de l'accord", dbg.get("calc", "a"), 8, 1e-4)
    dbg.set("calc", "a", 1); T.wait(5)
    T.near("TML-012 puis laisse la main", dbg.get("calc", "a"), 1, 1e-4)

    -- La tête de lecture et le clic sur la règle.
    seek(0); T.wait(2)
    T.wait(30)
    T.near("TML-020 la tête suit le temps", dbg.playhead(), dbg.get("time", "beat"), 0.2)
    local x, y = dbg.timeline_point(4)      -- zoom au plus large, pour voir le temps 16
    for _ = 1, 4 do dbg.mouse(x, y, false); dbg.mouse_wheel(-5); T.wait(1) end
    T.wait(2)
    local asked = dbg.steady()
    click_beat(16)
    local beat, most = dbg.get("time", "beat"), 16.2 + (dbg.steady() - asked) * 4   -- la lecture continue, à 240 battements par minute
    T.check("TML-021 un clic au temps 16 y amène", beat >= 15.8 and beat <= most, string.format("battement %.2f, entre 15,8 et %.2f", beat, most))
    seek(49.9); reach(50.1); T.wait(60)
    T.check("TML-022 chord: joue le fondu d'un accord de la timeline", dbg.get("calc", "a") > 1.5, dbg.get("calc", "a"))
end

--- Glisse la souris d'un point à un autre, un petit pas par image comme une main lente.
local function drag(x0, y0, x1, y1, steps)
    dbg.mouse(x0, y0, false); T.wait(2)
    dbg.mouse(x0, y0, true); T.wait(2)
    for i = 1, steps do
        dbg.mouse(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps, true)
        T.wait(1)
    end
    dbg.mouse(x1, y1, false); T.wait(3)
end

local function by_hand()
    timeline_scene({ { name = "A", startBeat = 4, endBeat = 8, hue = 0.1 } }, {})
    dbg.timeline_paused(true)
    dbg.create("MathNode", "piste"); T.wait(4)
    local px = dbg.timeline_point(1) - dbg.timeline_point(0)

    -- Les accords : corps, puis bord droit.
    local x, y = dbg.chord_point("A", 6)
    drag(x, y, x + 3 * px, y, 60)
    local from, to = dbg.chord_span("A")
    T.check("TML-040 un accord se glisse lentement, de 3 temps", from == 7 and to == 11, from .. " à " .. to)
    dbg.undo(); T.wait(2)
    from, to = dbg.chord_span("A")
    T.check("TML-041 et revient avec l'annulation", from == 4 and to == 8, from .. " à " .. to)
    x, y = dbg.chord_point("A", 8)
    drag(x, y, x + 2 * px, y, 40)
    from, to = dbg.chord_span("A")
    T.check("TML-042 son bord droit aussi", from == 4 and to == 10, from .. " à " .. to)
    dbg.undo(); T.wait(2)

    -- Les pistes sont à l'écran et répondent.
    dbg.keyframe("piste", "a", 2, 0); T.wait(3)
    dbg.keyframe("piste", "a", 6, 1); T.wait(3)
    x, y = dbg.lane_point("piste", "a", 4, 0.5)
    T.check("TML-043 une piste d'automation se voit", x ~= nil and dbg.on_panel("Timeline", x, y), tostring(x) .. ", " .. tostring(y))
    if not x then return end
    T.near("TML-044 un temps y est à la même place que sur la règle", x, (dbg.timeline_point(4)), 0.01)
    x, y = dbg.lane_point("piste", "a", 4, 0.8)
    dbg.mouse(x, y, false); T.wait(2)
    for _ = 1, 2 do dbg.mouse(x, y, true); T.wait(1); dbg.mouse(x, y, false); T.wait(1) end
    T.wait(3)
    local beats = dbg.keyframe_beats("piste", "a")
    T.check("TML-045 un double-clic y pose une image clé", #beats == 3 and math.abs(beats[2] - 4) < 0.1, table.concat(beats, " "))
    T.wait(30)      -- sinon le clic suivant ferait un nouveau double-clic
    x, y = dbg.lane_point("piste", "a", 6, 1)
    drag(x, y, x + 2 * px, y, 30)
    beats = dbg.keyframe_beats("piste", "a")
    T.check("TML-046 une image clé se glisse", math.abs(beats[3] - 8) < 0.1, table.concat(beats, " "))
    dbg.undo(); T.wait(2)
    beats = dbg.keyframe_beats("piste", "a")
    T.check("TML-047 et revient avec l'annulation", math.abs(beats[3] - 6) < 0.01, table.concat(beats, " "))

    -- La boucle : Maj + glisser, puis un de ses bords.
    x, y = dbg.timeline_point(2)
    dbg.hold_shift(true)
    drag(x, y, x + 6 * px, y, 40)
    dbg.hold_shift(false); T.wait(2)
    local active, start, stop = dbg.loop_region()
    T.check("TML-048 Maj + glisser trace une boucle, au temps près", active and start == 2 and stop == 8, start .. " à " .. stop)
    x, y = dbg.timeline_point(8)
    drag(x, y, x + 4 * px, y, 30)
    active, start, stop = dbg.loop_region()
    T.check("TML-049 son bord se glisse", active and start == 2 and stop == 12, start .. " à " .. stop)
    dbg.undo(); dbg.undo(); T.wait(2)
    active = dbg.loop_region()
    T.check("TML-050 et tout s'annule", not active)

    -- Un repère est dessiné là où il est posé.
    dbg.seek(10); T.wait(3)
    dbg.press("M"); T.wait(3)
    dbg.seek(0); T.wait(3)
    x, y = dbg.timeline_point(10)
    dbg.mouse(x, y - 6, false); T.wait(2); dbg.mouse(x, y - 6, true); T.wait(1); dbg.mouse(x, y - 6, false); T.wait(2)
    T.near("TML-051 un clic sur un repère y amène", dbg.get("time", "beat"), 10, 0.05)
    dbg.timeline_paused(false)
end

local function scene_mark()
    timeline_scene({ { name = "A", startBeat = 0, endBeat = 4, hue = 0.1 } }, {})
    T.check("TML-030 sans scène de surfaces, pas de Z", not dbg.chord_has_scene("A"))
    dbg.zone_add("ecran", 0, 0, 1, 1); T.wait(2)
    dbg.scene_capture("A"); T.wait(2)
    T.check("TML-031 une scène captée se voit", dbg.chord_has_scene("A"))
    dbg.rename_chord("A", "B"); T.wait(2)
    T.check("TML-032 elle suit l'accord renommé", dbg.chord_has_scene("B") and not dbg.chord_has_scene("A"))
    dbg.undo(); T.wait(2)
    T.check("TML-033 et revient avec l'annulation", dbg.chord_has_scene("A") and not dbg.chord_has_scene("B"))
end

return T.parts({
    { "Une fois par image", once_per_frame },
    { "Boucles", loops },
    { "Coût et ordre", cost_and_order },
    { "Valeurs du dehors", outside_values },
    { "Allure", timed = true, pace },         -- sur un PC chargé, GRA-042 ne se mesure pas
    { "Pause", pause },
    { "Timeline", timeline },
    { "À la main", by_hand },
    { "Repère de scène", function() scene_mark() reset() end },
})
