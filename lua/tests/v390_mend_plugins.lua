-- v390_mend_plugins.lua — défauts d'avant la 3.9 corrigés dans les plugins, l'API Lua, le catalogue et la publication
-- (FIX-1450 à FIX-1649).
--
-- Le catalogue et la publication parlent à tests/fake_web.py, sur ce PC. BBFX_GITHUB_API donne son adresse.

local T = require "tests.harness"

local SITE = os.getenv("BBFX_GITHUB_API") or ""
local SCRIPT = (os.getenv("BBFX_REPO") or "../../..") .. "/tests/fake_web.py"
local PAGES = T.tmp("site")

-- ── Outils ──────────────────────────────────────────────────────────────────

local function write(path, bytes) local f = assert(io.open(path, "wb")); f:write(bytes); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local bytes = f:read("a"); f:close(); return bytes end
local function has(text, piece) return tostring(text):find(piece, 1, true) ~= nil end
local function forget() collectgarbage(); collectgarbage() end
local function fails(id, piece, call, ...)
    local ok, why = pcall(call, ...)
    T.check(id, not ok and has(why, piece), ok and "aucune erreur" or why)
end
--- Une texture existe encore si OGRE connaît sa taille.
local function known(texture) return (bbfx.frameBuffer.getResolution(texture)) > 0 end
--- Une image TGA d'une seule couleur, de 4 points sur 4.
local function plain(path, r, g, b)
    write(path, string.char(0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 4, 0, 24, 0) .. string.char(b, g, r):rep(16))
    return path
end

--- Installe un plugin d'essai. `more` : ce qui s'ajoute à son manifeste.
local function install(id, init, permissions, more)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local dir = T.tmp("plugin_" .. id:gsub("%p", "_"))
    T.make_folder(dir)
    local manifest = { id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" }, description = "Essai",
        category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = permissions or {} }
    for key, value in pairs(more or {}) do manifest[key] = value end
    write(dir .. "/manifest.json", bbfx.json.encode(manifest))
    write(dir .. "/init.lua", init)
    local done = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    assert(done.ok, done.error)
    return bbfx.plugin.info(id).directory
end
local function state(id) local info = bbfx.plugin.info(id); return info and info.state end
local function why(id) local info = bbfx.plugin.info(id); return info and info.last_error or "" end
--- Ce qu'un plugin trouve : `body` range ses trouvailles dans la table `found`.
local function report(id, body, permissions)
    install(id, "local found = {}\n" .. body .. "\nerror('TROUVE [' .. table.concat(found, ' ') .. ']')", permissions)
    bbfx.plugin.enable(id)
    local said = why(id)
    bbfx.plugin.uninstall(id)
    return said
end
local ON = "return { onEnable = function(ctx) %s end }"

-- ── Le site d'essai ─────────────────────────────────────────────────────────

local open = false
local function page(name, body, status)
    write(PAGES .. "/" .. name, body)
    if status then write(PAGES .. "/" .. name .. ".status", tostring(status)) else os.remove(PAGES .. "/" .. name .. ".status") end
end
local function asked(piece)
    local count = 0
    for line in (read(PAGES .. "/requests.txt") or ""):gmatch("[^\n]+") do if has(line, piece) then count = count + 1 end end
    return count
end
local function site(id)
    if not open then
        T.remove_folder(PAGES); T.make_folder(PAGES)
        local words = string.format('-B "%s" %s "%s"', SCRIPT, SITE:match(":(%d+)$") or "0", PAGES)
        if T.linux then os.execute("python3 " .. words .. " > /dev/null 2>&1 &") else os.execute('start "" /b python ' .. words .. " > nul 2>&1") end
        open = T.wait_until(function() return read(PAGES .. "/requests.txt") ~= nil end, 900)
    end
    return T.check(id .. " le site d'essai répond", open, "BBFX_GITHUB_API=" .. SITE)
end

-- ── Requêtes et téléchargements ─────────────────────────────────────────────

local function web()
    if not site("FIX-1450") then return end
    page("bonjour", "salut")
    -- Le programme de réponse ne quitte jamais le fil de l'image : Lua crée et jette pendant que le réseau travaille.
    local come, right = 0, 0
    for i = 1, 60 do bbfx.http.get(SITE .. "/bonjour", function(r) come = come + 1; if r.status == 200 and r.body == "salut" and i > 0 then right = right + 1 end end) end
    T.wait_until(function()
        local waste = {}
        for k = 1, 400 do waste[k] = function() return k end end
        collectgarbage()
        return come == 60
    end, 1800)
    T.equal("FIX-1451 soixante requêtes pendant que Lua travaille : toutes répondues, et justes", come .. " / " .. right, "60 / 60")

    -- Un téléchargement manqué garde le fichier qu'il devait remplacer.
    local folder = T.tmp("telecharge")
    T.remove_folder(folder); T.make_folder(folder)
    local target = folder .. "/fichier.txt"
    local function load(from, more)
        local ok, path, error
        local wanted = { timeout = 10, onComplete = function(...) ok, path, error = ... end }
        for key, value in pairs(more or {}) do wanted[key] = value end
        bbfx.http.download(from, target, wanted)
        T.wait_until(function() return ok ~= nil end, 1800)
        return ok, error
    end
    write(target, "ancien")
    for i, case in ipairs({ { "/absent.txt" }, { "/bonjour", { sha256 = ("0"):rep(64) } }, { "" } }) do
        local ok, error = load(case[1] == "" and "http://127.0.0.1:1/x" or SITE .. case[1], case[2])
        T.check("FIX-145" .. (1 + i) .. " téléchargement manqué : dit, et l'ancien fichier reste", ok == false and error ~= "" and read(target) == "ancien",
            tostring(ok) .. " | " .. tostring(error) .. " | " .. tostring(read(target)))
    end
    T.check("FIX-1455 réussi : le nouveau prend la place", load(SITE .. "/bonjour") == true and read(target) == "salut", read(target))
    T.equal("FIX-1456 rien ne traîne à côté", table.concat(T.names_in(folder), " "), "fichier.txt")
    T.remove_folder(folder)
