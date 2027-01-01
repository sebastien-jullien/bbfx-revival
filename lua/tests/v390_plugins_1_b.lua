-- v390_plugins_1_b.lua — défauts d'avant la 3.9 corrigés dans les bibliothèques Lua : séquenceur, accords, nœuds de temps,
-- objets, caméra, courbes, galerie (FIX-3650 à FIX-3699).

local T = require "tests.harness"
require "helpers"
require "logger"

local animator = bbfx.Animator.instance()
local function gone(...) for _, node in ipairs { ... } do animator:removeNode(node) end end

--- Fait passer `count` pas de `dt` secondes à ce nœud, à la main : le résultat ne dépend pas du PC.
local function steps(node, count, dt, before)
    for i = 1, count do
        if before then before(i) end
        node:getInput("dt"):setValue(dt)
        node:update()
    end
end

--- Pour T.check : cet appel va au bout, ou son erreur.
local function runs(f, ...) local ok, why = pcall(f, ...); return ok, ok and "" or tostring(why) end

--- Une note qui retient si elle est allumée, et combien de fois elle est partie.
local function lamp()
    local note = { lit = false, starts = 0 }
    function note:on() self.lit, self.starts = true, self.starts + 1 end
    function note:off() self.lit = false end
    return note
end

--- `count` temps de ce séquenceur, écrit à 120 : un temps dure une demi-seconde.
local function beats(sequencer, count) steps(sequencer.beatNode, count, 0.5) end

