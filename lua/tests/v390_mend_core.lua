-- v390_mend_core.lua — défauts d'avant la 3.9 corrigés dans le cœur : cache de fichiers, pistes et images clés, graphe,
-- nœuds de script, langues, shaders (FIX-1000 à FIX-1199).
--
-- Les adresses visées sont à 127.0.0.x : rien ne sort de ce PC.

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120) end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end
local function has(text, part) return text ~= nil and text:find(part, 1, true) ~= nil end
local function press(key, ctrl) dbg.press(key, ctrl and "ctrl" or nil); T.wait(3) end

-- ── Le cache de fichiers ──────────────────────────────────────────────────

local NOWHERE = "https://127.0.0.1:1/rien"          -- aucun service à ce port : la demande échoue tout de suite

--- Range un texte dans le cache, sous l'empreinte `hash`, à défaut la sienne. Rend l'empreinte et le chemin.
local function stored(text, hash)
    local draft = tmp("contenu.bin")
    write(draft, text)
    hash = hash or bbfx.assets.compute_sha256(draft)
    os.remove(draft)
    local path = bbfx.assets.cache_path(hash)
    T.make_folder((path:gsub("[/\\][^/\\]*$", "")))
    write(path, text)
    return hash, path
end

local function cache()
    local assets = bbfx.assets
    local wrong = {}
    for _, hash in ipairs({ "", "ab", ("0"):rep(63), ("0"):rep(65), ("0"):rep(63) .. "g", "../../" .. ("a"):rep(58), "C:/Windows/" .. ("a"):rep(53) }) do
        if assets.cache_path(hash) ~= "" or assets.is_cached(hash) then wrong[#wrong + 1] = hash end
    end
    T.equal("FIX-1000 ce qui n'est pas une empreinte ne donne aucun chemin", table.concat(wrong, " "), "")
    T.equal("FIX-1001 en majuscules, la même empreinte", assets.cache_path(("AB"):rep(32)), assets.cache_path(("ab"):rep(32)))
    assets.is_cached("ee" .. ("0"):rep(62)); assets.cache_path("ee" .. ("0"):rep(62))
    T.check("FIX-1002 demander ne crée aucun dossier", not has(" " .. table.concat(T.names_in(assets.cache_root()), " ") .. " ", " ee "))

    local path, why = assets.download(NOWHERE, "../../../dehors")
    T.check("FIX-1003 une fausse empreinte est refusée", path == "" and has(why, "64 hexadecimal digits"), why)
    path, why = assets.download("http://127.0.0.1:1/rien", ("0"):rep(64))
    T.check("FIX-1004 une adresse sans https aussi", path == "" and has(why, "HTTPS"), why)

    local hash, file = stored("un contenu juste " .. os.time())
    path, why = assets.download(NOWHERE, hash)
    T.check("FIX-1005 un contenu déjà là est rendu sans rien demander", path == file and why == "", tostring(path) .. " | " .. tostring(why))
    local cut = ("5c"):rep(32)
    _, file = stored("un contenu coupé", cut)
    path, why = assets.download(NOWHERE, cut)
    T.check("FIX-1006 un contenu coupé n'est pas pris pour bon", path == "" and why ~= "", tostring(path) .. " | " .. tostring(why))
    T.check("FIX-1007 et il quitte le cache", not assets.is_cached(cut) and read(file) == nil and read(file .. ".part") == nil)

    -- Avec une fonction : l'appel rend la main, la réponse vient entre deux images, même demandée depuis une coroutine finie.
    local answers = {}
    local given = select("#", assets.download(NOWHERE, hash, function(p, e) answers.good = { p, e } end))
    T.check("FIX-1008 avec une fonction, l'appel n'attend pas", given == 0 and answers.good == nil)
    coroutine.wrap(function() assets.download(NOWHERE, cut, function(p, e) answers.bad = { p, e } end) end)()
    assets.download(NOWHERE, "faux", function() answers.told = true; error("dans la fonction") end)
    collectgarbage()
    T.wait_until(function() return answers.good and answers.bad and answers.told end, 900)
    T.check("FIX-1009 elle reçoit le chemin", answers.good and answers.good[1] == assets.cache_path(hash) and answers.good[2] == "", answers.good and answers.good[2])
    T.check("FIX-1010 ou l'erreur", answers.bad and answers.bad[1] == "" and answers.bad[2] ~= "", answers.bad and answers.bad[2])
    T.check("FIX-1011 une erreur dans la fonction n'arrête rien", answers.told)
    os.remove(assets.cache_path(hash))
end

local function silent()
    -- Un serveur qui accepte sans répondre occupe le fil du réseau : celui qui attendait n'attend plus quand la réponse vient.
    local port, script, ready = tonumber(os.getenv("BBFX_MEND_PORT") or "") or 47811, tmp("muet.py"), tmp("muet.pret")
    write(script, ([[
import socket, time
door = socket.socket(); door.bind(('127.0.0.1', %d)); door.listen(5)
open(r'%s', 'w').close()
time.sleep(8)
]]):format(port, ready))
    os.remove(ready)
    if T.linux then os.execute(('python3 -B "%s" > /dev/null 2>&1 &'):format(script)) else os.execute(('start "" /b python -B "%s" > nul 2>&1'):format(script)) end
    if not T.check("FIX-1014 le serveur muet est là", T.wait_until(function() return read(ready) ~= nil end, 900)) then return end
    local address, late = ("https://127.0.0.1:%d/muet"):format(port), nil
    bbfx.assets.download(address, ("1a"):rep(32), function(_, why) late = why end)
    local from = dbg.steady()
    local path, why = dbg.asset_wait(address, ("2b"):rep(32), 1)
    local took = dbg.steady() - from
    T.check("FIX-1015 l'attente s'arrête au bout de la patience donnée", path == "" and why == "Download timeout" and took < 4, string.format("%s en %.1f s", why, took))
    T.check("FIX-1016 le serveur parti, la première demande a sa réponse", T.wait_until(function() return late ~= nil end, 1800), late)
    T.wait(180)                         -- la seconde arrive à son tour, pour quelqu'un qui n'attend plus
    os.remove(script); os.remove(ready)
    T.equal("FIX-1017 et le Studio continue", #dbg.frame_errors(), 0)
end

local function picture()
    local source = "resources/materials/textures/BeachStones.jpg"
    local hash = stored(read(source))
    local file = "essai_du_cache.jpg"
    local pack = tmp("liste.lua")
    write(pack, ('return { essai_du_cache = { file = "%s", hash_sha256 = "%s", type = "texture" } }'):format(file, hash))
    bbfx.assets.load_pack(pack)
    os.remove(pack)
    T.equal("FIX-1020 la liste connaît l'image", bbfx.assets.resolve("essai_du_cache"), file)
    T.equal("FIX-1021 une image du cache se charge par son nom", bbfx.assets.load("essai_du_cache"), file)
    reset()
    add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }); add("TextureNode", "image", { texture = file })
    dbg.link("objet", "entity", "image", "entity"); T.ready(6)
    T.equal("FIX-1022 et un objet la porte", dbg.node_error("image"), "")
    dbg.new(); T.wait(6)
    os.remove(bbfx.assets.cache_path(hash))
