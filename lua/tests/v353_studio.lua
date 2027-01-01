-- v353_studio.lua — les gestes de l'éditeur, chacun vérifié par son effet
--
-- Remplace test_suite.lua (3.2.5), dont la moitié des contrôles étaient toujours vrais.
local T = require 'tests.harness'

local function reset() dbg.new(); T.wait(4) end
local function create(...)
    for _, node in ipairs({ ... }) do dbg.create(node[1], node[2]) end
    T.wait(6)
end
local function pos(name) local _, x, y = dbg.node_pos(name); return x or 0, y or 0 end

-- ── Graphe : créer, relier, propager, annuler ───────────────────────────────
local function graph()
    reset()
    create({ "MathNode", "a" }, { "MathNode", "b" }, { "MathNode", "c" })
    T.check("STU-001 les nœuds créés sont dans le graphe", T.exists("a") and T.exists("b") and T.exists("c"))
    dbg.link("a", "out", "b", "a"); dbg.link("a", "out", "c", "a"); T.wait(2)
    T.equal("STU-002 une sortie alimente deux entrées",
        T.link_count("a", "out", "b", "a") + T.link_count("a", "out", "c", "a"), 2)
    dbg.set("a", "a", 2.0); dbg.set("a", "b", 0.5); T.wait(4)
    T.near("STU-003 la valeur se propage", dbg.get("b", "a"), dbg.get("a", "out"), 1e-4)
    T.check("STU-004 et n'est pas nulle", math.abs(dbg.get("b", "a")) > 0.01, dbg.get("b", "a"))
    dbg.unlink("a", "out", "c", "a"); T.wait(2)
    T.equal("STU-005 un lien retiré disparaît", T.link_count("a", "out", "c", "a"), 0)

    dbg.ui_enable("a", false); T.wait(2)
    local held = dbg.get("b", "a")
    dbg.set("a", "a", 9.0); T.wait(3)
    T.near("STU-006 un nœud éteint ne calcule plus", dbg.get("b", "a"), held, 1e-4)
    dbg.undo(); T.wait(3)
    T.check("STU-007 annuler le rallume", dbg.is_enabled("a") and math.abs(dbg.get("b", "a") - held) > 0.1)

    local before = T.snapshot({ "a", "b", "c" })
    dbg.ui_delete("a"); dbg.ui_delete("b"); dbg.ui_delete("c"); T.wait(3)
    T.equal("STU-008 trois suppressions", #T.nodes(), 0)
    for _ = 1, 3 do dbg.undo(); T.wait(2) end
    local after, gaps = T.snapshot({ "a", "b", "c" }), {}
    for _, n in ipairs({ "a", "b", "c" }) do
        for _, d in ipairs(T.differences(before, after, n)) do table.insert(gaps, n .. " " .. d) end
    end
    T.check("STU-009 trois annulations rendent les nœuds et leurs liens", #gaps == 0, table.concat(gaps, " ; "))
    dbg.undo(); T.wait(2)
    T.check("STU-010 un geste neuf efface ce qui était à rétablir", dbg.redo_depth() > 0)
    create({ "MathNode", "d" })
    dbg.ui_delete("d"); T.wait(2)
    T.equal("STU-011 plus rien à rétablir", dbg.redo_depth(), 0)
    T.graph_is_sound("STU-012 graphe sain")
end

-- ── Éditeur : sélection, alignement, groupes, commentaires ──────────────────
local function editor()
    reset()
    create({ "MathNode", "n1" }, { "MathNode", "n2" }, { "MathNode", "n3" })
    T.wait(12)
    dbg.select_nodes("n1", "n2", "n3"); T.wait(4)
    T.equal("STU-020 trois nœuds sélectionnés", #dbg.selection(), 3)
    dbg.align("left"); T.wait(8)
    local x1, x2, x3 = pos("n1"), pos("n2"), pos("n3")
    T.check("STU-021 aligner à gauche", math.abs(x1 - x2) < 1 and math.abs(x1 - x3) < 1, x1 .. " " .. x2 .. " " .. x3)
    dbg.distribute("vertically"); T.wait(8)
    local ys = {}
    for i = 1, 3 do local _, y = pos("n" .. i); ys[i] = y end
    table.sort(ys)
    T.check("STU-022 ranger en colonne écarte les nœuds", ys[2] - ys[1] > 20 and ys[3] - ys[2] > 20, table.concat(ys, " "))
    dbg.distribute("horizontally"); T.wait(8)
    local _, y1 = pos("n1"); local _, y2 = pos("n2")
    T.check("STU-023 ranger en ligne", math.abs(y1 - y2) < 1 and math.abs(pos("n1") - pos("n2")) > 20)

    dbg.group("Rythme")
    T.equal("STU-024 grouper la sélection", table.concat(dbg.list_groups(), ","), "Rythme")
    dbg.comment("n1", "à régler"); dbg.collapse("n2", true)
    T.reopen("studio_editor")
    T.equal("STU-025 le groupe suit le projet", table.concat(dbg.list_groups(), ","), "Rythme")
    T.equal("STU-026 le commentaire aussi", dbg.get_comment("n1"), "à régler")
    T.equal("STU-027 le nœud replié aussi", dbg.is_collapsed("n2"), true)
    dbg.ungroup("Rythme")
    T.equal("STU-028 dégrouper", #dbg.list_groups(), 0)
end

-- ── Scène : objets, textures, matériaux, shaders, caméra ────────────────────
local function scene()
    reset()
    create({ "SceneObjectNode", "boule" })
    local before = dbg.image_stats()
    dbg.shader_apply("hexagonal.frag", "boule"); T.wait(10)
    T.check("STU-030 un shader posé sur l'objet se voit", dbg.image_stats().colors > before.colors, dbg.image_stats().colors)

    local x = function() local t = dbg.image_stats().thumb; local best, at = -1, 0
        for c = 0, 15 do local s = 0; for r = 0, 8 do s = s + t[(r * 16 + c) * 3 + 1] + t[(r * 16 + c) * 3 + 2] + t[(r * 16 + c) * 3 + 3] end
            if s > best then best, at = s, c end end
        return at end
    dbg.transform("boule", 60, 0, 0); T.wait(6)
    local right = x()
    dbg.transform("boule", -60, 0, 0); T.wait(6)
    T.check("STU-031 déplacer l'objet le déplace à l'écran", right > x() + 3, right .. " puis " .. x())

    create({ "SceneObjectNode", "lune" })
    dbg.transform("boule", 0, 0, 0)
    dbg.reparent("lune", "boule"); T.wait(3)
    dbg.undo(); T.wait(3); dbg.redo(); T.wait(3)
    T.graph_is_sound("STU-032 rattacher un objet à un autre, annuler, rétablir")

    T.check("STU-033 créer un matériau", dbg.material_create("essai_matiere") and not dbg.material_create("essai_matiere"))
end

-- ── Mode performance : pads, macros, fondu, roue de presets, faders ─────────
local function performance()
    reset()
    create({ "MathNode", "cible" }, { "MathNode", "autre" })
    dbg.mode("performance"); T.wait(6)
    T.check("STU-040 passer en mode performance", dbg.performance_mode())

    dbg.trigger_set_action(0, 0, "disable:cible"); dbg.trigger_fire(0, 0); T.wait(4)
    T.equal("STU-041 un déclencheur agit", dbg.is_enabled("cible"), false)
    dbg.trigger_fire(0, 0); T.wait(4)
    T.equal("STU-042 le même déclencheur revient en arrière", dbg.is_enabled("cible"), true)
    dbg.trigger_set_macro(0, 1, { "disable:cible", "wait:0.25", "disable:autre" })
    dbg.trigger_fire(0, 1); T.wait(2)
    T.equal("STU-043 la macro commence", dbg.is_enabled("cible"), false)
    T.check("STU-044 elle va au bout après son attente", T.wait_until(function() return not dbg.is_enabled("autre") end, 200))
    dbg.set_enabled("cible", true); dbg.set_enabled("autre", true)

    dbg.set("cible", "b", 0.0); T.wait(2); dbg.crossfade_capture("A")
    dbg.set("cible", "b", 10.0); T.wait(2); dbg.crossfade_capture("B")
    dbg.crossfade_set(0.5); T.wait(4)
    T.near("STU-045 le fondu mélange les deux états", dbg.get("cible", "b"), 5.0, 0.05)
    dbg.crossfade_set(0.0); T.wait(3)
    T.near("STU-046 côté A", dbg.get("cible", "b"), 0.0, 0.05)
    dbg.crossfade_auto(0.5)
    T.check("STU-047 le fondu automatique arrive au bout", T.wait_until(function() return dbg.crossfade_pos() > 0.99 end, 300),
        dbg.crossfade_pos())

    local count = #T.nodes()
    dbg.wheel_add("perlin_pulse"); dbg.wheel_fire(0)
    T.check("STU-048 la roue charge son preset", T.wait_until(function() return #T.nodes() > count end, 100))
    dbg.wheel_remove("perlin_pulse")

    dbg.fader_assign(0, "cible", "a"); T.equal("STU-049 affecter un fader", dbg.fader_get(0), "cible.a")
    dbg.mode("studio"); T.wait(4)
    T.check("STU-050 revenir au mode studio", not dbg.performance_mode())
end

-- ── Entrées : MIDI et OSC sans matériel ─────────────────────────────────────
local function inputs()
    reset()
    create({ "MidiInputNode", "midi" }, { "MidiOutputNode", "midi_out" }, { "OscInputNode", "osc" }, { "OscOutputNode", "osc_out" })
    dbg.midi_inject(1, 0x90, 60, 100); T.wait(3)
    T.near("STU-060 une note MIDI arrive", dbg.get("midi", "note"), 60, 0.01)
    dbg.midi_inject(1, 0xB0, 7, 64); T.wait(3)
    T.near("STU-061 un bouton rotatif MIDI aussi", dbg.get("midi", "cc_value"), 64 / 127, 0.01)
    for _, n in ipairs({ "midi", "midi_out", "osc", "osc_out" }) do T.equal("STU-062 " .. n .. " sans erreur", dbg.node_error(n), "") end
end

--- Renommer un nœud : tout ce qui le désigne suit, et revient avec Ctrl+Z.
local function rename()
    dbg.new(); T.wait(6)
    dbg.create("LFONode", "onde"); dbg.create("LFONode", "vague"); T.wait(4)
    dbg.link("vague", "out", "onde", "amplitude")
    dbg.fader_assign(0, "vague", "frequency")
    dbg.trigger_set_action(0, 0, "enable:vague"); dbg.trigger_set_macro(0, 1, { "disable:vague", "enable:onde" })
    dbg.keyframe("vague", "frequency", 4, 2)
    dbg.bind_key("vague", "K")
    dbg.midi_learn_port("vague", "frequency"); dbg.midi_inject(1, 0xB0, 21, 64); T.wait(3)
    dbg.select_nodes("vague", "onde"); T.wait(2); dbg.group("ensemble")
    dbg.comment("vague", "réglée à l'oreille"); dbg.collapse("vague", true)
    dbg.crossfade_capture("A"); T.wait(2)
    local function state() return (dbg.state_json(""):gsub('"(time|current_beat|playhead)":[^,}]+', "")) end
    local before = state()
    local _, count = before:gsub("%f[%w]vague%f[%W]", "")
    T.check("STU-070 la scène désigne le nœud en plusieurs endroits", count >= 8, count)
    local _, x, y = dbg.node_pos("vague")
    dbg.rename("vague", "vagues"); T.wait(3)
    T.equal("STU-071 tout suit le nouveau nom", state(), (before:gsub("%f[%w]vague%f[%W]", "vagues")))
    local _, x2, y2 = dbg.node_pos("vagues")
    T.check("STU-072 le nœud reste à sa place", x2 == x and y2 == y, tostring(x2) .. "," .. tostring(y2))
    T.check("STU-073 ses liens tiennent", table.concat(dbg.graph_links(), " "):find("vagues.out -> onde.amplitude", 1, true) ~= nil)
    dbg.undo(); T.wait(3)
    T.equal("STU-074 Ctrl+Z rend l'ancien nom partout", state(), before)
    dbg.rename("vague", "onde"); T.wait(2)
    T.check("STU-075 un nom pris ne change rien", dbg.node_type("vague") == "LFONode" and state() == before)
end

--- Pistes et faders prennent la plage de l'entrée qu'ils conduisent.
local function ranges()
    reset(); create({ "SceneObjectNode", "objet" }, { "LightNode", "lampe" }, { "MathNode", "calcul" })
    local function lane(id, node, port, value, low, high)
        dbg.keyframe(node, port, 0, value); T.wait(1)
        local a, b = dbg.lane_range(node, port)
        T.check(id .. " " .. port, a == low and b == high, tostring(a) .. " à " .. tostring(b))
    end
    lane("STU-080 piste", "objet", "rotation.y", 90, -360, 360)
    lane("STU-081 piste", "objet", "position.x", 5, -100, 100)
    lane("STU-082 piste", "lampe", "diffuse.r", 0.5, 0, 1)
    lane("STU-083 piste d'une entrée sans plage connue", "calcul", "a", 0.5, 0, 1)
    dbg.keyframe("calcul", "a", 4, 7); T.wait(1)
    local _, high = dbg.lane_range("calcul", "a")
    T.check("STU-084 une image clé hors bornes élargit la piste", high >= 7, high)
    dbg.seek(4); T.wait(3)
    T.near("STU-085 et sa valeur est bien celle qui est jouée", dbg.get("calcul", "a"), 7, 0.2)
end

-- ── Les cinq tutoriels du manuel (chapitre 17), geste par geste ─────────────
local function object(mesh, name)
    dbg.create("SceneObjectNode", name); T.wait(3)
    dbg.set_param(name, "mesh_file", mesh); T.wait(6)
    T.equal("TUT-000 " .. mesh .. " s'ouvre", dbg.node_error(name), "")
end
local function link(id, from, out, to, input)
    dbg.link(from, out, to, input); T.wait(2)
    T.equal(id .. " " .. out .. " vers " .. input, T.link_count(from, out, to, input), 1)
end
--- Plus petite et plus grande valeur d'une entrée pendant quelques images.
local function span(node, port, frames)
    local low, high = math.huge, -math.huge
    for _ = 1, frames do local v = dbg.get(node, port); low, high = math.min(low, v), math.max(high, v); T.wait(1) end
    return low, high
end

local function tutorials()
    -- 1. Rotation sur quatre temps.
    reset(); dbg.tempo(120)
    object("cube.mesh", "cube")
    dbg.keyframe("cube", "rotation.y", 0, 0); dbg.keyframe("cube", "rotation.y", 4, 360)
    dbg.seek(0); T.wait(3)
    local before = dbg.image_stats()
    -- Un temps et demi : à un quart de tour juste, un cube a la même image qu'au départ.
    dbg.seek(1.5); T.wait(3)
    -- Un quart de tour par temps ; la lecture a pu avancer pendant ces trois images.
    local angle, beat = dbg.get("cube", "rotation.y"), dbg.get("time", "beat")
    T.check("TUT-010 le cube tourne d'un quart de tour par temps", beat >= 1.5 and math.abs(angle - math.min(beat, 4) * 90) < 5,
        string.format("%.1f degrés au temps %.2f", angle, beat))
    local change = 0
    for i, v in ipairs(dbg.image_stats().thumb) do change = change + math.abs(v - before.thumb[i]) end
    T.check("TUT-011 et l'image le montre", change > 300, change)

    -- 2. Sphère qui grossit avec les graves (le son est joué à la place du micro).
    reset(); object("sphere.mesh", "sphere")
    create({ "AudioCaptureNode", "capture" }, { "AudioAnalyzerNode", "analyse" }, { "MapperNode", "echelle" })
    if T.link_count("capture", "audio", "analyse", "audio") == 0 then link("TUT-020", "capture", "audio", "analyse", "audio") end
    link("TUT-021", "analyse", "band_0", "echelle", "in")
    dbg.set("echelle", "in_min", 0); dbg.set("echelle", "in_max", 1); dbg.set("echelle", "out_min", 0.5); dbg.set("echelle", "out_max", 3)
    for _, axis in ipairs({ "x", "y", "z" }) do link("TUT-022", "echelle", "out", "sphere", "scale." .. axis) end
    T.wait(4)
    T.near("TUT-023 en silence, la sphère est à la moitié", dbg.get("sphere", "scale.x"), 0.5, 0.05)

    -- 3. Plasma sur un plan, vitesse au contrôleur MIDI.
    reset(); object("bbfx_plane.mesh", "bbfx_plane")
    dbg.create_with_shader("plasma", "passthrough.vert", "plasma.frag"); T.wait(6)
    link("TUT-030", "bbfx_plane", "entity", "plasma", "entity")
    T.near("TUT-031 la vitesse est une entrée", dbg.get("plasma", "speed"), 3, 1e-4)

    -- 4. Vidéo en boucle sur une sphère.
    reset(); object("sphere.mesh", "sphere")
    create({ "TheoraClipNode", "clip" }, { "MaterialBridgeNode", "pont" })
    dbg.set_param("clip", "filename", "resources/video/bombe_reverse.ogg")
    link("TUT-040", "clip", "material_ready", "pont", "material_source")
    link("TUT-041", "sphere", "entity", "pont", "entity"); T.wait(1); T.ready(19)
    --- Changement de l'image en deux secondes de spectacle, par grandes cases : le grain fin de l'image s'y annule.
    local function motion()
        local sum, before = 0, dbg.image_stats().thumb
        for _ = 1, 120 do
            T.wait(1)
            local now = dbg.image_stats().thumb
            for i = 1, #now do sum = sum + math.abs(now[i] - before[i]) / #now end
            before = now
        end
        return sum
    end
    local playing = motion()
    dbg.ui_enable("pont", false); T.wait(6)
    local still = motion()
    T.check("TUT-042 la vidéo défile sur la sphère", playing > 1 and still < playing / 10, playing .. " puis " .. still)

    -- 5. Preset sur un déclencheur, en mode Performance.
    reset(); create({ "SceneObjectNode", "scene_drop" }, { "SceneObjectNode", "scene_intro" })
    dbg.trigger_set_macro(0, 0, { "enable:scene_drop", "wait:4", "disable:scene_intro" })
    dbg.performance_mode(true); T.wait(4)
    dbg.press("1"); T.wait(4)
    T.check("TUT-050 la touche 1 lance la macro : quatre temps d'attente", dbg.get("scene_drop", "enabled") == 1 and dbg.get("scene_intro", "enabled") == 1)
    T.wait_until(function() return dbg.get("scene_intro", "enabled") == 0 end, 600)
    T.equal("TUT-051 puis la première scène s'éteint", dbg.get("scene_intro", "enabled"), 0)
    dbg.performance_mode(false); T.wait(4)
end

return function()
    graph()
    editor()
    scene()
    performance()
    inputs()
    rename()
    ranges()
    tutorials()
    reset()
end
