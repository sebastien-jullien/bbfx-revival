-- v390_plugins_3_b.lua — défauts d'avant la 3.9 corrigés dans les plugins : fichiers, langues, mémoire des nœuds, code chargé
-- (FIX-3550 à FIX-3599).

local T = require "tests.harness"

local function write(path, bytes) local f = assert(io.open(path, "wb")); f:write(bytes); f:close() end
local function state(id) local info = bbfx.plugin.info(id); return info and info.state end
local function why(id) local info = bbfx.plugin.info(id); return info and info.last_error or "" end

--- Installe un plugin d'essai, éteint. `files` : ses autres fichiers, par chemin ; `more` : ce qui s'ajoute à son manifeste.
local function install(id, init, permissions, files, more)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local dir = T.tmp("plugin_" .. id:gsub("%p", "_"))
    T.make_folder(dir)
    local manifest = { id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" }, description = "Essai",
        category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = permissions or {} }
    for key, value in pairs(more or {}) do manifest[key] = value end
    write(dir .. "/manifest.json", bbfx.json.encode(manifest))
    write(dir .. "/init.lua", init)
    for path, bytes in pairs(files or {}) do
        if path:find("/") then T.make_folder(dir .. "/" .. path:match("^(.*)/")) end
        write(dir .. "/" .. path, bytes)
    end
    local done = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    return done
end
--- Installe et allume un plugin dont `onEnable` contient `body`, puis vérifie qu'il est allé jusqu'au bout.
local function passes(name, id, body, permissions, files)
    local done = install(id, "return { onEnable = function(ctx)\n" .. body .. "\nend }", permissions, files)
    T.check(name, done.ok and bbfx.plugin.enable(id) and state(id) == "ENABLED", done.error or why(id))
end
local function put(kind, name)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 200)
end

--- Une image TGA d'une seule couleur.
local function plain(size)
    return string.char(0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, size, 0, size, 0, 24, 0) .. string.char(40, 80, 200):rep(size * size)
end
--- Un shader qui n'a qu'un réglage : son nom dit lequel a été pris.
local function shader(setting)
    return "#version 330 core\nin vec2 oUv0;\nout vec4 colour;\nuniform float " .. setting .. ";  // def 0.7\nvoid main() { colour = vec4(oUv0, " .. setting .. ", 1.0); }\n"
end

-- ── Fichiers ──────────────────────────────────────────────────────────────

