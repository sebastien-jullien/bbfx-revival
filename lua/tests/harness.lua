-- harness.lua — petit moteur de tests du Studio
--
-- Chaque suite est une coroutine qui avance entre deux images : elle peut créer, attendre
-- le résultat (`T.wait`), agir par les mêmes chemins que l'interface, puis vérifier.
-- Le Studio se ferme à la fin avec le code 0 (tout est bon) ou 1.

local T = { pass = 0, failures = {}, known = {}, unjudged = {}, name = "" }
local KNOWN = require "tests.known_failures"

-- Le pilote de carte de WSL n'avance son horloge que par pas de 67 ms (2^26 ns) : il ne mesure pas une image.
-- Le temps de la carte y vaut alors zéro, et la mesure est notée.
local COARSE = 2^26 / 1e6
local measured, noted = dbg.perf_report, false
if measured then
    dbg.perf_report = function(...)
        local report = measured(...)
        local steps = report.gpu.median / COARSE
        if steps > 0.99 and math.abs(steps - math.floor(steps + 0.5)) < 1e-4 then
            if not noted then print("  note : l'horloge de cette carte avance par pas de 67 ms, le temps de la carte n'est pas jugé") end
            noted = true
            for key in pairs(report.gpu) do report.gpu[key] = 0 end
        end
        return report
    end
end

-- Une suite peut se jouer en plusieurs passages, donnés par BBFX_SHARE : « 2/4 », la deuxième part sur quatre, pendant que
-- d'autres essais tournent ; « timed », les seules parties qui jugent une vitesse, quand rien d'autre ne tourne. Sans elle, tout.
local SHARE = os.getenv("BBFX_SHARE") or ""
local TIMED = SHARE == "timed"
local rank, shares = SHARE:match("^(%d+)/(%d+)$")
assert(rank or TIMED or SHARE == "", "BBFX_SHARE : « 2/4 » ou « timed »")
local CROWDED = rank ~= nil
rank, shares = tonumber(rank or 1), tonumber(shares or 1)
local met, taken, apart = 0, 0, 0       -- parties et contenus rencontrés, joués ici, laissés au passage « timed »

--- Vrai si ce passage joue le contenu suivant : ils se répartissent l'un après l'autre entre les parts.
function T.mine()
    met = met + 1
    local mine = (met - 1) % shares == rank - 1
    if mine then taken = taken + 1 end
    return mine
end

--- Une vitesse ne se juge pas pendant que d'autres essais tournent.
local function in_the_calm(id)
    return not CROWDED or T.check(id, false, "une vitesse, jugée au milieu d'autres essais : mettre `timed = true` à sa partie")
end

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

--- En Debug, rien n'est optimisé : un calcul pur y prend jusqu'à dix fois plus longtemps. Sa limite se multiplie par ce
--- nombre ; en Release, ce que reçoit l'utilisateur, elle reste exacte.
T.unhurried = dbg.debug_build and 10 or 1

--- Juge une vitesse. Trop lente pendant que d'autres programmes occupent le PC, elle ne dit rien de BBFx :
--- elle est comptée à part, « non jugée ». BBFX_STRICT=1 : jugée quoi qu'il arrive.
function T.timed(id, ok, detail)
    if not in_the_calm(id) then return false end
    local others = dbg.other_load()
    if ok or not T.wsl and others < 0.35 or os.getenv("BBFX_STRICT") == "1" then return T.check(id, ok, detail) end
    local why = tostring(detail) .. (T.wsl and " — carte prêtée par Windows (WSL)" or string.format(" — PC occupé à %.0f %% par d'autres programmes", others * 100))
    table.insert(T.unjudged, id .. " — " .. why)
    print("  NON JUGÉ: " .. id .. " — " .. why)
end

--- Un geste plus court qu'une image ne se voit pas : `pass()` rend sa plus longue image, et recommence, trois
--- fois au plus, tant qu'elle dépasse `most`. Faux si le PC, trop occupé, n'a jamais permis de juger.
function T.sampled(id, most, pass)
    if not in_the_calm(id) then return false end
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