end

-- ── Les pistes ────────────────────────────────────────────────────────────

local function beats() return table.concat(dbg.keyframe_beats("piste", "a"), " ") end
local function at(beat) return dbg.lane_value("piste", "a", beat) end
local function shown() return dbg.get("piste", "a") end
--- Une piste neuve sur `piste.a`, avec ces images clés `{ temps, valeur }`.
local function lane(keys)
    reset()
    dbg.timeline_paused(true); dbg.seek(0)
    add("MathNode", "piste")
    for _, key in ipairs(keys) do dbg.keyframe("piste", "a", key[1], key[2]) end
    T.wait(3)
end
--- Ouvre un projet dont la seule piste, sur `piste.a`, a ces images clés, en JSON.
local function opened(keyframes)
    reset(); add("MathNode", "piste")
    local path = T.tmp("pistes.bbfx-project")
    dbg.save(path)
    dbg.json_set(path, "/automation/lanes", ([[ [{"id":"","nodeName":"piste","portName":"a","displayName":"a","hue":0,"muted":false,
        "collapsed":false,"armed":false,"minVal":0,"maxVal":10,"keyframes":%s}] ]]):format(keyframes))
    dbg.load(path); T.wait(8)
    dbg.timeline_paused(true)
    os.remove(path)
end