local function twins()
    T.clear()
    local init = [[
        ctx.plugin.loadTexture("textures/fond.tga")
        ctx.plugin.registerPreset("rond", { category = "Shader", primary = "shader", links = {}, nodes = {
            { name = "shader", type = "ShaderFxNode", params = { vert_shader = "passthrough.vert", frag_shader = ctx.plugin.loadShader("my_shader.frag") } } } })]]
    local pair = { { "essais.anneaux", "rouge", 4 }, { "essais.zebres", "verte", 8 } }
    for _, p in ipairs(pair) do
        passes("FIX-3550 " .. p[1] .. " charge ses fichiers", p[1], init, nil, { ["my_shader.frag"] = shader(p[2]), ["textures/fond.tga"] = plain(p[3]) })
    end
    for _, p in ipairs(pair) do
        T.clear()
        local copy = dbg.load_preset(p[1] .. ".rond")
        T.wait_until(function() return #T.nodes() > 0 end, 200); T.wait(4)
        local node = T.nodes()[1]
        T.equal("FIX-3551 " .. p[1] .. " montre son shader", node and dbg.get_param(node, "frag_shader"), p[1] .. "/my_shader.frag")
        T.near("FIX-3552 et pas celui de l'autre", node and dbg.get(node, p[2]) or 0, 0.7, 0.001)
        local info = dbg.preset_info(copy)
        T.equal("FIX-3553 sans rien annoncer d'absent", table.concat(info and info.problems or { "aucun preset" }, " ; "), "")
        T.equal("FIX-3554 " .. p[1] .. " a son image", (bbfx.frameBuffer.getResolution(p[1] .. "/textures/fond.tga")), p[3])
    end

    -- Un projet d'avant donne le nom court : il se trouve toujours.
    T.clear()
    install("essais.court", [[return { onEnable = function(ctx) ctx.plugin.registerPreset("court", { category = "Shader", primary = "shader", links = {}, nodes = {
        { name = "shader", type = "ShaderFxNode", params = { vert_shader = "passthrough.vert", frag_shader = "my_shader.frag" } } } }) end }]])
    bbfx.plugin.enable("essais.court")
    dbg.load_preset("essais.court.court")
    T.wait_until(function() return #T.nodes() > 0 end, 200); T.wait(4)
    local node = T.nodes()[1]
    T.check("FIX-3555 un nom court marche encore", node and dbg.node_error(node) == "" and dbg.get(node, "rouge") + dbg.get(node, "verte") > 0.6, node and dbg.node_error(node))
    T.clear()

    -- Une image refaite sous le même nom est relue avec le plugin.
    write(bbfx.plugin.info("essais.zebres").directory .. "/textures/fond.tga", plain(16))
    bbfx.plugin.reload("essais.zebres")
    T.equal("FIX-3556 une image refaite est relue", (bbfx.frameBuffer.getResolution("essais.zebres/textures/fond.tga")), 16)
    for _, id in ipairs { "essais.anneaux", "essais.zebres", "essais.court" } do bbfx.plugin.uninstall(id) end
end

local function missing()
    passes("FIX-3560 un fichier absent n'arrête pas le plugin", "essais.absent", [[
        assert(bbfx.fs.readFile("etat.json") == nil, "readFile")
        assert(#bbfx.fs.readLines("liste.txt") == 0, "readLines")
        assert(bbfx.http.sha256File("etat.json") == "", "sha256File")
        for _, name in ipairs { "loadShader", "loadTexture", "loadMaterial", "loadParticleTemplate" } do
            local ok, said = pcall(ctx.plugin[name], "absent.xyz")
            assert(not ok and tostring(said):find("file not found", 1, true), name .. " : " .. tostring(said))
        end
        bbfx.fs.writeFile("lignes.txt", "a\r\nb\r\n")
        local lines = bbfx.fs.readLines("lignes.txt")
        assert(#lines == 2 and lines[1] == "a" and lines[2] == "b", "fin de ligne de Windows")]], { "fs", "network" })
    T.equal("FIX-3561 et son journal reste vide", #dbg.plugin_log("essais.absent"), 0)
    bbfx.plugin.uninstall("essais.absent")

    install("essais.dehors", [[return { onEnable = function() bbfx.fs.readFile("../../settings.json") end }]], { "fs" })
    T.check("FIX-3562 sortir de son dossier l'arrête toujours", not bbfx.plugin.enable("essais.dehors") and state("essais.dehors") == "FAILED", state("essais.dehors"))
    bbfx.plugin.uninstall("essais.dehors")

    passes("FIX-3563 matières et particules sont rendues par leur nom", "essais.verre", [[
        local glass, rain = ctx.plugin.loadMaterial("materials/verre.material"), ctx.plugin.loadParticleTemplate("particles/pluie.particle")
        assert(glass == "EssaisVerre", tostring(glass))
        assert(rain == "EssaisPluie", tostring(rain))
        assert(ctx.plugin.loadMaterial("materials/vide.material") == nil, "un fichier sans matière")]], nil, {
        ["materials/verre.material"] = "material EssaisVerre\n{\n    technique\n    {\n        pass\n        {\n        }\n    }\n}\n",
        ["materials/vide.material"] = "// rien\n",
        ["particles/pluie.particle"] = "particle_system EssaisPluie\n{\n    quota 10\n    emitter Point\n    {\n        emission_rate 1\n    }\n}\n",
    })
    bbfx.plugin.uninstall("essais.verre")
end

-- ── Langues et manifeste ──────────────────────────────────────────────────

local function words()
    local id = "essais.fleurs"
    install(id, [[return { onEnable = function(ctx) for _, name in ipairs { "Rose", "Lys" } do
        ctx.plugin.registerNodeType(name, { inputs = { "petals" }, outputs = {}, process = function() end }) end end }]], nil, {
        ["lang/fr.json"] = '{ "nodes": { "Rose": { "name": "Une rose", "names": { "petals": "Pétales" } }, "essais.fleurs.Lys": { "name": "Un lys" } } }' })
    bbfx.plugin.enable(id)
    local before = dbg.language()
    dbg.language("fr"); T.wait(2)
    T.equal("FIX-3570 un nœud traduit sous son nom court", dbg.node_name(id .. ".Rose") .. " " .. dbg.port_name(id .. ".Rose", "petals"), "Une rose Pétales")
    T.equal("FIX-3571 ou sous son nom complet", dbg.node_name(id .. ".Lys"), "Un lys")
    dbg.language(before); T.wait(2)
    bbfx.plugin.uninstall(id)

    T.check("FIX-3572 64 caractères accentués sont acceptés", install("essais.accents", "return {}", nil, nil, { name = ("é"):rep(64) }).ok)
    if bbfx.plugin.info("essais.accents") then bbfx.plugin.uninstall("essais.accents") end
    T.check("FIX-3573 65 sont refusés", not install("essais.accents", "return {}", nil, nil, { name = ("é"):rep(65) }).ok)
end

local function chunks()
    passes("FIX-3575 load et loadfile suivent l'environnement donné", "essais.charge", [[
        local mine = {}
        assert(load("valeur = 1", "essai", "t", mine))()
        assert(mine.valeur == 1 and valeur == nil, "load")
        local other = {}
        assert(loadfile("bout.lua", "t", other))()
        assert(other.valeur == 2 and valeur == nil, "loadfile")
        assert(load("return bbfx ~= nil"))()
        assert(load("return io", "essai", "t", {})() == nil, "rien de plus")
        assert(load("valeur = 3"))()
        assert(valeur == 3, "sans environnement, celui du plugin")]], nil, { ["bout.lua"] = "valeur = 2" })
    bbfx.plugin.uninstall("essais.charge")
end

-- ── La mémoire d'un nœud ──────────────────────────────────────────────────

local function memory()
    T.clear()
    local id = "essais.compte"
    install(id, [[return { onEnable = function(ctx)
        ctx.plugin.registerNodeType("Compte", { inputs = { "entity" }, outputs = { "n" }, process = function(self, ports, state)
            self:getTargetNodeName()
            state.n = (state.n or 0) + 1
            ports.n = state.n
        end })
    end }]])
    T.check("FIX-3580 le nœud qui compte est là", bbfx.plugin.enable(id), why(id))
    for _, name in ipairs { "un", "deux", "trois" } do put("SceneObjectNode", name) end
    put(id .. ".Compte", "seul"); put(id .. ".Compte", "pour_trois")
    dbg.link("un", "entity", "seul", "entity")
    for _, name in ipairs { "un", "deux", "trois" } do dbg.link(name, "entity", "pour_trois", "entity") end
    T.wait(4)
    local one, three = dbg.get("seul", "n"), dbg.get("pour_trois", "n")
    T.wait_until(function() return dbg.get("seul", "n") >= one + 60 end, 400)
    T.equal("FIX-3581 relié à trois objets, il compte pour chacun au même pas", dbg.get("pour_trois", "n") - three, dbg.get("seul", "n") - one)

    T.wait_until(function() return dbg.get("seul", "n") > 300 end, 900)
    local live = dbg.get("seul", "n")
    dbg.replay(8)
    T.wait_until(dbg.replaying, 200); T.frames(20)
    local again = dbg.get("seul", "n")
    T.check("FIX-3582 une partie rejouée part d'une mémoire neuve", again > 0 and again < live / 2, live .. " puis " .. again)
    dbg.replay()
    T.wait_until(function() return not dbg.replaying() end, 200); T.wait(4)
    T.check("FIX-3583 le direct retrouve ensuite la sienne", dbg.get("seul", "n") >= live, live .. " puis " .. dbg.get("seul", "n"))
    T.clear()
    bbfx.plugin.uninstall(id)
end

return T.parts {
    { "Deux plugins, un même nom de fichier", twins },
    { "Fichiers absents et noms rendus", missing },
    { "Langues et manifeste", words },
    { "Code chargé par un plugin", chunks },
    { "Mémoire d'un nœud de plugin", memory },
}
