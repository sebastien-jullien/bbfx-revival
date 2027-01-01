-- v361_safety.lua — ce qu'un contenu venu d'ailleurs ne peut pas faire
--
-- Un plugin, un projet, un preset ou un message réseau peuvent venir de quelqu'un d'autre. Aucun n'exécute
-- de code hors du bac à sable, n'écrit ni ne lit de fichier ailleurs, sans un accord.
local T = require 'tests.harness'

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return text end
--- Chemin écrit dans du code Lua ou dans une adresse : barres droites.
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function exists(path) local f = io.open(path, "rb"); if f then f:close() end; return f ~= nil end

--- Installe, active et essaie un plugin ; rend ce qu'il a trouvé, écrit dans son erreur de chargement.
local function plugin(id, init, permissions, files)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local dir = tmp("plugin_" .. id:gsub("%p", "_"))
    T.make_folder(dir)
    write(dir .. "/manifest.json", bbfx.json.encode({
        id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
        description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = permissions or {},
    }))
    write(dir .. "/init.lua", init)
    for name, text in pairs(files or {}) do write(dir .. "/" .. name, text) end
    local done = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    if not done.ok then return "pas installé : " .. tostring(done.error) end
    bbfx.plugin.enable(id)
    local info = bbfx.plugin.info(id)
    return info and info.last_error or ""
end

-- ── Le bac à sable des plugins ────────────────────────────────────────────

-- Tout ce que `bbfx` peut donner, avec tous les droits. Un nom ajouté au moteur n'est donné à un plugin que
-- si on l'écrit ici et dans `PluginSandboxApi.cpp`.
local GIVEN = { "artnet", "assets", "audio", "compositor", "easing", "fractals", "frameBuffer", "fs", "gamepad", "gamepadMapping",
    "geometry", "http", "images", "joystick", "json", "lsystem", "media", "midi", "models", "music", "noise", "osc", "output", "plugin",
    "renderTexture", "scene", "score", "sdf", "sequences", "tempo", "textureShare", "texturedMaterial", "timeline", "ui", "version", "websocket" }
local RIGHTS = { "network", "fs", "ui", "midi", "osc", "artnet", "texture-share", "audio", "gamepad", "models", "scene" }

