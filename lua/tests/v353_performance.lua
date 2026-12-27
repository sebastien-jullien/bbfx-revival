-- v353_performance.lua — PANIC, fondu A/B, faders et mise en page du mode Performance
local T = require 'tests.harness'

local function perform(on) dbg.performance_mode(on); T.wait(4) end
local function gaps_between(before, after, names)
    local out = {}
    for _, n in ipairs(names) do
        for _, d in ipairs(T.differences(before, after, n)) do table.insert(out, n .. " " .. d) end
    end
    return out
end
local function same(before, after, names)
    local gaps = gaps_between(before, after, names)
    return #gaps == 0, table.concat(gaps, " ; "):sub(1, 300)
end

-- ── PANIC sans être passé par le mode Performance ───────────────────────────
local function at_opening()
    dbg.open_demo("demo_mesh_morph"); T.wait(12)
    local names = T.nodes()
    dbg.timeline_paused(true); T.wait(2)
    local before, seen = T.snapshot(names), dbg.image_stats()
    dbg.panic_all(); T.wait(3)
    T.check("PRF-001 PANIC ALL juste après l'ouverture ne change rien", same(before, T.snapshot(names), names))
    local now = dbg.image_stats()
    T.check("PRF-002 la scène reste visible", now.busy > 0.5 * seen.busy and now.mean > 0.5 * seen.mean,
        string.format("%.3f puis %.3f", seen.busy, now.busy))
    perform(true); dbg.panic_all(); T.wait(3)
    T.check("PRF-003 pareil depuis le mode Performance", same(before, T.snapshot(names), names))
    perform(false)

    -- Les réglages du spectacle reviennent, ceux de l'édition restent.
    dbg.new(); T.wait(4)
    dbg.create("MathNode", "m"); T.wait(4)
    dbg.ui_set("m", "a", 3.0); T.wait(3)
    dbg.live_set("m", "a", 8.0); dbg.live_set("m", "enabled", 0); T.wait(2)
    dbg.panic_all(); T.wait(2)
    T.near("PRF-004 PANIC rend la valeur éditée", dbg.get("m", "a"), 3.0)
    T.check("PRF-005 et l'état actif", dbg.is_enabled("m"))
    dbg.undo(); T.wait(2)
    T.near("PRF-006 Ctrl+Z rend l'état d'avant", dbg.get("m", "a"), 8.0)
    T.equal("PRF-007 état actif compris", dbg.is_enabled("m"), false)
    dbg.panic_all(); T.wait(2)
    T.near("PRF-008 l'état de repos n'a pas bougé", dbg.get("m", "a"), 3.0)
    dbg.timeline_paused(false)
end

