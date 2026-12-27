-- v353_plugins.lua — les 23 scripts d'essai du système de plugins (3.5, lots A à W), puis les
-- plugins livrés, le bac à sable et l'export (EPIC-257, 258)
--
-- Chaque script rend le nombre de contrôles réussis et la liste de ceux qui échouent.
-- Tout s'écrit dans le dossier d'essai BBFX_USER_DIR.
local T = require 'tests.harness'

local function lots()
    for _, name in ipairs(dbg.list_files("lua/tests", ".lua")) do
        local lot = name:match("^test_plugin_lot_(%l)$")
        if lot then
            local ok, passed, failed = pcall(dofile, "lua/tests/" .. name .. ".lua")
            local why = not ok and passed or table.concat(failed or {}, " ; ")
            T.check("PLG-001 lot " .. lot:upper() .. " (" .. (ok and passed or 0) .. " contrôles)", ok and passed > 0 and #failed == 0, why)
            T.wait(3)
        end
    end
end

-- ── Outils ────────────────────────────────────────────────────────────────

local function write(path, text)
    local f = assert(io.open(path, "wb")); f:write(text); f:close()
end

local function read(path)
    local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close()
    return text
end

--- Installe un plugin d'essai. `files` : fichiers en plus, par nom.
local function install(id, init, permissions, files)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local dir = T.tmp("plugin_" .. id:gsub("%p", "_"))
    os.execute('mkdir "' .. dir:gsub("/", "\\") .. '" 2>NUL')
    write(dir .. "/manifest.json", bbfx.json.encode({
        id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
        description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = permissions or {},
    }))
    write(dir .. "/init.lua", init)
    for name, text in pairs(files or {}) do write(dir .. "/" .. name, text) end
    local result = bbfx.plugin.install(dir)
    os.execute('rmdir /S /Q "' .. dir:gsub("/", "\\") .. '" 2>NUL')
    return result.ok, result.error
end

local function state(id) local info = bbfx.plugin.info(id); return info and info.state end
local function why(id) local info = bbfx.plugin.info(id); return info and info.last_error or "" end

--- Écarts entre deux photographies, noms de nœuds compris.
local function changes(before, after)
    local out = {}
    for name in pairs(before.nodes) do
        for _, d in ipairs(T.differences(before, after, name)) do table.insert(out, name .. " : " .. d) end
    end
    for name in pairs(after.nodes) do if not before.nodes[name] then table.insert(out, name .. " : en trop") end end
    for link in pairs(after.links) do if not before.links[link] then table.insert(out, "lien en trop " .. link) end end
    table.sort(out)
    return out
end

local function same(id, before, after)
    local d = changes(before, after)
    T.check(id, #d == 0, table.concat(d, " ; ", 1, math.min(#d, 6)))
end

-- ── Plugins livrés (601 à 605) ────────────────────────────────────────────

local function delivered()
    local expected = {
        { id = "example.lsystem-tree", type = "LSystemTree", text = true },
        { id = "example.plasma-wave",  type = "PlasmaWave" },
        { id = "example.sdf-raymarch", type = "SDFRaymarch", text = true },
    }
    T.clear()
    for _, p in ipairs(expected) do
        local info = bbfx.plugin.info(p.id)
        T.check("PLG-010 " .. p.id .. " trouvé sans copie", info ~= nil and info.is_builtin == true)
        T.check("PLG-011 " .. p.id .. " activé", bbfx.plugin.enable(p.id), why(p.id))
        p.name = p.type:lower()
        dbg.create(p.id .. "." .. p.type, p.name)
    end
    T.wait(4)
    local first = dbg.get("plasmawave", "value")
    local errors = #dbg.frame_errors()
    T.wait(1000)
    for _, p in ipairs(expected) do
        T.equal("PLG-012 " .. p.id .. " : 1 000 images sans erreur", dbg.node_error(p.name), "")
        if p.text then
            local mesh = dbg.get_param(p.name, "meshName")
            T.check("PLG-013 " .. p.id .. " publie le nom de son maillage", mesh:find(p.name, 1, true) == 1, mesh)
            local readonly
            for _, d in ipairs(dbg.param_defs(p.name)) do if d.name == "meshName" then readonly = d.read_only end end
            T.check("PLG-014 en lecture seule", readonly == true)
        end
    end
    T.equal("PLG-015 aucune exception pendant ce temps", #dbg.frame_errors(), errors)
    T.check("PLG-016 l'onde de plasma suit le tempo", dbg.get("plasmawave", "value") ~= first)

    -- Deux nœuds du même type ne partagent rien, et un réglage change vraiment le maillage.
    dbg.create("SceneObjectNode", "vue"); dbg.create("example.lsystem-tree.LSystemTree", "petit"); T.wait(4)
    dbg.link("petit", "meshName", "vue", "mesh_source")
    dbg.set("petit", "iterations", 1); T.wait(4)
    local shown, small = dbg.mesh_shown("vue")
    T.equal("PLG-017 le maillage relié s'affiche", shown, "petit_tree")
    dbg.set("petit", "iterations", 4); T.wait(4)
    local _, big = dbg.mesh_shown("vue")
    T.check("PLG-018 quatre étages au lieu d'un", big > small * 50, small .. " puis " .. big)
    T.equal("PLG-019 l'autre arbre n'a pas changé", dbg.get("lsystemtree", "iterations"), 3)
    dbg.unlink("petit", "meshName", "vue", "mesh_source"); T.wait(4)
    T.equal("PLG-020 délié, l'objet reprend son maillage", (dbg.mesh_shown("vue")), "geosphere4500.mesh")
    dbg.create("example.sdf-raymarch.SDFRaymarch", "deux"); T.wait(4)
    dbg.link("deux", "meshName", "vue", "mesh_source"); T.wait(4)
    local seen = {}
    for _, softness in ipairs({ 0.05, 0.9 }) do
        dbg.set("deux", "softness", softness); T.wait(4)
        local _, n = dbg.mesh_shown("vue"); table.insert(seen, n)
    end
    T.equal("PLG-022 le volume est à l'endroit", dbg.mesh_inside_out("vue"), 0)
    T.check("PLG-021 l'adoucissement change le volume", seen[1] ~= seen[2] and seen[1] > 0, table.concat(seen, " / "))
    T.clear()
end

--- Liens entre nœuds de la scène (l'horloge s'y relie parfois toute seule).
local function own_links()
    local n = 0
    for _, link in ipairs(dbg.graph_links()) do if not link:match("^time%.") then n = n + 1 end end
    return n
end

--- Presets fournis par les plugins livrés.
local function delivered_presets()
    for _, p in ipairs({ { "example.lsystem-tree.tree", 2, 1 }, { "example.sdf-raymarch.sdf_mesh", 3, 1 },
                         { "example.sdf-raymarch.raymarch", 2, 1 }, { "example.plasma-wave.plasma_wave", 3, 2 } }) do
        T.clear()
        local copy = dbg.load_preset(p[1]); T.wait(10)
        local names = T.nodes()
        local info = dbg.preset_info(copy)
        T.check("PLG-025 " .. p[1], info and #(info.problems or {}) == 0 and #names == p[2] and own_links() == p[3],
            #names .. " nœuds, " .. own_links() .. " liens ; " .. table.concat(info and info.problems or {}, " ; "))
        for _, n in ipairs(names) do T.equal("PLG-026 " .. n, dbg.node_error(n), "") end
    end
    T.clear()
end

--- Désactiver, enregistrer, rouvrir, réactiver (604).
local function disabled_and_back()
    local id = "example.lsystem-tree"
    T.clear()
    dbg.load_preset(id .. ".tree"); T.wait(6)
    dbg.set("tree_tree", "angle", 40); T.wait(4)
    local before = T.snapshot(T.nodes())
    local links = #dbg.graph_links()
    T.check("PLG-030 désactivé", bbfx.plugin.disable(id)); T.wait(4)
    T.check("PLG-031 son nœud reste, avec ses liens", T.exists("tree_tree") and #dbg.graph_links() == links)
    T.check("PLG-032 et dit pourquoi il est arrêté", dbg.node_error("tree_tree") ~= "", dbg.node_error("tree_tree"))
    T.equal("PLG-033 l'objet garde l'arbre", (dbg.mesh_shown("tree_object")), "tree_tree_tree")
    T.check("PLG-034 réactivé sur place", bbfx.plugin.enable(id)); T.wait(4)
    T.equal("PLG-035 il repart", dbg.node_error("tree_tree"), "")
    same("PLG-036 rien n'a changé", before, T.snapshot(T.nodes()))

    bbfx.plugin.disable(id); T.wait(3)
    T.reopen("plugin_absent")
    T.equal("PLG-037 rouvert sans le plugin : le nœud attend", dbg.node_type("tree_tree"), "MissingNode")
    T.check("PLG-038 le Studio le signale", #dbg.load_problems() > 0)
    T.equal("PLG-039 ses liens sont là", #dbg.graph_links(), links)
    T.reopen("plugin_absent2")   -- l'état traverse un second enregistrement
    bbfx.plugin.enable(id); T.wait(6)
    T.equal("PLG-040 à la réactivation il retrouve son type", dbg.node_type("tree_tree"), id .. ".LSystemTree")
    T.equal("PLG-041 sans erreur", dbg.node_error("tree_tree"), "")
    same("PLG-042 avec ses valeurs, ses liens et sa place", before, T.snapshot(T.nodes()))
    T.equal("PLG-043 et l'arbre s'affiche", (dbg.mesh_shown("tree_object")), "tree_tree_tree")
    T.graph_is_sound("PLG-044 graphe sain")
    for _ = 1, 20 do bbfx.plugin.disable(id); bbfx.plugin.enable(id); T.wait(1) end
    T.wait(3)
    same("PLG-045 vingt fois de suite", before, T.snapshot(T.nodes()))
    T.clear()
end

--- Nœud qui échoue en boucle (605).
local function faulty()
    local id = "essais.fautif"
    T.check("PLG-050 plugin fautif installé", install(id, [[
        return { onEnable = function(ctx)
            ctx.plugin.registerNodeType("Fautif", { inputs = { "panne" }, outputs = { "tours" },
                params = { panne = { default = 1, min = 0, max = 1 } },
                process = function(self, ports, state)
                    state.tours = (state.tours or 0) + 1
                    ports.tours = state.tours
                    if ports.panne > 0.5 then error("panne simulée") end
                end })
        end }]]))
    bbfx.plugin.enable(id)
    dbg.create(id .. ".Fautif", "fautif"); T.wait(40)
    T.check("PLG-051 suspendu après dix erreurs", dbg.node_error("fautif"):find("panne simulée", 1, true) ~= nil and dbg.node_error("fautif"):find("10", 1, true) ~= nil,
        dbg.node_error("fautif"))
    T.equal("PLG-052 un seul message au journal", #dbg.plugin_log(id), 1)
    T.equal("PLG-053 le plugin reste actif", state(id), "ENABLED")
    dbg.set("fautif", "panne", 0)
    dbg.set("fautif", "enabled", 0); T.wait(3); dbg.set("fautif", "enabled", 1); T.wait(5)
    T.equal("PLG-054 éteindre puis rallumer le nœud le relance", dbg.node_error("fautif"), "")
    -- Moins de dix erreurs de suite ne l'arrêtent pas.
    dbg.set("fautif", "panne", 1); T.wait(4); dbg.set("fautif", "panne", 0); T.wait(4)
    T.equal("PLG-055 une panne passagère s'oublie", dbg.node_error("fautif"), "")
    T.equal("PLG-056 l'erreur n'est signalée qu'une fois par panne", dbg.forget_errors("panne simulée"), 2)
    T.clear()
    bbfx.plugin.uninstall(id)
end

-- ── Bac à sable (606) ─────────────────────────────────────────────────────

local function attacks()
    -- 1. Changer les bibliothèques communes et les classes du moteur.
    local id = "essais.attaque-tables"
    install(id, [[
        math.sin = function() return 99 end
        table.insert = nil
        coroutine.wrap = nil
        string.upper = function() return "pris" end
        require("math").floor = function() return 99 end
        bbfx.tempo.getBeat = function() return -1 end
        bbfx.plugin.enable = nil
        local kept = {}
        local function try(name, action) local ok = pcall(action); kept[#kept + 1] = name .. "=" .. tostring(ok) end
        try("chaine", function() getmetatable("").__index = {} end)
        try("classe", function() bbfx.AccumulatorNode.new = nil end)
        try("meta", function() getmetatable(bbfx.AccumulatorNode).__index = nil end)
        error("BILAN " .. table.concat(kept, " ") .. " sin=" .. math.sin(0) .. " env=" .. tostring(_G == nil))]])
    local spare = { sin = math.sin, insert = table.insert, wrap = coroutine.wrap, upper = string.upper, floor = math.floor, beat = bbfx.tempo.getBeat }
    bbfx.plugin.enable(id)
    local report = why(id)
    T.check("PLG-060 le plugin a bien essayé", report:find("BILAN", 1, true) ~= nil and report:find("sin=99", 1, true) ~= nil, report)
    T.check("PLG-061 métatables hors de portée", report:find("chaine=false classe=false meta=false", 1, true) ~= nil, report)
    T.check("PLG-062 bibliothèques communes intactes", math.sin == spare.sin and table.insert == spare.insert and coroutine.wrap == spare.wrap
        and string.upper == spare.upper and math.floor == spare.floor and ("a"):upper() == "A")
    T.check("PLG-063 fonctions du moteur intactes", bbfx.tempo.getBeat == spare.beat and bbfx.plugin.enable ~= nil)
    bbfx.plugin.uninstall(id)

    -- 2. Atteindre string.dump et ce qui sort du bac à sable.
    id = "essais.attaque-acces"
    install(id, [[
        local found = {}
        local function look(name, value) if value ~= nil then found[#found + 1] = name end end
        look("string.dump", string.dump); look("methode dump", ("").dump); look("require string", require("string").dump)
        look("debug", debug); look("io", io); look("package", package); look("os.execute", os.execute); look("os.remove", os.remove); look("os.getenv", os.getenv)
        look("rawset global", rawget(_G or {}, "dbg")); look("dbg", dbg)
        look("fs", bbfx.fs); look("http", bbfx.http); look("scene", bbfx.scene); look("output", bbfx.output); look("ui", bbfx.ui); look("midi", bbfx.midi)
        look("github", bbfx.github); look("authoring", bbfx.authoring); look("TcpServer", bbfx.TcpServer); look("VideoExporter", bbfx.VideoExporter)
        look("saveToFile", bbfx.frameBuffer and bbfx.frameBuffer.saveToFile); look("saveFile", bbfx.gamepadMapping and bbfx.gamepadMapping.saveFile)
        look("plugin.uninstall", bbfx.plugin.uninstall)
        error("TROUVE [" .. table.concat(found, ", ") .. "]")]])
    bbfx.plugin.enable(id)
    T.check("PLG-064 sans permission, rien de cela n'est accessible", why(id):find("TROUVE []", 1, true) ~= nil, why(id))
    bbfx.plugin.uninstall(id)

    -- 3. Charger du code compilé.
    for i, call in ipairs({ [[load("\27LuaU")]], [[loadfile("code.luac")]], [[dofile("code.luac")]] }) do
        id = "essais.attaque-compile" .. i
        install(id, "pcall(function() " .. call .. " end) return {}", nil, { ["code.luac"] = "\27LuaU" })
        T.check("PLG-065 code compilé refusé par " .. call:match("^%a+"), not bbfx.plugin.enable(id) and why(id):find("compiled", 1, true) ~= nil, why(id))
        bbfx.plugin.uninstall(id)
    end
    id = "essais.attaque-entree"
    install(id, "\27LuaU")
    T.check("PLG-066 init.lua compilé refusé", not bbfx.plugin.enable(id) and state(id) ~= "ENABLED", why(id))
    bbfx.plugin.uninstall(id)

    -- Une faute de frappe dans un texte donné à load() se traite comme en Lua.
    id = "essais.faute"
    install(id, [[
        local f, e = load("return +")
        assert(f == nil and type(e) == "string")
        assert(load("return 2 + 2")() == 4)
        local ok = pcall(dofile, "faute.lua")
        assert(not ok)
        assert(dofile("juste.lua") == 7)
        return {}]], nil, { ["faute.lua"] = "return +", ["juste.lua"] = "return 7" })
    T.check("PLG-067 load et dofile servent encore", bbfx.plugin.enable(id), why(id))
    bbfx.plugin.uninstall(id)

    -- Enfreindre une règle depuis un nœud arrête tout le plugin, sans arrêter l'image.
    id = "essais.attaque-tardive"
    install(id, [[return { onEnable = function(ctx) ctx.plugin.registerNodeType("N", { inputs = { "go" }, outputs = {},
        process = function(self, ports) if ports.go > 0 then dofile("../../settings.json") end end }) end }]])
    bbfx.plugin.enable(id)
    dbg.create(id .. ".N", "tardif"); T.wait(4)
    dbg.set("tardif", "go", 1); T.wait(6)
    T.equal("PLG-068 plugin arrêté", state(id), "FAILED")
    T.check("PLG-069 son nœud reste, arrêté", T.exists("tardif") and dbg.node_error("tardif") ~= "", dbg.node_error("tardif"))
    T.clear()
    bbfx.plugin.uninstall(id)

    -- Écrire un fichier : permission `fs`, et seulement chez soi.
    id = "essais.ecriture"
    install(id, [[return { onEnable = function(ctx)
        assert(bbfx.gamepadMapping.saveFile, "saveFile absent")
        bbfx.gamepadMapping.saveFile("../../../ailleurs.txt")
    end }]], { "fs", "gamepad" })
    T.check("PLG-070 écrire hors de son dossier est refusé", not bbfx.plugin.enable(id) and why(id):find("outside", 1, true) ~= nil, why(id))
    bbfx.plugin.uninstall(id)

    -- Un plugin en erreur, corrigé sur place, se réessaie.
    id = "essais.corrige"
    install(id, "error('pas encore')")
    T.check("PLG-071 en erreur", not bbfx.plugin.enable(id) and state(id) == "FAILED")
    write(bbfx.plugin.info(id).directory .. "/init.lua", "return {}")
    T.check("PLG-072 corrigé, il se réactive", bbfx.plugin.enable(id) and state(id) == "ENABLED" and why(id) == "", why(id))
    bbfx.plugin.uninstall(id)

    -- Un panneau part avec son plugin, et un plugin ne ferme pas celui d'un autre.
    install("essais.panneau-a", [[return { onEnable = function() bbfx.ui.registerPanel("Panneau A", function() bbfx.ui.text("a") end) end }]], { "ui" })
    install("essais.panneau-b", [[return { onEnable = function() bbfx.ui.unregisterPanel("Panneau A") end }]], { "ui" })
    bbfx.plugin.enable("essais.panneau-a"); bbfx.plugin.enable("essais.panneau-b"); T.wait(4)
    T.check("PLG-073 le panneau est là", dbg.panel_visible("Panneau A"))
    bbfx.plugin.disable("essais.panneau-a"); T.wait(4)
    T.check("PLG-074 il part avec son plugin", not dbg.panel_visible("Panneau A"))
    bbfx.plugin.uninstall("essais.panneau-a"); bbfx.plugin.uninstall("essais.panneau-b")
end

-- ── Export (610 à 613) ────────────────────────────────────────────────────

local HARD = 'É "guillemets" \'apostrophes\' \\ fin]] ]==]\nligne 2\ttabulation — œ 日本'

local NAME = 'Été "direct" — l\'œil \\ ]]'

local function exports()
    local meta = { id = "essais.export", name = NAME, author = "Zoé \"Z\" L'Été", description = HARD, license = "MIT" }
    local function read_back(path)
        local chunk, err = loadfile(path .. "/init.lua", "t")
        T.check("PLG-080 l'interpréteur relit l'export", chunk ~= nil, err)
        return chunk and chunk().capture
    end

    -- Une scène avec de tout : liens, réglages, texte difficile, code Lua, nœud éteint.
    T.clear()
    dbg.create("SceneObjectNode", "objet é"); dbg.create("PerlinFxNode", "perlin"); dbg.create("LFONode", "lfo")
    dbg.create("OscOutputNode", "texte"); T.wait(4)
    dbg.link("objet é", "entity", "perlin", "entity"); dbg.link("lfo", "out", "objet é", "position.y")
    dbg.set("lfo", "frequency", 0.123456); dbg.set("lfo", "amplitude", 0); dbg.set("perlin", "enabled", 0)
    dbg.set_param("texte", "address", HARD); T.wait(6)
    local names = T.nodes()
    local scene, links, graph = T.snapshot(names), own_links(), dbg.capture_graph()
    local part = dbg.capture_graph({ "objet é", "perlin" })
    T.check("PLG-081 scène de départ", #names >= 4 and links >= 2, #names .. " nœuds, " .. links .. " liens")
    local path, err = bbfx.authoring.exportScenePreset(meta, graph)
    T.check("PLG-082 scène exportée", path ~= nil, err)
    local capture = path and read_back(path)
    T.equal("PLG-083 même nombre de nœuds dans le fichier", capture and #capture.nodes, #names)
    T.equal("PLG-084 le nom difficile est intact", bbfx.plugin.info(meta.id).name, NAME)

    dbg.new(); T.wait(4)
    dbg.create("MathNode", "autre"); T.wait(4)
    T.check("PLG-085 plugin activé", bbfx.plugin.enable(meta.id), why(meta.id)); T.wait(8)
    same("PLG-086 la scène est revenue à l'identique", scene, T.snapshot(T.nodes()))
    T.graph_is_sound("PLG-087 graphe sain")
    dbg.undo(); T.wait(6)
    T.check("PLG-088 annuler rend la scène d'avant", T.exists("autre") and #T.nodes() == 1, table.concat(T.nodes(), ", "))
    dbg.redo(); T.wait(6)
    same("PLG-089 rétablir aussi", scene, T.snapshot(T.nodes()))

    -- Sous-graphe : il s'ajoute, sous d'autres noms si les siens sont pris.
    meta.id = "essais.sous-graphe"
    path, err = bbfx.authoring.exportSubgraph(meta, part)
    T.check("PLG-090 sous-graphe exporté", path ~= nil, err)
    capture = path and read_back(path)
    local kept_links = {}
    for _, l in ipairs(capture and capture.links or {}) do if l.from_node ~= "time" then table.insert(kept_links, l.from_node .. ">" .. l.to_node) end end
    T.check("PLG-091 deux nœuds, le lien qui les relie", capture and #capture.nodes == 2 and #kept_links == 1, table.concat(kept_links, " "))
    local count = #T.nodes()
    bbfx.plugin.enable(meta.id); T.wait(8)
    T.check("PLG-092 il s'ajoute à la scène", #T.nodes() == count + 2 and own_links() == links + 1,
        #T.nodes() .. " nœuds, " .. own_links() .. " liens")
    T.clear()
    bbfx.plugin.disable(meta.id); bbfx.plugin.enable(meta.id); T.wait(8)
    local alone = { nodes = { ["objet é"] = scene.nodes["objet é"], perlin = scene.nodes["perlin"] }, links = {} }
    for link in pairs(scene.links) do if not link:find("lfo", 1, true) and not link:find("texte", 1, true) then alone.links[link] = true end end
    same("PLG-093 seul, il est identique au départ", alone, T.snapshot(T.nodes()))
    T.clear()

    -- Sorties.
    local kept = dbg.outputs()
    local a, b = dbg.output_add(800, 600), dbg.output_add(640, 480)
    dbg.output_warp(a, 0.05, 0.02, 0.95, 0, 0, 1, 1, 0.98); dbg.output_blend(b, 0.1, 0.2, 0, 0, 1.8); T.wait(5)
    local wanted = { dbg.output_state(a), dbg.output_state(b) }
    meta.id = "essais.sorties"
    path, err = bbfx.authoring.exportOutputTemplate(meta, dbg.outputs())
    T.check("PLG-094 sorties exportées", path ~= nil, err)
    if path then read_back(path) end
    bbfx.output.applyTemplate(kept); T.wait(6)
    T.equal("PLG-095 sorties retirées", dbg.output_state(b), "")
    bbfx.plugin.enable(meta.id); T.wait(8)
    T.equal("PLG-096 première sortie identique", dbg.output_state(a), wanted[1])
    T.equal("PLG-097 seconde sortie identique", dbg.output_state(b), wanted[2])
    dbg.undo(); T.wait(6)
    T.equal("PLG-098 annulable", dbg.output_state(b), "")

    -- Nom déjà pris, export refusé : le plugin en place ne change pas.
    local init = bbfx.plugin.info(meta.id).directory .. "/init.lua"
    local before = read(init)
    path, err = bbfx.authoring.exportOutputTemplate(meta, {})
    T.check("PLG-100 un nom déjà pris est refusé", path == nil and err:find("already exists", 1, true) ~= nil, err)
    meta.overwrite, meta.license = true, "Inconnue"
    path, err = bbfx.authoring.exportOutputTemplate(meta, {})
    T.check("PLG-101 un plugin qui ne serait pas valide aussi", path == nil and err ~= "", err)
    T.equal("PLG-102 le plugin en place est intact", read(init), before)
    meta.license = "MIT"
    T.check("PLG-103 remplacé si on le demande", bbfx.authoring.exportOutputTemplate(meta, {}) ~= nil)
    T.equal("PLG-104 l'ancien est gardé à côté", read(bbfx.plugin.userDir() .. "/." .. meta.id .. ".previous/init.lua"), before)

    -- Contenu impossible : une erreur lisible, tout de suite.
    for i, bad in ipairs({ { nodes = { { type = "MathNode" } } }, { nodes = "x" }, { nodes = {}, links = { {} } }, 12 }) do
        local ok, e = pcall(bbfx.scene.applyPreset, bad)
        T.check("PLG-105 scène refusée " .. i, not ok, e)
    end
    for i, bad in ipairs({ { { width = "large" } }, { 1 }, { { width = 0, height = 10 } }, "x" }) do
        local ok, e = pcall(bbfx.output.applyTemplate, bad)
        T.check("PLG-106 sorties refusées " .. i, not ok, e)
    end
    -- Sans la permission `scene`, un plugin n'y touche pas : voir PLG-064.
    for _, id in ipairs({ "essais.export", "essais.sous-graphe", "essais.sorties" }) do bbfx.plugin.uninstall(id) end
    bbfx.output.applyTemplate(kept); T.wait(4)
    T.clear()
end

--- Les six modèles de départ donnent chacun un plugin qui marche.
local function models()
    local n, presets = 0, 0
    for _, file in ipairs(dbg.list_files("lua/plugin", ".lua")) do
        local model = file:match("^template_(.+)$")
        if model then
            n = n + 1
            local id = "essais.modele-" .. model:gsub("_", "-")
            dbg.plugin_new_wizard(id, model)
            T.check("PLG-120 modèle " .. model, bbfx.plugin.enable(id), why(id)); T.wait(6)
            T.equal("PLG-121 toujours actif", state(id), "ENABLED")
            for _, name in ipairs((bbfx.plugin.info(id) or {}).presets or {}) do
                T.clear(); presets = presets + 1
                local copy = dbg.load_preset(name); T.wait(8)
                T.equal("PLG-123 son preset " .. name, table.concat((dbg.preset_info(copy) or {}).problems or { "absent" }, " ; "), "")
                for _, node in ipairs(T.nodes()) do T.equal("PLG-124 " .. node, dbg.node_error(node), "") end
            end
            T.clear()
            bbfx.plugin.uninstall(id)
        end
    end
    T.equal("PLG-122 six modèles", n, 6)
    T.equal("PLG-125 dont deux avec un preset", presets, 2)
    T.clear()
end

local function links_out()
    for _, url in ipairs({ "https://example.org/page?a=1&b=2#fin", "HTTP://example.org" }) do
        T.check("PLG-110 adresse suivie : " .. url, dbg.is_openable_link(url))
    end
    for _, url in ipairs({ "", "file:///C:/Windows/System32/calc.exe", "javascript:alert(1)", 'https://x" & calc & "', "https://x y", "https://x\nhttps://y", "calc.exe", "httpsx://a" }) do
        T.check("PLG-111 adresse refusée : " .. url:gsub("\n", " "), not dbg.is_openable_link(url))
    end
end

return function()
    T.check("PLG-000 dossier utilisateur isolé", dbg.user_dir_overridden(), "BBFX_USER_DIR absent")
    if not dbg.user_dir_overridden() then return end
    dbg.new(); T.wait(4)
    for _, id in ipairs(bbfx.plugin.list()) do   -- restes d'un essai interrompu
        if id:match("^essais%.") then bbfx.plugin.uninstall(id) end
    end
    lots()
    delivered()
    delivered_presets()
    disabled_and_back()
    faulty()
    attacks()
    exports()
    models()
    links_out()
    for _, id in ipairs({ "example.lsystem-tree", "example.plasma-wave", "example.sdf-raymarch" }) do bbfx.plugin.disable(id) end
    T.wait(3)
end
