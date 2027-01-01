-- engine.lua — le moteur seul (bbfx.exe), sans le Studio
--
--   bbfx.exe tests/lua/engine.lua
--
-- 1. Le graphe : un calcul par nœud et par image, comme dans le Studio.
-- 2. BBFX_DEMO : la démo indiquée est chargée et tourne pendant BBFX_FRAMES images (60 d'office),
--    ou BBFX_SECONDS secondes. BBFX_SHOT : fichier où garder sa dernière image.
-- Code de sortie : 0 si tout passe, 1 sinon.

package.path = "lua/?.lua;" .. package.path

local animator = bbfx.Animator.instance()
local time = bbfx.RootTimeNode.instance()
local failures, passed = 0, 0

local function check(id, ok, detail)
    if ok then passed = passed + 1 else failures = failures + 1 end
    print((ok and "PASS: " or "FAIL: ") .. id .. (ok and "" or " — " .. tostring(detail)))
end

animator:addNode(time)

-- Losange : haut → gauche et droite → bas, et une boucle de deux nœuds.
local calls, seen = {}, {}
local function node(name, inputs, compute)
    calls[name] = 0
    local n = bbfx.LuaAnimationNode(name, function(self)
        calls[name] = calls[name] + 1
        self:getOutput("out"):setValue(compute(function(p) return self:getInput(p):getValue() end))
    end)
    for _, p in ipairs(inputs) do n:addInput(p) end
    n:addOutput("out")
    animator:addNode(n)
    return n
end

local top    = node("haut", { "a" }, function(v) return v("a") + 1 end)
local left   = node("gauche", { "a" }, function(v) return v("a") * 2 end)
local right  = node("droite", { "a" }, function(v) return v("a") * 3 end)
local bottom = node("bas", { "a", "b" }, function(v) return v("a") + v("b") end)
local x      = node("x", { "a" }, function(v) return v("a") + 1 end)
local y      = node("y", { "a" }, function(v) return v("a") end)
animator:addPort(time, "total", top, "a")
animator:addPort(top, "out", left, "a"); animator:addPort(top, "out", right, "a")
animator:addPort(left, "out", bottom, "a"); animator:addPort(right, "out", bottom, "b")
animator:addPort(x, "out", y, "a"); animator:addPort(y, "out", x, "a")

-- Une erreur dans un nœud est écrite au journal sans arrêter la démo : ici, c'est un échec.
local function any_error()
    for _, name in ipairs(animator:getNodeNames()) do
        local n = animator:getNodeByName(name)
        if n and n:getErrorText() ~= "" then return name .. " : " .. n:getErrorText() end
    end
end

local demo = os.getenv("BBFX_DEMO")
local ok, message = true, nil
if demo then ok, message = pcall(dofile, demo) end
check("ENG-001 démo chargée", ok, message)

-- Sans le Studio aussi, une fonction confiée au tempo est appelée, et une texture carrée ne déforme pas l'image de la fenêtre.
local ticks, due, slot = 0, 0, nil
bbfx.tempo.onSubdivision(16, function() ticks = ticks + 1 end)
local folder = (os.getenv("TEMP") or os.getenv("TMPDIR") or "."):gsub("\\", "/")
local function picture(name)
    local path = folder .. "/bbfx_test_" .. name .. ".png"
    bbfx.frameBuffer.saveToFile(path)
    local file = io.open(path, "rb"); local bytes = file and file:read("a") or ""
    if file then file:close(); os.remove(path) end
    return bytes
end
local before, after
if not demo then
    local scene = bbfx.Engine.instance():getSceneManager()
    scene:getRootSceneNode():createChildSceneNode("essai"):attachObject(scene:createEntity("essai", "ogrehead.mesh"))
    local camera = scene:getCamera("MainCamera")
    camera:setPosition(Ogre.Vector3(0, 0, 120)); camera:lookAt(Ogre.Vector3(0, 0, 0))
    scene:setAmbientLight(Ogre.ColourValue(1, 1, 1))
end

local frames, limit, late = 0, tonumber(os.getenv("BBFX_FRAMES") or 60), 0
local first = nil
local seconds, started = tonumber(os.getenv("BBFX_SECONDS") or 0), nil
if seconds > 0 then limit = math.huge end
local watch = bbfx.LuaAnimationNode("zz_fin", function(self)
    frames = frames + 1
    started = started or os.clock()
    if limit == math.huge and frames > 10 and os.clock() - started >= seconds then limit = frames end
    if frames == 5 then first = { y = y:getOutput("out"):getValue(), calls = {} }; for n, c in pairs(calls) do first.calls[n] = c end end
    late = math.max(late, math.abs(bottom:getOutput("out"):getValue() - 5 * top:getOutput("out"):getValue()))
    local now = math.floor(bbfx.tempo.getBeat() * 16)        -- deux seizièmes dans une même image : un seul appel
    if slot and now ~= slot then due = due + 1 end
    slot = now
    if frames == 3 then
        ticks, due = 0, 0
        if not demo then
            before = picture("avant")
            local square = bbfx.renderTexture.create("essai_carre", 64, 64)
            square.setCamera("MainCamera"); square.update()
        end
    end
    if frames == 8 and not demo then after = picture("apres") end
    -- Écran en veille, rien ne retient les images : soixante passent en moins d'un seizième de temps.
    if frames == limit and due < 2 and os.clock() - started < 5 then limit = limit + 1 end
    if frames == limit then
        check("ENG-020 les fonctions du tempo sont appelées", ticks > 0 and math.abs(ticks - due) <= 2, ticks .. " pour " .. due)
        if not demo then
            -- Une image vide tient en trois mille octets.
            check("ENG-021 une texture carrée laisse l'image de la fenêtre comme elle était", #before > 8000 and before == after, #before .. " et " .. #(after or ""))
        end
        local wrong = any_error()
        check("ENG-002 aucun nœud en erreur", not wrong, wrong)
        local shot = os.getenv("BBFX_SHOT")
        if shot then bbfx.Engine.instance():getRenderWindow():writeContentsToFile(shot) end
        for name, count in pairs(calls) do
            check("ENG-010 " .. name .. " : un calcul par image", count - first.calls[name] == limit - 5, count - first.calls[name])
        end
        check("ENG-011 la valeur traverse le graphe en une image", late < 1e-2, late)
        check("ENG-012 une boucle avance d'un pas par image", y:getOutput("out"):getValue() - first.y == limit - 5, y:getOutput("out"):getValue() - first.y)
        print(string.format("=== Results: %d PASS, %d FAIL ===", passed, failures))
        bbfx.Engine.instance():stopRendering()
        if failures > 0 then os.exit(1) end
    end
end)
-- Relié au bas du losange et à la boucle : il passe après eux.
watch:addInput("a"); watch:addInput("b")
animator:addNode(watch)
animator:addPort(bottom, "out", watch, "a"); animator:addPort(y, "out", watch, "b")
