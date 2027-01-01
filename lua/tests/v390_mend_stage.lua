-- v390_mend_stage.lua — défauts d'avant la 3.9 corrigés sur la scène : presets et fichiers de l'utilisateur, partition, zones et
-- sorties, panneaux des plugins (FIX-2200 à FIX-2399).

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.toast_clear() end
local function names() return table.concat((T.nodes()), " ") end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end
--- Le message est affiché : on cherche le plus long morceau fixe de sa traduction.
local function said(english)
    local best = ""
    for piece in (dbg.tr(english) .. "{}"):gmatch("(.-){}") do if #piece > #best then best = piece end end
    return dbg.toast_showing(best)
end

local MINE = bbfx.userFile("presets", "lua"):gsub("\\", "/"):match("^(.*)/[^/]*$")
local function mine(name) return MINE .. "/" .. name .. ".lua" end
local function load(name)
    local id = dbg.load_preset(name)
    T.wait_until(function() local info = dbg.preset_info(id); return info and info.state ~= "pending" end)
    T.wait(3)
    return dbg.preset_info(id) or { state = "failed", nodes = {}, problems = {} }
end
--- Une scène vide de tout, sauf un objet et un plan par nom donné.
local function stage(name, ...)
    add("SceneObjectNode", "objet_" .. name)
    local held = { "objet_" .. name }
    for _, shot in ipairs { ... } do add("ShotNode", shot); held[#held + 1] = shot end
    dbg.scene_make(name, held); T.wait(6)
end
local function shown() return dbg.scene_mix().to end
local function seek(beat) dbg.seek(beat); T.wait(4) end

-- ── Presets de l'utilisateur ──────────────────────────────────────────────

local function clocks()
    reset()
    write(mine("essai_horloge"), 'return { version = 3, name = "essai_horloge", nodes = { { name = "time", type = "MathNode" } }, links = {} }')
    write(mine("essai_horloge_vraie"), 'return { version = 3, name = "essai_horloge_vraie", nodes = { { name = "time", type = "RootTimeNode" }, { name = "calcul", type = "MathNode" } }, links = {} }')
    local before = names()
    T.equal("FIX-2200 un nœud nommé « time » : le preset est refusé", load("essai_horloge").state, "failed")
    T.equal("FIX-2201 et rien n'est créé", names(), before)
    local from = dbg.get("time", "total"); T.wait(10)
    T.check("FIX-2202 le temps avance toujours", dbg.get("time", "total") > from)
    T.equal("FIX-2203 l'horloge elle-même y est permise", load("essai_horloge_vraie").state, "loaded")
    os.remove(mine("essai_horloge")); os.remove(mine("essai_horloge_vraie"))
end

local function broken()
    reset()
    write(mine("essai_illisible"), "return { nodes = ")
    write(mine("essai_inconnu"), 'return { version = 3, name = "essai_inconnu", nodes = { { name = "a", type = "NexistePasNode" } }, links = {} }')
    write(mine("Ambiance 2.5"), 'return { version = 3, name = "Ambiance 2.5", nodes = { { name = "Ambiance 2.5", type = "MathNode" } }, links = {} }')
    load("essai_illisible")
    T.check("FIX-2204 un preset illisible dit lequel", dbg.toast_showing("essai_illisible"))
    add("MathNode", "avant"); dbg.set_param("avant", "operation", "multiply")
    local before = names()
    T.equal("FIX-2205 un preset sans un seul type connu est refusé", load("essai_inconnu").state, "failed")
    T.equal("FIX-2206 sans rien laisser", names(), before)
    reset()
    local info = load("Ambiance 2.5")
    T.check("FIX-2207 un point dans le nom ne le coupe pas", info.prefix:find("Ambiance", 1, true) == 1, info.prefix)
    for _, name in ipairs { "essai_illisible", "essai_inconnu", "Ambiance 2.5" } do os.remove(mine(name)) end
end

local function kept()
    reset()
    add("MathNode", "calcul")
    -- Le nom porte la marque des essais : le dossier qui bloque l'écriture peut s'effacer.
    T.check("FIX-2208 enregistrer un preset", dbg.preset_save("bbfx_test_garde", "calcul"))
    local path = mine("bbfx_test_garde")
    local text = read(path)
    T.make_folder(path .. ".part")
    dbg.set_param("calcul", "operation", "multiply"); T.wait(2)
    T.check("FIX-2209 une écriture impossible est dite", not dbg.preset_save("bbfx_test_garde", "calcul"))
    T.equal("FIX-2210 l'ancien fichier est intact", read(path), text)
    T.remove_folder(path .. ".part"); os.remove(path)

    stage("Rouge")
    local file = tmp("rouge_garde.bbfx-scene")
    dbg.scene_save("Rouge", file); text = read(file)
    T.make_folder(file .. ".part"); dbg.toast_clear()
    T.check("FIX-2211 une scène qui ne s'écrit pas est dite", not dbg.scene_save("Rouge", file))
    T.equal("FIX-2212 l'ancienne est intacte", read(file), text)
    T.remove_folder(file .. ".part"); os.remove(file)
end

--- Une scène gardée dans un fichier et un preset du même nom : deux entrées, deux contenus.
local function twins()
    reset()
    stage("Jumeau")
    local file = (MINE:gsub("/presets$", "/scenes")) .. "/Jumeau.bbfx-scene"
    T.make_folder(MINE:gsub("/presets$", "/scenes"))
    T.check("FIX-2213 la scène est gardée", dbg.scene_save("Jumeau", file))
    write(mine("Jumeau"), 'return { version = 3, name = "Jumeau", nodes = { { name = "seul", type = "MathNode" } }, links = {} }')
    reset()
    dbg.material_names()                    -- la liste est relue
    local found = {}
    for _, name in ipairs(dbg.presets()) do if name:find("Jumeau", 1, true) then found[#found + 1] = name end end
    T.equal("FIX-2214 les deux sont dans la liste", #found, 2)
    local kinds = {}
    for _, name in ipairs(found) do
        reset(); load(name); T.wait(4)
        kinds[#kinds + 1] = dbg.scene_list()["Jumeau"] and "scene" or "preset"
    end
    table.sort(kinds)
    T.equal("FIX-2215 et chacun charge le sien", table.concat(kinds, " "), "preset scene")
    os.remove(file); os.remove(mine("Jumeau"))
end

-- ── Scènes ajoutées ───────────────────────────────────────────────────────

local function added()
    reset()
    stage("Bleu")
    local file = tmp("bleu_ajoutee.bbfx-scene")
    dbg.scene_save("Bleu", file)
    reset()
    stage("Rouge"); dbg.scene_show("Rouge", 0); T.wait(6)
    dbg.scene_add(file); T.wait(12)
    T.equal("FIX-2216 une scène ajoutée passe à l'image", shown(), "Bleu")
    dbg.undo(); T.wait(8)
    T.equal("FIX-2217 annuler rend celle d'avant", shown(), "Rouge")
    dbg.redo(); T.wait(12)
    T.equal("FIX-2218 rétablir la remontre", shown(), "Bleu")
    os.remove(file)
end

-- ── Partition ─────────────────────────────────────────────────────────────

local function score()
    reset(); dbg.timeline_paused(true)
    stage("Rouge", "plan_a", "plan_c"); stage("Vert"); stage("Bleu", "plan_b")
    bbfx.score.write { { name = "Un", bars = 2, scene = "Rouge", shots = { { "plan_a" } } }, { name = "Deux", bars = 2, scene = "Bleu", shots = { { "plan_b" } } },
        { name = "Trois", bars = 2, scene = "Rouge" }, { name = "Quatre", bars = 2, scene = "Vert" }, { name = "Cinq", bars = 2 } }
    T.wait(4)
    seek(17)
    T.equal("FIX-2219 de retour dans la première scène, son plan est le sien", (dbg.view_now().shot or ""), "plan_a")
    seek(9)
    T.equal("FIX-2220 et la seconde garde le sien", (dbg.view_now().shot or ""), "plan_b")
    seek(34)
    T.equal("FIX-2221 une section sans scène continue celle d'avant", shown(), "Vert")
    dbg.scene_show("Bleu", 0); T.wait(4)
    seek(35)
    T.equal("FIX-2222 la tête déplacée montre ce que joue la partition, même après une scène choisie à la main", shown(), "Vert")

    -- En lecture, un saut vers une section qui continue la précédente.
    seek(9); dbg.timeline_paused(false); T.wait(4)
    bbfx.score.jump("Cinq")
    T.check("FIX-2223 un saut en lecture montre la scène que la section continue", T.wait_until(function() return shown() == "Vert" end, 400), shown())
    dbg.timeline_paused(true); T.wait(4)

    -- Une partition qui commence après le début : avant elle, il n'y a rien de lancé.
    bbfx.score.write { { name = "Drop", bar = 2, bars = 2, scene = "Rouge" } }
    T.wait(4); dbg.scene_show("", 0); T.wait(4)
    seek(9)
    T.equal("FIX-2224 dans la section, sa scène", shown(), "Rouge")
    bbfx.score.write { { name = "Un", bars = 3, scene = "Rouge" }, { name = "Deux", bar = 6, bars = 2, scene = "Bleu" } }
    T.wait(4); seek(26); seek(16)
    T.equal("FIX-2225 dans un trou, la scène d'avant le trou", shown(), "Rouge")
    bbfx.score.write({}); T.wait(2)
end

--- Un nœud d'animation se pose sur la partition et se remet à la bonne pose.
local function cued()
    reset(); dbg.timeline_paused(true)
    add("SceneObjectNode", "ninja", { mesh_file = "ninja.mesh" })
    add("AnimationStateNode", "marche")
    dbg.link("ninja", "entity", "marche", "entity"); T.wait(10)
    bbfx.score.write { { name = "Un", bars = 8, shots = { { "marche", bar = 2 } } } }
    T.wait(4)
    T.check("FIX-2226 la partition garde un nœud d'animation", dbg.score_text():find("marche", 1, true) ~= nil, dbg.score_text())
    seek(6)
    local first = dbg.image_stats()
    seek(6.5); local apart = dbg.image_stats()
    seek(12); seek(6); local again = dbg.image_stats()
    local function gap(a, b) local sum = 0; for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end return sum / #a.thumb end
    T.check("FIX-2227 au même battement, la même pose ; un demi-battement plus loin, une autre", gap(first, again) < 0.05 and gap(first, apart) > gap(first, again), gap(first, again) .. " et " .. gap(first, apart))
    bbfx.score.write({}); T.wait(2)
end

-- ── Zones et sorties ──────────────────────────────────────────────────────

local function pairs_of(list)
    local out = {}
    for _, p in ipairs(dbg.blend_pairs(list)) do out[#out + 1] = p.a .. "-" .. p.b end
    table.sort(out)
    return table.concat(out, " ")
end

local function zones()
    reset()
    T.equal("FIX-2228 deux écrans côte à côte", pairs_of { { 1, 0, 0, 100, 50 }, { 2, 100, 0, 100, 50 } }, "1-2")
    T.equal("FIX-2229 dans l'autre ordre, la même paire", pairs_of { { 2, 100, 0, 100, 50 }, { 1, 0, 0, 100, 50 } }, "1-2")
    T.equal("FIX-2230 quatre en carré : quatre bords, aucune diagonale",
        pairs_of { { 1, 0, 0, 100, 50 }, { 2, 100, 0, 100, 50 }, { 3, 0, 50, 100, 50 }, { 4, 100, 50, 100, 50 } }, "1-2 1-3 2-4 3-4")
    T.equal("FIX-2231 deux écrans éloignés : rien", pairs_of { { 1, 0, 0, 100, 50 }, { 2, 400, 0, 100, 50 } }, "")

    -- Les zones restent reliées quand les sorties sont reposées, et quand ce geste est annulé.
    local out = dbg.output_add(320, 180); T.wait(4)
    local zone, other = dbg.zone_add("mur", 0, 0, 0.5, 0.5), dbg.zone_add("autre", 0.5, 0, 0.5, 0.5)
    dbg.zone_assign(zone, out); T.wait(4)
    local all = dbg.outputs()
    bbfx.output.applyTemplate(all); T.wait(6)
    T.equal("FIX-2232 des sorties reposées gardent leur zone", dbg.zone_output(zone), out)
    T.equal("FIX-2233 et l'autre zone reste libre", dbg.zone_output(other), -1)
    dbg.undo(); T.wait(6)
    T.equal("FIX-2234 annuler aussi", dbg.zone_output(zone), out)

    -- Commencer un projet pendant l'étalonnage rend l'image.
    dbg.wizard_start(out); T.wait(4)
    T.check("FIX-2235 l'étalonnage est ouvert", dbg.calibrating() >= 0)
    dbg.new(); T.wait(8)
    T.equal("FIX-2236 un nouveau projet le ferme", dbg.calibrating(), -1)
    T.check("FIX-2237 et retire la mire", not (dbg.output_state(out) or ""):find('"active":true', 1, true), dbg.output_state(out))
    T.check("FIX-2238 sans zone fantôme", (dbg.output_state(out) or ""):find('"zoneId":%-1') ~= nil or dbg.output_state(out) == "", dbg.output_state(out))
end

--- Un écran débranché : la sortie devient une petite fenêtre dans le coin, et le dit.
local function unplugged()
    reset()
    local out = dbg.output_add(1920, 1080); T.wait(4)
    local all = dbg.outputs()
    for _, one in ipairs(all) do one.monitorIndex = 9; one.fullscreen = true end
    dbg.toast_clear(); bbfx.output.applyTemplate(all); T.wait(10)
    local x, y, w, h = dbg.output_rect(out):match("(-?%d+),(-?%d+),(%d+),(%d+)")
    local screen = { dbg.screens()[1]:match("(-?%d+),(-?%d+),(%d+),(%d+)") }
    T.check("FIX-2239 petite et dans l'écran", w and tonumber(w) <= tonumber(screen[3]) / 3 + 2 and tonumber(h) <= tonumber(screen[4]) / 2, dbg.output_rect(out) .. " dans " .. dbg.screens()[1])
    T.check("FIX-2240 sa taille d'image est gardée", dbg.output_state(out):find('"width":1920', 1, true) ~= nil)
    T.check("FIX-2241 et c'est dit", said("Output {}: screen {} is not there. It is shown small on the main screen."))
    dbg.undo(); T.wait(6)
end

-- ── Matières ──────────────────────────────────────────────────────────────

local function matters()
    reset()
    dbg.material_create("Essai/Une"); dbg.material_create("Essai/Deux"); T.wait(4)
    local path = tmp("matieres.bbfx-project")
    dbg.save(path); T.wait(2)
    dbg.json_set(path, "/extra/materials/0", '{"name":"Absente/Matiere","created":false}')
    dbg.load(path); T.wait(8)
    local all = " " .. table.concat(dbg.material_names(), " ") .. " "
    T.check("FIX-2242 une matière absente ne fait pas perdre les suivantes", all:find(" Essai/Deux ", 1, true) ~= nil)
    T.check("FIX-2243 elle est nommée", table.concat(dbg.load_problems(), " "):find("Absente/Matiere", 1, true) ~= nil, table.concat(dbg.load_problems(), " "))
    dbg.save(path); T.wait(2)
    T.check("FIX-2244 et reste dans le projet", (read(path) or ""):find("Absente/Matiere", 1, true) ~= nil)
    os.remove(path)
end

-- ── Panneaux et shaders des plugins ───────────────────────────────────────

local function install(id, init, permissions, files)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local dir = tmp("plugin_" .. id:gsub("%p", "_"))
    T.make_folder(dir)
    write(dir .. "/manifest.json", bbfx.json.encode({ id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
        description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = permissions or {} }))
    write(dir .. "/init.lua", init)
    for name, text in pairs(files or {}) do write(dir .. "/" .. name, text) end
    local result = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    bbfx.plugin.enable(id); T.wait(4)
    return result.ok, result.error
end

local function panels()
    reset()
    local code = [[return { onEnable = function() bbfx.ui.registerPanel("Réglages", function() end) end }]]
    install("essais.jumeau-a", code, { "ui" }); install("essais.jumeau-b", code, { "ui" })
    local function there(who) return dbg.panel_visible("###plugin/essais.jumeau-" .. who .. "/Réglages") end
    T.check("FIX-2245 deux plugins, deux panneaux du même titre", there("a") and there("b"))
    bbfx.plugin.disable("essais.jumeau-b"); T.wait(4)
    T.check("FIX-2246 éteindre le second laisse le premier", there("a") and not there("b"))
    bbfx.plugin.uninstall("essais.jumeau-a"); bbfx.plugin.uninstall("essais.jumeau-b")
end

return T.parts({
    { "Nœud nommé time", clocks },
    { "Presets illisibles", broken },
    { "Fichiers gardés", kept },
    { "Même nom", twins },
    { "Scène ajoutée", added },
    { "Place dans la partition", score },
    { "Animation lancée", cued },
    { "Zones reliées", zones },
    { "Écran débranché", unplugged },
    { "Matières absentes", matters },
    { "Panneaux jumeaux", panels },
})