end

-- ── Catalogue ───────────────────────────────────────────────────────────────

local function entry(id, more)
    local e = { id = id, name = id, version = "1.0.0", bbfx_version = ">=3.5", author = "Essais", description = "Essai", category = "Custom", license = "MIT" }
    for key, value in pairs(more or {}) do e[key] = value end
    return e
end
local function index(...) return bbfx.json.encode({ plugins = { ... } }) end

local function catalogue()
    if not site("FIX-1460") then return end
    local real = bbfx.community.indexUrl()
    -- Une fiche fautive ne cache pas les autres ; une réponse illisible garde la liste d'avant.
    T.equal("FIX-1461 quatre fiches, dont une mal écrite et une sans nom", bbfx.community.loadFromString(index(entry("essais.a"), entry("essais.b", { size = "12 Ko" }),
        entry("", {}), entry("essais.d"))), true)
    T.equal("FIX-1462 les deux bonnes sont là", table.concat(bbfx.community.list(), " "), "essais.a essais.d")
    T.check("FIX-1463 une réponse illisible est dite", bbfx.community.loadFromString("<html>").ok == false and bbfx.community.lastError() ~= "")
    T.equal("FIX-1464 et la liste reste", bbfx.community.size(), 2)

    -- Un lien vers un plugin plus récent que la liste gardée.
    bbfx.community.setIndexUrl(SITE .. "/index.json")
    page("index.json", index(entry("essais.a"), entry("essais.nouveau", { githubIssue = 7, rating = 1, ratingCount = 3 })))
    page("repos_bonneballefx_bbfx-community-plugins_issues_7", '{"reactions":{"+1":80,"-1":20}}')
    dbg.community_refresh()
    T.check("FIX-1465 la liste du site", bbfx.community.info("essais.nouveau") ~= nil, table.concat(bbfx.community.list(), " "))
    bbfx.deeplink.dispatch("bbfx://install/essais%2Enouveau?utm_source=essai#haut")
    T.wait_until(function() return asked("/issues/7") > 0 end, 300); T.wait(10)
    dbg.read_text(); T.wait(3)
    local shown = dbg.shown_text()
    T.check("FIX-1466 le lien ouvre sa fiche, avec les cent avis de la page", has(shown, "essais.nouveau") and has(shown, "100"), shown:sub(1, 400))
    T.wait(120)
    T.equal("FIX-1467 les avis ne sont demandés qu'une fois", asked("/issues/7"), 1)
    dbg.show_panel("Community Browser", false); T.wait(3)

    -- Sans réseau, une seule demande, et la liste d'avant.
    os.remove(PAGES .. "/index.json")
    local before = asked("/index.json")
    dbg.community_refresh(); T.wait(60)
    T.equal("FIX-1468 le site ne répond plus : une seule demande", asked("/index.json") - before, 1)
    T.equal("FIX-1469 la liste reste", bbfx.community.size(), 2)
    bbfx.community.setIndexUrl(real)

    local link = bbfx.deeplink.parse("bbfx://install/lot.feux?x=1#a")
    T.equal("FIX-1470 un lien suivi par un site", link.kind .. " " .. link.pluginId, "Install lot.feux")
    T.equal("FIX-1471 un signe codé se lit après le découpage", bbfx.deeplink.parse("bbfx://run/a%20b/c%2Fd").extra, "c/d")
end

-- ── Publication ─────────────────────────────────────────────────────────────

local function publication()
    if not site("FIX-1475") then return end
    page("user", '{"login":"zoe"}')
    bbfx.github.storeToken("jeton-essai")
    T.equal("FIX-1476 un jeton posé sans nom retrouve le sien", bbfx.github.storedLogin(), "zoe")
    page("repos_zoe_bbfx-community-plugins_git_refs", '{"message":"Reference already exists"}', 422)
    T.check("FIX-1477 une branche déjà là convient", bbfx.github.ensureBranch("essai", "abc"))
    page("repos_zoe_bbfx-community-plugins_git_refs", '{"message":"Object does not exist"}', 422)
    T.check("FIX-1478 un point de départ inconnu est un refus", not bbfx.github.ensureBranch("essai", "abc"))
    local path = "repos_zoe_bbfx-community-plugins_contents_plugins_mon%20essai_%C3%A9.lua"
    page(path, "{}")
    T.check("FIX-1479 un fichier au nom accentué part", bbfx.github.commitFile("essai", "plugins/mon essai/é.lua", "return {}", "essai"))
    T.equal("FIX-1480 avec le jeton", asked("%C3%A9.lua Bearer jeton-essai"), 1)
    bbfx.github.storeToken("", "")
    T.check("FIX-1481 déconnecté", not bbfx.github.isAuthenticated())
end

-- ── Plugins ─────────────────────────────────────────────────────────────────

