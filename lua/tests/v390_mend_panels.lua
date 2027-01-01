-- v390_mend_panels.lua — défauts d'avant la 3.9 dans les panneaux : prises, timeline, historique, vue 3D (FIX-1650 à 1899).

local T = require "tests.harness"

local function press(key, mods) dbg.press(key, mods); T.wait(3) end
local function undo(times) for _ = 1, times or 1 do dbg.undo(); T.wait(2) end end
--- Un clic, assez loin du précédent pour ne pas en faire un double.
local function click(x, y) T.wait(25); dbg.mouse(x, y, false); T.wait(2); dbg.mouse(x, y, true); T.wait(2); dbg.mouse(x, y, false); T.wait(2) end
--- Glisse la souris, bouton 0 ou 1, un pas par image ; `held` : sans lâcher. Assez loin du geste d'avant, comme `click`.
local function drag(x0, y0, x1, y1, held, button)
    T.wait(25); dbg.mouse(x0, y0, false, button); T.wait(2)
    dbg.mouse(x0, y0, true, button); T.wait(2)
    for i = 1, 12 do dbg.mouse(x0 + (x1 - x0) * i / 12, y0 + (y1 - y0) * i / 12, true, button); T.wait(1) end
    if not held then dbg.mouse(x1, y1, false, button); T.wait(3) end
end

--- Deux nœuds de calcul, lecture arrêtée au début, la timeline à 30 points par temps.
local function scene()
    dbg.new(); T.wait(4)
    dbg.timeline_paused(true)
    dbg.show_panel("Timeline", true)
    dbg.create("MathNode", "calcul"); dbg.create("MathNode", "autre"); T.wait(4)
    dbg.seek(0); dbg.timeline_view(0, 30); T.wait(2)
    dbg.clear_selection()
end
local function lane(node, port, ...)
    for _, key in ipairs({ ... }) do dbg.keyframe(node, port, key[1], key[2]) end
    T.wait(3)
end
local function row(list) for i, value in ipairs(list) do list[i] = string.format("%.4g", value) end return table.concat(list, " ") end
local function beats(port, node) return row(dbg.keyframe_beats(node or "calcul", port or "a")) end
local function levels(port, node) return row(dbg.keyframe_values(node or "calcul", port or "a")) end
--- Une touche dans la timeline, qui doit d'abord prendre le clavier.
local function key_in(key, mods) dbg.focus_panel("Timeline"); T.wait(3); press(key, mods) end
--- Place d'une valeur sur une piste, que la molette amène à l'écran : la timeline défile en plusieurs images.
local function at(port, beat, value)
    local left, top, wide, high = dbg.panel_rect("Timeline")
    local x, y = dbg.lane_point("calcul", port, beat, value)
    if y < top + 180 or y > top + high - 30 then
        dbg.mouse(left + wide / 2, top + high - 40, false); T.wait(2)
        dbg.mouse_wheel(y < top + 180 and 5 or -5); T.wait(3)
        local last
        T.wait_until(function() last, x, y = y, dbg.lane_point("calcul", port, beat, value); return y and last and math.abs(y - last) < 0.01 end, 120)
    end
    return x, y
end
--- Une prise sur `calcul.a` : { temps, valeur }.
local function played(replace, ...)
    dbg.record_arm("calcul", "a", replace)
    dbg.record_start(); T.wait(2)
    for _, key in ipairs({ ... }) do dbg.record_value("calcul", "a", key[2], key[1]) end
    T.wait(1)
end
local function recording() return dbg.take_state().recording end