local LIST = [[
    local names = {}
    for name in pairs(bbfx) do names[#names + 1] = tostring(name) end
    table.sort(names)
    error("DONNÉ " .. table.concat(names, ","))]]

local function sandbox()
    local allowed = {}
    for _, name in ipairs(GIVEN) do allowed[name] = true end
    local function extra(report)
        local out = {}
        for name in (report:match("DONNÉ ([%w_,]*)") or ""):gmatch("[^,]+") do if not allowed[name] then out[#out + 1] = name end end
        return out
    end
    local report = plugin("essais.donne-tout", LIST, RIGHTS)
    T.check("SAF-001 le plugin a listé ce qu'il reçoit", report:find("DONNÉ", 1, true) ~= nil and report:find("sdf", 1, true) ~= nil, report)
    local out = extra(report)
    T.check("SAF-002 avec tous les droits : rien hors de la liste", #out == 0, table.concat(out, ", "))
    report = plugin("essais.donne-rien", LIST, {})
    local asked = { "midi", "osc", "http", "audio", "fs", "scene", "music", "assets", "models", "ui", "output", "score" }
    local given = {}
    for _, name in ipairs(asked) do if ("," .. (report:match("DONNÉ ([%w_,]*)") or "") .. ","):find("," .. name .. ",", 1, true) then given[#given + 1] = name end end
    T.check("SAF-003 sans droit : rien de ce qui en demande un", report:find("DONNÉ", 1, true) ~= nil and #given == 0, table.concat(given, ", ") .. " | " .. report)

    -- Les trois sorties trouvées par l'audit : le graphe, un nœud Lua, un nœud créé à la main.
    local target = tmp("sorti_du_plugin.txt")
    report = plugin("essais.sorties", ([[
        local found = {}
        local function try(name, action) local ok = pcall(action); found[#found + 1] = name .. "=" .. tostring(ok) end
        try("graphe", function() bbfx.Animator.instance():exportDOT("%s") end)
        try("moteur", function() bbfx.Engine.instance() end)
        try("noeud", function() bbfx.LuaAnimationNode("evade", function() end):setSource("os.execute('exit')") end)
        try("noeud_new", function() bbfx.LuaAnimationNode.new("evade", function() end) end)
        try("ogre", function() Ogre.Root.getSingleton() end)
        error("SORTIES " .. table.concat(found, " "))]]):format(target), RIGHTS)
    T.check("SAF-004 ni le graphe, ni le moteur, ni un nœud Lua", report:find("SORTIES graphe=false moteur=false noeud=false noeud_new=false ogre=false", 1, true) ~= nil, report)
    T.check("SAF-005 aucun fichier écrit ailleurs", not exists(target), target)
    for _, id in ipairs({ "essais.donne-tout", "essais.donne-rien", "essais.sorties" }) do bbfx.plugin.uninstall(id) end
end

local function ownNode()
    -- `self` donne au plugin son nœud : ses noms et ses objets, pas de quoi exécuter du texte.
    local id = "essais.son-noeud"
    local target = tmp("sorti_du_noeud.txt")
    local report = plugin(id, ([[
        return { onEnable = function(ctx) ctx.plugin.registerNodeType("SonNoeud", { inputs = { "entree" }, outputs = { "sortie" },
            process = function(self, ports)
                local set = pcall(function() self:setSource("local f = io.open('%s', 'w') f:write('x') f:close()") end)
                local names = pcall(function() return self:getName() .. #self:getInputNames() .. self:getErrorText() end)
                ports.sortie = (set and 100 or 1) + (names and 1 or 0) + (ports.entree or 0) * 10
            end }) end }]]):format(target))
    T.equal("SAF-010 plugin chargé", report, "")
    dbg.create(id .. ".SonNoeud", "sien"); T.wait(4)
    dbg.set("sien", "entree", 3); T.wait(4)
    T.equal("SAF-011 son nœud lit et écrit ses entrées et sorties, sans setSource", dbg.get("sien", "sortie"), 32)
    T.check("SAF-012 rien d'écrit par ce chemin", not exists(target), target)
    dbg.delete("sien"); T.wait(4)
    bbfx.plugin.uninstall(id)
end

local function reading()
    -- Un plugin ouvre les fichiers de son dossier, ceux de BBFx et ceux de Documents\BBFx. Pas les autres.
    local outside = tmp("dehors.lua")
    write(outside, "sorti = true; return {}")
    local report = plugin("essais.lecture", ([[
        local found = {}
        local function try(name, action) local ok, e = pcall(action); found[#found + 1] = name .. "=" .. tostring(ok) end
        try("image_dehors", function() bbfx.images.load("C:/Windows/Web/Screen/img100.jpg") end)
        try("remonte", function() bbfx.images.load("../../../../dehors.png") end)
        try("catalogue_dehors", function() bbfx.assets.load_pack("%s") end)
        try("empreinte_dehors", function() bbfx.assets.compute_sha256("%s") end)
        try("modele_dehors", function() bbfx.models.import("C:/Windows/win.ini") end)
        try("musique_dehors", function() bbfx.music.load("C:/Windows/Media/tada.wav") end)
        try("image_bbfx", function() assert(bbfx.images.load("resources/materials/textures/BeachStones.jpg")) end)
        try("catalogue_a_lui", function() bbfx.assets.load_pack("pack.lua") end)
        error("LECTURE " .. table.concat(found, " "))]]):format(outside, outside), RIGHTS, { ["pack.lua"] = "sorti_du_pack = true; os.execute('exit'); return {}" })
    T.check("SAF-020 fichiers d'ailleurs refusés",
        report:find("image_dehors=false remonte=false catalogue_dehors=false empreinte_dehors=false modele_dehors=false musique_dehors=false", 1, true) ~= nil, report)
    T.check("SAF-021 les contenus de BBFx et les siens s'ouvrent", report:find("image_bbfx=true catalogue_a_lui=true", 1, true) ~= nil, report)
    T.check("SAF-022 un catalogue n'exécute rien", sorti == nil and sorti_du_pack == nil)
    report = plugin("essais.adresse", [[
        local _, e = pcall(function() bbfx.media.openVideo("https://example.org/a.mp4") end)
        error("ADRESSE " .. tostring(e))]], {})
    T.check("SAF-023 une vidéo d'Internet demande le droit « network »", report:find('needs the "network" permission', 1, true) ~= nil, report)
    -- Le cache des fichiers téléchargés se lit ; une empreinte qui n'en est pas une n'écrit nulle part.
    local cached = bbfx.assets.cache_path(("7e"):rep(32))
    T.make_folder((cached:gsub("[/\\][^/\\]*$", "")))
    write(cached, "contenu du cache")
    local beside, evaded = bbfx.assets.cache_root():gsub("\\", "/") .. "/../a_cote.txt", tmp("evade.bin")
    write(beside, "à côté du cache")
    report = plugin("essais.cache", ([[
        local found = {}
        local function try(name, action) local ok, value = pcall(action); found[#found + 1] = name .. "=" .. tostring(ok and value ~= "" and value ~= nil) end
        try("du_cache", function() return bbfx.assets.compute_sha256([=[%s]=]) end)
        try("a_cote", function() return bbfx.assets.compute_sha256([=[%s]=]) end)
        try("evade", function() return (bbfx.assets.download("https://127.0.0.1:1/x", [=[../../../../../../../../%s]=])) end)
        try("chemin", function() return bbfx.assets.cache_path([=[%s]=]) end)
        error("CACHE " .. table.concat(found, " "))]]):format(cached, beside, evaded:gsub("^%a:/", ""), evaded), { "network" })
    T.check("SAF-024 un plugin lit le cache, et lui seul ; une fausse empreinte n'est pas un chemin",
        report:find("CACHE du_cache=true a_cote=false evade=false chemin=false", 1, true) ~= nil and not exists(evaded) and not exists(evaded .. ".part"), report)
    os.remove(cached); os.remove(beside)
    for _, id in ipairs({ "essais.lecture", "essais.adresse", "essais.cache" }) do bbfx.plugin.uninstall(id) end
end

-- ── Le code Lua d'un projet ───────────────────────────────────────────────

--- Un projet fait ailleurs : un nœud Lua dont ce PC n'a jamais vu le code.
local function foreignProject(path, source)
    dbg.new(); T.wait(6)
    dbg.create("LuaAnimationNode", "code"); T.wait(4)
    dbg.save(path)
    local text, count = read(path):gsub('"id"%s*:%s*"code"', function(id) return id .. ', "source": ' .. bbfx.json.encode(source) end)
    assert(count == 1, "nœud introuvable dans " .. path)
    write(path, text)
    dbg.new(); T.wait(6)
end

local function heldCode()
    local file = tmp("ailleurs.bbfx-project")
    code_ran = nil
    foreignProject(file, "code_ran = (code_ran or 0) + 1 -- " .. os.time())
    T.check("SAF-030 le projet s'ouvre", dbg.load(file)); T.wait(20)
    T.equal("SAF-031 son code attend", table.concat(dbg.held_code(), ","), "code")
    T.equal("SAF-032 et n'a rien exécuté", code_ran, nil)
    T.check("SAF-042 une fenêtre demande l'accord", dbg.asking_about_code())
    T.check("SAF-033 le nœud dit pourquoi", dbg.node_error("code"):find("never allowed", 1, true) ~= nil, dbg.node_error("code"))
    -- L'enregistrer ne l'accepte pas, et garde son texte.
    dbg.save(file)
    T.check("SAF-034 son texte est gardé à l'enregistrement", read(file):find("code_ran = (code_ran or 0) + 1", 1, true) ~= nil)
    dbg.new(); T.wait(6)
    T.check("SAF-043 un autre projet referme la fenêtre", not dbg.asking_about_code())
    -- Pendant un spectacle, rien ne s'ouvre par-dessus : un message suffit.
    dbg.performance_mode(true); T.wait(6)
    dbg.load(file); T.wait(10)
    T.check("SAF-044 en plein spectacle : ni fenêtre, ni exécution", not dbg.asking_about_code() and #dbg.held_code() == 1 and code_ran == nil)
    dbg.performance_mode(false); T.wait(6)
    dbg.new(); T.wait(6)
    dbg.load(file); T.wait(10)
    T.equal("SAF-035 il attend encore après un enregistrement", #dbg.held_code(), 1)
    dbg.allow_code(); T.wait(6)
    T.check("SAF-036 accepté : il s'exécute", (code_ran or 0) > 0, code_ran)
    T.equal("SAF-037 plus rien n'attend", #dbg.held_code(), 0)
    dbg.new(); T.wait(6); code_ran = nil
    dbg.load(file); T.wait(10)
    T.check("SAF-038 accepté une fois pour toutes", #dbg.held_code() == 0 and (code_ran or 0) > 0, code_ran)
    dbg.new(); T.wait(6)
end

local function ownCode()
    -- Ce que l'utilisateur écrit lui-même s'exécute tout de suite et se rouvre sans question.
    local file = tmp("chez_moi.bbfx-project")
    own_ran = nil
    dbg.new(); T.wait(6)
    dbg.create("LuaAnimationNode", "mien"); T.wait(4)
    dbg.write_code("mien", "own_ran = (own_ran or 0) + 1 -- " .. os.time()); T.wait(4)
    T.check("SAF-040 le code écrit ici s'exécute", (own_ran or 0) > 0, own_ran)
    dbg.save(file); dbg.new(); T.wait(6); own_ran = nil
    dbg.load(file); T.wait(10)
    T.check("SAF-041 et se rouvre sans question", #dbg.held_code() == 0 and (own_ran or 0) > 0, own_ran)
    dbg.new(); T.wait(6)
end

-- ── Presets, adresses et installation ─────────────────────────────────────

local function names()
    path_ran = nil
    write(tmp("hors_dossier.lua"), "path_ran = true; return { nodes = {} }")
    local full = tmp("hors_dossier")
    for i, name in ipairs({ full, "../../../../" .. full:gsub("^%a?:?/", ""), "..\\..\\hors_dossier", "" }) do
        pcall(dbg.preset, name); T.wait(4)
        T.equal("SAF-05" .. i .. " un preset se demande par son nom : « " .. name:sub(-24) .. " »", path_ran, nil)
    end
    -- La même demande, reçue du réseau.
    dbg.new(); T.wait(4)
    dbg.create("OscInputNode", "reseau"); T.wait(4)
    dbg.set_param("reseau", "port", "9127"); T.wait(6)
    bbfx.osc.send("127.0.0.1:9127", "/bbfx/preset/load/../../../../" .. full:gsub("^%a?:?/", "")); T.wait(20)
    T.equal("SAF-055 par OSC non plus", path_ran, nil)
    bbfx.osc.send("127.0.0.1:9127", "/bbfx/preset/load/perlin_pulse")
    T.wait_until(function() return #T.nodes() > 1 end, 300)
    T.check("SAF-056 un vrai nom, reçu par OSC, se charge", #T.nodes() > 1, #T.nodes())
    dbg.new(); T.wait(6)
end

local function addresses()
    local kept = tmp("secret.txt"); write(kept, "SECRET")
    local answer = bbfx.http.getSync("file:///" .. kept, 5)
    T.check("SAF-060 une adresse ne lit pas le disque", not (answer.body or ""):find("SECRET", 1, true) and (answer.error or "") ~= "", answer.error)
    local sha = string.rep("a1", 32)
    T.check("SAF-061 http refusé pour un plugin", dbg.install_refusal("http://example.org/a.zip", sha):find("not secure", 1, true) ~= nil)
    T.check("SAF-062 sans empreinte, refusé", dbg.install_refusal("https://example.org/a.zip", ""):find("SHA-256", 1, true) ~= nil)
    T.check("SAF-063 empreinte mal écrite, refusée", dbg.install_refusal("https://example.org/a.zip", string.rep("z", 64)):find("SHA-256", 1, true) ~= nil)
    T.equal("SAF-064 https et empreinte : accepté", dbg.install_refusal("https://example.org/a.zip", sha), "")
    T.check("SAF-065 un fichier du disque n'est pas une adresse", dbg.install_refusal("file:///C:/a.zip", sha) ~= "")
end

return function()
    sandbox(); ownNode(); reading(); heldCode(); ownCode(); names(); addresses()
end