local function reloading()
    local hot = bbfx.hotreload
    hot.setEnabled(false)                      -- l'essai demande lui-même chaque passage
    local one, two = install("essais.un", "return {}"), install("essais.deux", "return {}")
    bbfx.plugin.enable("essais.un"); bbfx.plugin.enable("essais.deux")
    hot.tick()
    local from = hot.reloadsPerformed()
    local function passed() local now = hot.reloadsPerformed(); local count = now - from; from = now; return count end
    hot.tick()
    T.equal("FIX-1485 rien n'a changé, rien n'est rechargé", passed(), 0)
    T.wait(20)
    write(one .. "/init.lua", "return { }"); write(two .. "/init.lua", "return { }")
    hot.tick()
    T.equal("FIX-1486 deux plugins enregistrés ensemble : les deux repartent", passed(), 2)
    T.make_folder(one .. "/nodes"); write(one .. "/nodes/neuf.lua", "return {}")
    hot.tick()
    T.equal("FIX-1487 un fichier ajouté se voit", passed(), 1)
    os.remove(one .. "/nodes/neuf.lua")
    hot.tick()
    T.equal("FIX-1488 un fichier retiré aussi", passed(), 1)
    -- Enregistré depuis BBFx : déjà rechargé, le passage suivant n'a plus rien à faire.
    local meta = { id = "essais.ecrit", name = "essais.ecrit", category = "Custom", permissions = { "fs" }, overwrite = true }
    local seen = "error('FS=' .. tostring(bbfx.fs ~= nil))"
    bbfx.authoring.writePlugin(meta, seen); bbfx.plugin.enable("essais.ecrit")
    T.check("FIX-1489 un plugin qui a le droit d'écrire", has(why("essais.ecrit"), "FS=true"), why("essais.ecrit"))
    hot.tick(); passed()
    bbfx.plugin.disable("essais.ecrit")
    meta.permissions = {}
    bbfx.authoring.writePlugin(meta, seen); bbfx.plugin.enable("essais.ecrit")
    T.check("FIX-1490 réécrit éteint, sans ce droit : il ne l'a plus", has(why("essais.ecrit"), "FS=false"), why("essais.ecrit"))
    meta.version = "1.0.1"
    bbfx.authoring.writePlugin(meta, "return {}"); hot.tick()
    T.equal("FIX-1491 enregistrer depuis BBFx ne recharge pas une seconde fois", passed(), 0)
    bbfx.plugin.uninstall("essais.ecrit"); bbfx.plugin.uninstall("essais.un"); bbfx.plugin.uninstall("essais.deux")

    -- Une faute enregistrée arrête aussi ceux qui en ont besoin ; corrigée, tout repart.
    local base = install("essais.base", "return {}")
    install("essais.dessus", "return {}", {}, { dependencies = { "essais.base" } })
    bbfx.plugin.enable("essais.base"); bbfx.plugin.enable("essais.dessus")
    T.equal("FIX-1492 les deux marchent", tostring(state("essais.base")) .. " " .. tostring(state("essais.dessus")), "ENABLED ENABLED")
    write(base .. "/init.lua", "return {"); bbfx.plugin.reload("essais.base")
    T.check("FIX-1493 une faute de frappe les arrête", state("essais.base") ~= "ENABLED" and state("essais.dessus") ~= "ENABLED",
        tostring(state("essais.base")) .. " " .. tostring(state("essais.dessus")))
    write(base .. "/init.lua", "return {}"); bbfx.plugin.reload("essais.base")
    T.equal("FIX-1494 corrigée, les deux repartent", tostring(state("essais.base")) .. " " .. tostring(state("essais.dessus")), "ENABLED ENABLED")
    bbfx.plugin.disable("essais.dessus"); bbfx.plugin.reload("essais.base")
    T.check("FIX-1495 celui qu'on a éteint à la main reste éteint", state("essais.dessus") ~= "ENABLED", state("essais.dessus"))
    bbfx.plugin.uninstall("essais.dessus"); bbfx.plugin.uninstall("essais.base")
    hot.setEnabled(true)
end

