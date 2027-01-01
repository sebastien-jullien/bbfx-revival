-- v390_plugins_3_a.lua — défauts d'avant la 3.9 corrigés dans la vie d'un plugin : ce qu'il garde, ses droits, ses ressources,
-- son installation et son retrait (FIX-3500 à FIX-3549).

local T = require "tests.harness"

local function write(path, bytes) local f = assert(io.open(path, "wb")); f:write(bytes); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local bytes = f:read("a"); f:close(); return bytes end
local function has(text, piece) return tostring(text):find(piece, 1, true) ~= nil end
--- Une image TGA d'une seule couleur, de 4 points sur 4.
local function plain(r, g, b) return string.char(0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 4, 0, 24, 0) .. string.char(b, g, r):rep(16) end

local function manifest(id, permissions, more)
    local all = { id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" }, description = "Essai",
        category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = permissions or {} }
    for key, value in pairs(more or {}) do all[key] = value end
    return bbfx.json.encode(all)
end
--- Installe un plugin d'essai sans retirer celui qui est déjà là. Rend son dossier, ou rien et la raison.
local function put(id, init, permissions, more, files)
    local dir = T.tmp("plugin_" .. id:gsub("%p", "_"))
    T.make_folder(dir)
    write(dir .. "/manifest.json", manifest(id, permissions, more))
    write(dir .. "/init.lua", init)
    for name, bytes in pairs(files or {}) do
        if name:find("/") then T.make_folder(dir .. "/" .. name:match("^(.*)/")) end
        write(dir .. "/" .. name, bytes)
    end
    local done = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    if not done.ok then return nil, done.error end
    return bbfx.plugin.info(id).directory
end
local function install(id, ...)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    return assert(put(id, ...))
end
local function state(id) local info = bbfx.plugin.info(id); return info and info.state end
local function why(id) local info = bbfx.plugin.info(id); return info and info.last_error or "" end
local ON = "return { onEnable = function(ctx) %s end }"

-- ── Ce qu'un plugin garde de son nœud ───────────────────────────────────────

local function kept()
    dbg.new(); T.wait(4)
    local id = "essais.garde"
    install(id, [[
        local kept = {}
        local function ask(call)
            local ok, e = pcall(call)
            if ok then return 1 end
            return tostring(e):find("no longer exists", 1, true) and 2 or 3
        end
        return { onEnable = function(ctx)
            ctx.plugin.registerNodeType("Garde", { inputs = { "a" }, outputs = { "n" }, process = function(self, ports)
                kept.node, kept.port, kept.object = kept.node or self, kept.port or self:getInput("a"), kept.object or self:getTargetSceneNode()
                ports.n = #self:getTargetSceneNodes() * 10 + (kept.port:getNode() == self and 1 or 0)
            end })
            ctx.plugin.registerNodeType("Relit", { outputs = { "noeud", "port", "objet" }, process = function(self, ports)
                if not kept.object then return end
                ports.noeud = ask(function() return kept.node:getName() end)
                ports.port = ask(function() return kept.port:getValue() end)
                ports.objet = ask(function() kept.object:setPosition(5, 0, 0) return kept.object:getPosition() end)
            end })
        end }]])
    T.check("FIX-3500 le plugin s'allume", bbfx.plugin.enable(id), why(id))
    dbg.create("SceneObjectNode", "objet"); dbg.create(id .. ".Garde", "garde"); dbg.create(id .. ".Relit", "relit")
    T.wait_until(function() return T.exists("objet") and T.exists("garde") and T.exists("relit") end, 100)
    dbg.link("objet", "entity", "garde", "entity")
    local function said() return ("%d %d %d"):format(dbg.get("relit", "noeud"), dbg.get("relit", "port"), dbg.get("relit", "objet")) end
    local function becomes(what) T.wait_until(function() return said() == what end, 200); return said() end
    T.equal("FIX-3501 le nœud, l'entrée et l'objet gardés répondent", becomes("1 1 1"), "1 1 1")
    T.equal("FIX-3502 un objet relié, et l'entrée retrouve son nœud", dbg.get("garde", "n"), 11)
    dbg.rename("objet", "autre"); T.wait(6)
    T.equal("FIX-3503 l'objet renommé répond encore", said(), "1 1 1")
    dbg.delete("autre")
    T.equal("FIX-3504 l'objet supprimé le dit", becomes("1 1 2"), "1 1 2")
    dbg.delete("garde")
    T.equal("FIX-3505 le nœud supprimé aussi", becomes("2 2 2"), "2 2 2")
    T.equal("FIX-3506 le plugin marche toujours", state(id), "ENABLED")
    dbg.new(); T.wait(4)
    bbfx.plugin.uninstall(id)
end

-- ── Ses droits et ses lectures ──────────────────────────────────────────────

