-- v353_presets.lua — charger un preset autant de fois que l'on veut (OBJ-353-110 à 114)
local T = require 'tests.harness'

local function load(name)
    local id = dbg.load_preset(name)
    T.wait_until(function()
        local info = dbg.preset_info(id)
        return info and info.state ~= "pending"
    end)
    T.wait(3)
    return id, dbg.preset_info(id)
end

local function same_set(a, b)
    if #a ~= #b then return false end
    for i = 1, #a do if a[i] ~= b[i] then return false end end
    return true
end

return function()
    T.clear()
    local empty = T.nodes()

    -- ── Chaque preset, deux fois ─────────────────────────────────────────
    local names = {}
    for _, n in ipairs(dbg.presets()) do
        if T.shipped("lua/presets/" .. n .. ".lua") then table.insert(names, n) end
    end
    T.check("PRS-001 catalogue de presets présent", #names >= 100, #names)
    -- BBFX_PRESETS=a,b limite la matrice à quelques presets, pour une mise au point.
    if os.getenv("BBFX_PRESETS") then
        names = {}
        for n in os.getenv("BBFX_PRESETS"):gmatch("[^,]+") do table.insert(names, n) end
    end
    for _, name in ipairs(names) do
        local faults = #dbg.frame_errors()
        local a, first = load(name)
        local _, second = load(name)
        local ok = first and second and first.state == "loaded" and second.state == "loaded"
        local detail = not ok and "chargement refusé"
        if ok then
            local seen = {}
            for _, n in ipairs(first.nodes) do seen[n] = true end
            for _, n in ipairs(second.nodes) do
                if seen[n] then ok, detail = false, "nom partagé : " .. n end
            end
            if #first.nodes == 0 or #first.nodes ~= #second.nodes then
                ok, detail = false, #first.nodes .. " nœuds puis " .. #second.nodes
            end
            if #first.problems > 0 then ok, detail = false, table.concat(first.problems, " ; ") end
            for _, list in ipairs({ first.nodes, second.nodes }) do
                for _, n in ipairs(list) do
                    if not T.exists(n) then ok, detail = false, "absent du graphe : " .. n end
                    if dbg.node_error(n) ~= "" then ok, detail = false, n .. " : " .. dbg.node_error(n) end
                end
            end
        end
        local problems = dbg.check_graph()
        if #problems > 0 then ok, detail = false, problems[1] end
        if ok then
            -- Retirer la première copie laisse la seconde entière.
            dbg.unload_preset(a)
            T.wait(3)
            for _, n in ipairs(first.nodes) do
                if T.exists(n) then ok, detail = false, "encore là : " .. n end
            end
            for _, n in ipairs(second.nodes) do
                if not T.exists(n) then ok, detail = false, "emporté avec l'autre copie : " .. n end
            end
        end
        T.clear()
        local errors = dbg.frame_errors()
        if #errors > faults then ok, detail = false, errors[#errors] end
        T.check("PRS-010 " .. name .. " × 2", ok, detail)
    end

    -- ── Réglages généraux ──────────────────────────────────────────────────
    -- Ils vont au nœud principal : un preset de shader s'affiche tel que réglé.
    do
        local _, info = load("hexagonal_grid")
        T.near("PRS-015 l'échelle du preset atteint le shader", dbg.get(info.primary, "scale"), 10.0, 0.001)
        T.near("PRS-016 l'espacement aussi", dbg.get(info.primary, "gap"), 0.05, 0.001)
        T.clear()
        dbg.create_with_shader("motif", "passthrough.vert", "hexagonal.frag"); T.wait(3)
        T.near("PRS-017 un shader ajouté seul prend ses valeurs d'office", dbg.get("motif", "scale"), 10.0, 0.001)
        T.clear()
    end

    -- ── Noms ─────────────────────────────────────────────────────────────
    local _, p1 = load("perlin_explosion")
    local _, p2 = load("perlin_explosion")
    T.equal("PRS-020 préfixe de la première copie", p1.prefix, "perlin_explosion")
    T.equal("PRS-021 préfixe de la seconde copie", p2.prefix, "perlin_explosion_2")
    local two = T.nodes()

    -- ── Annuler ×2, rétablir ×2 ──────────────────────────────────────────
    dbg.undo(); T.wait(3)
    local one = T.nodes()
    T.check("PRS-030 annuler une fois ne laisse que la première copie",
            #one == #p1.nodes, #one .. " nœuds")
    dbg.undo(); T.wait(3)
    T.check("PRS-031 annuler deux fois vide la scène", same_set(T.nodes(), empty), #T.nodes())
    T.graph_is_sound("PRS-032 graphe cohérent après deux annulations")
    dbg.redo(); T.wait(3)
    T.check("PRS-033 rétablir une fois ramène la première copie", same_set(T.nodes(), one))
    local links_one = #dbg.graph_links()
    dbg.redo(); T.wait(3)
    T.check("PRS-034 rétablir deux fois ramène les deux copies", same_set(T.nodes(), two))
    T.check("PRS-035 les liens reviennent aussi", #dbg.graph_links() > links_one, #dbg.graph_links())
    T.graph_is_sound("PRS-036 graphe cohérent après deux rétablissements")

    -- ── Placement hors du dessin (OBJ-353-112) ───────────────────────────
    T.check("PRS-040 rangement hors du dessin de l'éditeur", dbg.layout_nodes(p2.nodes))
    T.wait(5)
    local seen, overlap = {}, nil
    for _, n in ipairs(two) do
        local known, x, y = dbg.node_pos(n)
        local key = math.floor(x) .. "/" .. math.floor(y)
        if not known then overlap = n .. " sans position"
        elseif seen[key] then overlap = n .. " posé sur " .. seen[key] end
        seen[key] = n
    end
    T.check("PRS-041 chaque nœud a sa place", overlap == nil, overlap)
    T.clear()

    -- ── Nom déjà pris (OBJ-353-113) ──────────────────────────────────────
    dbg.create("MathNode", "calcul"); T.wait(2)
    dbg.create("MathNode", "calcul"); T.wait(2)
    T.check("PRS-050 deux créations sous le même nom donnent deux nœuds",
            T.exists("calcul") and T.exists("calcul_2") and #T.nodes() == #empty + 2, table.concat(T.nodes(), ", "))
    T.graph_is_sound("PRS-051 graphe cohérent avec deux noms voisins")
    dbg.undo(); T.wait(3)
    T.check("PRS-052 annuler retire le second, garde le premier", T.exists("calcul") and not T.exists("calcul_2"))
    T.graph_is_sound("PRS-053 graphe cohérent après annulation")

    -- ── Preset absent ────────────────────────────────────────────────────
    local before = #T.nodes()
    local _, missing = load("preset_qui_n_existe_pas")
    T.check("PRS-060 un preset absent est refusé sans rien créer",
            missing and missing.state == "failed" and #T.nodes() == before)
    T.clear()
end
