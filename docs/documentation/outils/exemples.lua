-- exemples.lua — exécute les exemples Lua écrits dans la documentation et vérifie leur effet.
-- Variables : BBFX_DOC_PAGES = dossier docs/documentation ; BBFX_USER_DIR = dossier d'essai (obligatoire :
-- les presets d'exemple y sont écrits).
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local PAGES, USER = os.getenv("BBFX_DOC_PAGES"), os.getenv("BBFX_USER_DIR")
assert(PAGES and USER, "BBFX_DOC_PAGES et BBFX_USER_DIR sont obligatoires")

-- Les blocs ```lua d'une page.
local function blocks(page)
    local file = assert(io.open(PAGES .. "/" .. page, "rb"))
    local text, list = file:read("a"):gsub("\r\n", "\n"), {}
    file:close()
    for code in text:gmatch("```lua\n(.-)\n```") do table.insert(list, code) end
    return list
end
local function block(page, mark)
    for _, code in ipairs(blocks(page)) do if code:find(mark, 1, true) then return code end end
    error("exemple introuvable dans " .. page .. " : " .. mark)
end
local function fresh() dbg.new() T.wait(8) end

local list = {}
local function step(name, fn) table.insert(list, { name, function() fresh() fn() end }) end

step("chaque exemple se lit", function()
    for _, page in ipairs({ "guide/console.md", "demarrer/premier-visuel.md", "reference/osc.md", "developpeurs/essais.md", "developpeurs/ecrire-noeud.md",
                            "developpeurs/ecrire-preset.md", "developpeurs/ecrire-shader.md", "developpeurs/ecrire-plugin.md" }) do
        for i, code in ipairs(blocks(page)) do
            local ok, why = load(code)
            T.check(page .. " exemple " .. i, ok ~= nil, why)
        end
    end
end)

step("console", function()
    load(block("guide/console.md", 'dbg.create("SceneObjectNode", "cube")'))() T.wait(6)
    load(block("guide/console.md", 'dbg.link("vague"'))() T.wait(4)
    local a = dbg.get("cube", "position.y") T.wait(20) local b = dbg.get("cube", "position.y")
    T.check("le cube suit la vague", a ~= b, a .. " puis " .. b)
end)

step("calcul en Lua", function()
    -- Le script est posé comme dans un projet enregistré : le champ `source` du nœud.
    local path = USER .. "/documents/exemple_script.bbfx-project"
    local file = assert(io.open(path, "wb"))
    file:write(bbfx.json.encode({ version = bbfx.version, graph = { links = {}, nodes = { { id = "script", type = "LuaAnimationNode",
        source = block("developpeurs/ecrire-noeud.md", "node:getInput") } } } })) file:close()
    dbg.load(path) T.wait(20)
    T.equal("le code venu d'un projet attend l'accord", #dbg.held_code(), 1)
    dbg.allow_code() T.wait(6)
    dbg.set("script", "in", 1) T.wait(3)
    T.near("sinus de 1, fois 10", dbg.get("script", "out"), math.sin(1) * 10, 0.01)
end)

local function preset(name, mark)
    local file = assert(io.open(USER .. "/documents/presets/" .. name .. ".lua", "wb"))
    file:write(block("developpeurs/ecrire-preset.md", mark)) file:close()
    dbg.load_preset(name) T.wait(8)
end
step("effet Mon essaim", function()
    preset("mon_essaim", "Mon essaim") T.ready(30)
    local energy, swarm
    for _, name in ipairs(T.nodes()) do
        if dbg.node_type(name) == "ControlsNode" then energy = name elseif dbg.node_type(name) == "SwarmNode" then swarm = name end
        T.equal("sans erreur : " .. name, dbg.node_error(name) or "", "")
    end
    T.check("ses curseurs et son essaim existent", energy and swarm, table.concat(T.nodes(), ", "))
    T.check("le curseur Energy existe", dbg.has_input(energy, "energy") or dbg.get(energy, "energy") ~= nil)
    T.check("les cubes se voient", dbg.image_stats().colors > 20, dbg.image_stats().colors)
end)
step("effet Mon phare", function()
    preset("mon_phare", "Mon phare") T.ready(30)
    local lamp, controls
    for _, name in ipairs(T.nodes()) do
        if dbg.node_type(name) == "LightNode" then lamp = name elseif dbg.node_type(name) == "ControlsNode" then controls = name end
        T.equal("sans erreur : " .. name, dbg.node_error(name) or "", "")
    end
    local rest = dbg.get(lamp, "power") dbg.set(controls, "light", 0.6) T.wait(6)
    T.check("Light règle la lampe", dbg.get(lamp, "power") > rest + 0.5, rest .. " puis " .. dbg.get(lamp, "power")) dbg.set(controls, "light", 0.3)
    dbg.music_load("resources/pack/music/neon.ogg") T.wait_until(function() return dbg.music_info().analyzed end, 3600) dbg.seek(128) dbg.music_play() dbg.timeline_paused(false)
    local low, high = math.huge, 0 for _ = 1, 160 do T.wait(1) local v = dbg.get(lamp, "power") low, high = math.min(low, v), math.max(high, v) end
    T.check("la grosse caisse la pousse", high > low + 2, low .. " à " .. high) dbg.set(controls, "kick", 0) T.wait(30)
    low, high = math.huge, 0 for _ = 1, 120 do T.wait(1) local v = dbg.get(lamp, "power") low, high = math.min(low, v), math.max(high, v) end
    T.near("Kick à 0 : elle ne bat plus", high - low, 0, 0.05)
end)
step("scène Ma grotte", function()
    preset("ma_grotte", "Ma grotte") T.ready(60)
    for _, name in ipairs(T.nodes()) do T.equal("sans erreur : " .. name, dbg.node_error(name) or "", "") end
    print("GROTTE", table.concat(T.nodes(), ", "), dbg.image_stats().colors)
    T.check("la grotte se voit", dbg.image_stats().colors > 20, dbg.image_stats().colors)
end)
step("scène Mes lyres", function()
    preset("mes_lyres", "Mes lyres") T.ready(60)
    for _, name in ipairs(T.nodes()) do T.equal("sans erreur : " .. name, dbg.node_error(name) or "", "") end
    T.check("les lyres se voient", dbg.image_stats().colors > 10, dbg.image_stats().colors)
    T.check("leurs faisceaux aussi", dbg.field_info().beams > 0, dbg.field_info().beams)
end)
step("preset ma_boule", function()
    preset("ma_boule", "Une boule qui respire")
    local a = dbg.get("ma_boule_bosses", "displacement") T.wait(20) local b = dbg.get("ma_boule_bosses", "displacement")
    T.check("les bosses bougent", a ~= b, tostring(a) .. " puis " .. tostring(b))
end)
step("preset mes_bosses", function()
    preset("mes_bosses", "qui se hérisse")
    T.near("le réglage arrive au nœud", dbg.get("mes_bosses_bosses", "displacement"), 0.4, 0.001)
end)
step("modèle", function()
    load(block("developpeurs/ecrire-preset.md", "mon_modele"))().setup() T.wait(6)
    T.check("le cube et la lampe existent", dbg.has_input("cube", "scale.x") and dbg.has_input("lampe", "power"))
end)

step("projet écrit à la main", function()
    local file = assert(io.open(PAGES .. "/reference/format-projet.md", "rb"))
    local code = file:read("a"):gsub("\r\n", "\n"):match("```json\n(.-)\n```") file:close()
    local path = USER .. "/documents/exemple.bbfx-project"
    file = assert(io.open(path, "wb")) file:write(code) file:close()
    dbg.load(path) T.wait(30)
    dbg.seek(1.8) T.wait_until(function() local b = dbg.playhead() return b >= 2 and b < 3 end, 120)
    T.near("le cube est à mi-tour au battement 2", dbg.get("cube", "rotation.y"), 180, 30)
end)

-- Un bloc d'un autre langage que Lua.
local function other(page, kind)
    local file = assert(io.open(PAGES .. "/" .. page, "rb"))
    local text = file:read("a"):gsub("\r\n", "\n") file:close()
    return assert(text:match("```" .. kind .. "\n(.-)\n```"), "bloc " .. kind .. " introuvable dans " .. page)
end
local function read(path) local f = assert(io.open(path, "rb"), path) local s = f:read("a"):gsub("\r\n", "\n") f:close() return s end
local function write(path, text) local f = assert(io.open(path, "wb"), path) f:write(text) f:close() end
local PLUGINS = USER:gsub("\\", "/") .. "/documents/plugins/"

step("shader anneaux", function()
    load(block("developpeurs/ecrire-shader.md", "mon-nom.anneaux"))() T.wait(4)
    local path = PLUGINS .. "mon-nom.anneaux/shaders/my_shader.frag"
    local file = io.open(path, "rb") if file then file:close() else path = PLUGINS .. "mon-nom.anneaux/my_shader.frag" end
    local code = other("developpeurs/ecrire-shader.md", "glsl")
    T.check("l'assistant écrit le shader de la page", read(path):find("uniform float rings", 1, true), path)
    write(path, code) bbfx.plugin.scan() T.check("le plugin s'allume", bbfx.plugin.enable("mon-nom.anneaux")) T.wait(8)
    dbg.create("SceneObjectNode", "boule") T.wait(5) local plain = dbg.image_stats().colors
    dbg.delete("boule") T.wait(6) T.check("son preset se charge", dbg.load_preset("mon-nom.anneaux.my-shader")) T.wait(25)
    local fx for _, name in ipairs(T.nodes()) do if dbg.node_type(name) == "ShaderFxNode" then fx = name end end
    T.check("un ShaderFxNode le porte", fx, fx) T.near("// def donne la valeur de départ", dbg.get(fx, "rings"), 6, 0.001)
    T.equal("sans erreur", dbg.node_error(fx), "") T.check("les anneaux se voient", dbg.image_stats().colors > plain + 3, plain .. " puis " .. dbg.image_stats().colors)
    dbg.image_change() T.wait(20) T.check("et bougent", dbg.image_change() > 0.2)
end)

step("plugin essai", function()
    load(block("developpeurs/ecrire-plugin.md", "mon-nom.essai"))() T.wait(4)
    local dir = PLUGINS .. "mon-nom.essai/"
    write(dir .. "init.lua", block("developpeurs/ecrire-plugin.md", "registerNodeType")) write(dir .. "manifest.json", other("developpeurs/ecrire-plugin.md", "json"))
    bbfx.plugin.scan() T.check("la carte d'identité est valable", dbg.plugin_validate(dir)) T.check("le plugin s'allume", bbfx.plugin.enable("mon-nom.essai")) T.wait(6)
    dbg.create("mon-nom.essai.my-fx", "double") T.wait(6) dbg.set("double", "in", 3) dbg.set("double", "gain", 2) T.wait(4)
    T.near("3 fois 2", dbg.get("double", "out"), 6, 0.001)
end)

step("panneaux de plugin", function()
    load(block("developpeurs/ecrire-plugin.md", "Mon panneau"))() load(block("developpeurs/ecrire-plugin.md", "Mon réglage"))() T.wait(8)
    T.check("le premier panneau est ouvert", dbg.panel_visible("###plugin//Mon panneau")) T.check("le deuxième aussi", dbg.panel_visible("###plugin//Mon réglage"))
end)

step("matière dans un plugin", function()
    local source = PAGES .. "/outils/exemple_matieres/mon-nom.matieres/"
    os.execute('mkdir "' .. (PLUGINS .. "mon-nom.matieres/materials"):gsub("/", "\\") .. '" >nul 2>&1')
    for _, name in ipairs({ "init.lua", "manifest.json", "materials/or.material" }) do write(PLUGINS .. "mon-nom.matieres/" .. name, read(source .. name)) end
    bbfx.plugin.scan() T.check("il s'allume", bbfx.plugin.enable("mon-nom.matieres")) T.wait(6)
    dbg.create("SceneObjectNode", "boule") T.wait(4) dbg.set_param("boule", "material", "MesMatieres/Or") T.wait(8)
    T.equal("la matière est trouvée", dbg.node_error("boule"), "") bbfx.plugin.disable("mon-nom.matieres")
end)

step("fiches d'appareil", function()
    local text, count = read(PAGES .. "/reference/format-fiche.md"):gsub("\r\n", "\n"), 0
    for code in text:gmatch("```json\n(.-)\n```") do
        count = count + 1
        local card, why = bbfx.fixtures.check(code)
        T.check("la fiche " .. count .. " est juste", card, why)
    end
    T.equal("les deux fiches de la page", count, 2)
end)

T.run(list)
