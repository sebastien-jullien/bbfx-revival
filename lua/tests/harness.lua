-- harness.lua — petit moteur de tests du Studio
--
-- Chaque suite est une coroutine qui avance entre deux images : elle peut créer, attendre
-- le résultat (`T.wait`), agir par les mêmes chemins que l'interface, puis vérifier.
-- Le Studio se ferme à la fin avec le code 0 (tout est bon) ou 1.

local T = { pass = 0, failures = {}, known = {}, unjudged = {}, name = "" }
local KNOWN = require "tests.known_failures"

local function show(v)
    if type(v) == "string" then return "'" .. v .. "'" end
    return tostring(v)
end

--- Vérifie une condition. `detail` explique l'échec.
function T.check(id, ok, detail)
    local why = detail and (" — " .. tostring(detail)) or ""
    if KNOWN[id] and not ok then
        table.insert(T.known, id)
        print("  CONNU (" .. KNOWN[id] .. "): " .. id .. why)
        return false
    end
    if KNOWN[id] then
        ok, why = false, " — corrigé : retirer la ligne de known_failures.lua"
    end
    if ok then
        T.pass = T.pass + 1
        print("  PASS: " .. id)
    else
        table.insert(T.failures, id .. why)
        print("  FAIL: " .. id .. why)
    end
    return ok
end

function T.equal(id, got, expected)
    return T.check(id, got == expected, "obtenu " .. show(got) .. ", attendu " .. show(expected))
end

function T.near(id, got, expected, tolerance)
    tolerance = tolerance or 1e-4
    local ok = type(got) == "number" and math.abs(got - expected) <= tolerance
    return T.check(id, ok, "obtenu " .. show(got) .. ", attendu " .. show(expected) .. " ± " .. tolerance)
end

--- Juge une vitesse. Trop lente pendant que d'autres programmes occupent le PC, elle ne dit rien de BBFx :
--- elle est comptée à part, « non jugée ». BBFX_STRICT=1 : jugée quoi qu'il arrive.
function T.timed(id, ok, detail)
    local others = dbg.other_load()
    if ok or others < 0.35 or os.getenv("BBFX_STRICT") == "1" then return T.check(id, ok, detail) end
    local why = string.format("%s — PC occupé à %.0f %% par d'autres programmes", tostring(detail), others * 100)
    table.insert(T.unjudged, id .. " — " .. why)
    print("  NON JUGÉ: " .. id .. " — " .. why)
end

--- Un geste plus court qu'une image ne se voit pas : `pass()` rend sa plus longue image, et recommence, trois
--- fois au plus, tant qu'elle dépasse `most`. Faux si le PC, trop occupé, n'a jamais permis de juger.
function T.sampled(id, most, pass)
    local longest
    for _ = 1, 3 do
        longest = pass()
        if longest <= most then return true end
    end
    if os.getenv("BBFX_STRICT") == "1" then return T.check(id .. " : images assez courtes", false, longest) end
    table.insert(T.unjudged, id .. " — images trop longues pour en juger : " .. longest)
    print("  NON JUGÉ: " .. id .. " — images trop longues pour en juger : " .. longest)
    return false
end

--- Dit si un fichier du dossier du programme est livré. Une compilation garde ceux qu'elle n'a
--- pas posés : d'anciens contenus peuvent rester à côté, ils ne sont pas à juger ici.
local shipped
function T.shipped(path)
    if shipped == nil then
        local list = io.open(".bbfx-manifest", "r")
        shipped = false
        if list then
            shipped = {}
            for line in list:lines() do shipped[line:gsub("\r$", ""):match("^%x+ (.+)$") or ""] = true end
            list:close()
        end
    end
    return not shipped or shipped[path] == true
end

--- Laisse passer `frames` images.
function T.wait(frames)
    for _ = 1, frames or 1 do coroutine.yield() end
end

--- Attend qu'une condition soit vraie. Rend false après `frames` images.
function T.wait_until(condition, frames)
    for _ = 1, frames or 300 do
        if condition() then return true end
        coroutine.yield()
    end
    return false
end

-- ── Lecture du graphe ─────────────────────────────────────────────────────

--- Attend que tout ce qui se charge à côté (vidéo, image, ambiance) soit là, puis `frames` images.
function T.ready(frames)
    if dbg.waiting() then T.wait_until(function() return not dbg.waiting() end, 3000); T.wait(3) end
    T.wait(frames or 1)
end

--- Noms des nœuds de la scène, sans les nœuds internes.
function T.nodes()
    local names, set = {}, {}
    for _, n in ipairs(bbfx.Animator.instance():getNodeNames()) do
        if n ~= "time" and not n:match("^shell/") and not n:match("^_dbg_") and not n:match("^_test_") then
            table.insert(names, n)
            set[n] = true
        end
    end
    table.sort(names)
    return names, set
end

--- Retire tous les nœuds de la scène.
function T.clear()
    dbg.clear()
    T.wait(3)
end

function T.exists(name)
    local _, set = T.nodes()
    return set[name] == true
end

