-- v353_types.lua — matrice des types de nœuds (EPIC-242)
--
-- Chaque type du catalogue est créé, réglé sur des valeurs qui ne sont pas celles d'origine,
-- relié, enregistré, rouvert, comparé, désactivé, supprimé puis rendu par l'annulation. Le
-- catalogue est lu dans le Studio : un type ajouté est couvert d'office.

local T = require "tests.harness"

-- Ressources livrées, différentes des choix d'origine.
local RESOURCES = {
    mesh = "cube.mesh", texture = "Chrome.jpg", material = "BaseWhite",
    particle = "BBFx/Fire", compositor = "Bloom",
}
-- Réglages qui ont besoin d'une valeur précise : [type.réglage] = valeur.
local TEXTS = {
    ["TheoraClipNode.filename"] = "resources/video/bombe_reverse.ogg",
    ["TheoraClipNode.reverse_filename"] = "resources/video/bombe.ogg",
    ["SplitterNode.outputs"] = "8",
}
-- Anciens noms encore acceptés : le nœud porte le nouveau.
local RENAMED = { SpoutOutputNode = "TextureShareOutputNode" }
-- Choix faits à la création, autres que ceux d'office.
local CREATE = {
    TheoraClipNode = function(n) dbg.create_with_param("TheoraClipNode", n, "filename", "resources/video/bombe_reverse.ogg") end,
    ShaderFxNode = function(n) dbg.create_with_shader(n, "audio_pulse.vert", "waveform.frag") end,
}

local function quote(s) return '"' .. s:gsub("\\", "\\\\"):gsub('"', '\\"') .. '"' end

--- Une valeur permise, différente de l'actuelle, écrite en JSON. nil : à laisser.
local function other_value(node_type, p)
    local text = TEXTS[node_type .. "." .. p.name]
    if text then return tonumber(text) and text or quote(text) end
    if p.type == "bool" then return p.value == "true" and "false" or "true" end
    if p.type == "color" then return "[0.25,0.5,0.75,1.0]" end
    if p.type == "vec3" then return "[1.0,2.0,3.0]" end
    if RESOURCES[p.type] then return quote(RESOURCES[p.type]) end
    if p.type == "enum" then
        for _, c in ipairs(p.choices) do if quote(c) ~= p.value then return quote(c) end end
        return nil
    end
    if p.type == "float" or p.type == "int" then
        for _, part in ipairs({ 0.375, 0.625 }) do
            local v = p.min + (p.max - p.min) * part
            if p.type == "int" then v = math.floor(v) end
            if math.abs(v - (tonumber(p.value) or 0)) > 1e-3 then
                return p.type == "int" and string.format("%d", v) or string.format("%.4f", v)
            end
        end
    end
    return nil
end

local function first(set, skip)
    local names = {}
    for n in pairs(set) do if not skip[n] then table.insert(names, n) end end
    table.sort(names)
    return names[1]
end