-- ── Trois pads allumés sur deux pages, une sortie réglée ────────────────────
local function pads()
    dbg.new(); T.wait(4)
    dbg.create("SceneObjectNode", "objet"); T.wait(4)
    local out = dbg.output_add(320, 180); T.wait(2)
    dbg.output_warp(out, 0.1, 0.1, 1, 0, 0, 1, 1, 1); dbg.output_blend(out, 0.2, 0, 0, 0, 2.2); T.wait(2)
    perform(true)
    local page = dbg.trigger_page_add()
    dbg.trigger_set_action(0, 0, "preset:perlin_pulse")
    dbg.trigger_set_action(0, 1, "disable:objet")
    dbg.trigger_set_action(page, 5, "preset:perlin_pulse")
    dbg.trigger_set_action(page, 6, "chord:essai")
    local calm = T.nodes()
    dbg.trigger_fire(0, 0); dbg.trigger_fire(0, 1); dbg.trigger_fire(page, 5); dbg.trigger_fire(page, 6); T.wait(8)
    dbg.set("objet", "position.x", 12.0); T.wait(2)
    local live, projection = T.nodes(), dbg.output_state(out)
    local before = T.snapshot(live)
    T.check("PRF-010 deux presets chargés par deux pages", #live > #calm + 2, #live)
    T.check("PRF-011 la sortie est réglée", projection:find("0.1", 1, true) ~= nil, projection:sub(1, 120))

    dbg.panic_all(); T.wait(4)
    T.equal("PRF-012 PANIC retire les nœuds des pads", table.concat(T.nodes(), ","), table.concat(calm, ","))
    local lit = 0
    for p = 0, page do for i = 0, 15 do if dbg.trigger_active(p, i) then lit = lit + 1 end end end
    T.equal("PRF-013 tous les pads sont éteints, sur toutes les pages", lit, 0)
    T.check("PRF-014 l'objet éteint se rallume, à sa place", dbg.is_enabled("objet") and dbg.get("objet", "position.x") == 0.0)
    T.equal("PRF-015 les accords aussi", dbg.chord_active("essai"), false)
    T.check("PRF-016 la sortie est à plat", dbg.output_state(out) ~= projection)

    dbg.undo(); T.wait(4)
    T.equal("PRF-017 Ctrl+Z ramène les nœuds", table.concat(T.nodes(), ","), table.concat(live, ","))
    T.check("PRF-018 avec leurs réglages et leurs liens", same(before, T.snapshot(live), live))
    T.equal("PRF-019 warp et fondu du projecteur compris", dbg.output_state(out), projection)
    T.check("PRF-020 pads et accord rallumés", dbg.trigger_active(0, 0) and dbg.trigger_active(0, 1)
        and dbg.trigger_active(page, 5) and dbg.chord_active("essai"))
    dbg.trigger_fire(0, 0); T.wait(4)
    T.check("PRF-021 un pad rallumé retire encore sa propre copie", #T.nodes() < #live and #T.nodes() > #calm, #T.nodes())
    dbg.panic_all(); T.wait(4)
    T.equal("PRF-022 un second PANIC range tout", table.concat(T.nodes(), ","), table.concat(calm, ","))
    dbg.output_remove(out)
    perform(false)
    T.graph_is_sound("PRF-023 graphe sain")
end

-- ── Fondu A/B avec un preset d'un côté, faders donnés d'office ──────────────
local function crossfade()
    dbg.new(); T.wait(4)
    dbg.create("SceneObjectNode", "objet"); T.wait(4)
    perform(true)
    local calm = #T.nodes()
    dbg.crossfade_preset("B", "perlin_pulse")
    T.wait(8)
    local mesh
    for _, n in ipairs(T.nodes()) do if dbg.node_type(n) == "SceneObjectNode" and n ~= "objet" then mesh = n end end
    T.check("PRF-030 le preset arrive du côté B", mesh ~= nil and #T.nodes() > calm)
    T.equal("PRF-031 côté A, il ne se voit pas", dbg.is_enabled(mesh), false)
    dbg.crossfade_set(0.5); T.wait(3)
    local half = dbg.get(mesh, "scale.x")
    T.check("PRF-032 au milieu, il est là", dbg.is_enabled(mesh))
    dbg.crossfade_set(1.0); T.wait(3)
    T.near("PRF-033 côté B, deux fois plus grand qu'au milieu", dbg.get(mesh, "scale.x"), 2 * half, 1e-3)
    dbg.set("objet", "position.x", 4.0); T.wait(5)
    T.near("PRF-034 curseur immobile : les réglages gardent la main", dbg.get("objet", "position.x"), 4.0)
    dbg.crossfade_auto(1.0)
    T.check("PRF-035 le fondu automatique revient en A", T.wait_until(function() return dbg.crossfade_pos() < 0.001 end, 300))
    T.wait(2)
    T.equal("PRF-036 et le preset disparaît", dbg.is_enabled(mesh), false)
    dbg.panic_all(); T.wait(4)
    T.equal("PRF-037 PANIC retire le preset du fondu", #T.nodes(), calm)

    dbg.create("PerlinFxNode", "perlin"); dbg.create("LFONode", "lfo"); T.wait(4)
    dbg.fader_auto(); T.wait(2)
    dbg.live_set("perlin", "displacement", 0.5); T.wait(2)
    local given, wrong = 0, {}
    for i = 0, 7 do
        local node, port = dbg.fader(i)
        if node ~= "" then
            given = given + 1
            if not dbg.has_input(node, port) then table.insert(wrong, node .. "." .. port) end
        end
    end
    T.check("PRF-038 des faders sont donnés d'office", given >= 2, given)
    T.check("PRF-039 chacun sur une entrée qui existe", #wrong == 0, table.concat(wrong, " "))
    perform(false)
end

-- ── Rien ne se superpose ────────────────────────────────────────────────────
local function layout(w, h)
    dbg.window_size(w, h); T.wait(6)
    dbg.new(); T.wait(4)
    dbg.create("SceneObjectNode", "un_objet_au_nom_vraiment_long"); dbg.create("PerlinFxNode", "perlin"); T.wait(4)
    perform(true)
    dbg.fader_assign(0, "un_objet_au_nom_vraiment_long", "position.x"); dbg.fader_auto()
    dbg.trigger_set_action(0, 3, "preset:spectrogram_displacement")
    dbg.crossfade_preset("B", "spectrogram_displacement")
    T.wait(8)
    local items, bad = dbg.perf_layout(), {}
    for i = 1, #items do
        for j = i + 1, #items do
            local a, b = items[i], items[j]
            if a.x0 < b.x1 - 0.5 and b.x0 < a.x1 - 0.5 and a.y0 < b.y1 - 0.5 and b.y0 < a.y1 - 0.5 then
                table.insert(bad, a.name .. "/" .. b.name)
            end
        end
        if items[i].x1 > w or items[i].y1 > h then table.insert(bad, items[i].name .. " hors de l'écran") end
    end
    local size = w .. "x" .. h
    T.check("PRF-040 éléments relevés en " .. size, #items > 40, #items)
    T.check("PRF-041 aucun texte superposé en " .. size, #bad == 0, table.concat(bad, " "):sub(1, 200))
    dbg.window_shot("output/tests/performance_" .. size .. ".png"); T.wait(3)
    dbg.panic_all(); T.wait(3)
    perform(false)
end

return function()
    at_opening()
    pads()
    crossfade()
    layout(1920, 1080)
    layout(1366, 768)
    dbg.window_size(1600, 900)
    T.clear()
end