local function rights()
    local id = "essais.droits"
    local names = T.linux and { "manifest.json", "./manifest.json" } or { "manifest.json", "MANIFEST.JSON", "./manifest.json", "manifest.json." }
    local folder = install(id, ([[
        local found = {}
        for _, name in ipairs({ "%s" }) do found[#found + 1] = tostring(bbfx.fs.writeFile(name, "{}")) end
        found[#found + 1] = tostring(bbfx.fs.writeFile("a_lui.txt", "oui"))
        error("TROUVE " .. table.concat(found, " "))]]):format(table.concat(names, '", "')), { "fs" })
    local before = read(folder .. "/manifest.json")
    bbfx.plugin.enable(id)
    T.check("FIX-3510 un plugin n'écrit pas son manifeste, mais le reste de son dossier", has(why(id), "TROUVE " .. ("false "):rep(#names) .. "true"), why(id))
    T.equal("FIX-3511 le manifeste est intact", read(folder .. "/manifest.json"), before)
    T.check("FIX-3512 le refus est au journal", has(table.concat(dbg.plugin_log(id), " ; "), "fs.writeFile denied"))
    bbfx.plugin.uninstall(id)

    folder = install(id, 'bbfx.http.download("http://127.0.0.1:1/x", "manifest.json", {}) return {}', { "network" })
    bbfx.plugin.enable(id)
    T.check("FIX-3513 ni en le téléchargeant", state(id) == "FAILED" and has(table.concat(dbg.plugin_log(id), " ; "), "http.download denied"), why(id))
    bbfx.plugin.uninstall(id)

    -- Un chemin relatif se cherche chez lui, puis chez BBFx, puis dans Documents\BBFx.
    local pictures = bbfx.plugin.userDir():gsub("[/\\]plugins[/\\]?$", "") .. "/essai_images_3a"
    T.make_folder(pictures); write(pictures .. "/verte.tga", plain(0, 255, 0))
    install("essais.relatif", 'error("TROUVE " .. tostring(bbfx.images.load("essai_images_3a/verte.tga") ~= nil) .. " " .. tostring((pcall(bbfx.images.load, "essai_images_3a/absente.tga"))))')
    bbfx.plugin.enable("essais.relatif")
    T.check("FIX-3514 une image de Documents\\BBFx, par son chemin relatif", has(why("essais.relatif"), "TROUVE true"), why("essais.relatif"))
    bbfx.plugin.uninstall("essais.relatif"); os.remove(pictures .. "/verte.tga")
end

-- ── Ses ressources ──────────────────────────────────────────────────────────

local function resources()
    dbg.new(); T.wait(4)
    local id = "essais.etincelles"
    local function sparks(rate)
        return ("particle_system essais/Etincelles\n{\n    quota 100\n    material BaseWhite\n    particle_width 1\n    particle_height 1\n    emitter Point\n    {\n        emission_rate %d\n        time_to_live 2\n        velocity 5\n    }\n}\n"):format(rate)
    end
    local folder = install(id, ON:format('ctx.plugin.loadParticleTemplate("particles/e.particle")'), {}, nil, { ["particles/e.particle"] = sparks(10) })
    local function rate(name)
        dbg.create("ParticleNode", name); T.wait_until(function() return T.exists(name) end, 100)
        dbg.set_param(name, "template", "essais/Etincelles"); T.wait(6)
        local system = dbg.particles(name)
        return system and system.rate or -1
    end
    bbfx.plugin.enable(id)
    local first = rate("avant")
    T.check("FIX-3515 ses particules se voient", first > 0, first)
    dbg.delete("avant"); T.wait(4)
    write(folder .. "/particles/e.particle", sparks(20))
    T.check("FIX-3516 rechargé", bbfx.plugin.reload(id), why(id))
    T.equal("FIX-3517 sans erreur sur ses ressources", table.concat(dbg.plugin_log(id), " ; "), "")
    T.near("FIX-3518 les particules sont les nouvelles", rate("apres"), first * 2, 0.01)
    dbg.new(); T.wait(4)
    bbfx.plugin.uninstall(id)

    -- Éteint puis retiré : son image quitte la mémoire.
    id = "essais.image"
    folder = install(id, ON:format('bbfx.fs.writeFile("nom.txt", ctx.plugin.loadTexture("textures/fond.tga"))'), { "fs" }, nil, { ["textures/fond.tga"] = plain(255, 0, 0) })
    bbfx.plugin.enable(id)
    local name = read(folder .. "/nom.txt") or ""
    T.check("FIX-3519 son image est connue", name ~= "" and bbfx.frameBuffer.getResolution(name) > 0, name)
    bbfx.plugin.disable(id); bbfx.plugin.uninstall(id)
    T.check("FIX-3520 retiré éteint, il ne laisse pas son image", bbfx.frameBuffer.getResolution(name) <= 0, name)

    -- Chaque activation rend le bac à sable de la précédente.
    id = "essais.memoire"
    install(id, "gros = ('x'):rep(200000) return {}")
    local function weight(times)
        for _ = 1, times do bbfx.plugin.enable(id); bbfx.plugin.disable(id) end
        collectgarbage(); collectgarbage()
        return collectgarbage("count")
    end
    local early = weight(5)
    local late = weight(30)
    T.check("FIX-3521 trente activations de plus ne gardent rien", late - early < 1500, ("%.0f Ko de plus"):format(late - early))
    bbfx.plugin.uninstall(id)
end

-- ── Versions, refus et erreurs ──────────────────────────────────────────────

local function versions()
    -- Sa version d'un plugin livré prend la place ; retirée, le plugin livré revient.
    local id = "example.plasma-wave"
    bbfx.plugin.enable(id)
    install("essais.dessus", "return {}", {}, { dependencies = { id } })
    T.check("FIX-3525 le plugin livré et celui qui s'en sert", bbfx.plugin.enable("essais.dessus") and state(id) == "ENABLED", why("essais.dessus"))
    local folder, error = put(id, "return {}", {}, { version = "9.0.0" })
    local info = bbfx.plugin.info(id)
    T.check("FIX-3526 une version installée prend la place", folder ~= nil and info.version == "9.0.0" and not info.is_builtin, error)
    T.equal("FIX-3527 les deux repartent avec elle", state(id) .. " " .. state("essais.dessus"), "ENABLED ENABLED")
    T.check("FIX-3528 elle se retire", bbfx.plugin.uninstall(id))
    info = bbfx.plugin.info(id)
    T.check("FIX-3529 le plugin livré revient", info ~= nil and info.is_builtin and info.version ~= "9.0.0")
    T.check("FIX-3530 et s'allume", bbfx.plugin.enable(id), why(id))
    bbfx.plugin.disable(id); bbfx.plugin.uninstall("essais.dessus")

    -- Un plugin refusé ne démarre par aucun chemin, et le journal dit pourquoi.
    id = "essais.refuse"
    folder = install(id, "return {}")
    write(folder .. "/manifest.json", manifest(id, {}, { bbfx_version = "==1.0.0" }))
    bbfx.plugin.unload(id)
    T.check("FIX-3531 refusé par sa version, il ne démarre pas", not bbfx.plugin.enable(id) and not bbfx.plugin.load(id) and state(id) == "FAILED", state(id))
    T.check("FIX-3532 le journal le dit", #dbg.plugin_log(id) > 0 and why(id) ~= "", why(id))
    bbfx.plugin.uninstall(id)

    -- Arrêté par une erreur, il le reste quand un autre s'installe.
    id = "essais.casse"
    install(id, ON:format("error('cassé')"))
    bbfx.plugin.enable(id)
    install("essais.autre", "return {}")
    T.check("FIX-3533 une erreur ne s'oublie pas", state(id) == "FAILED" and has(why(id), "cassé"), state(id) .. " " .. why(id))
    bbfx.plugin.uninstall(id); bbfx.plugin.uninstall("essais.autre")
end

-- ── Installer et retirer ────────────────────────────────────────────────────

local function places()
    local id, root = "essais.place", bbfx.plugin.userDir()
    -- Le reste d'une installation coupée ne bloque pas la suivante.
    T.make_folder(root .. "/." .. id .. ".new"); write(root .. "/." .. id .. ".new/reste.txt", "à moitié")
    local folder = install(id, "return {}")
    T.check("FIX-3536 installé malgré un reste", read(folder .. "/init.lua") == "return {}" and read(folder .. "/reste.txt") == nil)
    T.check("FIX-3537 le reste n'est plus là", read(root .. "/." .. id .. ".new/reste.txt") == nil)

    -- Posé à la main dans un dossier d'un autre nom.
    bbfx.plugin.unload(id)
    assert(os.rename(folder, root .. "/ancien-nom"))
    bbfx.plugin.scan()
    local again, error = put(id, "return {}")
    T.check("FIX-3538 déjà là sous un autre nom : refusé, avec ce nom", again == nil and has(error, "ancien-nom"), error)
    T.check("FIX-3539 il se retire", bbfx.plugin.uninstall(id) and bbfx.plugin.info(id) == nil and read(root .. "/ancien-nom/init.lua") == nil)

    -- Un fichier encore ouvert : rien n'est à moitié effacé (Linux, lui, l'accepte).
    folder = install(id, "return {}")
    if not T.linux then
        local open = assert(io.open(folder .. "/init.lua", "rb"))
        T.check("FIX-3540 un fichier ouvert empêche le retrait", not bbfx.plugin.uninstall(id) and bbfx.plugin.info(id) ~= nil)
        open:close()
        T.check("FIX-3541 son dossier est entier", read(folder .. "/manifest.json") ~= nil and read(folder .. "/init.lua") == "return {}")
    end
    T.check("FIX-3542 fermé, il se retire", bbfx.plugin.uninstall(id) and read(folder .. "/init.lua") == nil)
    T.check("FIX-3543 et se réinstalle", put(id, "return {}") ~= nil and bbfx.plugin.enable(id), why(id))
    bbfx.plugin.uninstall(id)
end

local all = T.parts {
    { "Ce qu'un plugin garde de son nœud", kept },
    { "Droits et lectures", rights },
    { "Ressources", resources },
    { "Versions, refus et erreurs", versions },
    { "Installer et retirer", places },
}
return function()
    bbfx.hotreload.setEnabled(false)       -- les fichiers changés ici ne se relisent qu'à la demande
    all()
    bbfx.hotreload.setEnabled(true)
end