--- Le graphe et la liste des nœuds concordent.
function T.graph_is_sound(id)
    local problems = dbg.check_graph()
    return T.check(id, #problems == 0, problems[1])
end

--- Compte les liens présents entre deux ports.
function T.link_count(from, out, to, input)
    local n, wanted = 0, from .. "." .. out .. " -> " .. to .. "." .. input
    for _, link in ipairs(dbg.graph_links()) do
        if link == wanted then n = n + 1 end
    end
    return n
end

-- ── Projets ───────────────────────────────────────────────────────────────

--- Fichier d'essai dans le dossier temporaire.
function T.tmp(name)
    return ((os.getenv("TEMP") or os.getenv("TMP") or "."):gsub("[/\\\\]+$", "") .. "/bbfx_test_" .. name):gsub("\\\\", "/")
end

--- Enregistre la scène, repart de zéro puis la rouvre.
function T.reopen(name)
    local path = T.tmp(name .. ".bbfx-project")
    dbg.save(path)
    dbg.new()
    T.wait(3)
    dbg.load(path)
    T.wait(4)
    os.remove(path)
end

-- ── Comparaison de nœuds ──────────────────────────────────────────────────

--- Photographie des nœuds : type, activation, entrées, réglages, sorties, liens, position.
function T.snapshot(names)
    local shot = { nodes = {}, links = {} }
    for _, n in ipairs(names) do
        local state = dbg.node_state(n)
        if state then
            local known, x, y = dbg.node_pos(n)
            if known then state.x, state.y = x, y end
            shot.nodes[n] = state
        end
    end
    for _, link in ipairs(dbg.graph_links()) do shot.links[link] = true end
    return shot
end

--- Écarts du nœud `name` entre deux photographies, sous forme de textes.
function T.differences(before, after, name)
    local a, b = before.nodes[name], after.nodes[name]
    if not a then return { "absent au départ" } end
    if not b then return { "disparu" } end
    local out = {}
    local function add(what, x, y) table.insert(out, what .. " : " .. tostring(x) .. " → " .. tostring(y)) end
    if a.type ~= b.type then add("type", a.type, b.type) end
    if a.x and b.x and (math.abs(a.x - b.x) > 1 or math.abs(a.y - b.y) > 1) then
        add("position", a.x .. "," .. a.y, b.x .. "," .. b.y)
    end
    local driven = {}
    for link in pairs(before.links) do
        local from, to = link:match("^(.-) %-> (.+)$")
        if to:sub(1, #name + 1) == name .. "." then driven[to:sub(#name + 2)] = true end
        if (to:sub(1, #name + 1) == name .. "." or from:sub(1, #name + 1) == name .. ".")
            and not after.links[link] then add("lien", link, "perdu") end
    end
    -- Piloté par un lien, l'état dépend de l'instant de la photographie.
    if a.enabled ~= b.enabled and not driven.enabled then add("actif", a.enabled, b.enabled) end
    for port, v in pairs(a.inputs) do
        local w = b.inputs[port]
        if w == nil then add("entrée " .. port, v, "absente")
        elseif port ~= "dt" and not driven[port] and math.abs(v - w) > 1e-3 * math.max(1, math.abs(v)) then add("entrée " .. port, v, w) end
    end
    for port in pairs(a.outputs) do if not b.outputs[port] then add("sortie " .. port, "présente", "absente") end end
    for param, v in pairs(a.params) do if b.params[param] ~= v then add("réglage " .. param, v, b.params[param]) end end
    table.sort(out)
    return out
end

-- ── Déroulement ───────────────────────────────────────────────────────────

local function finish()
    for _, e in ipairs(dbg.frame_errors()) do
        table.insert(T.failures, "exception pendant une image — " .. e)
    end
    for _, what in ipairs(dbg.failed_creations()) do
        table.insert(T.failures, "création ratée — " .. what)
    end
    print(string.format("\n=== Results: %d PASS, %d FAIL, %d connus ===", T.pass, #T.failures, #T.known))
    for _, f in ipairs(T.failures) do print("  - " .. f) end
    if #T.unjudged > 0 then print("  " .. #T.unjudged .. " vitesses non jugées : PC occupé") end
    dbg.each_frame(nil)
    dbg.quit(#T.failures == 0 and T.pass > 0 and 0 or 1)
end

--- Suite en plusieurs parties : une partie qui échoue n'empêche pas les suivantes.
function T.parts(parts)
    local wanted = os.getenv("BBFX_PART")      -- morceaux de titres, séparés par des virgules : ne passer que ces parties-là
    local function chosen(title)
        for piece in (wanted or ""):gmatch("[^,]+") do if title:find(piece, 1, true) then return true end end
        return not wanted
    end
    return function()
        for _, part in ipairs(parts) do
            if chosen(part[1]) then
                print("  · " .. part[1])
                dbg.other_load()
                local ok, err = pcall(part[2])
                if not ok then T.check(part[1] .. " s'exécute jusqu'au bout", false, err) end
            end
        end
    end
end

--- Lance des suites `{ {nom, fonction}, … }` l'une après l'autre.
function T.run(suites)
    dbg.expect_verdict()   -- un arrêt avant la fin compte comme un échec
    dofile("lua/demos/demo_studio.lua")   -- même éclairage que le Studio lancé sans script
    local co = coroutine.create(function()
        T.wait(10)   -- premières images : l'éditeur et la scène s'installent
        for _, suite in ipairs(suites) do
            T.name = suite[1]
            print("\n--- " .. suite[1] .. " ---")
            dbg.other_load()
            local ok, err = pcall(suite[2])
            if not ok then T.check(suite[1] .. " s'exécute jusqu'au bout", false, err) end
        end
    end)
    dbg.each_frame(function()
        local ok, err = coroutine.resume(co)
        if not ok then T.check("moteur de tests", false, err) end
        if coroutine.status(co) == "dead" then finish() end
    end)
end

return T