local function callbacks()
    dbg.new(); T.wait(4)
    local id = "essais.compteur"
    local folder = install(id, ON:format([[
        local n = 0
        bbfx.tempo.onSubdivision(4, function() n = n + 1; bbfx.fs.writeFile("n.txt", tostring(n)) end)
        bbfx.osc.on("/essai/plugin", function() bbfx.fs.writeFile("osc.txt", "oui") end)
        bbfx.tempo.onNextBeat(function() error("ici") end)]]), { "fs", "osc" })
    local function count() return tonumber(read(folder .. "/n.txt") or "") or 0 end
    bbfx.plugin.enable(id)
    T.wait_until(function() return count() > 2 end, 600)
    T.check("FIX-1500 ses fonctions sont appelées", count() > 2, count())
    T.wait_until(function() return #dbg.plugin_log(id) > 0 end, 300)
    local log = table.concat(dbg.plugin_log(id), " ; ")
    T.check("FIX-1501 une erreur dans l'une d'elles dit laquelle", has(log, "bbfx.tempo.onNextBeat") and has(log, "ici"), log)
    for _ = 1, 3 do bbfx.plugin.reload(id) end
    local mine, start = 0, nil
    local handle = bbfx.tempo.onSubdivision(4, function() mine = mine + 1; start = start or count() end)
    T.wait_until(function() return mine >= 9 end, 600)
    T.check("FIX-1502 rechargé trois fois, il compte comme un seul", math.abs(count() - (start or 0) - 8) <= 1, count() - (start or 0))
    bbfx.plugin.disable(id)
    local last = count()
    mine = 0
    T.wait_until(function() return mine >= 5 end, 600)
    bbfx.tempo.off(handle)
    T.equal("FIX-1503 arrêté, il n'agit plus", count(), last)
    bbfx.plugin.uninstall(id)

    -- Deux plugins sur la même entrée : le dernier dessine, l'autre reprend la place quand il part.
    dbg.create("MathNode", "regle"); T.wait(4)
    dbg.select("regle"); dbg.show_panel("Inspector", true); T.wait(4)
    for _, name in ipairs({ "a", "b" }) do
        install("essais.widget-" .. name, ON:format('bbfx.ui.registerInspectorWidget("operation", function(node, port, value) bbfx.ui.text("WIDGET-' .. name .. '"); return false, value end)'), { "ui" })
        bbfx.plugin.enable("essais.widget-" .. name)
    end
    local function drawn() T.wait(2); dbg.read_text(); T.wait(3); local text = dbg.shown_text(); return (has(text, "WIDGET-a") and "a" or "") .. (has(text, "WIDGET-b") and "b" or "") end
    T.equal("FIX-1504 le dernier inscrit dessine", drawn(), "b")
    bbfx.plugin.disable("essais.widget-b")
    T.equal("FIX-1505 il part, le premier revient", drawn(), "a")
    bbfx.plugin.uninstall("essais.widget-a"); bbfx.plugin.uninstall("essais.widget-b")
    T.equal("FIX-1506 aucun des deux, le réglage reprend son dessin", drawn(), "")
end

local function sandbox()
    local rights = bbfx.authoring.detectPermissions("bbfx.music.load('a') bbfx.score.add() bbfx.renderTexture.create('a', 1, 1)")
    table.sort(rights)
    T.equal("FIX-1510 les droits d'un code, une fois chacun", table.concat(rights, " "), "audio scene")
    T.equal("FIX-1511 enregistrer une image demande d'écrire", table.concat(bbfx.authoring.detectPermissions("bbfx.frameBuffer.saveToFile('a.png')"), " "), "fs")
    T.equal("FIX-1512 dessiner ne demande rien", #bbfx.authoring.detectPermissions("bbfx.renderTexture.create('a', 1, 1) bbfx.tempo.getBeat()"), 0)

    -- Un chemin qui remonte ne sort pas du dossier, même quand le fichier existe.
    local beside = bbfx.plugin.userDir() .. "/essai_dehors_1.tga"
    plain(beside, 255, 128, 0)
    local folder = install("essais.chemins", [[
        local found = {}
        local function try(name, action) local ok, got = pcall(action); found[#found + 1] = name .. "=" .. tostring(ok and got ~= nil) end
        try("image", function() return bbfx.images.load("../essai_dehors_1.tga") end)
        try("suite", function() return bbfx.sequences.loadSequence("..", "essai_dehors_%d.tga", 1, 1) end)
        try("motif", function() local s = bbfx.sequences.loadSequence(".", "../essai_dehors_%d.tga", 1, 1); return s.frameCount() > 0 and s or nil end)
        try("dedans", function() return bbfx.images.load("dedans.tga") end)
        error("TROUVE " .. table.concat(found, " "))]])
    plain(folder .. "/dedans.tga", 0, 128, 255)
    bbfx.plugin.enable("essais.chemins")
    T.check("FIX-1513 « .. » ne fait pas sortir un plugin de son dossier", has(why("essais.chemins"), "TROUVE image=false suite=false motif=false dedans=true"), why("essais.chemins"))
    bbfx.plugin.uninstall("essais.chemins"); os.remove(beside)

    local said = report("essais.lignes", [[
        bbfx.fs.writeFile("a.txt", "a\r\nb")
        for _, line in ipairs(bbfx.fs.readLines("a.txt")) do found[#found + 1] = #line end]], { "fs" })
    T.check("FIX-1514 les lignes d'un fichier de Windows, sans leur retour", has(said, "TROUVE [1 1]"), said)

    -- Écrire dit la vérité, et ne coupe jamais l'ancien fichier.
    local path = T.tmp("ecrit.txt")
    T.check("FIX-1515 écrit", bbfx.fs.writeFile(path, "a\r\nb") == true and read(path) == "a\r\nb")
    T.equal("FIX-1516 et relu", table.concat(bbfx.fs.readLines(path), "|"), "a|b")
    T.protect(path, true)
    local ok = bbfx.fs.writeFile(path, "neuf")
    T.check("FIX-1517 la réponse dit ce qui est sur le disque", (ok and read(path) == "neuf") or (not ok and read(path) == "a\r\nb"), tostring(ok) .. " " .. tostring(read(path)))
    T.protect(path, false); os.remove(path)
    T.equal("FIX-1518 dans un dossier absent : non", bbfx.fs.writeFile(T.tmp("absent") .. "/x/y.txt", "a"), false)
end

-- ── Tempo, timeline, OSC, graphe ────────────────────────────────────────────

local function language()
    dbg.new(); T.wait(4)
    -- Une fonction donnée depuis une coroutine vit plus longtemps qu'elle.
    local seen, moved = false, 0
    local line = bbfx.timeline.create({ duration = 10 })
    coroutine.wrap(function()
        bbfx.tempo.onNextBeat(function() seen = true end)
        line.addEvent(0.5, function() moved = moved + 1 end)
    end)()
    forget()
    line.play(); line.update(1)
    T.wait_until(function() return seen end, 300)
    T.equal("FIX-1520 une fonction donnée depuis une coroutine finie", tostring(seen) .. " " .. moved, "true 1")

    -- Un nœud absent : une erreur Lua qui le dit, à l'endroit fautif.
    local animator = bbfx.Animator.instance()
    local none = animator:getNodeByName("faute")
    fails("FIX-1521 addNode", "addNode", function() animator:addNode(none) end)
    fails("FIX-1522 removeNode", "removeNode", function() animator:removeNode(none) end)
    fails("FIX-1523 addPort", "addPort", function() animator:addPort(none, "a", none, "b") end)
    fails("FIX-1524 setPreOp", "setPreOp", function() animator:setPreOp(true, none, none, 0) end)
    T.wait(3)

    -- Un événement qui en ajoute, un autre qui les efface tous.
    line = bbfx.timeline.create({ duration = 10 })
    local calls = 0
    line.addEvent(0.5, function() for _ = 1, 100 do line.addEvent(0.6, function() calls = calls + 1 end) end end)
    line.play(); line.update(0.55); line.update(0.1)
    T.equal("FIX-1525 un événement qui en ajoute cent", calls, 100)
    line = bbfx.timeline.create({ duration = 10 }); calls = 0
    for i = 1, 3 do line.addEvent(i * 0.1, function() calls = calls + 1; line.clearEvents() end) end
    line.play(); line.update(1); line.update(1)
    T.equal("FIX-1526 un événement qui les efface laisse finir ceux du moment", calls, 3)

    -- Courbes.
    line = bbfx.timeline.create({ duration = 1 })
    line.addKey(0, 0); line.addKey(1, 1, "easeInCubic")          -- la courbe est celle de l'arrivée
    line.seek(0.5)
    T.near("FIX-1527 une courbe est suivie", line.getValue(), 0.125, 0.001)
    line = bbfx.timeline.create({ duration = 1 })
    line.addKey(0, 0); line.addKey(1, 1, "inconnue")
    line.seek(0.5)
    T.near("FIX-1528 une courbe inconnue va tout droit", line.getValue(), 0.5, 0.001)

    -- Départ, retour en arrière, reprise après la fin, boucle.
    local heard = ""
    line = bbfx.timeline.create({ duration = 1 })
    for name, at in pairs({ a = 0, b = 0.5, c = 1 }) do line.addEvent(at, function() heard = heard .. name end) end
    local function play(...) heard = ""; line.play(); for _, dt in ipairs({ ... }) do line.update(dt) end; return heard end
    T.equal("FIX-1529 du début à la fin, bornes comprises", play(0.1, 0.5, 0.6), "abc")
    T.check("FIX-1530 arrivée au bout, elle s'arrête", not line.isPlaying())
    T.equal("FIX-1531 relancée, elle repart du début", play(0.1, 0.5, 0.6), "abc")
    line.seek(0.25)
    T.equal("FIX-1532 revenue en arrière, ce qui suit repart", play(0.5, 0.5), "bc")
    line.setSpeed(-1); line.seek(1)
    T.equal("FIX-1533 à l'envers", play(0.1, 0.5, 0.6), "cba")
    line.setSpeed(1); line.setLoop(true); line.seek(0.75)
    T.equal("FIX-1534 en boucle, rien ne se perd au passage", play(0.5, 0.5), "cab")

    -- OSC : chaque valeur sous son type.
    bbfx.osc.listen(9127)
    local function carried(address, value)
        for _ = 1, 40 do                        -- le port s'ouvre
            bbfx.osc.send("127.0.0.1:9127", address, value); T.wait(3)
            if bbfx.osc.get(address) ~= nil then break end
        end
        return bbfx.osc.get(address)
    end
    T.equal("FIX-1535 un entier", tostring(math.type(carried("/essai/entier", 42))) .. " " .. tostring(bbfx.osc.get("/essai/entier")), "integer 42")
    T.equal("FIX-1536 un nombre à virgule", math.type(carried("/essai/virgule", 42.0)), "float")
    T.equal("FIX-1537 vrai et faux", tostring(carried("/essai/vrai", true)) .. " " .. tostring(carried("/essai/faux", false)), "1 0")
    T.equal("FIX-1538 un texte", carried("/essai/texte", "a"), "a")
    fails("FIX-1539 une table est refusée", "osc.send", bbfx.osc.send, "127.0.0.1:9127", "/essai", {})

    -- Textes JSON.
    local loop = {}; loop.loop = loop
    fails("FIX-1540 une table qui se contient", "contains itself", bbfx.json.encode, loop)
    local deep = {}
    for _ = 1, 50 do deep = { deep } end
    T.check("FIX-1541 cinquante étages passent", #bbfx.json.encode(deep) >= 100)
    local back = bbfx.json.decode(bbfx.json.encode({ a = "\xE9", b = 1 }))
    T.check("FIX-1542 un signe illisible ne coûte que lui", type(back) == "table" and back.b == 1 and type(back.a) == "string")

    T.check("FIX-1543 un compositeur illisible est refusé", bbfx.compositor.registerCustom("FixEssai", "n'importe quoi") == false)
    local function effect(name) return "compositor " .. name .. "\n{\n technique\n {\n  target_output\n  {\n   input previous\n  }\n }\n}\n" end
    T.check("FIX-1544 un autre nom que le sien aussi", bbfx.compositor.registerCustom("FixAutre", effect("FixUn")) == false)
    T.check("FIX-1545 sous le sien, il est pris", bbfx.compositor.registerCustom("FixDeux", effect("FixDeux")) == true)
end

-- ── Formes, bruits, images ──────────────────────────────────────────────────

--- Les points d'une forme : place, face à la caméra, coin de l'image.
local function shape(places)
    local out = {}
    for i, p in ipairs(places) do for _, v in ipairs({ p[1], p[2], p[3], 0, 0, 1, (i == 2 or i == 3) and 1 or 0, i > 2 and 1 or 0 }) do out[#out + 1] = v end end
    return out
end
--- Un mur droit devant la caméra, à la profondeur `z`.
local function wall(z, w, h) w, h = w or 900, h or 900; return shape({ { -w, -h, z }, { w, -h, z }, { w, h, z }, { -w, h, z } }) end

local OLD = { 0.310949, 0.205095, -0.202080, -0.541495, -0.651644, -0.048991, 0.186626, 0.629217, -0.600848, -0.419399 }   -- relevées sur la 3.8.0

local function shapes()
    local g = bbfx.geometry
    local three = shape({ { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } })
    T.equal("FIX-1550 un triangle vers un point absent", g.createMesh("fix_forme", three, { 1, 2, 3 }), "")
    T.equal("FIX-1551 un triangle incomplet", g.createMesh("fix_forme", three, { 0, 1 }), "")
    T.equal("FIX-1552 un triangle juste", g.createMesh("fix_forme", three, { 0, 1, 2 }), "fix_forme")
    fails("FIX-1553 une valeur qui n'en est pas une, à sa place", "value 5", g.createMesh, "fix_forme", { 0, 0, 0, 0, "a", 1, 0, 0 }, { 0, 1, 2 })

    local made = bbfx.lsystem.create({ axiom = "F", rules = { F = "FFFFFFFFFF" }, iterations = 12 })
    local from = dbg.steady()
    T.check("FIX-1554 un L-système sans fin est refusé, sans remplir le PC", not pcall(made.derive) and dbg.steady() - from < 20, dbg.steady() - from)
    fails("FIX-1555 une faute dans la fonction d'un volume garde son message", "ici", bbfx.sdf.toMesh, "fix_volume", function() error("ici") end, -1, -1, -1, 1, 1, 1, 8)
    fails("FIX-1556 une fonction qui ne rend rien", "must return a number", bbfx.sdf.toMesh, "fix_volume", function() end, -1, -1, -1, 1, 1, 1, 8)
    fails("FIX-1557 un volume trop fin", "256", bbfx.sdf.toMesh, "fix_volume", function() return 1 end, -1, -1, -1, 1, 1, 1, 2000)

    -- Bruits : les mêmes valeurs qu'avant, une image par réglage.
    local n, worst = bbfx.noise, 0
    for i, old in ipairs(OLD) do worst = math.max(worst, math.abs(n.simplex2D(i * 0.37 - 1.3, i * -0.61 + 2.2, i % 3) - old)) end
    T.check("FIX-1558 les bruits n'ont pas changé", worst < 1e-5, worst)
    local small, large = n.generateTexture(16, 16, { scale = 2 }), n.generateTexture(16, 16, { scale = 8 })
    T.check("FIX-1559 deux échelles, deux images", small ~= large and known(small) and known(large), small .. " / " .. large)
    T.equal("FIX-1560 le même réglage rend la même", n.generateTexture(16, 16, { scale = 2 }), small)
    local names = {}
    for i = 1, 40 do names[i] = bbfx.fractals.julia(8, 8, { cReal = -0.8 + i * 0.01 }) end
    local left = 0
    for _, name in ipairs(names) do if known(name) then left = left + 1 end end
    T.check("FIX-1561 quarante fractales : les trente-deux dernières restent", left == 32 and not known(names[1]) and known(names[40]), left)
    local cells, dark, light = n.generateTexture(8, 8, { kind = "worley", scale = 3 }), 255, 0
    for i = 0, 63 do local v = (bbfx.frameBuffer.getPixel(cells, i % 8, i // 8)); dark, light = math.min(dark, v), math.max(light, v) end
    T.check("FIX-1562 les cellules vont du sombre au clair", dark < 60 and light > 200, dark .. " à " .. light)

    -- Images partagées : la dernière poignée emporte la texture, pas la première.
    local folder = T.tmp("images")
    T.remove_folder(folder); T.make_folder(folder)
    local one, two = bbfx.images.load(plain(folder .. "/i_1.tga", 255, 0, 0)), bbfx.images.load(folder .. "/i_1.tga")
    one.release(); one.release()
    T.check("FIX-1563 une image montrée deux fois reste après le premier départ", known(two.getTextureName()))
    two.release()
    T.check("FIX-1564 et part avec le second", not known(two.getTextureName()))
    plain(folder .. "/i_2.tga", 0, 255, 0)
    write(folder .. "/a.gif", "GIF89a\1\0\1\0\x80\0\0\0\0\0\xFF\xFF\xFF" .. "\x21\xF9\4\0\10\0\0\0" .. "\x2C\0\0\0\0\1\0\1\0\0\2\2\x44\1\0"
        .. "\x21\xF9\4\0\10\0\0\0" .. "\x2C\0\0\0\0\1\0\1\0\0\2\2\x4C\1\0" .. "\x3B")
    for i, load in ipairs({ function() return bbfx.sequences.loadSequence(folder, "i_%d.tga", 1, 2) end, function() return bbfx.sequences.loadGif(folder .. "/a.gif") end }) do
        local first, second = load(), load()
        local count, name = second.frameCount(), second.getTextureName()
        first = nil; forget()
        T.check("FIX-156" .. (4 + i) .. " une animation rechargée garde ses images", count == 2 and known(name), count .. " " .. name)
        second = nil; forget()
        T.check("FIX-156" .. (6 + i) .. " oubliée partout, elle les rend", not known(name), name)
    end
    T.remove_folder(folder)
    -- Une vidéo ouverte par un script s'en va avec lui.
    local clip = bbfx.TheoraClip("resources/video/bombe.ogg")
    local texture = clip:getMaterialName():gsub("_mat$", "")
    local there = known(texture)
    clip = nil; forget()
    T.check("FIX-1571 une vidéo oubliée par son script rend sa texture", there and not known(texture), texture)
    if bbfx.media.ffmpegAvailable() then
        local gone = 0
        for _ = 1, 3 do
            local clip = bbfx.media.openVideo("resources/video/bombe.ogg", { width = 64, height = 64 })
            local name = clip.getTextureName()
            local there = name ~= "" and known(name)
            clip.close()
            if there and not known(name) then gone = gone + 1 end
        end
        T.equal("FIX-1569 une vidéo fermée rend sa texture", gone, 3)
    else
        print("  (pas de ffmpeg sur ce PC : FIX-1569 n'est pas joué)")
    end
end

local function speed()
    local n, from = bbfx.noise.simplex2D, dbg.steady()
    for i = 1, 100000 do n(i * 0.01, i * 0.02, 7) end
    local took = dbg.steady() - from
    T.timed("FIX-1570 cent mille points de bruit en moins d'un quart de seconde", took < 0.25, took)
end

-- ── Textures de rendu ───────────────────────────────────────────────────────

local function targets()
    dbg.new(); T.wait(4)
    local g = bbfx.geometry
    local orange, blue = plain(T.tmp("orange.tga"), 255, 128, 0), plain(T.tmp("bleu.tga"), 0, 0, 255)
    local pictures = { bbfx.images.load(orange), bbfx.images.load(blue) }
    local faces = { 0, 1, 2, 0, 2, 3 }
    g.createMesh("fix_mur_a", wall(20), faces, bbfx.texturedMaterial(pictures[1].getTextureName()))
    g.createMesh("fix_mur_b", wall(-20), faces, bbfx.texturedMaterial(pictures[2].getTextureName()))
    for _, name in ipairs({ "a", "b" }) do
        dbg.create("SceneObjectNode", "mur_" .. name); T.wait(3)
        dbg.set_param("mur_" .. name, "mesh_file", "fix_mur_" .. name)
    end
    T.wait(6)
    local function centre(rt)
        rt.update()
        local all, size = rt.readPixels(), rt.getWidth()
        local at = (rt.getHeight() // 2 * size + size // 2) * 4
        return { all[at + 1], all[at + 2], all[at + 3], all[at + 4] }
    end
    local function name(c) return c[1] > c[3] + 60 and "orange" or c[3] > c[1] + 60 and "bleu" or table.concat(c, ",") end
    local with = bbfx.renderTexture.create("fix_rt", 64, 64)
    T.check("FIX-1580 la texture suit la caméra", with.setCamera("MainCamera"))
    local seen = centre(with)
    T.check("FIX-1581 readPixels donne rouge, vert, bleu, opacité", seen[1] > 200 and seen[2] > 60 and seen[2] < 200 and seen[3] < 60 and seen[4] == 255, table.concat(seen, ","))
    local r, v, b = bbfx.frameBuffer.getPixel("fix_rt", 32, 32)
    T.equal("FIX-1582 et getPixel dit pareil", table.concat({ r, v, b }, ","), table.concat({ seen[1], seen[2], seen[3] }, ","))

    -- Avec un tampon de profondeur, le plus proche couvre ; sans lui, le dernier dessiné, où qu'il soit.
    local without = bbfx.renderTexture.create("fix_rt_sans", 64, 64, { depthBuffer = false })
    without.setCamera("MainCamera")
    local near = { name(centre(with)), name(centre(without)) }
    g.updateVertices("fix_mur_a", wall(-20)); g.updateVertices("fix_mur_b", wall(20)); T.wait(2)
    local far = { name(centre(with)), name(centre(without)) }
    T.equal("FIX-1583 avec profondeur, le plus proche", near[1] .. " puis " .. far[1], "orange puis bleu")
    T.check("FIX-1584 sans profondeur, le même dans les deux cas", near[2] == far[2] and near[2]:match("%a"), near[2] .. " puis " .. far[2])
    without.release()

    -- Une texture refaite sous le même nom se montre.
    local material = bbfx.texturedMaterial("fix_rt")
    with = bbfx.renderTexture.create("fix_rt", 32, 32)
    with.setCamera("MainCamera"); with.update()
    dbg.create("FullscreenOverlayNode", "ecran"); T.wait(3)
    dbg.set_param("ecran", "material", bbfx.texturedMaterial("fix_rt")); T.wait(6)
    dbg.delete("mur_a"); dbg.delete("mur_b"); T.wait(4)
    local stats = dbg.image_stats()
    T.check("FIX-1585 une texture refaite sous le même nom se montre", stats and stats.mean > 15, stats and stats.mean)
    dbg.delete("ecran"); T.wait(4)

    -- Une forme agrandie à la main reste visible quand son départ est hors du champ.
    dbg.create("SceneObjectNode", "grand"); T.wait(3)
    g.createMesh("fix_grand", shape({ { -9000, 0, 0 }, { -8999, 0, 0 }, { -8999, 1, 0 }, { -9000, 1, 0 } }), faces, bbfx.texturedMaterial(pictures[1].getTextureName()))
    dbg.set_param("grand", "mesh_file", "fix_grand"); T.wait(4)
    local before = dbg.image_stats().mean
    g.updateVertices("fix_grand", wall(0)); T.wait(3)
    local after = dbg.image_stats().mean
    T.check("FIX-1586 une forme agrandie par updateVertices reste à l'image", after > before + 20, before .. " puis " .. after)
    dbg.delete("grand"); T.wait(3)

    -- La texture carrée ne déforme ni l'image principale, ni ce qu'elle montre.
    dbg.create("SceneObjectNode", "carre"); T.wait(3)
    g.createMesh("fix_carre", wall(0, 30, 30), faces, bbfx.texturedMaterial(pictures[1].getTextureName()))
    dbg.set_param("carre", "mesh_file", "fix_carre"); T.wait(6)
    dbg.image_change()
    with.setCamera("MainCamera"); with.update(); T.wait(3)
    T.check("FIX-1587 l'image principale ne bouge pas", dbg.image_change() < 0.5)
    with.release()
    with = bbfx.renderTexture.create("fix_rt", 128, 128)
    with.setCamera("MainCamera"); with.update()
    local all, wide, high = with.readPixels(), 0, 0
    local function lit(x, y) return all[(y * 128 + x) * 4 + 1] > 128 end
    for i = 0, 127 do if lit(i, 64) then wide = wide + 1 end; if lit(64, i) then high = high + 1 end end
    T.check("FIX-1588 un carré vu de face reste un carré", wide > 10 and math.abs(wide - high) <= math.max(3, wide * 0.15), wide .. " sur " .. high)
    -- Le carré monte : seule la moitié haute est orange, et c'est la première lue.
    g.updateVertices("fix_carre", shape({ { -900, 0, 0 }, { 900, 0, 0 }, { 900, 900, 0 }, { -900, 900, 0 } })); T.wait(2)
    with.update(); all = with.readPixels()
    T.check("FIX-1590 readPixels commence en haut", lit(64, 2) and not lit(64, 125), all[(2 * 128 + 64) * 4 + 1] .. " puis " .. all[(125 * 128 + 64) * 4 + 1])
    with.release()
    T.check("FIX-1589 rendue, elle n'existe plus", not known("fix_rt"))
    for _, picture in ipairs(pictures) do picture.release() end
    os.remove(orange); os.remove(blue)
    T.clear()
end

-- ── Un autre Studio, qui se ferme ───────────────────────────────────────────

local function closing()
    local folder, script = T.tmp("studio_ferme"), T.tmp("ferme.lua")
    T.remove_folder(folder); T.make_folder(folder)
    write(script, [[
        dofile("lua/demos/demo_studio.lua")
        local n = 0
        bbfx.tempo.onSubdivision(4, function() n = n + 1; if n == 2 then error("faute du rappel") end; if n > 6 then dbg.quit(0) end end)
        bbfx.osc.on("/essai", function() end)
        for _ = 1, 20 do bbfx.TcpServer(0, 1, "127.0.0.1") end
        kept = { bbfx.InputRecorder(), bbfx.StdinReader }
        collectgarbage(); collectgarbage()]])
    local port = tostring((tonumber(os.getenv("BBFX_COMMAND_PORT") or "") or 33600) + 9000)
    local ok, _, code = T.other_studio(folder, script, folder .. "/journal.txt", { BBFX_COMMAND_PORT = port })
    local log = read(folder .. "/journal.txt") or ""
    T.check("FIX-1595 fermé avec des abonnements en cours, il finit bien", ok and code == 0, tostring(code) .. " " .. log:sub(-300))
    T.check("FIX-1596 l'erreur d'un rappel dit d'où elle vient", has(log, "bbfx.tempo.onSubdivision") and has(log, "faute du rappel"), log:sub(-600))
    T.remove_folder(folder); os.remove(script)
end

--- Un plugin nomme ses fichiers comme il veut : le tri des programmes d'OGRE, par le début du nom, ne vaut que pour ce qui est livré.
local function shaders()
    local id = "essais.verre"
    local frag = "#version 330 core\nin vec2 oUv0; out vec4 c;\nvoid main() { c = vec4(oUv0, 0.0, 1.0); }\n"
    write(install(id, "return {}") .. "/Glass_essai.frag", frag)
    T.check("FIX-2297 le plugin démarre", bbfx.plugin.enable(id), why(id)); T.wait(6)
    dbg.assistant.settings { other_programs = true } T.wait(2)
    local ticket = dbg.tool("find_content", { text = "Glass_essai", kind = "shader" })
    T.wait_until(function() return dbg.tool_reply(ticket) ~= nil end, 600)
    dbg.assistant.settings { other_programs = false }
    T.check("FIX-2298 son shader « Glass… » est proposé", has((dbg.tool_reply(ticket) or {}).text or "", "Glass_essai.frag"), (dbg.tool_reply(ticket) or {}).text)
    bbfx.plugin.uninstall(id); T.wait(4)
end

local all = T.parts {
    { "Requêtes et téléchargements", web },
    { "Catalogue", catalogue },
    { "Publication", publication },
    { "Rechargement des plugins", reloading },
    { "Fonctions confiées par un plugin", callbacks },
    { "Bac à sable", sandbox },
    { "Tempo, timeline, OSC et graphe", language },
    { "Formes, bruits et images", shapes },
    { "Vitesse des bruits", speed, timed = true },
    { "Textures de rendu", targets },
    { "Shaders d'un plugin", shaders },
    { "Fermeture", closing },
}
return function()
    all()
    if open then bbfx.http.getSync(SITE .. "/stop", 5); T.remove_folder(PAGES) end
end