--- Laisse passer ce nombre exact d'images, pour ce qui se compte par image.
function T.frames(count)
    for _ = 1, count do coroutine.yield() end
end

--- Laisse passer `frames` images.
--- À partir de vingt, au moins le temps qu'elles prennent à 60 par seconde : un écran virtuel en montre bien plus.
--- Une partie rejouée a son propre temps, compté en images : elle n'attend rien.
function T.wait(frames)
    frames = frames or 1
    local over = frames >= 20 and not dbg.replaying() and dbg.steady() + frames / 60
    for _ = 1, frames do coroutine.yield() end
    while over and dbg.steady() < over do coroutine.yield() end
end

--- Attend qu'une condition soit vraie. Rend false après `frames` images, et au moins le temps qu'elles prennent à 60 par seconde.
function T.wait_until(condition, frames)
    frames = frames or 300
    local over, seen = dbg.steady and dbg.steady() + frames / 60 or 0, 0
    while seen < frames or over > 0 and dbg.steady() < over do
        if condition() then return true end
        coroutine.yield(); seen = seen + 1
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
    return (((os.getenv("TEMP") or os.getenv("TMP") or os.getenv("TMPDIR") or "."):gsub("[/\\\\]+$", "") .. "/bbfx_test_" .. name):gsub("\\\\", "/"))       -- le chemin seul, sans le compte de gsub
end

-- ── Windows et Linux ──────────────────────────────────────────────────────

T.linux = package.config:sub(1, 1) == "/"
--- Un Linux dans Windows : la carte graphique y est prêtée, ses vitesses ne disent rien d'un vrai PC.
local version = T.linux and io.open("/proc/version", "r")
T.wsl = version and version:read("a"):find("microsoft", 1, true) ~= nil or false
if version then version:close() end
--- Début d'un texte gardé par le coffre du système (Secret.cpp).
T.vault = T.linux and "vault:" or "dpapi:"

--- Vrai si le système sait garder un secret. Sous Linux, il y faut un trousseau ouvert.
function T.keeps_secrets()
    return bbfx.github.encodeToken("essai") ~= ""
end

--- Lance une commande ; ses chemins sont entre guillemets doubles.
function T.shell(command)
    return os.execute(T.linux and command or '"' .. command .. '"')       -- cmd.exe retire les guillemets du dehors
end

--- Dossier créé, avec ceux qui le contiennent.
function T.make_folder(path)
    return T.shell(T.linux and 'mkdir -p "' .. path .. '"' or 'mkdir "' .. path:gsub("/", "\\") .. '" 2>nul')
end

--- Dossier d'essai effacé, avec ce qu'il contient.
function T.remove_folder(path)
    assert(path:find("bbfx_test_", 1, true), "seul un dossier d'essai s'efface : " .. path)
    return T.shell(T.linux and 'rm -rf "' .. path .. '"' or 'rmdir /S /Q "' .. path:gsub("/", "\\") .. '" 2>nul')
end

