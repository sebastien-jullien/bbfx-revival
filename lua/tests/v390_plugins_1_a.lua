-- v390_plugins_1_a.lua — défauts d'avant la 3.9 corrigés dans les modules Lua : JSON, partition écrite, nœuds de temps, écriture
-- des effets, et modules du moteur seul (FIX-3600 à FIX-3649).

local T = require "tests.harness"

local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120) end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for port, value in pairs(values or {}) do dbg.set(name, port, value) end
    T.wait(2)
end
--- Le regroupement des bandes seul : créé par le catalogue, il viendrait avec un analyseur qui écrirait ses entrées.
local function bands(first)
    require("studio_nodes").BandSplitNode("bandes")
    dbg.set("bandes", "smoothing", 0.99); dbg.set("bandes", "band_0", first)
    T.wait(2)
end

-- ── JSON ──────────────────────────────────────────────────────────────────

local function tables()
    local loop = {} loop.me = loop
    T.check("FIX-3600 une table qui se contient est refusée", not pcall(bbfx.json.encode, loop) and not pcall(bbfx.score.build, { { "Un", scene = loop } }))
    T.equal("FIX-3601 cent mille crochets n'arrêtent rien", bbfx.json.decode(("["):rep(100000) .. ("]"):rep(100000)), nil)
    local deep = {} local at = deep for _ = 1, 60 do at.a = {} at = at.a end
    T.check("FIX-3602 soixante étages passent", bbfx.json.decode(bbfx.json.encode(deep)) ~= nil)
    T.check("FIX-3603 un entier trop grand pour Lua ne devient pas négatif", bbfx.json.decode("18446744073709551615") > 1.8e19)
end

-- ── Nœuds de temps ────────────────────────────────────────────────────────

local function restarts()
    reset()
    add("RampNode", "rampe", { rate = 0.1, target = 1 })
    add("EnvelopeFollowerNode", "enveloppe", { attack = 2, ["in"] = 1 })
    bands(3)
    local function pass()
        T.wait(60)      -- du direct : chaque nœud s'éloigne de son départ
        dbg.replay(0); T.frames(4)
        local seen = { dbg.get("rampe", "out"), dbg.get("enveloppe", "out"), dbg.get("bandes", "low") }
        dbg.replay()
        return seen
    end
    local first, second = pass(), pass()
    T.near("FIX-3605 une partie rejouée : la rampe part de la valeur visée", first[1], 1, 0.0001)
    T.check("FIX-3606 l'enveloppe repart de zéro", first[2] < 0.2, first[2])
    T.near("FIX-3607 les bandes partent du son lui-même", first[3], 1, 0.0001)
    T.equal("FIX-3608 deux passages, mêmes valeurs", table.concat(second, " "), table.concat(first, " "))
end

local function ramps()
    reset()
    add("RampNode", "rampe", { rate = 0.001 })
    dbg.set("rampe", "target", 0.0009); T.frames(3)
    T.check("FIX-3609 la rampe garde sa vitesse tout près de la cible", dbg.get("rampe", "out") < 0.0008, dbg.get("rampe", "out"))
end

local function held()
    reset()
    add("EnvelopeFollowerNode", "enveloppe", { ["in"] = 0.8 })
    local function out() return dbg.get("enveloppe", "out") end
    T.wait_until(function() return out() > 0.7999 end)
    local low, high = 1, 0
    for _ = 1, 30 do T.frames(1) low, high = math.min(low, out()), math.max(high, out()) end
    T.near("FIX-3610 un signal tenu ne tremble pas", high - low, 0, 0.0001)
    dbg.set("enveloppe", "in", 0.5)
    low = 1
    for _ = 1, 60 do T.frames(1) low = math.min(low, out()) end
    T.near("FIX-3611 la descente s'arrête au signal", low, 0.5, 0.0001)
end

local function rates()
    reset()
    bands(0)
    local function second(perSecond)
        dbg.set("bandes", "band_0", 0); dbg.replay(0, perSecond); T.frames(3)
        dbg.set("bandes", "band_0", 3); T.frames(perSecond)
        local low = dbg.get("bandes", "low")
        dbg.replay()
        return low
    end
    local slow, fast = second(30), second(144)
    T.near("FIX-3612 le même adoucissement à 30 et à 144 images par seconde", slow, fast, 0.03)
    T.near("FIX-3613 et celui d'avant à 60", second(60), 0.4528, 0.02)
end

-- ── Écriture des effets ───────────────────────────────────────────────────

local function drives()
    local fx = require("show").new("essai")
    fx:add("LFONode", "onde"); fx:add("SceneObjectNode", "boule"); fx:knobs({ { "Energy", 0.5 } })
    fx:drive("onde.out", "boule.position.y", 40)
    fx:drive("controls.energy", "boule.position.x", 10, 5)
    local function settings(id) for _, node in ipairs(fx.nodes) do if node.id == id then return node.settings end end end
    T.equal("FIX-3615 une onde multipliée passe entière", settings("x boule position y").clamp, false)
    T.equal("FIX-3616 un curseur garde ses bornes", settings("x boule position x").clamp, nil)
    local ok, why = pcall(fx.drive, fx, "onde.out", "boule.position.y", 2)
    T.check("FIX-3617 une seconde conduite de la même entrée se dit", not ok and why:find("boule.position.y", 1, true) ~= nil, why)
