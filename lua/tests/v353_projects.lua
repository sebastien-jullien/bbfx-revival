-- v353_projects.lua — projets : format, ouverture, remise à zéro, alerte (EPIC-245, 246, 248)
--
-- Les fichiers sont modifiés par leur contenu JSON puis ouverts comme le ferait l'utilisateur ;
-- l'état en mémoire est lu dans la même forme (dbg.state_json).

local T = require "tests.harness"

local function open(path)
    dbg.load(path)
    T.wait(6)
end

local function new()
    dbg.new()
    T.wait(6)
end

local function same_file(a, b)
    local function read(p) local f = io.open(p, "rb"); if not f then return nil end; local s = f:read("a"); f:close(); return s end
    local x = read(a)
    return x ~= nil and x == read(b)
end

local function copy(from, to)
    local f = assert(io.open(from, "rb")); local s = f:read("a"); f:close()
    local g = assert(io.open(to, "wb")); g:write(s); g:close()
end

local function read_text(path) local f = assert(io.open(path, "rb")); local s = f:read("a"); f:close(); return s end
local function write_text(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end

local function exists(path) local f = io.open(path, "rb"); if f then f:close() end; return f ~= nil end

--- Scène simple enregistrée dans un fichier d'essai.
local function sample(name)
    new()
    dbg.create("MathNode", "calc")
    dbg.create("SceneObjectNode", "Torus.001")
    T.wait(3)
    local path = T.tmp(name .. ".bbfx-project")
    os.remove(path)
    T.check("préparation de " .. name, dbg.save(path))
    return path
end

-- ── Format ────────────────────────────────────────────────────────────────

local function tempo()
    for _, bpm in ipairs({ 97, 143 }) do
        local path = sample("tempo")
        dbg.set("time", "bpm", bpm)
        dbg.save(path)
        dbg.json_set(path, "/timeline/time_signature", '"7/8"')
        new()
        T.check("PRJ-001 tempo d'office après Nouveau", tonumber(dbg.state_json("/timeline/bpm")) ~= bpm)
        open(path)
        T.near("PRJ-002 tempo " .. bpm .. " rouvert", dbg.get("time", "bpm"), bpm, 0.001)
        dbg.save(path)
        T.equal("PRJ-003 signature rythmique conservée", dbg.json_get(path, "/timeline/time_signature"), '"7/8"')
        os.remove(path)
    end
    -- Projet 3.5.2 : le tempo réglé est celui du nœud de temps, le champ valait toujours 120.
    local path = sample("tempo352")
    dbg.set("time", "bpm", 133)
    dbg.save(path)
    dbg.json_set(path, "/version", '"3.5.2"')
    dbg.json_set(path, "/timeline/bpm", "120.0")
    open(path)
    T.near("PRJ-004 tempo d'un projet 3.5.2", dbg.get("time", "bpm"), 133, 0.001)
    os.remove(path)
end

local function bindings()
    local path = sample("bindings")
    local five = [[{"version":2,"bindings":[
        {"node":"calc","port":"a","source_type":0,"source_id":21,"scale":2.5,"offset":-1.0,"invert":false},
        {"node":"calc","port":"b","source_type":1,"source_id":60,"scale":1.0,"offset":0.25,"invert":true},
        {"node":"Torus.001","port":"position.x","source_type":2,"source_id":3,"scale":10.0,"offset":0.0,"invert":false},
        {"node":"Torus.001","port":"position.y","source_type":3,"source_id":1,"scale":0.5,"offset":4.0,"invert":false},
        {"node":"time","port":"bpm","source_type":4,"source_id":65,"scale":60.0,"offset":90.0,"invert":false}]}]]
    dbg.json_set(path, "/extra/learnBindings", five)
    open(path)
    local wanted = dbg.json_get(path, "/extra/learnBindings/bindings")
    dbg.save(path)
    T.equal("PRJ-010 cinq associations relues et réécrites", dbg.json_get(path, "/extra/learnBindings/bindings"), wanted)
    T.equal("PRJ-011 association sur un nom à point", dbg.state_json("/extra/learnBindings/bindings/2/node"), '"Torus.001"')

    local entry = [[{"version":1,"entries":[{"name":"mon_motif","filename":"mon_motif.png","hash":"ab","size_bytes":12,
        "type":"texture","source_url":"","category":"geometric","license":"CC0","author":"moi"}]}]]
    dbg.json_set(path, "/extra/assetManifest", entry)
    open(path)
    T.equal("PRJ-012 manifeste d'assets relu", bbfx.assets.resolve("mon_motif"), "mon_motif.png")
    dbg.save(path)
    T.equal("PRJ-013 manifeste d'assets réécrit", dbg.json_get(path, "/extra/assetManifest/entries/0/name"), '"mon_motif"')
    new()
    T.equal("PRJ-014 manifeste sans reste après Nouveau", bbfx.assets.resolve("mon_motif"), "")
    os.remove(path)
end

local function dotted_names()
    local path = sample("points")
    dbg.json_set(path, "/chords", [[ [{"name":"A","startBeat":2,"endBeat":4,"hue":0.1,
        "snapshot":[{"node":"Torus.001","port":"position.x","value":7.5}]}] ]])
    dbg.json_set(path, "/performance/faders/0", '{"nodeName":"Torus.001","portName":"position.y","minVal":0,"maxVal":5}')
    dbg.json_set(path, "/automation/lanes", [[ [{"id":"l","nodeName":"Torus.001","portName":"position.z","displayName":"z",
        "hue":0,"muted":false,"collapsed":false,"armed":false,"minVal":0,"maxVal":10,
        "keyframes":[{"beat":0,"value":3,"mode":"Linear"},{"beat":100,"value":3,"mode":"Linear"}]}] ]])
    dbg.json_set(path, "/performance/chordSnapshots", '{"A":[{"node":"Torus.001","port":"scale.x","value":2}]}')
    open(path)
    T.equal("PRJ-020 fader sur Torus.001", dbg.fader_get(0), "Torus.001.position.y")
    bbfx.RootTimeNode.instance():seekToBeat(1.5)
    T.check("PRJ-021 accord joué sur Torus.001",
        T.wait_until(function() return math.abs(dbg.get("Torus.001", "position.x") - 7.5) < 0.01 end, 300))
    T.near("PRJ-022 piste jouée sur Torus.001", dbg.get("Torus.001", "position.z"), 3, 0.01)
    dbg.save(path)
    T.equal("PRJ-023 cliché réécrit nœud et port séparés", dbg.json_get(path, "/performance/chordSnapshots/A/0/node"), '"Torus.001"')
    -- Ancienne forme : nom et port collés.
    dbg.json_set(path, "/chords/0/snapshot", '{"Torus.001.position.x": 4.5}')
    dbg.json_set(path, "/version", '"3.5.2"')
    open(path)
    T.equal("PRJ-024 ancien accord : nœud retrouvé", dbg.state_json("/chords/0/snapshot/0/node"), '"Torus.001"')
    T.equal("PRJ-025 ancien accord : port retrouvé", dbg.state_json("/chords/0/snapshot/0/port"), '"position.x"')
    os.remove(path)
end

local function older_projects()
    local list = {}
    for _, name in ipairs(dbg.list_files("lua/tests/data/v352", ".bbfx-project")) do
        table.insert(list, "lua/tests/data/v352/" .. name .. ".bbfx-project")
    end
    T.check("PRJ-030 projets 3.5.2 de référence présents", #list >= 10, #list)
    local more = os.getenv("BBFX_PROJECTS")   -- projets personnels, copiés avant d'être ouverts
    if more then
        for _, name in ipairs(dbg.list_files(more, ".bbfx-project")) do table.insert(list, more .. "/" .. name .. ".bbfx-project") end
    end
    for _, source in ipairs(list) do
        local name = source:match("([^/\\]+)%.bbfx%-project$")
        local path = T.tmp(name .. ".bbfx-project")
        copy(source, path)
        local version = (dbg.json_get(path, "/version") or '"3.0"'):gsub('"', "")
        local backup = path .. "." .. version .. ".bak"
        os.remove(backup)
        open(path)
        local ids, missing = 0, {}
        local _, present = T.nodes()
        while dbg.json_get(path, "/graph/nodes/" .. ids) do
            local id = dbg.json_get(path, "/graph/nodes/" .. ids .. "/id"):gsub('"', "")
            if id ~= "time" and not id:match("^shell/") and not present[id] then table.insert(missing, id) end
            ids = ids + 1
        end
        T.check("PRJ-031 " .. name .. " : tous les nœuds", ids > 0 and #missing == 0, table.concat(missing, ", "))
        local problems = dbg.load_problems()
        T.check("PRJ-032 " .. name .. " : ouvert sans perte", #problems == 0, problems[1])
        T.graph_is_sound("PRJ-033 " .. name .. " : graphe cohérent")
        T.check("PRJ-034 " .. name .. " : non modifié à l'ouverture", not dbg.project_modified())
        T.check("PRJ-035 " .. name .. " : enregistré", dbg.save(path))
        T.check("PRJ-036 " .. name .. " : original gardé en ." .. version .. ".bak", same_file(source, backup))
        copy(source, T.tmp("temoin"))
        dbg.save(path)
        T.check("PRJ-037 " .. name .. " : la copie n'est pas remplacée", same_file(source, backup))
        os.remove(path); os.remove(backup); os.remove(T.tmp("temoin"))
    end
end

local function unknown_fields()
    local path = sample("inconnus")
    local places = { "", "/graph", "/graph/nodes/0", "/timeline", "/automation", "/performance", "/extra", "/graph/nodes/0/params" }
    for _, place in ipairs(places) do dbg.json_set(path, place .. "/futur", '{"a":[1,2]}') end
    open(path)
    dbg.create("MathNode", "autre")
    T.wait(3)
    dbg.save(path)
    for _, place in ipairs(places) do
        T.equal("PRJ-040 champ inconnu conservé dans « " .. place .. " »", dbg.json_get(path, place .. "/futur"), '{"a":[1,2]}')
    end
    new()
    dbg.save(path)
    T.equal("PRJ-041 un nouveau projet ne reprend pas les champs du précédent", dbg.json_get(path, "/futur"), nil)
    os.remove(path)
end

-- ── Ouverture ─────────────────────────────────────────────────────────────

local function broken_files()
    local good = sample("bon")
    dbg.create("MathNode", "en_plus")
    T.wait(3)
    local before = table.concat((T.nodes()), " ")
    local bad = T.tmp("casse.bbfx-project")
    local f = io.open(good, "rb"); local text = f:read("a"); f:close()
    local cases = {
        ["tronqué"] = text:sub(1, #text // 2),
        ["vide"] = "",
        ["d'un autre format"] = "[1, 2, 3]",
        ["sans graphe"] = '{"version":"3.5.3"}',
        ["à nœud sans type"] = '{"graph":{"nodes":[{"id":"x"}],"links":[]}}',
        ["à accords illisibles"] = '{"graph":{"nodes":[],"links":[]},"chords":{"a":1}}',
        ["à lien incomplet"] = '{"graph":{"nodes":[],"links":[{"from_node":"a"}]}}',
    }
    for name, content in pairs(cases) do
        local g = io.open(bad, "wb"); g:write(content); g:close()
        open(bad)
        T.equal("PRJ-050 fichier " .. name .. " : la scène reste", table.concat((T.nodes()), " "), before)
        T.equal("PRJ-051 fichier " .. name .. " : le projet garde son nom", dbg.project_path(), good)
        T.check("PRJ-052 fichier " .. name .. " : échec affiché", dbg.toast_showing("Cannot open"))
    end
    open(T.tmp("absent.bbfx-project"))
    T.equal("PRJ-053 fichier absent : la scène reste", table.concat((T.nodes()), " "), before)

    T.equal("PRJ-054 dossier absent : enregistrement en échec", dbg.save(T.tmp("dossier_absent") .. "/x.bbfx-project"), false)
    T.check("PRJ-055 dossier absent : échec affiché", dbg.toast_showing("Not saved"))
    os.execute('attrib +R "' .. good:gsub("/", "\\") .. '"')
    local kept = T.tmp("temoin"); copy(good, kept)
    T.equal("PRJ-056 fichier protégé : enregistrement en échec", dbg.save(good), false)
    T.check("PRJ-057 fichier protégé : contenu intact", same_file(good, kept))
    T.check("PRJ-058 fichier protégé : projet encore à enregistrer", dbg.project_modified())
    os.execute('attrib -R "' .. good:gsub("/", "\\") .. '"')
    os.remove(good); os.remove(bad); os.remove(kept)
end

local function load_report()
    local path = sample("absents")
    dbg.json_set(path, "/graph/nodes/0/type", '"TypeDUnPluginAbsent"')
    local calc = dbg.json_get(path, "/graph/nodes/0/id")
    open(path)
    local text = table.concat(dbg.load_problems(), "\n")
    T.check("PRJ-060 type inconnu signalé", text:find("TypeDUnPluginAbsent", 1, true) ~= nil, text)
    T.check("PRJ-061 rapport affiché", dbg.toast_showing("could not be restored"))
    dbg.save(path)
    T.equal("PRJ-062 le nœud garde son type au réenregistrement", dbg.json_get(path, "/graph/nodes/0/type"), '"TypeDUnPluginAbsent"')
    T.equal("PRJ-063 et son nom", dbg.json_get(path, "/graph/nodes/0/id"), calc)

    new()
    dbg.create_with_param("TheoraClipNode", "film", "filename", "resources/video/bombe.ogg")
    dbg.create("SceneObjectNode", "objet")
    dbg.create("TextureNode", "image")
    T.wait(4)
    dbg.save(path)
    for i = 0, 3 do
        local id = dbg.json_get(path, "/graph/nodes/" .. i .. "/id")
        if id == '"film"' then dbg.json_set(path, "/graph/nodes/" .. i .. "/params/filename", '"absent.ogg"') end
        if id == '"objet"' then dbg.json_set(path, "/graph/nodes/" .. i .. "/params/mesh_file", '"absent.mesh"') end
        if id == '"image"' then dbg.json_set(path, "/graph/nodes/" .. i .. "/params/texture", '"absente.png"') end
    end
    dbg.json_set(path, "/graph/links", '[{"from_node":"objet","from_port":"entity","to_node":"image","to_port":"entity"}]')
    open(path)
    text = table.concat(dbg.load_problems(), "\n")
    for _, file in ipairs({ "absent.ogg", "absent.mesh", "absente.png" }) do
        T.check("PRJ-064 fichier manquant signalé : " .. file, text:find(file, 1, true) ~= nil, text)
    end
    os.remove(path)
end

--- Projet qui remplit tout ce qu'une remise à zéro doit vider.
local function full_project()
    local path = sample("plein")
    dbg.json_set(path, "/chords", '[{"name":"Reste","startBeat":0,"endBeat":3,"hue":0.4}]')
    dbg.json_set(path, "/timeline", '{"bpm":171,"time_signature":"5/4"}')
    dbg.json_set(path, "/automation", [[{"lanes":[{"id":"l","nodeName":"calc","portName":"a","displayName":"a","minVal":0,"maxVal":1,
        "keyframes":[{"beat":0,"value":1}]}],"cueMarkers":[{"beat":4,"name":"R"}],"triggerEvents":[{"beat":400,"action":"enable:calc"}],
        "loopRegion":{"active":true,"startBeat":0,"endBeat":64}}]])
    dbg.json_set(path, "/performance", [=[{"triggerPages":[[{"label":"R1","action":"enable:calc","momentary":true,"hue":0.2}],
        [{"label":"R2","action":"enable:calc","momentary":false,"hue":0.3}]],"compositorStack":[],
        "faders":[{"nodeName":"calc","portName":"a","minVal":0,"maxVal":9}],"chordSnapshots":{"Reste":[{"node":"calc","port":"a","value":1}]},
        "chordZoneSnapshots":{}}]=])
    dbg.json_set(path, "/midi_mappings", [=[[{"deviceId":-1,"channel":0,"midiType":"cc","number":7,"targetType":"fader","targetIndex":0,"min":0,"max":1}]]=])
    dbg.json_set(path, "/extra/learnBindings", '{"version":2,"bindings":[{"node":"calc","port":"a","source_type":0,"source_id":9,"scale":1,"offset":0,"invert":false}]}')
    dbg.json_set(path, "/extra/effectRack", '{"keyBindings":{"calc":104},"gamepadBindings":{"calc":"button_a"}}')
    dbg.json_set(path, "/extra/nodeEditor", '{"groups":[{"name":"G","hue":0.5,"nodes":["calc"]}],"comments":{"calc":"note"},"collapsed":["calc"]}')
    dbg.json_set(path, "/extra/surfaceMap/zones", "[]")
    return path
end

local function leftovers()
    new()
    local fresh = dbg.state_json("")
    local path = full_project()
    local function dirty()
        open(path)
        dbg.zone_add("reste", 0, 0, 1, 1)
        dbg.ui_enable("calc", false)
        dbg.ui_enable("calc", true)
        dbg.select("calc")
        bbfx.RootTimeNode.instance():seekToBeat(20)
        T.wait(2)
    end
    dirty()
    T.check("PRJ-070 le projet de contrôle remplit l'état", dbg.state_json("") ~= fresh)
    local asked = os.clock()
    new()
    local beat = dbg.get("time", "beat")
    local most = (os.clock() - asked) * 2 + 0.05   -- 120 battements par minute, depuis la demande
    T.equal("PRJ-071 Nouveau : rien ne reste", dbg.state_json(""), fresh)
    T.equal("PRJ-072 Nouveau : historique d'annulation vide", dbg.undo_depth() + dbg.redo_depth(), 0)
    T.equal("PRJ-073 Nouveau : plus de nœuds", #T.nodes(), 0)
    T.equal("PRJ-074 Nouveau : plus de sélection", dbg.selected(), "")
    T.check("PRJ-075 Nouveau : la lecture repart du début", beat >= 0 and beat <= most, string.format("battement %.2f, au plus %.2f", beat, most))

    -- Mêmes scènes, ouvertes depuis une scène vide puis depuis une scène pleine.
    local other = sample("autre")
    for kind, act in pairs({
        ["Ouvrir"] = function() open(other) end,
        ["Démo"] = function() dbg.open_demo("demo_mesh_morph"); T.wait(12) end,
        ["Modèle"] = function() dbg.open_template("ambient"); T.wait(12) end,
    }) do
        local function state() return (dbg.state_json(""):gsub('"value":[-%d.e+]+', "")) end
        new(); act()
        local clean, nodes = state(), table.concat((T.nodes()), " ")
        dirty(); act()
        T.equal("PRJ-076 " .. kind .. " : aucun reste", state(), clean)
        T.equal("PRJ-077 " .. kind .. " : mêmes nœuds", table.concat((T.nodes()), " "), nodes)
        T.equal("PRJ-078 " .. kind .. " : historique d'annulation vide", dbg.undo_depth(), 0)
    end
    os.remove(path); os.remove(other)
end

-- ── Projet modifié ────────────────────────────────────────────────────────

local function star() T.wait(2); return dbg.window_title():sub(-1) == "*" end

local function modified_flag()
    local path = sample("indicateur")
    T.wait(6)
    T.check("PRJ-080 enregistré : non modifié", not dbg.project_modified())
    T.check("PRJ-081 pas d'astérisque", not star())
    T.check("PRJ-082 le titre porte le nom du projet", dbg.window_title():find("indicateur", 1, true) ~= nil, dbg.window_title())
    dbg.ui_enable("calc", false)
    T.check("PRJ-083 une commande modifie", dbg.project_modified() and star())
    dbg.press("Z", "ctrl"); T.wait(3)
    T.check("PRJ-084 annuler jusqu'à l'état enregistré", not dbg.project_modified() and not star())
    dbg.press("Y", "ctrl"); T.wait(3)
    T.check("PRJ-085 rétablir modifie de nouveau", dbg.project_modified() and star())
    dbg.press("S", "ctrl"); T.wait(3)
    T.check("PRJ-086 Ctrl+S enregistre et efface l'astérisque", not dbg.project_modified() and not star())
    dbg.press("Z", "ctrl"); T.wait(3)
    T.check("PRJ-087 annuler après l'enregistrement modifie", dbg.project_modified())
    dbg.save(path)
    -- 120 commandes : la pile d'annulation déborde, l'état enregistré n'est plus atteignable.
    for i = 1, 120 do dbg.ui_enable("calc", i % 2 == 0) end
    for _ = 1, 120 do dbg.press("Z", "ctrl") end
    T.wait(3)
    T.check("PRJ-088 pile débordée : toujours modifié", dbg.project_modified())
    dbg.save(path)
    local edits = {
        ["tempo"] = function() dbg.press("=") end,
        ["fader"] = function() dbg.fader_assign(2, "calc", "a") end,
        ["zone"] = function() dbg.zone_add("z", 0, 0, 1, 1) end,
        ["preset"] = function() dbg.load_preset("cube_transform"); T.wait(6) end,
        ["réglage par la console"] = function() dbg.set("calc", "a", 3) end,
    }
    for name, edit in pairs(edits) do
        dbg.save(path)
        T.check("PRJ-089 avant « " .. name .. " » : non modifié", not dbg.project_modified())
        edit(); T.wait(3)
        T.check("PRJ-090 « " .. name .. " » modifie le projet", dbg.project_modified())
    end
    dbg.save(path)
    T.wait(60)   -- la lecture tourne, la scène bouge
    dbg.performance_mode(true); T.wait(5); dbg.performance_mode(false); T.wait(5)
    T.check("PRJ-091 jouer et passer en mode Performance ne modifie pas", not dbg.project_modified())
    os.remove(path)
end

local function leave_alert()
    local other = sample("ouvert")
    local own = T.tmp("quitte.bbfx-project")
    local gestures = {
        { "Nouveau", function() dbg.request("new") end, function() return dbg.project_path() == "" and #T.nodes() == 0 end },
        { "Ctrl+N", function() dbg.press("N", "ctrl") end, function() return dbg.project_path() == "" and #T.nodes() == 0 end },
        { "Ouvrir", function() dbg.request("open", other) end, function() return dbg.project_path() == other end },
        { "Ctrl+O", function() dbg.choose_file(other); dbg.press("O", "ctrl") end, function() return dbg.project_path() == other end },
        { "Glisser-déposer", function() dbg.drop_file(other) end, function() return dbg.project_path() == other end },
        { "Démo", function() dbg.request("demo", "demo_mesh_morph") end, function() return T.exists("knot") end },
        { "Modèle", function() dbg.request("template", "ambient") end, function() return dbg.window_title():find("ambient", 1, true) ~= nil end },
        { "Quitter", function() dbg.request("exit") end, function() return not dbg.is_running() end },
        { "Croix", function() dbg.close_window() end, function() return not dbg.is_running() end },
        { "Ctrl+Q", function() dbg.press("Q", "ctrl") end, function() return not dbg.is_running() end },
    }
    for _, g in ipairs(gestures) do
        local name, act, done = g[1], g[2], g[3]
        local function work()
            os.remove(own)
            new()
            dbg.create("MathNode", "travail")
            T.wait(3)
            dbg.save(own)
            dbg.ui_enable("travail", false)
            T.wait(2)
        end
        work(); act()
        T.check("PRJ-100 " .. name .. " : question posée", T.wait_until(dbg.asking_to_leave, 10))
        dbg.answer_leave("cancel"); T.wait(8)
        T.check("PRJ-101 " .. name .. ", Annuler : rien ne change",
            T.exists("travail") and dbg.project_path() == own and dbg.project_modified() and dbg.is_running() and not dbg.asking_to_leave())

        act(); T.wait_until(dbg.asking_to_leave, 10)
        dbg.press("Escape"); T.wait(8)
        T.check("PRJ-102 " .. name .. ", Échap vaut Annuler", T.exists("travail") and dbg.is_running() and not dbg.asking_to_leave())

        act(); T.wait_until(dbg.asking_to_leave, 10)
        dbg.answer_leave("save")
        local ok = T.wait_until(done, 20)
        dbg.keep_running()
        T.wait(8)
        T.check("PRJ-103 " .. name .. ", Enregistrer : le geste suit", ok)
        T.equal("PRJ-104 " .. name .. ", Enregistrer : le fichier a la modification", dbg.json_get(own, "/graph/nodes/1/ports/enabled") or dbg.json_get(own, "/graph/nodes/0/ports/enabled"), "0.0")

        work(); act(); T.wait_until(dbg.asking_to_leave, 10)
        dbg.answer_leave("discard")
        ok = T.wait_until(done, 20)
        dbg.keep_running()
        T.wait(8)
        T.check("PRJ-105 " .. name .. ", Ne pas enregistrer : le geste suit", ok)
        T.check("PRJ-106 " .. name .. ", Ne pas enregistrer : fichier inchangé", (dbg.json_get(own, "/graph/nodes/1/ports/enabled") or "1.0") == "1.0")

        work(); dbg.save(own); act()
        ok = T.wait_until(done, 20)
        T.check("PRJ-107 " .. name .. ", projet non modifié : aucune question", ok and not dbg.asking_to_leave())
        dbg.keep_running()
        T.wait(8)
    end

    -- Enregistrer un projet sans nom, puis renoncer dans la boîte de fichiers : on reste.
    new()
    dbg.create("MathNode", "travail")
    T.wait(3)
    dbg.request("new"); T.wait_until(dbg.asking_to_leave, 10)
    dbg.choose_file(""); dbg.answer_leave("save"); T.wait(8)
    T.check("PRJ-108 nom refusé : la scène reste", T.exists("travail"))

    local dialogs = dbg.file_dialogs()
    os.remove(own)
    dbg.choose_file(own)
    dbg.press("S", "ctrl"); T.wait(4)
    T.equal("PRJ-109 Ctrl+S sans nom ouvre « Enregistrer sous »", dbg.file_dialogs(), dialogs + 1)
    T.check("PRJ-110 et enregistre sous le nom choisi", exists(own) and dbg.project_path() == own)
    dbg.press("S", "ctrl"); T.wait(4)
    T.equal("PRJ-111 le Ctrl+S suivant ne redemande rien", dbg.file_dialogs(), dialogs + 1)
    os.remove(own); os.remove(other)
end

local function escape_key()
    new()
    dbg.create("SceneObjectNode", "objet")
    T.wait(3)
    dbg.select("objet"); T.wait(3)
    T.equal("PRJ-120 nœud sélectionné", dbg.selected(), "objet")
    dbg.performance_mode(true); T.wait(3)
    dbg.press("Escape"); T.wait(3)
    T.check("PRJ-121 Échap quitte le mode Performance", not dbg.performance_mode())
    T.equal("PRJ-122 sans désélectionner", dbg.selected(), "objet")
    for name, open_popup in pairs({
        ["À propos"] = function() dbg.press("F1") end,
        ["Réglages"] = function() dbg.press(",", "ctrl") end,
        ["Palette de commandes"] = function() dbg.press("P", "ctrl shift") end,
        ["Export"] = function() dbg.press("E", "ctrl") end,
    }) do
        open_popup(); T.wait(4)
        T.check("PRJ-123 " .. name .. " ouverte", dbg.popup_open())
        dbg.press("Escape"); T.wait(4)
        T.check("PRJ-124 " .. name .. " fermée par Échap", not dbg.popup_open())
        T.equal("PRJ-125 " .. name .. " : la sélection reste", dbg.selected(), "objet")
    end
    dbg.press("Escape"); T.wait(3)
    T.equal("PRJ-126 Échap désélectionne", dbg.selected(), "")
    for _ = 1, 10 do dbg.press("Escape"); T.wait(1) end
    T.check("PRJ-127 dix appuis de plus : le Studio reste ouvert", dbg.is_running() and not dbg.asking_to_leave())
end

--- À plusieurs BBFx : rien ne s'ouvre sans qu'on le demande, et le projet garde ce qu'il partage.
local function network()
    bbfx.osc.listen(9131)
    T.check("PRJ-129 un port écouté est bien vu occupé", not dbg.udp_port_free(9131))
    bbfx.osc.listen(0)
    for _, port in ipairs({ 33196, 33197, 33198 }) do T.check("PRJ-130 port " .. port .. " fermé", dbg.udp_port_free(port)) end
    local path = sample("network")
    local text = read_text(path)
    -- Le deuxième fader est partagé ; à côté, les réglages d'une version d'avant.
    local shared, count = text:gsub('"sharedFaders":%s*%[%s*%]', '"sharedFaders":[2],"role":"slave","knownPeers":[{"hostname":"régie","ip":"192.168.1.20"}]')
    T.equal("PRJ-131 le projet a ses réglages réseau", count, 1)
    write_text(path, shared)
    local errors = #dbg.frame_errors()
    open(path)
    local again = T.tmp("network2.bbfx-project")
    dbg.save(again)
    local saved = read_text(again)
    T.check("PRJ-132 le fader partagé est conservé", saved:find('"sharedFaders":%s*%[%s*2%s*%]') ~= nil)
    T.check("PRJ-133 un projet d'avant s'ouvre quand même", T.exists("calc") and #dbg.frame_errors() == errors)
    for _, port in ipairs({ 33196, 33197, 33198 }) do T.check("PRJ-134 ouvrir ce projet n'ouvre pas " .. port, dbg.udp_port_free(port)) end
    new()
end

return function()
    tempo()
    network()
    bindings()
    dotted_names()
    older_projects()
    unknown_fields()
    broken_files()
    load_report()
    leftovers()
    modified_flag()
    leave_alert()
    escape_key()
    new()
end