--- Noms de ce que contient un dossier.
function T.names_in(path)
    local list, names = T.tmp("noms.txt"), {}
    T.shell((T.linux and 'ls -A "' .. path .. '"' or 'dir /b "' .. path:gsub("/", "\\") .. '"') .. ' > "' .. list .. '"')
    for name in io.lines(list) do names[#names + 1] = name:gsub("\r$", "") .. "" end
    os.remove(list)
    return names
end

--- Interdit ou permet d'écrire dans un fichier.
function T.protect(path, on)
    return T.shell(T.linux and (on and "chmod a-w " or "chmod u+w ") .. '"' .. path .. '"'
        or "attrib " .. (on and "+R " or "-R ") .. '"' .. path:gsub("/", "\\") .. '"')
end

--- Lance un second Studio, avec ses propres réglages, et attend sa fin. `more` : d'autres variables à lui donner.
function T.other_studio(folder, script, log, more)
    local given, slash = "", function(path) return T.linux and path or (path:gsub("/", "\\")) end
    local values = { BBFX_USER_DIR = slash(folder) }
    for name, value in pairs(more or {}) do values[name] = value end
    for name, value in pairs(values) do given = given .. (T.linux and name .. '="' .. value .. '" ' or 'set "' .. name .. '=' .. value .. '" && ') end
    return T.shell(given .. (T.linux and './bbfx-studio "' or '.\\bbfx-studio.exe "') .. script .. '" > "' .. slash(log) .. '" 2>&1')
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
    for param, v in pairs(a.params) do if b.params[param] ~= v and not (driven[param] and b.params[param] ~= nil) then add("réglage " .. param, v, b.params[param]) end end
    table.sort(out)
    return out
end

-- ── Déroulement ───────────────────────────────────────────────────────────

local function finish()
    for _, e in ipairs(dbg.frame_errors()) do
        table.insert(T.failures, "exception pendant une image — " .. e)
    end
    -- Un essai n'éclaire jamais la salle de quelqu'un : tout ce que BBFx envoie aux lampes reste sur ce PC.
    local outside = dbg.dmx and dbg.dmx.outside() or ""
    if outside ~= "" then table.insert(T.failures, "un paquet de lumière est parti hors de ce PC, vers " .. outside) end
    -- Deux textures de sortes différentes à la même place : OpenGL refuse de dessiner. Le shader doit dire la place de chacune.
    local log = io.open((os.getenv("BBFX_USER_DIR") or "") .. "/settings/bbfx.log", "r")
    local clash = log and log:read("a"):match("([^\r\n]*\n[^\n]*\n[^\n]*\n[^\n]*active samplers[^\r\n]*)")
    if log then log:close() end
    if clash then table.insert(T.failures, "deux textures à la même place dans un shader — " .. clash:gsub("%s+", " ")) end
    for _, what in ipairs(dbg.failed_creations()) do
        table.insert(T.failures, "création ratée — " .. what)
    end
    -- La recette dit quelle version elle essaie : une Release compilée sans optimisation fausserait toutes les vitesses.
    local wanted = os.getenv("BBFX_CONFIG")
    if wanted and (wanted:lower() == "release") == dbg.debug_build then
        table.insert(T.failures, "le programme lancé n'est pas une version " .. wanted)
    end
    print(string.format("\n=== Results: %d PASS, %d FAIL, %d connus ===", T.pass, #T.failures, #T.known))
    for _, f in ipairs(T.failures) do print("  - " .. f) end
    if #T.unjudged > 0 then print("  " .. #T.unjudged .. " vitesses non jugées : PC occupé") end
    if SHARE ~= "" then print(string.format("=== Share %s: %d of %d ===", SHARE, taken, met + apart)) end      -- la recette compte que rien ne manque
    dbg.each_frame(nil)
    dbg.quit(#T.failures == 0 and T.pass + (TIMED and #T.unjudged or 0) > 0 and 0 or 1)
end

--- Suite en plusieurs parties `{ titre, fonction }` : une partie qui échoue n'empêche pas les suivantes.
--- `timed = true` : elle juge une vitesse et passe quand rien d'autre ne tourne. `shared = true` : elle entre dans chaque
--- part et répartit elle-même ses contenus, par `T.mine()`.
function T.parts(parts)
    local wanted = os.getenv("BBFX_PART")      -- morceaux de titres, séparés par des virgules : ne passer que ces parties-là
    local function chosen(title)
        for piece in (wanted or ""):gmatch("[^,]+") do if title:find(piece, 1, true) then return true end end
        return not wanted
    end
    local function now(part)
        if not chosen(part[1]) then return false end
        if part.timed then
            if CROWDED then apart = apart + 1 else taken = taken + 1 end
            if TIMED then met = met + 1 end
            return not CROWDED
        end
        return not TIMED and (part.shared or T.mine())
    end
    return function()
        for _, part in ipairs(parts) do
            if now(part) then
                print("  · " .. part[1])
                dbg.other_load()
                local from = dbg.steady()
                local ok, err = pcall(part[2])
                if not ok then T.check(part[1] .. " s'exécute jusqu'au bout", false, err) end
                print(string.format("  fin de « %s » : %.1f s", part[1], dbg.steady() - from))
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