local function sequencer()
    require "sequencer"
    for turn, order in ipairs { { 4, 8 }, { 8, 4 } } do
        local s, note = Sequencer:new({ bpm = 120 }), lamp()
        for _, at in ipairs(order) do s:scheduleNote(at, { { note = note, duration = 4 } }) end
        beats(s, 8)
        T.check("FIX-3650 deux notes qui se touchent, ordre " .. turn .. " : l'objet reste allumé", note.lit)
        beats(s, 4)
        T.check("FIX-3651 puis s'éteint à la fin de la seconde, ordre " .. turn, not note.lit)
        s:delete()
    end

    local said, tell = {}, Logger.error
    Logger.error = function(text) said[#said + 1] = text end
    local counted = 0
    local s, good = Sequencer:new({ bpm = 120 }, function() counted = counted + 1 end), lamp()
    s:scheduleNote(2, { { note = { on = function() error("fausse note") end, off = function() end }, duration = 1 } })
    s:scheduleNote(2, { { note = good, duration = 20 } })
    beats(s, 7)
    Logger.error = tell
    T.equal("FIX-3652 une note en erreur n'arrête pas la suivante, partie une seule fois", good.starts, 1)
    T.equal("FIX-3653 les temps sont tous comptés", counted, 7)
    T.check("FIX-3654 l'erreur est dite une fois", #said == 1 and said[1]:find("fausse note", 1, true) ~= nil, table.concat(said, " | "))

    local name = s.beatNode:getName()
    s:delete()
    T.check("FIX-3655 un séquenceur supprimé quitte le graphe", animator:getNodeByName(name) == nil)
end

local function chords()
    require "sequencer"; require "chord"
    local s, first, second = Sequencer:new({ bpm = 120 }), lamp(), lamp()
    local sync, chord = { sequencer = s }, Chord:create()
    for state, note in ipairs { first, second } do chord:addState(state); chord:defState(state, note, 1, 999) end
    chord:switch(2, sync); beats(s, 2)
    chord:switch(1, sync); beats(s, 2)
    T.check("FIX-3656 changer d'accord éteint l'ancien et allume le nouveau", first.lit and not second.lit)
    beats(s, 496); chord:switch(1, sync); beats(s, 600)
    T.check("FIX-3657 un accord renvoyé ne s'éteint pas à l'heure du premier envoi", first.lit)
    s:delete()
end

local function delay()
    require "temporal_nodes"
    local d = DelayNode:new({ delay_time = 5 })._node
    d:getInput("in"):setValue(1)
    steps(d, 700, 1 / 144)
    T.near("FIX-3658 à 144 images par seconde, rien avant cinq secondes", d:getOutput("out"):getValue(), 0, 0.001)
    steps(d, 300, 1 / 144)
    T.near("FIX-3659 et la valeur arrive ensuite", d:getOutput("out"):getValue(), 1, 0.001)
    gone(d)
    d = DelayNode:new({ delay_time = 60 })._node
    steps(d, 20000, 1 / 240, function(i) d:getInput("in"):setValue(i) end)
    T.near("FIX-3660 une minute de retard à 240 images par seconde", d:getOutput("out"):getValue(), 20000 - 60 * 240, 3)
    gone(d)
end

local function waves()
    require "temporal_nodes"
    local wave = LFONode:new({ waveform = LFONode.SAW, frequency = 0.5 })._node
    T.check("FIX-3661 une entrée libre n'a pas de source", animator:getSource(wave:getInput("beatFrac")) == nil)
    local clock = bbfx.LuaAnimationNode("autre_horloge", function() end)
    clock:addOutput("frac")
    animator:addNode(clock)
    animator:addPort(clock, "frac", wave, "beatFrac")
    T.equal("FIX-3662 reliée, elle dit laquelle", animator:getSource(wave:getInput("beatFrac")):getName(), clock:getName())
    wave:getInput("beat_sync"):setValue(1)
    local total, worst = 0, 0
    steps(wave, 300, 1 / 60, function()
        if total > 0 then      -- l'image d'avant, contre l'onde calculée d'après cette horloge seule
            local apart = math.abs(wave:getOutput("out"):getValue() - ((total * 0.5) % 1 * 2 - 1))
            worst = math.max(worst, math.min(apart, 2 - apart))
        end
        total = total + 0.07
        wave:getInput("beatFrac"):setValue(total % 1)
    end)
    T.near("FIX-3663 l'onde suit cette horloge, même quand elle croise celle du show", worst, 0, 0.01)
    gone(wave, clock)
end

local function objects()
    require "object"; require "effect"
    bbfx_globals()
    local root = scene:getRootSceneNode()
    local function free(name)      -- un nom rendu peut resservir
        local ok, node = pcall(function() return root:createChildSceneNode(name) end)
        if ok then Ogre.destroyNode(node) end
        return ok
    end
    local head = Object:fromMesh("ogrehead.mesh")
    local name = head.name
    T.check("FIX-3664 le nœud d'un objet présent garde son nom", not free(name))
    head:delete()
    T.check("FIX-3665 supprimé, l'objet quitte le décor", free(name) and free(name .. "child/"))
    T.check("FIX-3666 le supprimer deux fois est sans effet", runs(function() head:delete() end))

    local camera = scene:createCamera("essai_camera")
    Object:fromCamera(camera):delete()
    T.check("FIX-3667 la caméra confiée à un objet lui survit", runs(function() assert(scene:getCamera("essai_camera")) end))

    local made, floor = pcall(function() return Object:fromFloorPlane("BaseWhite") end)
    T.check("FIX-3668 le sol se crée", made and floor.movable ~= nil, tostring(floor))
    local name = made and floor.name or ""
    T.check("FIX-3669 `Effect.clear` s'exécute", runs(Effect.clear))
    T.check("FIX-3670 il retire les objets et laisse la caméra", free(name) and runs(function() assert(scene:getCamera("MainCamera")) end))
    T.check("FIX-3671 `Effect.sky` s'exécute", runs(Effect.sky, false))
    T.check("FIX-3672 `Effect.shadows` s'exécute", runs(Effect.shadows, 0))
end

local function orbit()
    require "camera"
    bbfx_globals()
    local track = SphereTrack:new(scene:createCamera("essai_orbite"))
    track.elevation = 0
    track:autoRotate(1)
    steps(track.animNode, 100, 0.01)
    local at = track.camNode:getPosition()
    T.near("FIX-3673 la caméra tourne seule d'un radian par seconde", track.azimuth, 1, 0.001)
    T.near("FIX-3674 à la distance demandée", math.sqrt(at.x * at.x + at.y * at.y + at.z * at.z), 200, 0.1)
    local before = track.azimuth
    T.check("FIX-3675 le graphe la fait avancer", T.wait_until(function() return track.azimuth > before end))
    gone(track.animNode); Ogre.destroyNode(track.camNode)
end

local function animations()
    require "animation"; require "note"
    bbfx_globals()
    local node = scene:getRootSceneNode():createChildSceneNode("essai_anime")
    local function clip(length)
        local a = Animation:new()
        for _, x in ipairs { 0, 10, 30 } do a:addFrames({ length = length, translate = Ogre.Vector3(x, 0, 0) }) end
        a:create(Animation.IM_SPLINE)
        return a
    end
    local a = clip(1); a:bind(node)
    local note = Note:fromAnimation(a)
    note:on(0.5); steps(a._dac_node, 100, 0.01)
    T.near("FIX-3676 une note lance l'animation à sa vitesse", a:getTime(), 0.5, 0.001)
    note:off(); steps(a._dac_node, 100, 0.01)
    T.near("FIX-3677 éteinte, elle l'arrête", a:getTime(), 0.5, 0.001)
    local worst = 0
    for i = 0, 10 do
        a:setTime(2 + i / 10); a:_sample(node)
        if i > 0 then worst = math.max(worst, math.abs(node:getPosition().x - 30)) end
    end
    T.near("FIX-3678 une courbe tient sa dernière position", worst, 0, 0.001)
    gone(a._dac_node); Ogre.destroyNode(node)
end

local function controllers()
    require "controller"
    local from, to = bbfx.LuaAnimationNode("essai_de", function() end), bbfx.LuaAnimationNode("essai_vers", function() end)
    from:addOutput("out"); to:addInput("in")
    animator:addNode(from); animator:addNode(to)
    for i, make in ipairs { Controller.linear, Controller.smooth, Controller.slide } do
        local node = make(from:getOutput("out"), to:getInput("in"))
        local before, after = animator:getSource(node:getInput("in")), animator:getSource(to:getInput("in"))
        T.check("FIX-3679 les deux bouts sont reliés, " .. i, before and after and before:getName() == from:getName() and after:getName() == node:getName())
        gone(node)
    end
    local ends = {}
    for _, rate in ipairs { 30, 60, 144 } do
        local node = Controller.smooth(nil, nil, 0.1)
        node:getInput("in"):setValue(1)
        steps(node, rate // 6, 1 / rate)      -- un sixième de seconde
        ends[#ends + 1] = node:getOutput("out"):getValue()
        gone(node)
    end
    T.near("FIX-3680 `smooth` : même valeur à 30 et à 60 images par seconde", ends[1], ends[2], 0.001)
    T.near("FIX-3681 et à 144", ends[3], ends[2], 0.001)
    gone(from, to)
end

local function keys()
    require "keymap"; require "joystick_mapping"
    local held, ran = keyboard, 0
    keyboard = { wasKeyPressed = function(_, code) return code == 1 end }
    Keymap.clear()
    Keymap.register(1, function() ran = ran + 1; for i = 2, 60 do Keymap.register(i, function() end) end end)
    local ok, why = pcall(Keymap.poll)
    T.check("FIX-3682 une touche peut en inscrire d'autres", ok and ran == 1, tostring(why))
    Keymap.clear(); keyboard = held

    local asked = {}
    local pad = Joystick:open(1)
    pad.joyMgr = { getAxisValue = function(_, which) asked.axis = which; return 1 end, isButtonDown = function(_, which) asked.button = which; return true end }
    local value, pressed
    pad:bind("axis", 0, function(v) value = v end); pad:bind("button", 0, function() pressed = true end)
    pad:poll()
    T.check("FIX-3683 la manette ouverte est celle qu'on lit", asked.axis == 1 and asked.button == 1 and value == 1 and pressed)
    local ok, first = pcall(function() return Joystick:open() end)
    T.check("FIX-3684 sans numéro, c'est la première", ok and first.index == 0, tostring(first))
end

local function tools()
    require "threads"; require "errorhandler"
    local done = false
    Thread:new(function() Thread.sleep(0.1); done = true end):start()
    Thread.schedule(0.05); Thread.schedule(0.05)
    local early = done
    Thread.schedule(0.06)
    T.check("FIX-3685 un fil démarre, attend et finit", not early and done)

    local path, say = T.tmp("journal_fix.txt"), print
    os.remove(path)
    Logger.init(path)
    print = function() end      -- le second journal ne s'ouvre pas : le dire suffit
    local ok, why = pcall(function() Logger.init(T.tmp("absent") .. "/plus/loin.txt"); Logger.info("ligne gardée") end)
    print = say
    Logger.close()
    local file = io.open(path, "rb"); local text = file and file:read("a") or ""; if file then file:close() end
    T.check("FIX-3686 un journal impossible à ouvrir laisse le premier en place", ok and text:find("ligne gardée", 1, true) ~= nil, tostring(why))
    T.check("FIX-3687 la date d'un fichier garde ses fractions de seconde", bbfx.fileModTime(path) % 1 ~= 0)
    os.remove(path)

    local before = debug
    require "remdebug"
    T.check("FIX-3688 `remdebug` laisse la bibliothèque `debug`", debug == before)
    local _, two = ErrorHandler.eval("1 + 1")
    T.equal("FIX-3689 la console calcule toujours", two, 2)

    local count, third = 0, nil
    curry(function(...) count, third = select("#", ...), (select(3, ...)) end, "o", nil)(7, nil)
    T.check("FIX-3690 un argument absent garde sa place", count == 4 and third == 7, count .. " " .. tostring(third))
end

local function pictures()
    require "compositors"; require "shader"
    bbfx_globals()
    local chain, real, window = {}, Ogre.CompositorManager, engine
    local manager = {
        addCompositor = function(_, _, name) chain[#chain + 1] = name end,
        removeCompositor = function() table.remove(chain) end,
        setCompositorEnabled = function() end,
    }
    Ogre.CompositorManager = { getSingleton = function() return manager end }
    engine = { getRenderWindow = function() return { getViewport = function() return 1 end } end }
    local ok, why = pcall(function() for _ = 1, 10 do Compositor.toggle("essai") end end)
    local many = #chain
    pcall(Compositor.remove, "essai")
    Ogre.CompositorManager, engine = real, window
    T.check("FIX-3691 dix bascules n'ajoutent l'effet qu'une fois", ok and many == 1 and #chain == 0, tostring(why) .. " " .. many)

    local said, warn = {}, Logger.warn
    Logger.warn = function(text) said[#said + 1] = text end
    local made, loaded = pcall(function()
        return Shader:load("perlin_deform.glsl", { mesh = { setMaterialName = function() end }, uniforms = {}, displacment = 1 })
    end)
    Logger.warn = warn
    local text = table.concat(said, " | ")
    T.check("FIX-3692 un réglage de shader mal écrit est nommé", made and text:find("uniforms", 1, true) and text:find("displacment", 1, true), text .. tostring(loaded))
    if made and loaded then gone(loaded._node) end
end

--- Le message d'une fonction qui doit refuser, ou "" si elle accepte.
local function refusal(f) local ok, why = pcall(f); return ok and "" or tostring(why) end

local function curves()
    local Show = require "show"
    local show = Show.new("essai")
    local set = show:scene("decor")
    set:add("LightNode", "lampe")
    show:curve("lampe.power", { { 1, 0 }, { 5, 2, "smooth" } })
    T.check("FIX-3693 une seconde courbe sur le même réglage est refusée avec son nom",
        refusal(function() show:curve("lampe.power", { { 9, 0 } }) end):find("lampe.power", 1, true) ~= nil)
    local why = refusal(function() show:curve("lampe.height", { { 1, 0 }, { 5, 2, "smoth" } }) end)
    T.check("FIX-3694 une allure inconnue est nommée avec son point", why:find("point 2", 1, true) and why:find("smoth", 1, true), why)

    local written = {}
    for _, shot in ipairs { "face", { "face" }, { shot = "face" } } do
        local one = Show.new("essai")
        local stage = one:scene("decor")
        stage:add("ShotNode", "face")
        one:section { "Un", bars = 8, scene = stage.id, shots = { shot } }
        local ok, document = pcall(function() return one:document() end)
        T.check("FIX-3699 la partition s'écrit, forme " .. #written + 1, ok, tostring(document))
        written[#written + 1] = ok and bbfx.json.encode(document.score) or tostring(document)
    end
    T.equal("FIX-3695 un plan écrit { \"nom\" }", written[2], written[1])
    T.equal("FIX-3696 un plan écrit { shot = \"nom\" }", written[3], written[1])
end

local function gallery()
    local Show, Gallery = require "show", require "gallery"
    local section, group = Show.section, Show.group
    local lines, groups
    Show.section = function(self, line) lines[#lines + 1] = line; return section(self, line) end
    Show.group = function(self, title, about, members) groups[#groups + 1] = members[1]; return group(self, title, about, members) end
    local wrong, order = {}, true
    for _, bars in ipairs { 4, 17, 18, 25, 33, 47, 66, 131, 200 } do
        lines, groups = {}, {}
        Gallery.compose { path = "essai.ogg", title = "Essai", bpm = 120, sections = { { bar = 0, bars = bars, kind = "drop", energy = 1 } } }
        local sum = 0
        for _, line in ipairs(lines) do
            sum = sum + line.bars
            if line.bars < 4 or line.bars > 16 then wrong[#wrong + 1] = bars .. ":" .. line.bars end
        end
        if sum ~= bars then wrong[#wrong + 1] = bars .. "=" .. sum end
        local met, due = {}, {}
        for _, line in ipairs(lines) do if not met[line.scene] then met[line.scene] = true; due[#due + 1] = line.scene end end
        order = order and table.concat(due, " ") == table.concat(groups, " ")
    end
    Show.section, Show.group = section, group
    T.equal("FIX-3697 chaque section d'un spectacle composé fait de 4 à 16 mesures", table.concat(wrong, " "), "")
    T.check("FIX-3698 les groupes suivent l'ordre des scènes", order)
end

return T.parts({
    { "Séquenceur", sequencer },
    { "Accords", chords },
    { "Retard", delay },
    { "Onde et horloge", waves },
    { "Objets du décor", objects },
    { "Caméra en orbite", orbit },
    { "Animations", animations },
    { "Contrôleurs", controllers },
    { "Touches et manettes", keys },
    { "Fils, journal, console", tools },
    { "Effets d'image et shaders", pictures },
    { "Courbes et plans", curves },
    { "Spectacle composé", gallery },
})