-- ── Les prises ──────────────────────────────────────────────────────────────
local function takes()
    -- Un geste d'avant la prise s'annule après elle, et retrouve toutes ses clés.
    scene()
    for beat = 1, 10 do dbg.keyframe("calcul", "a", beat, beat % 2) end
    T.wait(3)
    local all = beats()
    dbg.select_keyframe("calcul", "a", 9); key_in("Delete")
    local nine = beats()
    T.equal("FIX-1650 la dernière clé est retirée", #dbg.keyframe_beats("calcul", "a"), 9)
    played(true, { 1.5, 0.2 }, { 4.5, 0.9 }, { 8.5, 0.1 })
    T.check("FIX-1651 en remplacement, la prise efface les clés qu'elle traverse", #dbg.keyframe_beats("calcul", "a") < 9, beats())
    undo()
    T.check("FIX-1652 annuler arrête la prise et la retire", not recording() and beats() == nine, beats())
    undo()
    T.equal("FIX-1653 puis rend la clé supprimée", beats(), all)

    -- Un geste fait pendant la prise s'annule seul.
    played(false, { 12, 0.3 }, { 13, 0.8 })
    dbg.ui_set("autre", "b", 3); undo()
    T.check("FIX-1654 un geste fait pendant la prise s'annule sans l'arrêter", recording() and dbg.get("autre", "b") ~= 3)
    dbg.keyframe("calcul", "a", 20, 0.5); T.wait(2)
    dbg.record_value("calcul", "a", 0.1, 21)
    dbg.record_stop(); T.wait(2)
    T.check("FIX-1655 une clé posée pendant la prise reste", beats():find("20", 1, true) and beats():find("21", 1, true), beats())
    undo()
    T.check("FIX-1656 la suite de la prise s'annule seule", not beats():find("21", 1, true) and beats():find("20", 1, true), beats())
    undo()
    T.check("FIX-1657 puis la clé posée", not beats():find("20", 1, true) and beats():find("13", 1, true), beats())
    undo()
    T.equal("FIX-1658 puis le début de la prise", beats(), all)

    -- Un nœud renommé pendant la prise garde ses clés d'avant.
    scene(); lane("calcul", "a", { 2, 0 }, { 6, 1 })
    played(false, { 3, 0.5 })
    dbg.rename("calcul", "neuf"); T.wait(3)
    dbg.record_value("neuf", "a", 0.9, 5)
    dbg.record_stop(); T.wait(2)
    T.equal("FIX-1659 la prise suit le nœud renommé", beats("a", "neuf"), "2 3 5 6")
    undo()
    T.equal("FIX-1660 et l'annulation rend ses clés d'avant", beats("a", "neuf"), "2 6")

    -- Deux pistes sur la même entrée, dans un projet d'avant.
    scene(); lane("calcul", "a", { 2, 0 }, { 6, 1 }); lane("calcul", "b", { 1, 0 }, { 3, 1 }, { 9, 0 })
    local path = T.tmp("deux_pistes.bbfx-project")
    dbg.save(path)
    for name, value in pairs({ id = '"calcul.a"', portName = '"a"' }) do dbg.json_set(path, "/automation/lanes/1/" .. name, value) end
    dbg.load(path); T.wait(6); os.remove(path)
    dbg.timeline_paused(true)
    played(false, { 4, 0.7 })
    dbg.record_stop(); T.wait(2)
    local lanes = dbg.lanes()
    T.check("FIX-1661 la prise va dans la première piste, l'autre ne change pas", lanes[1].keys == 3 and lanes[2].keys == 3, lanes[1].keys .. " et " .. lanes[2].keys)
    undo(); lanes = dbg.lanes()
    T.check("FIX-1662 l'annulation aussi", lanes[1].keys == 2 and lanes[2].keys == 3, lanes[1].keys .. " et " .. lanes[2].keys)

    -- Une boucle parcourue en remplacement.
    scene(); lane("calcul", "a", { 1, 0 }, { 4, 0.5 }, { 7.5, 1 })
    path = T.tmp("boucle.bbfx-project")
    dbg.save(path)
    dbg.json_set(path, "/automation/loopRegion", '{"active":true,"startBeat":0,"endBeat":8}')
    dbg.load(path); T.wait(6); os.remove(path)
    dbg.timeline_paused(true)
    played(true, { 7, 0.2 }, { 2, 0.9 })
    local got = beats()
    T.check("FIX-1663 revenue au début de la boucle, la prise a effacé ses deux bouts", not (" " .. got .. " "):find(" 1 ", 1, true) and not got:find("7.5", 1, true) and (" " .. got .. " "):find(" 4 ", 1, true), got)
    dbg.record_stop(); T.wait(2)

    -- En pause, la commande qui bouge encore corrige son point.
    scene(); lane("calcul", "a", { 1, 0 })
    played(false, { 3, 0.2 }, { 3, 0.6 }, { 3, 0.9 })
    T.check("FIX-1664 trois valeurs au même temps n'y laissent que la dernière", beats() == "1 3" and levels() == "0 0.9", beats() .. " : " .. levels())
    dbg.record_stop(); T.wait(2)

    -- Le disque refuse la suite.
    scene(); lane("calcul", "a", { 1, 0 })
    dbg.toast_clear()
    played(false, { 3, 0.4 })
    dbg.take_break(); T.wait(1)
    dbg.set("calcul", "b", 2); dbg.record_value("calcul", "a", 0.8, 4); T.wait(20)
    dbg.record_stop(); T.wait(2)
    T.check("FIX-1665 une prise mal écrite se dit", dbg.toast_showing("could not be written to the end") and not dbg.toast_showing("Take saved") and not recording())
    T.check("FIX-1666 le mouvement noté reste dans la piste", #dbg.keyframe_beats("calcul", "a") >= 2, beats())

    -- Un autre projet pendant REC : son historique part vide.
    played(false, { 6, 0.4 }, { 7, 0.8 })
    dbg.new(); T.wait(5)
    T.check("FIX-1667 un autre projet arrête la prise et repart sans historique", not recording() and dbg.undo_depth() == 0, dbg.undo_depth())
end

-- ── La timeline à la souris ─────────────────────────────────────────────────
local function by_hand()
    scene(); lane("calcul", "a", { 2, 0 }, { 6, 1 }, { 10, 0.5 })
    local px = dbg.timeline_point(1) - dbg.timeline_point(0)

    -- Une clé tirée au-delà de sa voisine : l'image suit la courbe pendant le geste.
    local x, y = dbg.lane_point("calcul", "a", 2, 0)
    if not T.check("FIX-1670 la piste se voit", x ~= nil and dbg.on_panel("Timeline", x, y)) then return end
    drag(x, y, x + 6 * px, y, true)
    local held = {}
    for _, beat in ipairs({ 5, 7, 9 }) do held[#held + 1] = dbg.lane_value("calcul", "a", beat) end
    dbg.mouse(x + 6 * px, y, false); T.wait(3)
    local off = 0
    for i, beat in ipairs({ 5, 7, 9 }) do off = math.max(off, math.abs(held[i] - dbg.lane_value("calcul", "a", beat))) end
    T.check("FIX-1671 pendant le geste, les mêmes valeurs qu'après", off < 0.02 and #dbg.keyframe_beats("calcul", "a") == 3, off)
    undo()
    T.equal("FIX-1672 l'annulation remet la clé à son rang", beats(), "2 6 10")

    -- Annuler pendant le geste défait ce geste, et lui seul.
    local depth = dbg.undo_depth()
    drag(x, y, x + 2 * px, y, true); undo()
    dbg.mouse(x + 3 * px, y, true); T.wait(2); dbg.mouse(x + 3 * px, y, false); T.wait(3)
    T.check("FIX-1673 Ctrl+Z pendant qu'on tire une clé la remet", beats() == "2 6 10" and dbg.undo_depth() == depth, beats() .. ", " .. dbg.undo_depth())

    -- Bouton lâché pendant que le panneau est fermé.
    drag(x, y, x + 1 * px, y, true)
    dbg.show_panel("Timeline", false); T.wait(3)
    dbg.mouse(x + 1 * px, y, false); T.wait(3)
    dbg.show_panel("Timeline", true); T.wait(4)
    local after = dbg.undo_depth()
    dbg.mouse(x + 5 * px, y, false); T.wait(4)
    T.check("FIX-1674 un glisser interrompu se termine là où il en était", after == depth + 1 and math.abs(dbg.keyframe_beats("calcul", "a")[1] - 3) < 0.1, beats())
    undo()

    -- Un seul choix à la fois : la clé cliquée, pas le repère choisi avant.
    dbg.seek(12); T.wait(2); press("M")
    local cues = dbg.ui_state().cues
    local cx, cy = dbg.timeline_point(12)
    click(cx, cy - 6)
    x, y = dbg.lane_point("calcul", "a", 6, 1); click(x, y)
    key_in("Delete")
    T.check("FIX-1675 Suppr retire la clé cliquée, pas le repère", dbg.ui_state().cues == cues and beats() == "2 10", dbg.ui_state().cues .. " repère, " .. beats())
    undo()
    x, y = dbg.lane_point("calcul", "a", 6, 1); click(x, y); click(cx, cy - 6)
    key_in("Delete")
    T.check("FIX-1676 et l'inverse", dbg.ui_state().cues == cues - 1 and beats() == "2 6 10", dbg.ui_state().cues .. " repère, " .. beats())
    undo()

    -- Les rangs choisis ne valent plus quand la piste a changé.
    lane("calcul", "a", { 4, 0.2 })
    dbg.select_keyframe("calcul", "a", 3); undo()
    key_in("Delete")
    T.equal("FIX-1677 après une annulation, Suppr n'efface pas une autre clé", beats(), "2 6 10")

    -- Collage : dans la piste où l'on a cliqué, et chaque clé dans la sienne.
    lane("calcul", "b", { 1, 0 }); undo()
    x, y = at("a", 6, 1); click(x, y); key_in("C", "ctrl")
    x, y = at("b", 5, 0.5); click(x, y)
    T.check("FIX-1678 une piste vide se voit", dbg.on_panel("Timeline", x, y))
    dbg.seek(7); T.wait(2); key_in("V", "ctrl")
    T.check("FIX-1679 Ctrl+V colle dans la piste cliquée, même vide", beats("b") == "7" and beats() == "2 6 10", beats() .. " | " .. beats("b"))
    x, y = at("a", 6, 1); click(x, y)
    T.wait(30)
    x, y = at("b", 7, 1)
    dbg.hold_shift(true); T.wait(1); click(x, y); dbg.hold_shift(false); T.wait(2)
    key_in("C", "ctrl")
    dbg.seek(20); T.wait(2); key_in("V", "ctrl")
    T.check("FIX-1680 des clés de deux pistes reviennent chacune dans la sienne", beats() == "2 6 10 20" and beats("b") == "7 21", beats() .. " | " .. beats("b"))
    undo()
    T.check("FIX-1681 en un seul geste", beats() == "2 6 10" and beats("b") == "7", beats() .. " | " .. beats("b"))

    -- Tout un long spectacle tient dans le panneau.
    lane("calcul", "a", { 6000, 0 })
    dbg.timeline_view(0, 30); T.wait(2)
    x, y = dbg.timeline_point(4)
    dbg.mouse(x, y, false); T.wait(2)
    for _ = 1, 30 do dbg.mouse_wheel(-5); T.wait(1) end
    x, y = dbg.timeline_point(6000)
    T.check("FIX-1682 dézoomée, la timeline montre 6000 temps", dbg.on_panel("Timeline", x, y), x)
    undo()
end

-- ── Ondes, noms, tempo, sauts ───────────────────────────────────────────────
local function shapes()
    scene(); lane("calcul", "a", { 40, 0 }, { 41, 1 })
    local formula = {
        [0] = function(t) return 0.5 + 0.5 * math.sin(2 * math.pi * t) end,
        [1] = function(t) return t % 1 < 0.5 and 1 or 0 end,
        [2] = function(t) t = t % 1; return 0.5 + 0.5 * (t < 0.25 and 4 * t or t < 0.75 and 2 - 4 * t or 4 * t - 4) end,
        [3] = function(t) return t % 1 end,
    }
    for shape, name in pairs({ [0] = "le sinus", "le carré", "le triangle", "la dent de scie" }) do
        dbg.wave(1, shape, 4, 2, 3, 0.5, 0.5); T.wait(1)
        local worst, where = 0, 0
        for i = 0, 95 do
            local t = i / 32 + 1 / 64
            local gap = math.abs(dbg.lane_value("calcul", "a", 4 + 2 * t) - formula[shape](t))
            if gap > worst then worst, where = gap, t end
        end
        T.check("FIX-1685 " .. name .. " a sa forme", worst < 0.02, string.format("écart de %.3f au cycle %.2f", worst, where))
        undo()
    end
    dbg.wave(1, 0, 4, 2, 3, 0.5, 0.5); dbg.wave(1, 0, 4, 2, 3, 0.25, 0.5); T.wait(1)
    T.near("FIX-1686 refaite, l'onde remplace la première", dbg.lane_value("calcul", "a", 4.5), 0.75, 1e-3)
    T.equal("FIX-1687 sans clé en double", #dbg.keyframe_beats("calcul", "a"), 2 + 3 * 16 + 1)
end

local function names()
    scene()
    local path = T.tmp("accords.bbfx-project")
    dbg.save(path)
    dbg.json_set(path, "/chords", '[{"name":"A","startBeat":0,"endBeat":4,"hue":0.1},{"name":"B","startBeat":4,"endBeat":8,"hue":0.2}]')
    dbg.load(path); T.wait(6); os.remove(path)
    dbg.zone_add("ecran", 0, 0, 1, 1); T.wait(2)
    dbg.scene_capture("B"); T.wait(2)
    local depth = dbg.undo_depth()
    dbg.toast_clear(); dbg.rename_chord("A", "B"); T.wait(2)
    T.check("FIX-1690 un accord ne prend pas le nom d'un autre", dbg.chord_span("A") ~= nil and dbg.chord_has_scene("B") and dbg.undo_depth() == depth and dbg.toast_showing("already used"))
    dbg.rename_chord("A", "A"); T.wait(2)
    T.equal("FIX-1691 le même nom ne fait pas de geste", dbg.undo_depth(), depth)

    -- Les repères gardent des noms différents après une réouverture.
    dbg.seek(2); T.wait(2); press("M"); dbg.save(path); dbg.load(path); T.wait(6)
    dbg.timeline_paused(true); dbg.seek(5); T.wait(2); press("M")
    local first, second = dbg.state_json("/automation/cueMarkers/0/name"), dbg.state_json("/automation/cueMarkers/1/name")
    T.check("FIX-1692 deux repères, deux noms", first and second and first ~= second, tostring(first) .. " et " .. tostring(second))
    os.remove(path)
end

local function tempo()
    scene()
    dbg.music_load("resources/pack/music/regie.ogg")
    T.wait_until(function() return dbg.music_info().analyzed end, 1800)
    dbg.timeline_paused(true); T.wait(3)
    local before, depth = dbg.tempo(), dbg.undo_depth()
    for _ = 1, 3 do press("=") end
    T.near("FIX-1695 + change le tempo du morceau", dbg.tempo(), before + 3, 0.01)
    T.equal("FIX-1696 trois appuis de suite font un seul geste", dbg.undo_depth(), depth + 1)
    undo(); T.wait(3)
    T.near("FIX-1697 que l'annulation défait", dbg.tempo(), before, 0.01)

    -- Un repère choisi à la main annule le saut demandé.
    scene(); dbg.tempo(120)
    bbfx.score.write({ { name = "Un", bars = 4 }, { name = "Deux", bars = 4 }, { name = "Trois", bars = 4 } })
    dbg.seek(20); T.wait(2); press("M")
    dbg.seek(1.5); T.wait(1)
    dbg.timeline_paused(false); T.wait(2)
    bbfx.score.jump("Trois"); T.wait(1)
    T.check("FIX-1698 un saut attend", dbg.score_pending() ~= nil)
    press("Right", "ctrl")
    T.check("FIX-1699 Ctrl+droite l'annule", dbg.score_pending() == nil and dbg.playhead() >= 20 and dbg.playhead() < 24, dbg.playhead())
    dbg.timeline_paused(true)
end

-- ── La vue 3D ───────────────────────────────────────────────────────────────
local function objects(...)
    dbg.new(); T.wait(4)
    dbg.timeline_paused(true); dbg.editor_camera(true)
    dbg.create("LightNode", "lampe")
    for _, name in ipairs({ ... }) do dbg.create_with_param("SceneObjectNode", name, "mesh_file", "cube_1m.mesh") end
    T.wait(8)
end
local function place(name) return dbg.handle_offset(name).x end

local function view()
    objects("bloc", "voisin"); dbg.set("voisin", "position.x", 60); T.wait(3)
    dbg.select("bloc"); T.wait(3); press("A"); press("W")
    local x, y = dbg.on_view(0, 0, 0)
    local eye = dbg.ui_state()
    local arm = 0.07 * math.sqrt(eye.eye_x ^ 2 + eye.eye_y ^ 2 + eye.eye_z ^ 2)
    local ax, ay = dbg.on_view(arm, 0, 0)
    local left, top, wide, high = dbg.panel_rect("Inspector")
    local depth = dbg.undo_depth()

    -- Lâchée hors de l'image, la poignée se pose là.
    drag(ax, ay, left + wide / 2, top + high / 2)
    local there = place("bloc")
    T.check("FIX-1700 une poignée se tire jusque sur un autre panneau", there > 1 and dbg.undo_depth() == depth + 1, there .. ", " .. dbg.undo_depth())
    dbg.mouse(x, y, false); T.wait(4)
    T.near("FIX-1701 revenue sur l'image, la souris ne tient plus l'objet", place("bloc"), there, 1e-4)
    undo()

    -- Échap pendant le geste ; puis un simple clic.
    drag(ax, ay, ax + 60, ay, true)
    T.check("FIX-1702 la poignée tire l'objet", place("bloc") > 1, place("bloc"))
    press("Escape")
    T.check("FIX-1703 Échap remet l'objet à sa place", math.abs(place("bloc")) < 1e-3 and dbg.undo_depth() == depth, place("bloc"))
    dbg.mouse(ax + 60, ay, false); T.wait(3)
    dbg.select("bloc"); T.wait(3)
    drag(ax, ay, ax + 40, ay); undo()
    T.equal("FIX-1704 un geste annulé peut se rétablir", dbg.redo_depth(), 1)
    click(ax, ay)
    T.equal("FIX-1705 un simple clic sur une poignée n'efface pas « Rétablir »", dbg.redo_depth(), 1)

    -- Choisir un autre objet pendant un geste aux touches termine ce geste.
    dbg.focus_panel("Viewport"); dbg.mouse(x, y, false); T.wait(3)
    press("G"); press("X")
    for i = 1, 8 do dbg.mouse(x + 5 * i, y, false); T.wait(1) end
    local moved = place("bloc")
    dbg.select("voisin"); T.wait(3)
    for i = 1, 4 do dbg.mouse(x + 40 + 5 * i, y, false); T.wait(1) end
    T.check("FIX-1706 l'objet choisi ensuite ne prend pas la place du premier", moved > 0.5 and math.abs(place("voisin")) < 1e-3 and math.abs(place("bloc") - moved) < 1e-3, moved .. " et " .. place("voisin"))
    undo()
    T.near("FIX-1707 et le geste s'annule", place("bloc"), 0, 1e-3)

    -- Le contour et la touche F suivent le nouveau modèle.
    dbg.select("bloc"); T.wait(2); dbg.focus_panel("Viewport"); press("F"); T.wait(40)
    local near = dbg.camera_state().distance
    dbg.ui_param("bloc", "mesh_file", "ogrehead.mesh"); T.ready(10)
    dbg.focus_panel("Viewport"); T.wait(2); press("F"); T.wait(40)
    local now = dbg.camera_state().distance
    dbg.select("voisin"); T.wait(3); dbg.select("bloc"); T.wait(3)
    dbg.focus_panel("Viewport"); T.wait(2); press("F"); T.wait(40)
    T.check("FIX-1708 F cadre le nouveau modèle, comme s'il venait d'être choisi", math.abs(now - near) > 10 and math.abs(now - dbg.camera_state().distance) < 0.5,
        near .. " puis " .. now .. ", choisi de nouveau " .. dbg.camera_state().distance)
end

local function capture()
    objects("bloc")
    local x0, y0, x1, y1 = dbg.view_rect()
    local x, y = (x0 + x1) / 2, (y0 + y1) / 2
    dbg.ui_set("bloc", "position.x", 5); T.wait(2)
    local depth = dbg.undo_depth()

    -- Bouton droit tenu dans la vue : les touches conduisent la caméra, avec Ctrl aussi.
    dbg.mouse(x, y, false, 1); T.wait(2); dbg.mouse(x, y, true, 1); T.wait(8)
    T.check("FIX-1710 le bouton droit prend la caméra", dbg.ui_state().fps)
    for _, key in ipairs({ "Z", "S", "E", "Q", "Y" }) do press(key, "ctrl") end
    T.check("FIX-1711 Ctrl avec une touche de vol n'annule rien, n'ouvre rien, ne quitte pas",
        dbg.undo_depth() == depth and not dbg.popup_open() and not dbg.asking_to_leave() and dbg.is_running(), dbg.undo_depth())
    -- F5 pendant ce temps : la souris revient.
    press("F5"); T.wait(4)
    T.check("FIX-1712 le mode Performance rend la souris", not dbg.ui_state().fps)
    dbg.mouse(x, y, false, 1); T.wait(2)
    local mx = dbg.mouse_state()
    T.near("FIX-1713 et la voit", mx, x, 1)
    press("F5"); T.wait(4)
    T.check("FIX-1714 de retour, la vue ne tient rien", not dbg.ui_state().fps)
    press("Z", "ctrl")
    T.equal("FIX-1715 bouton relâché, Ctrl+Z annule de nouveau", dbg.undo_depth(), depth - 1)

    -- Bouton droit tenu depuis un autre panneau : la caméra ne tourne pas au passage.
    local left, top, wide, high = dbg.panel_rect("Inspector")
    local a = dbg.ui_state()
    drag(left + wide / 2, top + high - 30, x, y, true, 1)
    for i = 1, 6 do dbg.mouse(x + 10 * i, y, true, 1); T.wait(1) end
    dbg.mouse(x + 60, y, false, 1); T.wait(3)
    local b = dbg.ui_state()
    T.check("FIX-1716 un geste venu d'ailleurs ne tourne pas la caméra", math.abs(a.eye_x - b.eye_x) + math.abs(a.eye_y - b.eye_y) + math.abs(a.eye_z - b.eye_z) < 1e-3)
    dbg.press("Escape"); T.wait(2)
end

local function stages()
    -- Un décor caché ne garde ni cible ni geste.
    objects("bloc", "acteur"); dbg.scene_make("Scène", { "acteur" }); T.wait(5)
    dbg.select("bloc"); T.wait(3)
    T.check("FIX-1720 la caméra suit l'objet choisi", dbg.camera_state().locked)
    dbg.scene_show("Scène", 0); T.wait(6)
    dbg.delete("bloc"); T.wait(4)
    dbg.scene_show("", 0); T.wait(6)
    T.check("FIX-1721 au retour, elle ne vise plus l'objet supprimé", not dbg.camera_state().locked and not dbg.ui_state().gizmo_target)
    T.equal("FIX-1722 aucune erreur d'image", #dbg.frame_errors(), 0)
end

-- ── Panneaux rangés autrement ───────────────────────────────────────────────
local function docking()
    scene(); lane("calcul", "a", { 2, 0 }, { 6, 1 })
    dbg.show_panel("Console", true); T.wait(3)
    local console = dbg.dock("Console", "Viewport"); T.wait(6)
    dbg.focus_panel("Console"); T.wait(4)
    T.check("FIX-1725 derrière un autre onglet, la vue ne montre plus ses repères", not dbg.panel_visible("##vpOverlay") and dbg.panel_visible("Console"))
    dbg.focus_panel("Viewport"); T.wait(4)
    T.check("FIX-1726 devant, elle les montre", dbg.panel_visible("##vpOverlay"))

    -- Détachée, la timeline reste en place quand on tire une clé.
    dbg.dock("Console", "Timeline"); T.wait(4)              -- sa place reste ouverte pendant ce temps
    local home = dbg.dock("Timeline"); T.wait(8)
    dbg.focus_panel("Timeline"); T.wait(4)
    local left, top = dbg.panel_rect("Timeline")
    local x, y = dbg.lane_point("calcul", "a", 6, 1)
    if T.check("FIX-1727 détachée, la timeline montre sa piste", x ~= nil and dbg.on_panel("Timeline", x, y)) then
        drag(x, y, x + 60, y)
        local l, t = dbg.panel_rect("Timeline")
        T.check("FIX-1728 tirer une clé ne déplace pas la fenêtre", l == left and t == top and math.abs(dbg.keyframe_beats("calcul", "a")[2] - 8) < 0.1, beats())
    end
    dbg.dock("Timeline", nil, home); T.wait(4); dbg.dock("Console", nil, console); T.wait(6)
    dbg.focus_panel("Timeline"); T.wait(2)
end

local function interface()
    dbg.new(); T.wait(4)
    local waited = {}
    for _, name in ipairs({ "U-244", "U-380", "U-381" }) do
        dbg.run_ui_tests(name); T.wait(2)
        T.wait_until(function() waited = dbg.ui_tests_result(); return waited.done end, 6000)
        local failed = table.concat(waited.failed or {}, " ; ")
        T.check("FIX-1730 " .. name .. " passe", waited.done and not failed:find(name, 1, true), failed)
    end
    T.clear()
end

return T.parts({
    { "Prises", takes },
    { "Timeline à la souris", by_hand },
    { "Ondes", shapes },
    { "Noms", names },
    { "Tempo et sauts", tempo },
    { "Poignées", view },
    { "Caméra tenue", capture },
    { "Décors", stages },
    { "Rangement", docking },
    { "Interface", interface },
})
