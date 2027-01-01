-- relecture.lua — relit le guide dans le programme : chaque affirmation est rejouée, puis vérifiée.
-- Une ligne « page | section | affirmation » par vérification. registre.py en tire le tableau de relecture.
-- Variables : BBFX_DOC_SCENE = pages voulues, séparées par des virgules (toutes si absent) ; BBFX_DOC_TOOLS = dossier de ce script.
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local ONLY, list, PAGE, SECTION = os.getenv("BBFX_DOC_SCENE"), {}, "", ""

local function ok(text, value, detail) return T.check(PAGE .. " | " .. SECTION .. " | " .. text, value and true or false, detail) end
local function near(text, got, want, tolerance) return T.near(PAGE .. " | " .. SECTION .. " | " .. text, got, want, tolerance or 0.01) end
local function same(text, got, want) return T.equal(PAGE .. " | " .. SECTION .. " | " .. text, got, want) end
local function section(name) SECTION = name end
--- Le début d'un message, dans la langue de l'interface, jusqu'à sa première partie variable.
local function said(english) return (dbg.tr(english):match("^[^{]+")) end
local function fresh() dbg.performance_mode(false) dbg.new() T.wait(8) dbg.toast_clear() dbg.editor_camera(true) dbg.mouse(1300, 985, false) T.wait(3) end
local function page(name, fn)
    local short, asked = name:match("([^/]+)$"), "," .. (ONLY or name) .. ","
    if not asked:find("," .. short .. ",", 1, true) and not asked:find("," .. name .. ",", 1, true) then return end
    list[#list + 1] = { name, function() dbg.window_size(1600, 1000) T.wait(8) PAGE = name fresh() fn() PAGE, SECTION = name, "fin" fresh() end }
end
local function node(kind, name, ports, params)
    dbg.create(kind, name) T.wait_until(function() return T.exists(name) end, 60) T.wait(3)
    for k, v in pairs(params or {}) do (v:match("^[%d%.,-]+$") and dbg.set_param or dbg.ui_param)(name, k, v) T.wait(2) end
    for k, v in pairs(ports or {}) do dbg.ui_set(name, k, v) end
    T.wait(3)
end
local function object(name, mesh) node("SceneObjectNode", name, nil, { mesh_file = mesh or "ogrehead.mesh", material = "" }) end
local function lamp() node("LightNode", "lampe", { ["position.x"] = 60, ["position.y"] = 80, ["position.z"] = 120 }) end
local function linked(text) return table.concat(dbg.graph_links(), "\n"):find(text, 1, true) ~= nil end
local function first_of(kind) for _, n in ipairs(T.nodes()) do if dbg.node_type(n) == kind then return n end end end
local function click(x, y) dbg.mouse(x, y, false) T.wait(3) dbg.mouse(x, y, true) T.wait(2) dbg.mouse(x, y, false) T.wait(5) end
local function key(name, mods) dbg.press(name, mods or "") T.wait(2) if mods then dbg.press("F24", "") end T.wait(3) end
local function stats() T.ready(4) return dbg.image_stats() end
local function change(fn, frames) dbg.image_change() T.wait(2) dbg.image_change() fn() T.ready(frames or 8) return dbg.image_change() end
local function moves(name, port, frames)
    local low, high = math.huge, -math.huge
    for _ = 1, frames or 90 do T.wait(1) local v = dbg.get(name, port) low, high = math.min(low, v), math.max(high, v) end
    return high - low, low, high
end

page("demarrer/installer", function()
    section("Où BBFx range tes fichiers")
    for _, n in ipairs({ "projects", "presets", "sets", "mappings", "exports", "recordings", "screenshots", "plugins", "autosave" }) do
        local folder = dbg.user_folder(n) or "" ok("`" .. n .. "` est sous Documents", folder:gsub("\\", "/"):lower():find("/documents/" .. n, 1, true), folder)
    end
end)

page("demarrer/premier-visuel", function()
    section("1. Pars d'un projet vide") same("il ne reste que l'horloge", #T.nodes(), 0)
    section("2. Crée un objet") dbg.create("SceneObjectNode", "objet") T.wait(10)
    ok("une boule est la forme de départ", dbg.get_param("objet", "mesh_file"):find("geosphere"), dbg.get_param("objet", "mesh_file"))
    section("3. Choisis sa forme") dbg.ui_param("objet", "mesh_file", "ogrehead.mesh") T.wait(6)
    ok("`ogrehead.mesh` s'affiche", tostring((dbg.mesh_shown("objet"))):find("ogrehead"))
    section("4. Ajoute une lampe") local dark = stats().mean lamp() ok("elle éclaire l'objet", stats().mean > dark, dark)
    dbg.rename("lampe", "soleil") T.wait(3) ok("le champ Name la renomme", T.exists("soleil") and not T.exists("lampe"))
    section("5. Déforme-la") dbg.create("PerlinFxNode", "bosses") T.wait(5) dbg.link("objet", "entity", "bosses", "entity") T.wait(5)
    ok("la surface ondule", change(function() end, 25) > 0.05)
    section("6. Ajoute un effet d'image") ok("l'image change", change(function() dbg.preset("mirror_kaleidoscope") end, 20) > 1)
    ok("un PostProcessNode est là", first_of("PostProcessNode"))
    section("7. Passe en mode concert") key("F5") T.wait(8) ok("F5 y entre", dbg.performance_mode()) key("Escape") T.wait(8) ok("Échap ramène à l'édition", not dbg.performance_mode())
    key("F5") T.wait(8) key("F5") T.wait(8) ok("F5 aussi", not dbg.performance_mode())
    section("8. Enregistre") local file = T.tmp("relecture.bbfx-project") dbg.choose_file(file) key("S", "ctrl") T.wait(12)
    ok("Ctrl+S demande un nom la première fois", dbg.file_dialogs() > 0) ok("le projet est écrit", io.open(file)) ok("l'étoile s'efface", not dbg.window_title():find("*", 1, true), dbg.window_title())
    os.remove(file)
end)

page("demarrer/tour-interface", function()
    section("Choisir quelque chose") object("tete") lamp() dbg.select("tete") T.wait(4) same("le nœud choisi est le même partout", dbg.selected(), "tete")
    section("Afficher, déplacer, fermer un panneau")
    for _, p in ipairs({ { "F2", "Console" }, { "F3", "Inspector" }, { "F4", "Timeline" }, { "F6", "Presets" }, { "F7", "Node Editor" }, { "F8", "Scene Hierarchy" }, { "F9", "Effect Rack" } }) do
        local before = dbg.panel_visible(p[2]) key(p[1]) T.wait(5) local during = dbg.panel_visible(p[2]) key(p[1]) T.wait(5)
        ok(p[1] .. " ouvre et ferme " .. p[2], before ~= during and dbg.panel_visible(p[2]) == before, tostring(before) .. " puis " .. tostring(during))
    end
    section("Les autres panneaux")
    for _, p in ipairs({ "Compositor Stack", "Shader Gallery", "Material Editor", "Set Editor", "Undo History" }) do
        dbg.show_panel(p, true) T.wait(5) ok(p .. " s'ouvre", dbg.panel_visible(p)) dbg.show_panel(p, false) T.wait(3)
    end
    key("L", "ctrl+shift") T.wait(8) ok("Ctrl+Shift+L ouvre le Learn Panel", dbg.panel_visible("Learn Bindings")) key("L", "ctrl+shift") T.wait(5) ok("et le ferme", not dbg.panel_visible("Learn Bindings"))
    section("L'aide dans le programme") key("P", "ctrl+shift") T.wait(8) ok("Ctrl+Shift+P ouvre la palette", dbg.popup_open()) key("Escape") key("Escape")
end)

page("guide/graphe", function()
    section("Créer un nœud") node("BeatDetectorNode", "battue") T.wait(6)
    ok("un BeatDetectorNode amène l'analyseur et la capture, reliés", first_of("AudioAnalyzerNode") and first_of("AudioCaptureNode") and #dbg.graph_links() >= 2, #dbg.graph_links())
    section("Relier") fresh() object("cube", "cube_1m.mesh") node("LFONode", "vague") node("RampNode", "montee")
    dbg.link("vague", "out", "cube", "position.x") dbg.link("vague", "out", "cube", "position.y") T.wait(5)
    same("une sortie part vers plusieurs entrées", T.link_count("vague", "out", "cube", "position.x") + T.link_count("vague", "out", "cube", "position.y"), 2)
    ok("la valeur traverse", (moves("cube", "position.x")) > 0)
    section("Choisir et déplacer") dbg.select_nodes("cube", "vague") T.wait(3) dbg.focus_panel("Node Editor") T.wait(5) key("C", "ctrl") key("V", "ctrl") T.wait(10)
    same("Ctrl+C, Ctrl+V copie deux nœuds", #T.nodes(), 5) ok("liens compris", #dbg.graph_links() >= 4, #dbg.graph_links())
    key("Delete") T.wait(8) same("Suppr retire les copies choisies", #T.nodes(), 3)
    dbg.select("montee") T.wait(3) dbg.focus_panel("Node Editor") T.wait(4) key("D", "ctrl") T.wait(8) same("Ctrl+D duplique", #T.nodes(), 4)
    key("Z", "ctrl") T.wait(8) same("Ctrl+Z l'annule", #T.nodes(), 3)
    section("Le menu d'un nœud") 
    dbg.ui_enable("vague", false) T.wait(4) near("éteint, il n'est plus calculé", (moves("vague", "out", 30)), 0) dbg.ui_enable("vague", true) T.wait(3)
    ok("rallumé, il repart", (moves("vague", "out", 60)) > 0)
    dbg.comment("cube", "La note") same("Add Comment garde une note", dbg.get_comment("cube"), "La note")
    dbg.select_nodes("cube", "vague") T.wait(6) dbg.group("Duo") T.wait(6) same("Group met deux nœuds dans un cadre", #dbg.list_groups(), 1) dbg.ungroup("Duo") T.wait(2) same("et se défait", #dbg.list_groups(), 0)
    dbg.collapse("cube", true) T.wait(2) ok("Collapse replie", dbg.is_collapsed("cube")) dbg.collapse("cube", false) T.wait(2) ok("Expand déplie", not dbg.is_collapsed("cube"))
    section("Régler un nœud") local depth = dbg.undo_depth() dbg.ui_set("cube", "position.z", 12) T.wait(3) near("un réglage s'applique", dbg.get("cube", "position.z"), 12)
    dbg.undo() T.wait(3) near("Ctrl+Z le défait", dbg.get("cube", "position.z"), 0) same("en une fois", dbg.undo_depth(), depth)
    dbg.ui_param("cube", "mesh_file", "absent.mesh") T.wait(5) ok("un maillage absent est dit", dbg.node_error("cube"):find(said("Mesh not found or unreadable: {}"), 1, true), dbg.node_error("cube"))
    section("Faire bouger une entrée") node("LightNode", "lampe") dbg.lua_eval('set("lampe", "position.y", 80)') T.wait(4) near("la console règle une entrée", dbg.get("lampe", "position.y"), 80)
    section("L'horloge") local t = dbg.get("time", "total") T.wait(20) ok("`total` avance", dbg.get("time", "total") > t) dbg.select("time") T.wait(4) dbg.focus_panel("Node Editor") T.wait(5) key("Delete") T.wait(8) same("elle ne se supprime pas", dbg.node_type("time"), "RootTimeNode")
    section("Un effet qui bouge tout seul") node("MapperNode", "echelle", { in_min = -1, in_max = 1, out_min = 20, out_max = 60 })
    dbg.link("vague", "out", "echelle", "in") T.wait(4) local _, low, high = moves("echelle", "out", 150) ok("de -1 à 1 vers 20 à 60", low >= 19.9 and high <= 60.1 and high - low > 20, low .. " à " .. high)
    section("Lire un nœud") fresh() object("tete") node("PerlinFxNode", "bosses") dbg.link("tete", "entity", "bosses", "entity") T.wait(4) ok("un lien d'objet va de `entity` à `entity`", linked("tete.entity -> bosses.entity"))
    dbg.ui_enable("bosses", false) T.wait(3) ok("un nœud s'éteint", not dbg.is_enabled("bosses")) dbg.ui_param("tete", "mesh_file", "absent.mesh") T.wait(4) ok("un nœud en erreur dit pourquoi", dbg.node_error("tete") ~= "", dbg.node_error("tete"))
    section("Un effet qui bouge tout seul") fresh() object("tete") lamp() node("LFONode", "vague") node("MapperNode", "echelle", { in_min = -1, in_max = 1, out_min = 20, out_max = 60 }) dbg.link("vague", "out", "echelle", "in") dbg.link("echelle", "out", "tete", "position.y") local _, low, high = moves("tete", "position.y", 150) ok("de -1 à 1, il donne 20 à 60", low >= 19.9 and high <= 60.1 and high - low > 20, low .. " à " .. high)
end)

page("guide/vue-3d", function()
    object("tete") lamp() local home = dbg.camera_state().distance
    section("Se déplacer") dbg.mouse(500, 400, false) T.wait(3) dbg.mouse_wheel(-3) T.wait(10) local far = dbg.camera_state().distance ok("la molette recule", far > home + 1, home .. " puis " .. far)
    key("Home") T.wait(20) near("Home revient au départ", dbg.camera_state().distance, home, 1)
    for _, k in ipairs({ "Keypad 1", "Keypad 3", "Keypad 7" }) do ok(k .. " change l'angle de vue", change(function() dbg.camera_orbit(0.6, 0.35) T.wait(4) dbg.image_change() dbg.press(k, "") end, 25) > 0.3) end
    dbg.ui_set("tete", "position.x", 150) dbg.select("tete") T.wait(4) dbg.mouse(500, 400, false) T.wait(2)
    ok("F cadre l'objet choisi", change(function() key("F") end, 30) > 1) dbg.ui_set("tete", "position.x", 0) key("Home") T.wait(20)
    section("Choisir") dbg.clear_selection() T.wait(4) click(494, 360) same("un clic sur l'objet le choisit", dbg.selected(), "tete") click(660, 640) ok("un clic dans le vide ne choisit plus rien", (dbg.selected() or "") == "", dbg.selected())
    section("Déplacer, tourner, agrandir")
    for _, g in ipairs({ { "translate", "position" }, { "rotate", "rotation" }, { "scale", "scale" } }) do
        dbg.select("tete") T.wait(4) ok("poignée " .. g[1] .. " : l'image change", change(function() dbg.handle_drag(g[1], 0, 60, 0) end, 10) > 0.2) dbg.undo() T.wait(5)
    end
    dbg.select("tete") dbg.mouse(500, 400, false) T.wait(4)
    local function at() local o = dbg.handle_offset("tete") return o.x or 0, math.abs(o.rx or 0) + math.abs(o.ry or 0) + math.abs(o.rz or 0) end
    ok("G puis la souris déplace, un clic valide", change(function() dbg.press("G", "") T.wait(4) for i = 1, 8 do dbg.mouse(500 + i * 14, 400, false) T.wait(1) end click(612, 400) end, 8) > 0.5)
    dbg.undo() T.wait(5) dbg.mouse(500, 400, false) T.wait(3) stats()
    local size = dbg.get("tete", "scale.x")
    local kept = change(function() dbg.press("S", "") T.wait(4) for i = 1, 8 do dbg.mouse(500 + i * 14, 400, false) T.wait(1) end key("Escape") end, 12) ok("Échap annule le geste", dbg.get("tete", "scale.x") == size and kept < 0.6, kept)
end)

page("guide/objets-3d", function()
    section("Ajouter un objet") object("cube", "cube_1m.mesh") local _, points = dbg.mesh_shown("cube") ok("la forme s'affiche", points and points > 0)
    section("Ses réglages") dbg.ui_set("cube", "position.x", -140) object("tete") lamp() for _, v in ipairs({ "false", "true" }) do ok("Visible " .. (v == "true" and "le remontre" or "le cache"), change(function() dbg.set_param("tete", "visible", v) end, 8) > 0.5) end
    section("Attacher un objet à un autre") local function shift(a, b) return math.max(math.abs(a.x - b.x), math.abs(a.y - b.y), math.abs(a.z - b.z)) end local free = dbg.shown_place("tete") dbg.reparent("tete", "cube") T.wait(5) near("attaché, l'objet ne bouge pas à l'image", shift(free, dbg.shown_place("tete")), 0) same("Parent nomme celui qui le porte", dbg.get_param("tete", "parent_node"), "cube")
    dbg.ui_set("cube", "position.y", 60) T.wait(5) near("il suit celui qui le porte", dbg.shown_place("tete").y - free.y, 60) object("bras", "torus.mesh") dbg.reparent("bras", "tete") T.wait(5) local hung = dbg.shown_place("bras") dbg.ui_set("cube", "position.y", 90) T.wait(5) near("un objet porté en porte un autre", dbg.shown_place("bras").y - hung.y, 30)
    dbg.ui_set("cube", "visible", 0) T.wait(5) ok("cacher le porteur cache les autres", not dbg.shown_place("tete").visible and not dbg.shown_place("bras").visible) dbg.ui_set("cube", "visible", 1) T.wait(5)
    local kept = dbg.shown_place("tete") T.reopen("attache") T.wait(8) same("l'attache est gardée dans le projet", dbg.get_param("tete", "parent_node"), "cube") near("et la place", shift(kept, dbg.shown_place("tete")), 0) dbg.reparent("tete", "") T.wait(4) near("détaché, il reste où il est", shift(kept, dbg.shown_place("tete")), 0) dbg.undo() T.wait(4) same("Ctrl+Z le rattache", dbg.get_param("tete", "parent_node"), "cube") dbg.ui_param("tete", "parent_node", "") T.wait(4)
    section("Éclairer") for _, l in ipairs({ "point", "directional", "spot" }) do dbg.ui_param("lampe", "light_type", l) T.wait(5) same("lampe " .. l, dbg.get_param("lampe", "light_type"), l) end
    section("Déformer") fresh() object("tete") lamp()
    for _, f in ipairs({ "PerlinFxNode", "WaveVertexShader" }) do node(f, "effet") dbg.link("tete", "entity", "effet", "entity") T.wait(8) ok(f .. " bouge la surface", change(function() end, 20) > 0.03) dbg.delete("effet") T.wait(6) end
    section("Faire tourner un objet sur la musique") object("cube", "cube_1m.mesh") dbg.keyframe("cube", "rotation.y", 0, 0) dbg.keyframe("cube", "rotation.y", 4, 360) T.wait(3)
    near("au battement 1, un quart de tour", dbg.lane_value("cube", "rotation.y", 1), 90, 1) near("au battement 4, un tour", dbg.lane_value("cube", "rotation.y", 4), 360, 1)
    section("Jouer une animation") fresh() for _, m in ipairs({ "ninja.mesh", "robot.mesh", "fish.mesh" }) do
        object("perso", m) lamp() node("AnimationStateNode", "geste") dbg.link("perso", "entity", "geste", "entity") T.wait(8)
        ok(m .. " contient des mouvements", tostring(dbg.get_param("geste", "available_animations")) ~= "", dbg.get_param("geste", "available_animations")) dbg.set("geste", "play", 1) T.wait(4)
        ok(m .. " bouge", change(function() end, 25) > 0.03) dbg.clear() T.wait(6)
    end
    section("Le décor") object("tete") lamp() for _, k in ipairs({ "color", "gradient", "skybox" }) do ok("fond " .. k, change(function() if not T.exists("ciel") then node("SkyboxNode", "ciel") end dbg.ui_param("ciel", "sky_type", k) dbg.set_param("ciel", "bg_color", "0.1,0.3,0.8") end, 15) > 0.5) end
    node("FogNode", "brume") ok("le brouillard se voit, une fois son Type choisi", change(function() dbg.ui_param("brume", "fog_type", "linear") end, 15) > 0.3)
end)

page("guide/matieres-textures", function()
    section("Poser une image sur un objet") object("tete") lamp() node("TextureNode", "rouille", nil, { texture = "RustySteel.jpg" })
    ok("l'image habille l'objet", change(function() dbg.link("tete", "entity", "rouille", "entity") end, 12) > 0.5)
    for _, m in ipairs({ "unlit", "lit", "emissive" }) do dbg.ui_param("rouille", "lighting_mode", m) T.wait(8) same("lighting_mode " .. m, dbg.get_param("rouille", "lighting_mode"), m) end
    section("Poser une matière") node("MaterialNode", "chrome", nil, { material = "BBFx/Chrome" }) local before = dbg.object_material("tete")
    dbg.link("tete", "entity", "chrome", "entity") T.wait(10) local over = dbg.object_material("tete") ok("la dernière reliée l'emporte", over ~= before, before .. " puis " .. over)
    dbg.ui_enable("chrome", false) T.wait(10) same("éteinte, la précédente revient", dbg.object_material("tete"), before)
    section("Mélanger, faire défiler, grouper")
    for _, k in ipairs({ "TextureBlendNode", "TextureCycleNode", "MultiTextureBankNode", "MaterialAnimNode", "NoiseTextureNode", "GrayscaleNode", "TextureFeedbackNode" }) do dbg.create(k, "n_" .. k) T.wait(5) ok(k .. " se crée", T.exists("n_" .. k)) end
    section("Montrer une image fabriquée par un nœud") fresh() object("tete") lamp() node("NoiseTextureNode", "bruit") node("MaterialBridgeNode", "pont")
    ok("le pont pose l'image sur l'objet", change(function() dbg.link("bruit", "texture_ready", "pont", "material_source") dbg.link("tete", "entity", "pont", "entity") end, 20) > 0.5)
    node("FullscreenOverlayNode", "ecran") ok("plein écran : l'image couvre tout", change(function() dbg.link("bruit", "texture_ready", "ecran", "material_source") end, 20) > 5) dbg.delete("ecran") T.wait(8)
    node("BillboardLayerNode", "panneau") ok("panneau dans la scène", change(function() dbg.link("bruit", "texture_ready", "panneau", "material_source") end, 20) > 0.3)
    section("Fabriquer une matière") fresh() object("tete") lamp() dbg.material_create("MaMatiere") T.wait(4) dbg.ui_param("tete", "material", "MaMatiere") T.wait(8)
    ok("changer sa couleur change l'objet aussitôt", change(function() dbg.material_edit("MaMatiere", "diffuse", 1, 0.1, 0.1) dbg.material_edit("MaMatiere", "ambient", 0.6, 0, 0) end, 10) > 0.3)
    local file = T.tmp("matiere.bbfx-project") dbg.save(file) dbg.new() T.wait(8) ok("un autre projet ne l'a pas", dbg.material_look("MaMatiere") == nil) dbg.load(file) T.wait(12) ok("le projet la garde", dbg.material_look("MaMatiere") ~= nil) os.remove(file)
end)

page("guide/shaders", function()
    section("Poser un shader sur un objet") object("plan", "bbfx_plane.mesh") ok("il peint l'objet", change(function() dbg.shader_apply("plasma.frag", "plan") end, 15) > 1)
    section("Le régler") local fx = first_of("ShaderFxNode") ok("ses curseurs sont des entrées", dbg.has_input(fx, "speed") and dbg.has_input(fx, "scale") and dbg.has_input(fx, "complexity"))
    ok("un curseur change l'image", change(function() dbg.ui_set(fx, "scale", dbg.get(fx, "scale") * 3) end, 6) > 0.5)
end)

page("guide/particules", function()
    section("Ajouter des particules") node("ParticleNode", "jet", nil, { template = "Examples/PurpleFountain" }) T.wait(60) ok("elles se voient", stats().busy > 0.003, stats().busy)
    section("Les accrocher à un objet") object("socle", "cube_1m.mesh") dbg.link("socle", "entity", "jet", "entity") T.wait(8) ok("elles suivent l'objet", change(function() dbg.ui_set("socle", "position.y", 80) end, 60) > 0.5)
    section("Les régler en direct") for _, p in ipairs({ "emission_rate", "lifetime", "velocity", "speed", "particle_size", "color.r", "color.g", "color.b", "color.a", "position.x", "position.y", "position.z" }) do ok("entrée `" .. p .. "`", dbg.has_input("jet", p)) end
    fresh() node("ParticleNode", "jet", nil, { template = "Examples/PurpleFountain" }) near("-1 garde la valeur du modèle", dbg.get("jet", "emission_rate"), -1)
    node("BeatTriggerNode", "battue") node("MapperNode", "echelle", { out_max = 300 }) dbg.link("battue", "envelope", "echelle", "in") dbg.link("echelle", "out", "jet", "emission_rate") T.wait(4)
    local gap, _, high = moves("jet", "emission_rate", 120) ok("les battements montent à 300", gap > 200 and high <= 300.1, high)
end)

page("guide/video", function()
    section("Poser une vidéo sur un objet") node("TheoraClipNode", "clip") T.ready(10)
    node("FullscreenOverlayNode", "ecran") dbg.link("clip", "material_ready", "ecran", "material_source") T.wait(30) ok("plein écran", stats().busy > 0.5, stats().busy)
    section("La caler sur la musique") dbg.set("clip", "play", 0) T.wait(6) same("play à 0 met en pause", dbg.get("clip", "playing"), 0) dbg.set("clip", "play", 1) T.wait(6) same("play à 1 joue", dbg.get("clip", "playing"), 1)
    local function pace(v) dbg.set("clip", "speed", v) T.wait(5) local a, t = dbg.video_time("clip"), dbg.get("time", "total") T.wait(40) return (dbg.video_time("clip") - a) / (dbg.get("time", "total") - t) end
    near("0,5 est un ralenti", pace(0.5), 0.5, 0.25) near("2 double", pace(2), 2, 0.5)
    node("MathNode", "place", { a = 2 }) dbg.set("clip", "speed", 1) dbg.link("place", "out", "clip", "time_control") T.wait(12)
    near("time_control impose la position", dbg.video_time("clip"), 2, 0.2)
    section("Plusieurs vidéos") for _, k in ipairs({ "VideoCrossfadeNode", "VideoLibraryNode", "VideoSlicerNode" }) do dbg.create(k, "n_" .. k) T.wait(6) ok(k .. " se crée", T.exists("n_" .. k)) end
end)

page("guide/effets-image", function()
    object("tete") lamp() section("Ajouter un effet") node("PostProcessNode", "un") dbg.ui_param("un", "compositor", "Kaleidoscope") T.wait(8) same("le nœud porte l'effet", dbg.get_param("un", "compositor"), "Kaleidoscope")
    section("La chaîne d'effets") node("PostProcessNode", "deux") dbg.ui_param("deux", "compositor", "Bloom") T.wait(8) local chain = dbg.effect_chain() same("deux effets dans l'ordre", #chain, 2)
    ok("changer l'ordre change l'image", change(function() dbg.effect_move("deux", 1) end, 10) > 0.05, dbg.effect_chain()[1])
    ok("Maj + clic ne garde que cet effet", change(function() dbg.effect_solo("deux") end, 10) > 0.3) ok("une seconde fois rend les autres", change(function() dbg.effect_solo("deux") end, 10) > 0.3)
    section("Animer un effet") node("LFONode", "vague", { frequency = 0.2 }) node("MapperNode", "cadrage", { in_min = -1, in_max = 1, out_min = 0.5, out_max = 1.5 }) dbg.link("vague", "out", "cadrage", "in") dbg.link("cadrage", "out", "un", "zoom") T.wait(4)
    ok("le kaléidoscope respire", (moves("un", "zoom", 120)) > 0.1) ok("`enabled` éteint l'effet", change(function() dbg.set("un", "enabled", 0) end, 10) > 0.3)
end)


page("guide/son-tempo", function()
    section("Les bandes de fréquences") node("AudioAnalyzerNode", "analyse") for band, hz in pairs({ [0] = 40, 100, 260, 700, 1700, 4000, 9000, 15000 }) do
        for _ = 1, 25 do dbg.audio_feed(0.8, hz) T.wait(1) end local best, top = -1, 0 for b = 0, 7 do local v = dbg.get("analyse", "band_" .. b) if v > top then best, top = b, v end end
        same(hz .. " Hz va dans `band_" .. band .. "`", best, band) for _ = 1, 25 do dbg.audio_feed(0, hz) T.wait(1) end
    end
    node("BandSplitNode", "trois") T.wait(6) for _, s in ipairs({ { 100, "low" }, { 1700, "mid" }, { 9000, "high" } }) do for _ = 1, 40 do dbg.audio_feed(0.8, s[1]) T.wait(1) end
        local l, m, h = dbg.get("trois", "low"), dbg.get("trois", "mid"), dbg.get("trois", "high") ok("BandSplitNode : " .. s[1] .. " Hz dans `" .. s[2] .. "`", dbg.get("trois", s[2]) >= math.max(l, m, h), ("%.2f %.2f %.2f"):format(l, m, h)) for _ = 1, 40 do dbg.audio_feed(0, 100) T.wait(1) end end
    section("Le tempo") dbg.tempo(100) T.wait(3) near("le champ BPM donne le tempo", dbg.get("time", "bpm"), 100) dbg.mouse(700, 760, false) dbg.focus_panel("Timeline") T.wait(4)
    section("Battre sans écouter") fresh() node("BeatTriggerNode", "battue") ok("`envelope` bat sans son", (moves("battue", "envelope", 90)) > 0.5)
    section("Voir le son") node("SpectrogramTextureNode", "spectre") node("FullscreenOverlayNode", "ecran") dbg.link("spectre", "texture_ready", "ecran", "material_source") for _ = 1, 40 do dbg.audio_feed(0.8, 400) T.wait(1) end ok("le spectrogramme se voit", stats().busy > 0.05, stats().busy)
end)

page("guide/timeline", function()
    object("cube", "cube_1m.mesh") lamp() section("La lecture") dbg.timeline_paused(false) T.wait(3) key("Space") ok("Espace met en pause", dbg.timeline_paused()) key("Space") ok("et relance", not dbg.timeline_paused())
    dbg.seek(8) T.wait(6) dbg.timeline_stop() T.wait(4) near("[] revient au début", dbg.playhead(), 0, 0.3) ok("et s'arrête", dbg.timeline_paused())
    section("Dessiner un mouvement") dbg.keyframe("cube", "position.y", 0, 0) dbg.keyframe("cube", "position.y", 8, 40) T.wait(3) near("à mi-chemin, la moitié", dbg.lane_value("cube", "position.y", 4), 20, 8)
    dbg.timeline_paused(true) dbg.seek(8) T.wait(6) near("en pause, la tête montre l'image", dbg.get("cube", "position.y"), 40, 0.5)
    section("Enregistrer ses gestes") for _, replace in ipairs({ false, true }) do
        dbg.new() T.wait(6) object("cube", "cube_1m.mesh") for b = 0, 8 do dbg.keyframe("cube", "position.x", b, 0) end dbg.timeline_paused(false) dbg.record_arm("cube", "position.x", replace) dbg.seek(1.9) dbg.record_start()
        for i = 1, 60 do dbg.record_value("cube", "position.x", i, dbg.playhead()) T.wait(1) end dbg.record_stop() T.wait(3) local beats = dbg.keyframe_beats("cube", "position.x")
        ok((replace and "RPL" or "OVR") .. " garde les images clés du début", beats[1] == 0, #beats .. " images clés") if replace then ok("Take saved est annoncé", dbg.toast_showing(said("Take saved. Find it under \"Takes\", next to REC."))) end
    end
    section("Les repères") fresh() dbg.timeline_paused(true) dbg.seek(2) T.wait(3) local cues = dbg.ui_state().cues key("M") dbg.seek(10) T.wait(3) key("M") same("M pose un repère", dbg.ui_state().cues, cues + 2)
    dbg.seek(0) T.wait(3) key("Right", "ctrl") near("Ctrl+→ va au suivant", dbg.playhead(), 2, 0.05) key("Right", "ctrl") near("puis au suivant", dbg.playhead(), 10, 0.05) key("Left", "ctrl") near("Ctrl+← revient", dbg.playhead(), 2, 0.05)
    section("Les accords") for _, name in ipairs({ "Intro", "Verse", "Chorus", "Bridge", "Drop" }) do ok(name .. " est là au départ", dbg.chord_span(name)) end object("cube", "cube_1m.mesh") local file = T.tmp("accords.bbfx-project") dbg.save(file)
    dbg.json_set(file, "/chords", '[{"name":"Refrain","startBeat":8,"endBeat":12,"hue":0.3,"transitionBeats":2,"snapshot":[{"node":"cube","port":"position.y","value":40}]}]') dbg.load(file) T.wait(8) os.remove(file) dbg.tempo(240) dbg.timeline_paused(false) dbg.seek(7) T.wait(2) near("avant l'accord, rien ne change", dbg.get("cube", "position.y"), 0)
    T.wait_until(function() return dbg.playhead() > 10.2 end, 600) near("dans l'accord, sa valeur retenue revient", dbg.get("cube", "position.y"), 40, 0.1) dbg.tempo(120)
end)

page("guide/presets-modeles", function()
    section("Partir d'un modèle") same("23 modèles", #dbg.list_files("lua/templates", ".lua"), 23) local demos = 0 for _, name in ipairs(dbg.list_files("lua/demos/projects", "_builder.lua")) do if name:match("^demo_") then demos = demos + 1 end end same("10 démos", demos, 10)
    node("MathNode", "travail") T.wait(20) dbg.request("template", "techno") T.wait(8) ok("BBFx propose d'abord d'enregistrer", dbg.asking_to_leave()) dbg.answer_leave("discard") T.wait(25) near("puis ouvre le modèle, à son tempo", dbg.tempo(), 135, 0.1)
    section("La roue") dbg.wheel_add("galaxy") T.wait(2) dbg.performance_mode(true) T.wait(8) local before = #T.nodes() dbg.wheel_fire(0) T.wait(12) ok("elle lance le preset", #T.nodes() > before) dbg.wheel_remove("galaxy")
end)

page("guide/projets", function()
    section("Enregistrer et ouvrir") object("tete") ok("une étoile signale un changement", T.wait_until(function() return dbg.window_title():find("*", 1, true) end, 300), dbg.window_title())
    local file = T.tmp("projets.bbfx-project") dbg.save(file) T.wait(3) ok("elle disparaît à l'enregistrement", not dbg.window_title():find("*", 1, true)) dbg.ui_set("tete", "position.x", 5) T.wait(3)
    dbg.request("new") T.wait(6) ok("Nouveau demande quoi faire des changements", dbg.asking_to_leave()) dbg.answer_leave("cancel") T.wait(6) ok("Cancel revient", T.exists("tete"))
    dbg.request("new") T.wait(6) dbg.answer_leave("discard") T.wait(10) ok("Don't save abandonne", not T.exists("tete")) dbg.drop_file(file) T.wait(20) ok("un projet déposé sur la fenêtre s'ouvre", T.exists("tete")) near("sans le changement abandonné", dbg.get("tete", "position.x"), 0)
    section("Les fichiers liés") fresh() node("TheoraClipNode", "clip") dbg.set_param("clip", "filename", "D:/absente/video.ogv") object("tete") dbg.save(file) dbg.new() T.wait(6) dbg.load(file) T.wait(15)
    ok("le reste du projet s'ouvre quand même", T.exists("tete") and T.exists("clip")) ok("le manque est signalé", #dbg.load_problems() > 0, #dbg.load_problems()) os.remove(file)
    key("Escape") key("Escape")
    section("Annuler") fresh() for i = 1, 105 do node("MathNode", "n" .. i) end same("jusqu'à 100 actions", dbg.undo_depth(), 100)
    section("Les anciens projets") local old = T.tmp("ancien.bbfx-project") object("vieux") dbg.save(old) dbg.json_set(old, "/version", '"3.5.0"') dbg.new() T.wait(6) dbg.load(old) T.wait(8) ok("il s'ouvre", T.exists("vieux")) dbg.save(old) local bak = io.open(old .. ".3.5.0.bak") ok("l'original est gardé en .bak", bak) if bak then bak:close() end os.remove(old) os.remove(old .. ".3.5.0.bak")
end)


page("guide/performance", function()
    object("cube", "cube_1m.mesh") lamp() dbg.performance_mode(true) T.wait(12) section("Les pads")
    local function pad(action) dbg.trigger_set_action(0, 12, action) dbg.trigger_fire(0, 12) T.wait(12) end local function again() dbg.trigger_fire(0, 12) T.wait(12) end
    section("Donner une action à un pad") pad("disable:cube") same("Disable Node éteint", dbg.get("cube", "enabled"), 0) again() same("le deuxième appui fait l'inverse", dbg.get("cube", "enabled"), 1)
    pad("preset:galaxy") ok("Load Preset ajoute", first_of("ParticleNode")) again() ok("puis retire", not first_of("ParticleNode"))
    pad("set_param:cube.position.y=30") near("Set Param donne la valeur", dbg.get("cube", "position.y"), 30) again() near("puis rend celle d'avant", dbg.get("cube", "position.y"), 0)
    dbg.trigger_momentary(0, 0, true) dbg.trigger_set_action(0, 0, "set_param:cube.position.y=30") dbg.hold_key("1", true) T.wait(10) near("Momentary tient tant que la touche est enfoncée", dbg.get("cube", "position.y"), 30) dbg.hold_key("1", false) T.wait(6) near("et s'arrête avec elle", dbg.get("cube", "position.y"), 0) dbg.trigger_momentary(0, 0, false)
    section("Écrire une macro") dbg.tempo(240) dbg.timeline_paused(false) dbg.trigger_set_macro(0, 13, { "set_param:cube.scale.x=2", "disable:cube", "wait:4", "enable:cube" }) dbg.trigger_fire(0, 13) T.wait(6) same("disable: éteint", dbg.get("cube", "enabled"), 0) ok("wait: attend", dbg.macro_running()) T.wait_until(function() return not dbg.macro_running() end, 600) same("enable: rallume", dbg.get("cube", "enabled"), 1)
    dbg.trigger_set_macro(0, 13, { "compositor:Bloom" }) dbg.trigger_fire(0, 13) T.wait(8) dbg.tempo(120)
    section("Les faders") dbg.fader_auto() T.wait(3) local n = 0 for i = 0, 7 do if dbg.fader(i) ~= "" then n = n + 1 end end ok("Auto-assign en remplit quelques-uns", n > 0, n)
    section("Le fondu") dbg.ui_set("cube", "position.x", 0) dbg.crossfade_capture("A") dbg.ui_set("cube", "position.x", 40) dbg.crossfade_capture("B") dbg.crossfade_set(0.5) T.wait(6) near("au milieu, la moitié", dbg.get("cube", "position.x"), 20, 1)
    dbg.crossfade_set(0) T.wait(4) dbg.crossfade_auto(4) T.wait_until(function() return not dbg.crossfading() end, 900) near("Auto va de A à B", dbg.crossfade_pos(), 1, 0.01)
    section("PANIC") local calm = #T.nodes() dbg.wheel_add("galaxy") dbg.wheel_fire(0) T.wait(12) dbg.panic_all() T.wait(10) near("la scène revient comme avant les gestes", dbg.get("cube", "position.y"), 0) ok("le preset lancé par la roue s'en va", #T.nodes() < calm + 1 and not first_of("ParticleNode"), #T.nodes()) dbg.performance_mode(false)
    section("La roue et les témoins") fresh() lamp() for _, p in ipairs(dbg.presets()) do dbg.wheel_remove(p) end dbg.wheel_add("galaxy") T.wait(3) dbg.wheel_fire(0) T.wait(12) ok("la roue lance le preset", first_of("ParticleNode")) object("boule", "geosphere4500.mesh") dbg.crossfade_capture("A") dbg.ui_set("boule", "position.x", 40) dbg.crossfade_capture("B") dbg.crossfade_set(0.5) T.wait(6) T.reopen("roue") T.wait(12) same("la roue est gardée dans le projet", table.concat(dbg.wheel(), " "), "galaxy") near("le fondu aussi", dbg.crossfade_pos(), 0.5)
end)

page("guide/set-editor", function()
    section("Préparer un set") local files = {} for i, mesh in ipairs({ "ogrehead.mesh", "cube_1m.mesh" }) do dbg.new() T.wait(6) object("piece" .. i, mesh) lamp() files[i] = T.tmp("set" .. i .. ".bbfx-project"):gsub("\\", "/") dbg.save(files[i]) end dbg.new() T.wait(6)
    local function segment(i, transition) return ('{"name":"n%d","source":"%s","duration_bars":1,"bpm":200,"transition":"%s","transition_beats":1}'):format(i, files[i], transition) end
    for _, transition in ipairs({ "cut", "crossfade", "fade_in", "fade_out" }) do
        local list = '{"segments":[' .. segment(1, transition) .. "," .. segment(2, transition) .. "]}" ok("le passage " .. transition .. " est gardé", dbg.set_list(list):find('"' .. transition .. '"', 1, true))
        section("Le jouer") dbg.set_play() T.wait(8) local now, playing = dbg.set_state() ok(transition .. " : Play Set part de la première étape", now == 1 and playing, now) ok(transition .. " : ouvre son projet", T.exists("piece1")) near(transition .. " : à son tempo", dbg.tempo(), 200)
        ok(transition .. " : la suite arrive seule", T.wait_until(function() return dbg.set_state() == 2 and T.exists("piece2") end, 900)) if transition ~= "fade_out" then ok(transition .. " : s'arrête après la dernière", T.wait_until(function() return not select(2, dbg.set_state()) end, 900)) else T.wait_until(function() return select(5, dbg.set_state()) > 0.99 end, 900) T.wait(60) end ok(transition .. " : la scène reste", T.exists("piece2"))
        if transition == "fade_out" then ok("fade_out finit au noir", select(5, dbg.set_state()) > 0.9, select(5, dbg.set_state())) end dbg.set_stop() T.wait(6) if transition == "fade_out" then near("Stop rend l'image", select(5, dbg.set_state()), 0, 0.01) end section("Préparer un set")
    end
    section("Le jouer") dbg.set_play() T.wait(8) dbg.set_step(1) ok("Next >> avance", T.wait_until(function() return dbg.set_state() == 2 end, 300)) T.wait(5) dbg.set_step(-1) ok("<< Prev recule", T.wait_until(function() return dbg.set_state() == 1 end, 300)) dbg.set_stop() dbg.set_list('{"segments":[]}') for _, f in ipairs(files) do os.remove(f) end
end)
page("guide/sorties-mapping", function()
    section("Ouvrir une sortie") local function count() local o = dbg.outputs() return #(o.slots or o.outputs or o) end local before = count() local id = dbg.output_add(1280, 720) T.wait(15) same("Add Output ajoute une fenêtre", count(), before + 1)
    section("Redresser l'image") local flat = dbg.output_state(id) dbg.output_warp(id, 0.1, 0.05, 0.9, 0, 0, 1, 1, 0.95) T.wait(5) local bent = dbg.output_state(id) ok("quatre coins se déplacent", bent ~= flat) dbg.output_warp_panic() T.wait(4) ok("PANIC Warp remet droit", dbg.output_state(id) ~= bent)
    dbg.wizard_start(id) T.wait(3) for _, c in ipairs({ { 0.1, 0.1 }, { 0.9, 0.1 }, { 0.1, 0.9 }, { 0.9, 0.9 } }) do dbg.wizard_click(c[1], c[2]) T.wait(3) end ok("le calage en quatre clics se termine", dbg.output_state(id) ~= flat, "") dbg.output_warp_reset(id)
    section("Raccorder deux projecteurs") flat = dbg.output_state(id) dbg.output_blend(id, 0.15, 0.15, 0, 0, 2.2) T.wait(4) ok("Edge Blend se règle", dbg.output_state(id) ~= flat) dbg.output_blend_reset(id)
    section("Projeter sur plusieurs surfaces") local zone = dbg.zone_add("Mur", 0.1, 0.1, 0.4, 0.6) dbg.zone_assign(zone, id) T.wait(3) same("une zone va sur une sortie", dbg.zone_output(zone), id) dbg.scene_capture("Chorus") T.wait(2) ok("un accord retient les zones", dbg.chord_has_scene("Chorus")) dbg.zone_remove(zone)
    section("Surveiller") key("M", "ctrl+shift") T.wait(6) ok("Ctrl+Shift+M ouvre la Master View", dbg.panel_visible("Master View")) dbg.show_panel("Master View", false) dbg.output_remove(id) T.wait(8) same("Remove la ferme", count(), before)
    section("Envoyer l'image à un autre logiciel") for _, k in ipairs({ "SpoutOutputNode", "TextureShareOutputNode", "NdiOutputNode" }) do node(k, "n_" .. k) dbg.set("n_" .. k, "enabled", 1) T.wait(6) ok(k .. " existe et dit qu'il n'est pas inclus", tostring(dbg.node_error("n_" .. k)):find(said(k == "NdiOutputNode" and "NDI output is not included in this version of BBFx: nothing is sent" or "Texture sharing is not included in this version of BBFx: nothing is sent"), 1, true), dbg.node_error("n_" .. k)) end
end)

page("guide/midi", function()
    object("cube", "cube_1m.mesh") section("Relier un bouton") dbg.midi_clear_bindings() dbg.midi_learn_port("cube", "position.x") T.wait(3) dbg.midi_inject(1, 0xB0, 20, 0) T.wait(3) dbg.midi_inject(1, 0xB0, 20, 127) T.wait(5) same("bouger le bouton relie l'entrée", dbg.midi_bindings(), 1)
    local top = dbg.get("cube", "position.x") dbg.midi_inject(1, 0xB0, 20, 0) T.wait(5) ok("et la conduit", top ~= dbg.get("cube", "position.x"), top)
    section("Ajuster une liaison") local file = T.tmp("midi.bbfx-project") dbg.save(file) dbg.midi_clear_bindings() dbg.new() T.wait(6) dbg.load(file) T.wait(8) same("la liaison est gardée dans le projet", dbg.midi_bindings(), 1) os.remove(file) dbg.midi_clear_bindings()
    same("trois mappings livrés", #dbg.list_files("data/mappings", ".bbfx-mapping"), 3)
    section("Dans le graphe") for _, k in ipairs({ "MidiInputNode", "MidiOutputNode" }) do node(k, "n_" .. k) ok(k .. " se crée", T.exists("n_" .. k)) end
    section("Brancher") fresh() dbg.midi_activity(true) local logged = dbg.midi_logged() dbg.midi_inject(1, 0x90, 60, 100) T.wait(6) ok("MIDI Activity montre ce qui arrive", dbg.midi_logged() > logged, dbg.midi_logged()) dbg.midi_activity(false)
    section("Aller plus loin avec le panneau Liaisons") object("cube", "cube_1m.mesh") dbg.learn_start("cube", "position.y") T.wait(4) ok("Learn attend un geste", dbg.learn_pending()) dbg.midi_inject(1, 0xB0, 33, 0) T.wait(4) dbg.midi_inject(1, 0xB0, 33, 127) T.wait(6) ok("un bouton MIDI le satisfait", not dbg.learn_pending()) dbg.learn_clear() dbg.midi_clear_bindings()
end)

page("guide/osc", function()
    object("cube", "cube_1m.mesh") node("OscInputNode", "tablette", nil, { address = "/salon/*" }) section("Recevoir") for _, a in ipairs({ "/salon/bouton", "/salon/fader" }) do dbg.osc_send("127.0.0.1:9000", a, a == "/salon/bouton" and 3 or 7) T.wait(20) near("`*` laisse passer " .. a, dbg.get("tablette", "value1"), a == "/salon/bouton" and 3 or 7) end
    section("Commander BBFx directement") node("OscInputNode", "commandes") same("adresse d'office", dbg.get_param("commandes", "address"), "/bbfx/*")
    dbg.osc_send("127.0.0.1:9000", "/bbfx/bpm", 128) T.wait(20) near("/bbfx/bpm", dbg.tempo(), 128, 0.1) dbg.osc_send("127.0.0.1:9000", "/bbfx/set/cube/position.y", 12) T.wait(20) near("/bbfx/set", dbg.get("cube", "position.y"), 12)
    dbg.osc_send("127.0.0.1:9000", "/bbfx/node/disable/cube", 1) T.wait(20) same("/bbfx/node/disable", dbg.get("cube", "enabled"), 0) dbg.osc_send("127.0.0.1:9000", "/bbfx/node/enable/cube", 1) T.wait(20) same("/bbfx/node/enable", dbg.get("cube", "enabled"), 1)
    dbg.osc_send("127.0.0.1:9000", "/bbfx/preset/load/galaxy", 1) T.wait(30) ok("/bbfx/preset/load", first_of("ParticleNode"))
    section("Envoyer") node("OscOutputNode", "envoi", nil, { address = "/salon/retour" }) ok("OscOutputNode a huit valeurs", dbg.has_input("envoi", "value1") and dbg.has_input("envoi", "value8"), dbg.node_state("envoi"))
end)

page("guide/manettes", function()
    object("cube", "cube_1m.mesh") dbg.gamepad_plug(true) T.wait(20) section("Brancher") ok("la manette est vue", dbg.gamepad_count() >= 1, dbg.gamepad_count())
    section("Relier une commande à une entrée") dbg.learn_start("cube", "rotation.y") T.wait(4) dbg.gamepad_move("leftStickX", 1) T.wait(10) ok("bouger le stick fait la liaison", not dbg.learn_pending()) dbg.gamepad_move("leftStickX", 0) T.wait(6) local a = dbg.get("cube", "rotation.y") dbg.gamepad_move("leftStickX", 1) T.wait(8) ok("le stick conduit l'entrée", dbg.get("cube", "rotation.y") ~= a) dbg.gamepad_move("leftStickX", 0) dbg.learn_clear()
    section("Dans le graphe") node("GamepadNode", "manette") node("MapperNode", "echelle", { in_min = -1, out_min = -180, out_max = 180 }) dbg.link("manette", "leftStickX", "echelle", "in") dbg.link("echelle", "out", "cube", "rotation.y") dbg.gamepad_move("leftStickX", 1) T.wait(10) near("stick à fond : 180 degrés", dbg.get("cube", "rotation.y"), 180, 1) dbg.gamepad_move("leftStickX", 0) T.wait(10) near("au repos : 0", dbg.get("cube", "rotation.y"), 0, 4)
    section("Allumer des nœuds avec un bouton") dbg.rack_learn_gamepad("cube") T.wait(4) dbg.gamepad_move("buttonA", 1) T.wait(6) dbg.gamepad_move("buttonA", 0) T.wait(6) local was = dbg.get("cube", "enabled") dbg.gamepad_move("buttonA", 1) T.wait(6) dbg.gamepad_move("buttonA", 0) T.wait(6) ok("un appui l'éteint", dbg.get("cube", "enabled") ~= was) dbg.gamepad_move("buttonA", 1) T.wait(6) dbg.gamepad_move("buttonA", 0) T.wait(6) same("le suivant le rallume", dbg.get("cube", "enabled"), was) dbg.gamepad_plug(false)
    section("Jouer tout de suite") fresh() object("cube", "cube_1m.mesh") dbg.gamepad_plug(true) T.wait(20)
    for _, m in ipairs({ { "ps5_vj_default", "PS5", { leftTrigger = 0, rightTrigger = 1, leftStickX = 2, leftStickY = 3, rightStickX = 4, rightStickY = 5 }, "dpadUp", 4 },
                         { "xbox_dj_setup", "Xbox", { leftStickX = 0, leftStickY = 1, rightStickX = 2, rightStickY = 3, leftTrigger = 4, rightTrigger = 5 }, "leftBumper", 4 },
                         { "switchpro_performance", "Switch Pro", { leftStickX = 0, leftStickY = 1, rightStickX = 2, rightStickY = 3 }, "leftTrigger", 10 } }) do
        dbg.gamepad_profile("resources/mappings/" .. m[1] .. ".bbfx-gamepad-mapping") T.wait(6)
        for control, i in pairs(m[3]) do
            -- Sur la manette simulée, une gâchette relâchée vaut -1 ; un fader n'est écrit que par un mouvement.
            local stick = control:find("Stick") local rest = stick and 0 or -1 dbg.fader_assign(i, "cube", "position.x")
            local function part() return (select(3, dbg.fader(i)) + 100) / 200 end      -- le fader montre la valeur de l'entrée, ici de -100 à 100
            dbg.gamepad_move(control, control:find("Y") and -1 or 1) T.wait(6) local full = part()
            dbg.gamepad_move(control, rest) T.wait(6) local back = part()
            ok(m[2] .. " : " .. control .. " conduit le fader " .. i + 1 .. ", puis le rend", math.abs(back - (stick and 0.5 or 0)) < 0.06 and full > 0.95, ("%.2f puis %.2f"):format(full, back))
        end
        for _, pad in ipairs({ { "buttonA", 0 }, { "buttonY", 3 }, { m[4], m[5] } }) do
            dbg.trigger_set_action(0, pad[2], "disable:cube") dbg.gamepad_move(pad[1], 1) T.wait(6) dbg.gamepad_move(pad[1], 0) T.wait(6) same(m[2] .. " : " .. pad[1] .. " joue le pad " .. pad[2] + 1, dbg.get("cube", "enabled"), 0)
            dbg.gamepad_move(pad[1], 1) T.wait(6) dbg.gamepad_move(pad[1], 0) T.wait(6)
        end
    end
    dbg.learn_clear() dbg.gamepad_plug(false)
end)

page("guide/dmx", function()
    section("Envoyer un canal à la main") node("DmxOutputNode", "fumee", nil, { universe = "7", channel = "10", count = "6" }) ok("une entrée par canal", dbg.has_input("fumee", "ch6") and not dbg.has_input("fumee", "ch7"))
    dbg.set("fumee", "ch1", 1) dbg.set("fumee", "ch2", 0.5) T.wait(4) same("1 devient 255", dbg.light.value(7, 10), 255) near("0,5 devient 128", dbg.light.value(7, 11), 128, 1)
    dbg.light.desk { blackout = true } T.wait(6) same("Au noir, d'office : s'éteint", dbg.light.value(7, 10), 0)
    dbg.ui_param("fumee", "in_dark", "keep") T.wait(6) same("Garde sa valeur", dbg.light.value(7, 10), 255) dbg.light.desk { blackout = false }
    section("Les projets d'avant") node("ArtnetOutputNode", "boitier", nil, { dest_ip = "127.0.0.1", universe = "3" }) ok("une Sortie Art-Net a toujours ses canaux", dbg.has_input("boitier", "ch1") and dbg.has_input("boitier", "ch3"))
    dbg.light.allow(true)      -- rien ne part sans accord ; ici vers ce PC seulement
    section("Recevoir d'une console de lumière") if bbfx.artnet.listen() then dbg.set("boitier", "ch1", 1) dbg.set("boitier", "ch2", 0.5) T.wait(25) local c = bbfx.artnet.getChannels(3) near("1 devient 255", c[1] * 255, 255) near("0,5 devient 128", c[2] * 255, 128, 1) bbfx.artnet.stop() else ok("port Art-Net libre", false) end
    node("ArtnetInputNode", "console", nil, { universe = "3" }) dbg.set("boitier", "ch1", 0.2) T.wait(20) local inspect = dbg.node_state("console") ok("chaque canal est une sortie de 0 à 1", pcall(dbg.get, "console", "ch1") and math.abs((dbg.get("console", "ch1") or -1) - 0.2) < 0.02, inspect)
    section("Un mur de LED") node("ArtnetVideoMapperNode", "mur") ok("source_texture, pixel_layout, pixel_format", dbg.has_input("mur", "source_texture") and dbg.get_param("mur", "pixel_layout") and dbg.get_param("mur", "pixel_format"))
end)

page("guide/plugins", function()
    section("Gérer ses plugins") for _, id in ipairs({ "example.lsystem-tree", "example.plasma-wave", "example.sdf-raymarch" }) do local before = #dbg.presets() ok(id .. " s'allume", bbfx.plugin.enable(id)) T.wait(12) bbfx.plugin.disable(id) T.wait(8) end
    section("La palette") for _, w in ipairs({ "timeline", "light", "perlin pulse", "mesh morph", "save", "panic" }) do ok("« " .. w .. " » trouve quelque chose", #dbg.palette_find(w) > 0) end
    section("En cas de souci") key("E", "ctrl+shift") T.wait(6) ok("Ctrl+Shift+E ouvre Plugin Errors", dbg.panel_visible("Plugin Errors##pmgr_err")) key("E", "ctrl+shift") T.wait(4)
    section("Installer") key("C", "ctrl+shift") T.wait(8) ok("Ctrl+Shift+C ouvre le Community Browser", dbg.panel_visible("Community Browser##v35")) key("C", "ctrl+shift") T.wait(4)
end)

page("guide/console", function()
    object("cube", "cube_1m.mesh") section("Premiers mots") dbg.lua_eval('set("cube", "position.y", 10)') T.wait(4) near("set donne une valeur", dbg.get("cube", "position.y"), 10) for _, c in ipairs({ "help()", "graph()", 'ports("cube")' }) do dbg.forget_errors("") ok(c .. " marche", pcall(dbg.lua_eval, c)) end
    section("Les gestes") local line, n = dbg.console_complete("dbg.crea") ok("Tab propose les commandes", n and n > 1, tostring(line) .. " " .. tostring(n))
    section("Fabriquer une scène") node("LFONode", "vague") dbg.link("vague", "out", "cube", "position.y") dbg.set("vague", "frequency", 0.5) ok("le cube suit la vague", (moves("cube", "position.y", 120)) > 0.5)
    section("Lancer un script") local file = T.tmp("scene.lua") local out = io.open(file, "w") out:write('dbg.create("LFONode", "depuis_script")') out:close() dbg.drop_file(file) ok("un fichier .lua déposé est lancé", T.wait_until(function() return T.exists("depuis_script") end, 120)) os.remove(file)
end)

assert(loadfile((os.getenv("BBFX_DOC_TOOLS") or ".") .. "/relecture_neuf.lua"))(T, page, section, ok, near, same, fresh, node, object, lamp, linked, first_of, click, key, stats, change, moves)
-- La relecture des pages de la 3.8.0, avec les mêmes fonctions.
assert(loadfile((os.getenv("BBFX_DOC_TOOLS") or ".") .. "/relecture_38.lua"))(T, page, section, ok, near, same, fresh, node, object, lamp, linked, first_of, click, key, stats, change, moves)
T.run(list)