end

-- ── Partition écrite ──────────────────────────────────────────────────────

local function score()
    reset()
    local function refused(word, ...)
        local ok, why = pcall(bbfx.score.build, ...)
        return not ok and tostring(why):find(word, 1, true) ~= nil, tostring(why)
    end
    local ok, why = pcall(bbfx.score.write, { { "Un" } }, { { "blackout" } })
    T.check("FIX-3620 une section et un repère sans autre champ", ok, why); T.wait(3)
    local before = bbfx.json.encode(dbg.score_json())
    local again = pcall(assert(load(bbfx.score.text()))); T.wait(3)
    T.check("FIX-3621 le texte de la partition la redonne", again and bbfx.json.encode(dbg.score_json()) == before)
    T.check("FIX-3622 aucun motif : une table vide", (pcall(bbfx.score.build, { { "Un", patterns = {} } })))
    T.check("FIX-3623 un champ inconnu dans un plan se dit", refused("beat", { { "Un", shots = { { "face", beat = 3 } } } }))
    local list = { { "Un", bars = 2 }, { "Deux", bars = 2 } }
    list[10], list[11] = { "Dix", bars = 2 }, { "Onze", bars = 2 }
    local names = {}
    for _, section in ipairs(bbfx.score.build(list).sections) do names[#names + 1] = section.name end
    T.equal("FIX-3624 une liste trouée garde son ordre", table.concat(names, " "), "Un Deux Dix Onze")
    T.check("FIX-3625 une demi-mesure se dit", refused("whole number", { { "Un", bars = 7.5 } }))
    T.check("FIX-3626 un mot à la place d'un nombre se dit, avec sa ligne", refused("section 2", { { "Un" }, { "Deux", bars = "huit" } }))
    local built = bbfx.score.build({ { "Chorus" } }, { { "blackout", section = dbg.tr("Chorus") } })
    T.equal("FIX-3627 un repère garde le nom écrit de sa section", built.cues[1].section, "Chorus")
    T.check("FIX-3628 des sections nommées par leur clé se disent", refused("a list is expected", { Un = { bars = 4 } }))
end

-- ── Modules du moteur seul ────────────────────────────────────────────────

local function takes()
    reset()
    require "recorder"
    require "player"
    local function clocks(prefix)
        local count = 0
        for _, name in ipairs(bbfx.Animator.instance():getNodeNames()) do if name:sub(1, #prefix) == prefix then count = count + 1 end end
        return count
    end
    local file = T.tmp("prise.bbfx-session")
    for _ = 1, 3 do record(file); T.wait(3); stoprecord() end
    T.equal("FIX-3630 trois prises, une seule horloge", clocks("recorder/"), 1)
    for _ = 1, 2 do replay(file); T.wait(3); stopreplay() end
    T.equal("FIX-3631 deux relectures, une seule horloge", clocks("player/"), 1)
    T.equal("FIX-3632 un fichier impossible à ouvrir n'est pas annoncé", record(T.tmp("dossier_absent/prise.bbfx-session")), nil)
    reset()
    record(file); T.wait(3); stoprecord()
    T.equal("FIX-3633 après une scène vidée, l'horloge revient", clocks("recorder/"), 1)
    record(file, { 114 }); T.wait(3); dbg.press("k"); dbg.press("r"); T.wait(40); stoprecord()
    local kept = io.open(file):read("a")
    T.check("FIX-3634 une touche pressée entre dans la prise, son relâchement aussi", kept:find('"code":107,"state":"press"', 1, true) and kept:find('"code":107,"state":"release"', 1, true), kept)
    T.check("FIX-3634 pas celle qui conduit la prise", not kept:find('"code":114', 1, true), kept)
    T.check("FIX-3634 les battements y sont", kept:find('"type":"beat"', 1, true), kept)
    local keys, seen = bbfx.InputManager.instance():getKeyboard(), false
    replay(file)
    T.wait_until(function() seen = seen or keys:wasKeyPressed(107); return seen end, 120)
    T.check("FIX-3635 la relecture refait le geste", seen)
    T.wait(60)
    T.check("FIX-3635 et ne laisse rien d'enfoncé", not keys:isKeyDown(107))
    stopreplay()
    os.remove(file)
end

local function turning()
    require "animation"
    local half = math.sqrt(0.5)
    local seen
    local animation = Animation:new()
    -- Un quart de tour, écrit avec les quatre signes opposés : le chemin le plus court reste le même.
    animation:addFrames({ length = 1, rotate = Ogre.Quaternion(1, 0, 0, 0) }, { length = 1, rotate = Ogre.Quaternion(-half, 0, -half, 0) })
    animation:create()
    animation._time = 0.5
    local ok, why = pcall(animation._sample, animation, { setOrientation = function(_, turn) seen = turn end })
    T.check("FIX-3635 une animation qui tourne se calcule", ok, why)
    T.near("FIX-3636 à mi-chemin d'un quart de tour : 45 degrés", seen and math.deg(2 * math.acos(math.min(1, math.abs(seen.w)))) or 0, 45, 0.1)
end

local function graphs()
    reset()
    require "declarative"
    local function node(name, input)
        local made = bbfx.LuaAnimationNode(name, function() end)
        made:addInput(input); made:addOutput("out")
        bbfx.Animator.instance():addNode(made)
        return made
    end
    local from, to, other = node("essai_a", "in"), node("essai_b", "position.y"), node("essai_c", "position.y")
    build({ nodes = { { name = "a", type = "existing", ref = from }, { name = "b", type = "existing", ref = to } }, links = { { from = "a.out", to = "b.position.y" } } })
    T.equal("FIX-3638 build relie une entrée à point", T.link_count("essai_a", "out", "essai_b", "position.y"), 1)
    local group = SubgraphNode:new("essai"):addNode(from, "a"):addNode(other, "c")
    group:link("a.out", "c.position.y")
    T.equal("FIX-3639 un groupe aussi", T.link_count("essai_a", "out", "essai_c", "position.y"), 1)
    local ok, why = pcall(group.link, group, "a.out", "absent.in")
    T.check("FIX-3640 un lien vers rien se dit", not ok and why:find("absent", 1, true) ~= nil, why)
    reset()
end

local function textures()
    require "textureset"
    T.check("FIX-3642 une liste de textures vide ne lève rien", TextureCycle:new():next() == nil and TextureCycle:new():prev() == nil)
    reset()
    dbg.create("SceneObjectNode", "bloc"); T.wait_until(function() return T.exists("bloc") end, 100)
    dbg.set_param("bloc", "mesh_file", "cube.mesh"); T.ready(10)
    local wears = { movable = { setMaterialName = function(_, name) dbg.set_param("bloc", "material", name) end } }
    local pair = function(a, b) return TextureSet:new({ uscroll = 0.2, vscroll = 0.1, vsweep = 0.2 }, TextureCycle:new({ { gray = a, color = b }, { gray = "Water01.jpg", color = "Chrome.jpg" } }), wears) end
    local one, two = pair("BumpyMetal.jpg", "RustySteel.jpg"), pair("clouds.jpg", "Water01.jpg")
    one:setSwap(two)
    one:on(); T.ready(10)
    dbg.image_change(); T.wait(20)
    local change = dbg.image_change()
    T.check("FIX-3643 un jeu de textures habille l'objet et le mélange avance", change > 0.1, change)
    T.equal("FIX-3643 sa matière est sur l'objet", dbg.get_param("bloc", "material"), one.mix:getMaterialName())
    one:next()
    T.equal("FIX-3643 `next` change de couple", one.cycle:current().gray, "Water01.jpg")
    T.check("FIX-3643 le pendant prend la place", one:swap() == two and two.active and not one.active and dbg.get_param("bloc", "material") == two.mix:getMaterialName())
    reset()
end

local function synced()
    reset()
    require "sync"
    local now = 0
    local function song(parts)
        local made = Sync:new(parts)
        made.sequencer.getTime = function() return now end
        return made
    end
    local two = song({ bpm = 120, bar = 4, cycle = 4, {}, {} })
    local waits = {}
    for _, ask in ipairs({ { 5, "beat" }, { 6, "bar" }, { 8, "bar" }, { 13, "cycle" }, { 16, "cycle" } }) do
        now = ask[1]
        waits[#waits + 1] = string.format("%g", now + two:untilNext(ask[2]))
    end
    T.equal("FIX-3645 au prochain temps, à la prochaine mesure, au prochain cycle", table.concat(waits, " "), "6 8 12 16 32")
    now = 32
    T.equal("FIX-3646 rien ne part après la fin", two:untilNext("bar"), nil)
    local long, bare = song({ bar = 4, cycle = 16, {}, {} }).map, song({ bar = 4, cycle = 16 }).map
    T.equal("FIX-3647 la carte compte toutes les mesures", #long.beat .. " " .. table.concat(long.bar, " ") .. " " .. #bare.beat, "33 17 33 17")
    two:setAutoMode({ isRunning = function() return true end, getBPM = function() return 90 end })
    two:step()
    T.near("FIX-3648 le tempo entendu règle le séquenceur", two.sequencer.beatDuration, 60 / 90, 0.0001)
    reset()
end

return T.parts({
    { "Tables et JSON", tables },
    { "Partie rejouée", restarts },
    { "Rampe", ramps },
    { "Enveloppe tenue", held },
    { "Adoucissement et cadence", rates },
    { "Entrées conduites", drives },
    { "Partition écrite", score },
    { "Prises", takes },
    { "Animation qui tourne", turning },
    { "Graphe écrit", graphs },
    { "Liste de textures", textures },
    { "Mesures et cycles", synced },
})