return function()
    T.clear()
    local types, node = {}, {}
    for _, t in ipairs(dbg.types()) do
        if t ~= "RootTimeNode" then table.insert(types, t) end   -- unique, toujours présent
    end
    T.check("TYP-001 catalogue de types présent", #types >= 60, #types)

    -- Créer. Le point dans le nom est celui des noms automatiques du Studio.
    for _, t in ipairs(types) do
        node[t] = t .. ".001"
        if CREATE[t] then CREATE[t](node[t]) else dbg.create(t, node[t]) end
    end
    T.wait(3)
    for _, t in ipairs(types) do
        T.equal("TYP-002 " .. t .. " porte son type", dbg.node_type(node[t]), RENAMED[t] or t)
    end
    -- Une valeur donnée à une entrée (fader, pad, Timeline, lien) se lit sur le réglage du même nom.
    local given, late = {}, {}
    for _, t in ipairs(types) do
        local state = dbg.node_state(node[t])
        for _, p in ipairs(state and dbg.param_defs(node[t]) or {}) do
            if state.inputs[p.name] and not p.read_only and (p.type == "float" or p.type == "int" or p.type == "bool") then
                local v = p.min + (p.max - p.min) * 0.375
                if p.type == "int" then v = math.floor(v) elseif p.type == "bool" then v = p.value == "true" and 0 or 1 end
                dbg.set(node[t], p.name, v)
                given[#given + 1] = { t, p.name, p.type == "bool" and v == 1 or p.type ~= "bool" and v, state.inputs[p.name] }
            end
        end
    end
    T.wait(3)
    for _, one in ipairs(given) do
        local shown = dbg.get_param(node[one[1]], one[2])
        if shown ~= one[3] and not (type(shown) == "number" and type(one[3]) == "number" and math.abs(shown - one[3]) < 1e-3 * math.max(1, math.abs(one[3]))) then
            late[#late + 1] = one[1] .. "." .. one[2] .. " = " .. tostring(shown) .. " au lieu de " .. tostring(one[3])
        end
    end
    for _, one in ipairs(given) do dbg.set(node[one[1]], one[2], one[4]) end
    T.wait(3)
    T.check("TYP-003 le réglage montré suit son entrée, pour " .. #given .. " réglages", #given > 40 and #late == 0, table.concat(late, " ; "))
    -- Régler puis relier : une source sur une entrée, une sortie vers un témoin.
    for i, t in ipairs(types) do
        local n = node[t]
        for _, p in ipairs(dbg.param_defs(n) or {}) do
            local v = not p.read_only and other_value(t, p)
            if v then dbg.set_param_json(n, p.name, v) end
        end
        dbg.create("MathNode", "src" .. i)
        dbg.create("MathNode", "sink" .. i)
    end
    T.wait(3)
    for i, t in ipairs(types) do
        local n = node[t]
        local state = dbg.node_state(n)
        if state then
            local skip = { enabled = true, dt = true }
            for _, p in ipairs(dbg.entity_inputs(n)) do skip[p] = true end
            local input, output = first(state.inputs, skip), first(state.outputs, { entity = true })
            if t == "SplitterNode" then output = "out_8" end   -- sortie créée par le réglage
            if input then dbg.link("src" .. i, "out", n, input) end
            if output then dbg.link(n, output, "sink" .. i, "a") end
            if state.inputs.entity then
                dbg.create("SceneObjectNode", "obj" .. i)
                dbg.link("obj" .. i, "entity", n, "entity")
            end
        end
    end
    T.wait(5)

    local names = {}
    for _, t in ipairs(types) do table.insert(names, node[t]) end
    local before = T.snapshot(names)
    T.reopen("types")
    local after = T.snapshot(names)
    for _, t in ipairs(types) do
        local d = T.differences(before, after, node[t])
        T.check("TYP-010 " .. t .. " enregistré puis rouvert", #d == 0, table.concat(d, " ; "))
    end
    T.graph_is_sound("TYP-011 graphe cohérent après réouverture")
    do  -- un LFO rouvert oscille : il est relié à l'horloge et calcule
        local low, high = math.huge, -math.huge
        dbg.set(node.LFONode, "frequency", 3.7)   -- sans rapport simple avec la cadence des images
        for i, t in ipairs(types) do   -- l'amplitude est l'entrée reliée au nœud source
            if t == "LFONode" then dbg.set("src" .. i, "a", 1.0) end
        end
        dbg.set(node.LFONode, "offset", 0.0)
        dbg.set(node.LFONode, "waveform", 0.0)
        dbg.set(node.LFONode, "beat_sync", 0.0)
        for _ = 1, 30 do
            T.wait(1)
            local v = dbg.get(node.LFONode, "out")
            low, high = math.min(low, v), math.max(high, v)
        end
        T.check("TYP-012 LFO rouvert : la sortie oscille", high - low > 0.5, low .. " à " .. high)
    end

    -- Désactiver, puis supprimer et annuler.
    for _, t in ipairs(types) do dbg.ui_enable(node[t], false) end
    T.wait(3)
    T.reopen("types_off")
    for _, t in ipairs(types) do
        local state = dbg.node_state(node[t])
        T.check("TYP-020 " .. t .. " désactivé le reste à la réouverture", state and not state.enabled,
            state and "actif" or "disparu")
    end
    for _, t in ipairs(types) do
        local n = node[t]
        if T.exists(n) then
            local was = T.snapshot({ n })
            dbg.ui_delete(n)
            T.wait(2)
            local gone = not T.exists(n)
            dbg.undo()
            T.wait(2)
            local d = T.differences(was, T.snapshot({ n }), n)
            T.check("TYP-030 " .. t .. " supprimé puis rendu", gone and #d == 0,
                gone and table.concat(d, " ; ") or "toujours là")
        end
    end
    T.graph_is_sound("TYP-031 graphe cohérent après annulations")
    T.clear()
    T.equal("TYP-040 plus aucun nœud à la fin", #T.nodes(), 0)
end