local function gestures()
    -- Caler : deux clés arrivent au même temps, aucune ne se perd, et l'annulation les rend.
    lane({ { 3.6, 1 }, { 3.9, 2 }, { 6.2, 5 } })
    local depth, before = dbg.undo_depth(), beats()
    dbg.select_keyframe("piste", "a", 0, 1)
    dbg.quantize(1); T.wait(2)
    T.check("FIX-1030 seules les clés choisies se calent", dbg.keyframe_beats("piste", "a")[1] == 4 and dbg.keyframe_beats("piste", "a")[2] == 4 and #dbg.keyframe_beats("piste", "a") == 3
        and math.abs(dbg.keyframe_beats("piste", "a")[3] - 6.2) < 1e-4, beats())
    T.near("FIX-1031 avant ce temps, la première", at(3.99), 1, 0.01)
    T.near("FIX-1032 dessus, la seconde", at(4), 2, 1e-4)
    T.equal("FIX-1033 un seul geste", dbg.undo_depth(), depth + 1)
    dbg.undo(); T.wait(2)
    T.equal("FIX-1034 l'annulation rend les temps", beats(), before)
    T.check("FIX-1035 et les valeurs", math.abs(at(3.6) - 1) < 1e-3 and math.abs(at(3.9) - 2) < 1e-3 and math.abs(at(6.2) - 5) < 1e-3, at(3.6) .. " " .. at(3.9) .. " " .. at(6.2))
    dbg.redo(); T.wait(2)
    T.near("FIX-1036 rejoué, le même calage", at(4), 2, 1e-4)
    dbg.undo(); T.wait(2)

    -- Sans choix, toute la piste ; et dans le désordre après calage, chaque valeur reste à sa clé.
    lane({ { 0.1, 0 }, { 0.9, 1 }, { 1.1, 2 }, { 2.1, 3 } })
    dbg.select_keyframe("piste", "a", 0, -1)
    dbg.quantize(1); T.wait(2)
    T.check("FIX-1037 sans choix, toute la piste", #dbg.keyframe_beats("piste", "a") == 4 and at(0) == 0 and math.abs(at(0.999) - 1) < 0.01 and at(1) == 2 and at(2) == 3, beats())

    -- Coller un motif bout à bout.
    lane({ { 0, 0 }, { 4, 1 } })
    before = beats()
    dbg.focus_panel("Timeline"); dbg.select_keyframe("piste", "a", 0, 1); T.wait(2)
    press("C", true); dbg.seek(4); T.wait(3); press("V", true)
    T.equal("FIX-1040 le motif se répète", #dbg.keyframe_beats("piste", "a"), 4)
    T.check("FIX-1041 et garde sa forme", math.abs(at(3) - 0.75) < 1e-3 and math.abs(at(5) - 0.25) < 1e-3 and math.abs(at(8) - 1) < 1e-3, at(3) .. " " .. at(5) .. " " .. at(8))
    dbg.undo(); T.wait(2)
    T.equal("FIX-1042 un seul Ctrl+Z le retire", beats(), before)

    -- Supprimer plusieurs clés, puis annuler.
    lane({ { 0, 0 }, { 1, 5 }, { 2, 6 }, { 3, 7 } })
    before = beats()
    dbg.focus_panel("Timeline"); dbg.select_keyframe("piste", "a", 1, 2); T.wait(2)
    press("Delete")
    T.check("FIX-1043 les deux clés choisies partent", #dbg.keyframe_beats("piste", "a") == 2 and at(3) == 7, beats())
    dbg.undo(); T.wait(2)
    T.check("FIX-1044 et reviennent", beats() == before and at(1) == 5 and at(2) == 6, beats())

    -- La plage de la piste revient avec l'annulation.
    local low, high = dbg.lane_range("piste", "a")
    dbg.keyframe("piste", "a", 5, high + 40); T.wait(2)
    local _, wide = dbg.lane_range("piste", "a")
    T.check("FIX-1045 une valeur hors de la plage l'agrandit", wide >= high + 40, wide)
    dbg.undo(); T.wait(2)
    local back, up = dbg.lane_range("piste", "a")
    T.check("FIX-1046 l'annulation rend la plage", back == low and up == high, back .. " à " .. up)
end

local function curves()
    opened('[{"beat":0,"value":0,"mode":"step"},{"beat":4,"value":1,"mode":"step"},{"beat":8,"value":2,"mode":"step"}]')
    T.check("FIX-1050 en palier, une clé compte dès son temps", at(3.9) == 0 and at(4) == 1 and at(7.9) == 1 and at(8) == 2, at(3.9) .. " " .. at(4) .. " " .. at(8))
    dbg.seek(4); T.wait(4)
    T.equal("FIX-1051 et dans l'image", shown(), 1)

    opened('[{"beat":8,"value":1,"mode":"linear"},{"beat":0,"value":0,"mode":"linear"}]')
    local order = dbg.keyframe_beats("piste", "a")
    T.check("FIX-1052 des clés dans le désordre se rangent", #order == 2 and order[1] == 0 and order[2] == 8, beats())
    T.near("FIX-1053 et se lisent bien", at(4), 0.5, 1e-4)

    for _, word in ipairs({ "Step", "STEP", "step" }) do
        opened(('[{"beat":0,"value":0,"mode":"%s"},{"beat":8,"value":1,"mode":"linear"}]'):format(word))
        T.equal("FIX-1054 l'allure « " .. word .. " »", at(4), 0)
    end
    for _, word in ipairs({ "ease_in", "EaseIn", "ease-in" }) do
        opened(('[{"beat":0,"value":0,"mode":"%s"},{"beat":8,"value":1,"mode":"linear"}]'):format(word))
        T.check("FIX-1055 l'allure « " .. word .. " »", at(4) < 0.4, at(4))
    end
    opened('[{"beat":0,"value":0,"mode":"doucement"},{"beat":8,"value":1,"mode":"linear"}]')
    T.near("FIX-1056 une allure inconnue reste une ligne droite", at(4), 0.5, 1e-4)

    -- Des poignées abîmées arrêtaient BBFx : le projet est refusé, sa partie nommée, et la scène ouverte reste.
    for _, handles in ipairs({ "[]", "[1]", '["a","b"]' }) do
        dbg.toast_clear()
        opened(('[{"beat":0,"value":0,"mode":"bezier","tangentIn":%s,"tangentOut":%s},{"beat":8,"value":1,"mode":"linear"}]'):format(handles, handles))
        T.check("FIX-1057 des poignées abîmées " .. handles .. " : refusé, et dit", T.exists("piste") and dbg.toast_showing("automation: "))
    end
    reset()
end

local function handle()
    opened('[{"beat":0,"value":0,"mode":"linear"},{"beat":8,"value":5,"mode":"bezier","tangentIn":[-2,0],"tangentOut":[2,0]},{"beat":16,"value":5,"mode":"linear"}]')
    dbg.focus_panel("Timeline"); dbg.select_keyframe("piste", "a", 1); T.wait(4)
    local x, y = dbg.lane_point("piste", "a", 10, 5)
    if not T.check("FIX-1060 la poignée est à l'écran", x ~= nil and dbg.on_panel("Timeline", x, y), tostring(x) .. ", " .. tostring(y)) then return end
    local depth, middle = dbg.undo_depth(), at(12)
    dbg.mouse(x, y, false); T.wait(2); dbg.mouse(x, y, true); T.wait(2); dbg.mouse(x, y, false); T.wait(3)
    T.equal("FIX-1061 un simple clic n'ajoute rien à l'historique", dbg.undo_depth(), depth)
    T.wait(30)
    dbg.select_keyframe("piste", "a", 1); T.wait(2)
    local _, top = dbg.lane_point("piste", "a", 10, 9)
    dbg.mouse(x, y, false); T.wait(2); dbg.mouse(x, y, true); T.wait(2)
    for i = 1, 6 do dbg.mouse(x, y + (top - y) * i / 6, true); T.wait(1) end
    dbg.mouse(x, top, false); T.wait(3)
    T.check("FIX-1062 tirée vers le haut, elle change la courbe", at(12) > middle + 0.2 and dbg.undo_depth() == depth + 1, middle .. " puis " .. at(12) .. ", " .. dbg.undo_depth() - depth .. " geste")
    dbg.undo(); T.wait(2)
    T.near("FIX-1063 et l'annulation la rend", at(12), middle, 1e-4)
end

local function paused()
    lane({ { 0, 0 } })
    dbg.seek(4); T.wait(4)
    dbg.keyframe("piste", "a", 4, 0.7); T.wait(3)
    T.near("FIX-1070 en pause, une clé posée sous la tête se voit", shown(), 0.7, 1e-4)
    dbg.set("piste", "a", 0.2); T.wait(10)
    T.near("FIX-1071 un réglage fait à la main reste", shown(), 0.2, 1e-4)
    dbg.undo(); T.wait(3)
    T.near("FIX-1072 annuler la clé se voit aussi", shown(), 0, 1e-4)
    dbg.redo(); T.wait(3)
    T.near("FIX-1073 et la rétablir", shown(), 0.7, 1e-4)

    -- Un nœud rallumé par une piste est déjà à sa place : il recevait ses valeurs une image trop tard.
    lane({ { 0, 0 }, { 4, 5 } })
    dbg.keyframe("piste", "enabled", 0, 0); dbg.keyframe("piste", "enabled", 3.9, 0); dbg.keyframe("piste", "enabled", 4, 1); T.wait(2)
    dbg.seek(1); T.wait(4)
    T.equal("FIX-1074 la piste l'éteint", dbg.get("piste", "enabled"), 0)
    T.near("FIX-1075 éteint, il reçoit quand même ses valeurs", shown(), 1.25, 1e-3)
    dbg.seek(5); T.wait(4)
    T.check("FIX-1076 rallumé, il est à sa place", dbg.get("piste", "enabled") == 1 and shown() == 5, shown())
    dbg.timeline_paused(false)
end

-- ── Le graphe et les nœuds de script ──────────────────────────────────────

local function scripted()
    reset()
    -- Un code qui redemande son entrée à chaque image, comme le montrait l'aide.
    add("MathNode", "source"); dbg.set("source", "a", 7)
    local seen, calls = nil, 0
    local node = bbfx.LuaAnimationNode("demandeur", function(self)
        self:addInput("force"); self:addOutput("sortie")
        seen, calls = self:getInput("force"):getValue(), calls + 1
        self:getOutput("sortie"):setValue(seen * 2)
    end)
    node:addInput("force"); node:addOutput("sortie")
    local graph = bbfx.Animator.instance()
    graph:addNode(node); T.wait(3)
    add("MathNode", "suite")
    dbg.link("source", "out", "demandeur", "force"); dbg.link("demandeur", "sortie", "suite", "a"); T.wait(6)
    T.check("FIX-1080 une entrée redemandée garde sa valeur et son lien", seen == 7 and T.link_count("source", "out", "demandeur", "force") == 1, seen)
    T.equal("FIX-1081 une sortie aussi", dbg.get("suite", "a"), 14)
    T.graph_is_sound("FIX-1082 graphe sain")
    dbg.delete("demandeur"); T.wait(10)
    T.check("FIX-1083 supprimé, il ne laisse rien", not T.exists("demandeur") and #dbg.frame_errors() == 0)

    -- Un nœud introuvable, donné au graphe : une erreur Lua qui nomme l'appel.
    local source, wrong = graph:getNodeByName("source"), {}
    for name, action in pairs({
        addNode = function() graph:addNode(nil) end,
        addPort = function() graph:addPort(graph:getNodeByName("absent"), "out", source, "a") end,
        removeNode = function() graph:removeNode(graph:getNodeByName("absent")) end,
        setPreOp = function() graph:setPreOp(true, source:getOutput("absente"), source:getInput("a"), 1) end,
    }) do
        local ok, why = pcall(action)
        if ok or not has(tostring(why), name) then wrong[#wrong + 1] = name .. " : " .. tostring(why) end
    end
    T.equal("FIX-1085 un nœud introuvable donne une erreur qui nomme l'appel", table.concat(wrong, " | "), "")
    T.check("FIX-1086 une entrée inconnue ne relie rien", pcall(function() graph:addPort(source, "out", graph:getNodeByName("suite"), "inconnue") end))
    T.wait(10)
    T.graph_is_sound("FIX-1087 graphe sain")

    -- Un lien programmé vers une entrée qui s'en va avant l'heure.
    add("PostProcessNode", "effet", { compositor = "ASCII" })
    local input = graph:getNodeByName("effet"):getInput("char_size")
    if T.check("FIX-1090 l'effet a son entrée", input ~= nil) then
        graph:setPreOp(true, source:getOutput("out"), input, dbg.get("time", "total") + 1)
        input = nil
        dbg.set_param("effet", "compositor", "Invert"); T.wait(4)
        T.wait(120)
        T.graph_is_sound("FIX-1091 l'heure passée, graphe sain")
        T.check("FIX-1092 et rien n'est relié à cette entrée", T.link_count("source", "out", "effet", "char_size") == 0)
    end

    -- Deux nœuds de script du même nom, reliés sans être inscrits : les deux se calculent.
    reset(); add("MathNode", "cible")
    local counts = { 0, 0 }
    local target, twins = graph:getNodeByName("cible"), {}
    for i = 1, 2 do
        twins[i] = bbfx.LuaAnimationNode("jumeau", function() counts[i] = counts[i] + 1 end)
        twins[i]:addOutput("out"); graph:addPort(twins[i], "out", target, i == 1 and "a" or "b")
    end
    T.wait(10)
    T.check("FIX-1095 deux homonymes sont calculés tous les deux", counts[1] >= 8 and counts[2] >= 8, counts[1] .. " et " .. counts[2])
    for i = 1, 2 do graph:removeNode(twins[i]) end
    T.wait(4)
end

local function impossible()
    reset()
    local graph, value = bbfx.Animator.instance(), 0 / 0
    local node = bbfx.LuaAnimationNode("fautif", function(self) self:getOutput("out"):setValue(value) end)
    node:addOutput("out"); graph:addNode(node); T.wait(2)
    add("LFONode", "suite"); dbg.link("time", "dt", "suite", "frequency"); T.wait(2)
    dbg.link("fautif", "out", "suite", "amplitude"); T.wait(6)
    T.check("FIX-1100 un nombre impossible se dit sur le nœud qui le donne", has(dbg.node_error("fautif"), "impossible number"), dbg.node_error("fautif"))
    value = 1; T.wait(10)
    T.equal("FIX-1101 et plus rien une fois corrigé", dbg.node_error("fautif") .. dbg.node_error("suite"), "")
    dbg.delete("fautif"); T.wait(4)
end

local function shader()
    reset()
    add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }); add("LightNode", "lampe"); add("ShaderFxNode", "effet")
    dbg.link("objet", "entity", "effet", "entity"); T.ready(4)
    local path = T.tmp("shader.bbfx-project")
    dbg.save(path)
    -- Un programme de points, donné comme programme de couleur : la carte le refuse.
    local text, count = read(path):gsub('("frag_shader"[^}]-")[%w_]+%.frag"', '%1inflate.vert"')
    if not T.check("FIX-1110 le projet nomme son shader", count >= 1, count) then return end
    write(path, text)
    local log = os.getenv("BBFX_USER_DIR") .. "/settings/bbfx.log"
    local function refused() local _, n = (read(log) or ""):gsub("no supportable Techniques", ""); return n end
    local before = refused()
    dbg.load(path); T.wait(120)
    os.remove(path)
    T.check("FIX-1111 le nœud dit quel shader ne se compile pas", has(dbg.node_error("effet"), "inflate.vert"), dbg.node_error("effet"))
    T.check("FIX-1112 le journal ne se remplit pas à chaque image", refused() - before <= 6, refused() - before .. " lignes en 120 images")
    reset()
end

-- ── Les langues ───────────────────────────────────────────────────────────

local function spoken()
    local id, language = "essais.traduit", dbg.language()
    local dir = tmp("plugin_traduit")
    T.make_folder(dir .. "/lang")
    write(dir .. "/manifest.json", bbfx.json.encode({
        id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
        description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = {},
    }))
    write(dir .. "/init.lua", "return {}")
    write(dir .. "/lang/fr.json", '{ "texts": { "A text of the test plugin": "Un texte du plugin", "Save": "Sauver" } }')
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local done = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    if not T.check("FIX-1120 le plugin s'installe", done.ok, done.error) then return end
    dbg.language("fr")
    local wrong = 0
    for _ = 1, 20 do
        bbfx.plugin.enable(id)
        if dbg.tr("A text of the test plugin") ~= "Un texte du plugin" or dbg.tr("Save") ~= "Enregistrer" then wrong = wrong + 1 end
        bbfx.plugin.disable(id)
        if dbg.tr("A text of the test plugin") ~= "A text of the test plugin" or dbg.tr("Save") ~= "Enregistrer" then wrong = wrong + 1 end
    end
    T.equal("FIX-1121 vingt fois allumé puis éteint : ses textes et ceux de BBFx sont justes", wrong, 0)
    bbfx.plugin.enable(id)
    bbfx.plugin.uninstall(id)
    T.equal("FIX-1122 désinstallé, il ne laisse aucun texte", dbg.tr("A text of the test plugin"), "A text of the test plugin")
    dbg.language(language)
end

return T.parts({
    { "Cache", cache },
    { "Serveur muet", silent },
    { "Image du cache", picture },
    { "Gestes sur les images clés", gestures },
    { "Allures", curves },
    { "Poignée", handle },
    { "Pause et rallumage", paused },
    { "Nœuds de script", scripted },
    { "Nombre impossible", impossible },
    { "Shader refusé", shader },
    { "Plugin traduit", spoken },
})
