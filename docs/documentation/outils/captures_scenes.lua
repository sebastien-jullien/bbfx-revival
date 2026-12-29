-- captures_scenes.lua — met en scène chaque tâche décrite par la documentation et la photographie.
-- Variables : BBFX_DOC_SHOTS = dossier des images ; BBFX_DOC_SCENE = noms de scènes séparés par des
-- virgules (toutes si absent) ; BBFX_DOC_TOOLS = dossier de ce script (pour les clics droits et le texte).
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local OUT, TOOLS = os.getenv("BBFX_DOC_SHOTS") or ".", os.getenv("BBFX_DOC_TOOLS") or "."
local ONLY = os.getenv("BBFX_DOC_SCENE")

-- Avec le titre anglais d'une fenêtre, sa place est notée dans cadres.txt : images.py recadre d'après elle, dans toutes les langues.
-- Un panneau dont la fenêtre porte un autre nom que le menu.
local TITLES = { ["Learn Panel"] = "Learn Bindings", ["Plugin Manager"] = "Plugin Manager##v35", ["Community Browser"] = "Community Browser##v35",
    ["Plugin Errors"] = "Plugin Errors##pmgr_err", Gamepad = "Gamepad##gp_panel", About = "About BBFx Studio", Shortcuts = "Keyboard Shortcuts" }
local function shot(name, title)
    dbg.window_shot(OUT .. "/" .. name .. ".png") T.wait(3)
    if not title then return end
    local x, y, w, h = dbg.panel_rect(TITLES[title] or title)
    T.check("la fenêtre « " .. title .. " » est là", w > 0)
    local f = io.open(OUT .. "/cadres.txt", "a") f:write(("%s %d %d %d %d\n"):format(name, x, y, w, h)) f:close()
end
--- La place et la direction d'une lampe ajoutée à la main : un script garde celles d'office.
local function comme_ajoutee(set, lampe)
    for axe, place in pairs({ x = 60, y = 80, z = 120 }) do set(lampe, "position." .. axe, place) set(lampe, "direction." .. axe, -place / 100) end
end
local function hover(x, y) dbg.mouse(x, y, false) T.wait(6) end
local function click(x, y) dbg.mouse(x, y, false) T.wait(3) dbg.mouse(x, y, true) T.wait(2) dbg.mouse(x, y, false) T.wait(5) end
local function double(x, y)
    dbg.mouse(x, y, false) T.wait(3)
    for _ = 1, 2 do dbg.mouse(x, y, true) T.wait(1) dbg.mouse(x, y, false) T.wait(1) end
    T.wait(8)
end
local function drag(x0, y0, x1, y1, drop)
    dbg.mouse(x0, y0, false) T.wait(3) dbg.mouse(x0, y0, true) T.wait(3)
    for i = 1, 12 do dbg.mouse(x0 + (x1 - x0) * i / 12, y0 + (y1 - y0) * i / 12, true) T.wait(1) end
    if drop ~= false then dbg.mouse(x1, y1, false) T.wait(6) end
end
-- Pendant un essai, le Studio ignore les gestes venus du PC. Il relit `dbg._each_frame` à chaque image : une valeur absente lève
-- ce filtre. Le clic droit ou le texte part alors d'un autre programme, puis l'essai reprend quand le geste est reçu.
local function helper(rest, x, y)
    if x then dbg.mouse(x, y, false) end T.wait(6)
    local signal, since, turn, after = OUT .. "/geste_fait.txt", os.time(), 0, 0
    local step = rawget(dbg, "_each_frame")
    os.remove(signal)
    setmetatable(dbg, { __index = function(_, key)
        if key ~= "_each_frame" then return nil end
        turn = turn + 1 if x then dbg.mouse(x, y, false) end      -- sinon la vraie souris reprend la main
        if turn == 2 then
            os.execute(('start "" /b powershell -NoProfile -ExecutionPolicy Bypass -File "%s/geste.ps1" -Dossier "%s" -Signal "%s" %s >nul 2>&1')
                :format(TOOLS, os.getenv("BBFX_DOC_STUDIO") or ".", signal, rest))
        end
        local seen = io.open(signal) if seen then seen:close() after = after + 1 end
        if after < 15 and os.time() - since < 40 then return nil end
        setmetatable(dbg, nil) rawset(dbg, "_each_frame", step) return step
    end })
    rawset(dbg, "_each_frame", nil) T.wait(1) os.remove(signal) T.wait(4)
end
local function right(x, y) helper(("-X %d -Y %d"):format(math.floor(x), math.floor(y)), x, y) end
local function type_text(text) helper(('-Texte "%s"'):format(text)) end
-- Une touche simulée laisse Ctrl et Maj appuyés pour l'interface : F24 seule les relâche.
local function release() dbg.press("F24", "") T.wait(2) end
local function close() dbg.press("Escape") T.wait(4) dbg.press("Escape") T.wait(4) hover(1300, 985) end
local pose = dofile(TOOLS .. "/pose.lua")(T, OUT)
local function fresh() dbg.new() T.wait(8) dbg.toast_clear() end
local function node(kind, name, x, y) dbg.create(kind, name) T.wait(4) end

local S = {}

function S.interface()
    dbg.open_demo("demo_vj_full") T.wait(70)
    dbg.select("geosphere") T.wait(6) dbg.toast_clear() T.wait(3)
    shot("interface_complete")
end

function S.menus()
    dbg.open_demo("demo_mesh_morph") T.wait(50) dbg.toast_clear()
    -- Le menu ouvert, avec un peu de ce qui l'entoure : sa place dépend de la langue.
    local function menu(name, submenu)
        local x, y, w, h = dbg.panel_rect("###Menu_00")
        T.check("le menu est ouvert : " .. name, h > 20)
        if submenu then local a, b, c, d = dbg.panel_rect("###Menu_01") w, h = a + c - x, math.max(y + h, b + d) - y end
        shot(name) x = math.max(0, x - 60)
        local f = io.open(OUT .. "/cadres.txt", "a") f:write(("%s %d 0 %d %d\n"):format(name, x, w + 120, y + h + 20)) f:close()
    end
    local x = 8.0      -- chaque titre : son texte, puis l'espace entre deux
    for _, m in ipairs({ { "file", "File" }, { "edit", "Edit" }, { "view", "View" }, { "connect", "Connect" }, { "stage", "Stage" }, { "plugins", "Plugins" }, { "help", "Help" } }) do
        local wide = utf8.len(dbg.tr(m[2])) * 8 + 16
        click(x + wide / 2, 10) menu("menu_" .. m[1]) x = x + wide
        if m[1] == "file" then hover(60, 101) T.wait(20) menu("menu_file_modeles", true) hover(60, 141) T.wait(20) menu("menu_file_demos", true) close() end   -- un sous-menu demande un Échap de plus
        close()
    end
end

function S.graphe()
    fresh() T.wait(150) shot("graphe_vide")
    dbg.open_demo("demo_mesh_morph") T.wait(60) dbg.toast_clear()
    right(850, 640) shot("graphe_creer_noeud")
    for i, y in ipairs({ 660, 700, 740 }) do hover(900, y) T.wait(12) shot("graphe_creer_noeud_" .. i) end
    close()
    double(850, 640) T.wait(8) type_text("calcul") shot("graphe_recherche") close()
    dbg.comment("geosphere", "La boule du refrain") dbg.select_nodes("geosphere", "perlin") T.wait(4)
    dbg.group("Boule") T.wait(20) shot("graphe_groupe_commentaire")
end

function S.noeud()
    dbg.open_demo("demo_mesh_morph") T.wait(60) dbg.toast_clear()
    right(1122, 218) shot("graphe_menu_noeud") close()
    right(930, 141) shot("graphe_menu_lien") close()
end

function S.inspector()
    fresh()
    local list = { { "SceneObjectNode", "objet" }, { "ParticleNode", "particules" }, { "MathNode", "calcul" }, { "ShaderFxNode", "shader" },
        { "CameraNode", "camera" }, { "LuaAnimationNode", "script" }, { "LightNode", "lampe" }, { "PostProcessNode", "effet" },
        { "MapperNode", "echelle" }, { "TextureNode", "texture" } }
    for _, n in ipairs(list) do dbg.create(n[1], n[2]) end T.wait(12)
    dbg.link("objet", "entity", "texture", "entity") dbg.set_param("texture", "texture", "RustySteel.jpg") T.wait(10)
    for _, n in ipairs(list) do dbg.select(n[2]) T.wait(8) shot("inspector_" .. n[2]) end
    dbg.select("lampe") T.wait(6) right(1490, 183) shot("inspector_menu") close()
    dbg.select_nodes("objet", "lampe", "camera") T.wait(6) shot("inspector_plusieurs")
end

function S.viewport()
    fresh()
    dbg.create("SceneObjectNode", "ogre") dbg.create("LightNode", "lampe") T.wait(6)
    dbg.set_param("ogre", "mesh_file", "ogrehead.mesh") dbg.set_param("ogre", "material", "")
    comme_ajoutee(dbg.set, "lampe") T.wait(10)
    dbg.select("ogre") T.wait(6) hover(492, 300)
    shot("viewport_deplacer")
    dbg.focus_panel("Viewport") dbg.press("E") T.wait(8) shot("viewport_tourner")
    dbg.press("T") T.wait(8) shot("viewport_taille")
    dbg.press("A") T.wait(4)
    dbg.clear_selection() T.wait(6) right(230, 150) hover(270, 164) T.wait(20) shot("viewport_menu_vide") click(1200, 989) T.wait(12)
    right(492, 300) hover(530, 314) T.wait(20) shot("viewport_menu_objet") close()
end

-- Une matière fabriquée dans le Material Editor et posée sur un objet
function S.matiere()
    fresh()
    dbg.create("SceneObjectNode", "ogre") dbg.create("LightNode", "lampe") T.wait(6) dbg.set_param("ogre", "mesh_file", "ogrehead.mesh")
    for axe, valeur in pairs({ x = 60, y = 80, z = 120 }) do dbg.set("lampe", "position." .. axe, valeur) end T.wait(6)
    dbg.material_create("Argile rouge") dbg.set_param("ogre", "material", "Argile rouge")
    dbg.show_panel("Material Editor", true) T.wait(14)   -- sa place vient de disposition.ini
    click(1240, 88) T.wait(8) shot("matiere_liste") click(860, 159) T.wait(8)          -- la liste, puis la deuxième ligne
    dbg.material_edit("Argile rouge", "diffuse", 0.9, 0.12, 0.08) dbg.material_edit("Argile rouge", "ambient", 0.35, 0.02, 0.02)
    dbg.material_edit("Argile rouge", "specular", 1, 0.8, 0.6) dbg.toast_clear() T.wait(12) hover(1300, 985) shot("p_material_editor")
    dbg.show_panel("Material Editor", false) T.wait(6)
end

-- Une manette simulée par le banc d'essai, puis une liaison faite en un geste
function S.manette()
    fresh() dbg.create("SceneObjectNode", "cube") T.wait(8)
    dbg.gamepad_plug(true) T.wait(30) dbg.gamepad_count(true)
    dbg.show_panel("Gamepad", true) T.wait(14) dbg.gamepad_move("leftStickX", 0.6) dbg.gamepad_move("buttonA", 1) T.wait(10) shot("p_gamepad", "Gamepad")
    dbg.gamepad_move("leftStickX", 0) dbg.gamepad_move("buttonA", 0) dbg.show_panel("Gamepad", false) T.wait(6)
    dbg.learn_start("cube", "rotation.y") T.wait(4) dbg.gamepad_move("leftStickX", 1) T.wait(8)
    T.check("le stick commande la rotation", dbg.get("cube", "rotation.y") > 0.9, dbg.get("cube", "rotation.y"))
    dbg.show_panel("Learn Panel", true) T.wait(14) shot("p_learn_manette", "Learn Panel") dbg.show_panel("Learn Panel", false) dbg.gamepad_plug(false) T.wait(6)
end

function S.timeline()
    fresh()
    dbg.create("LightNode", "lampe") dbg.create("SceneObjectNode", "boule") T.wait(8)
    dbg.timeline_paused(true)
    for _, k in ipairs({ { 0, 1 }, { 4, 6 }, { 8, 2 }, { 12, 8 }, { 16, 1 } }) do dbg.keyframe("lampe", "power", k[1], k[2]) end
    for _, k in ipairs({ { 0, 0 }, { 6, 180 }, { 16, 360 } }) do dbg.keyframe("boule", "rotation.y", k[1], k[2]) end
    dbg.seek(5) T.wait(4) dbg.focus_panel("Timeline")
    dbg.press("M") T.wait(4) dbg.seek(12) T.wait(2) dbg.press("M") T.wait(4)
    local x0, y0 = dbg.timeline_point(4) local x1 = dbg.timeline_point(12)
    dbg.hold_shift(true) T.wait(2) drag(x0, y0, x1, y0) dbg.hold_shift(false) T.wait(4)
    dbg.seek(6.5) T.wait(6) shot("timeline_complete")
    local cx, cy = dbg.chord_point("Verse", 6) right(cx, cy) shot("timeline_menu_accord") close()
    local ok, kx, ky = pcall(dbg.lane_point, "lampe", "power", 4, 6)
    if ok and kx then right(kx, ky) shot("timeline_menu_cle") close() double(kx, ky) T.wait(6) shot("timeline_edit_cle") close() end
    right(245, 892) shot("timeline_menu_piste") close()
    click(215, 740) T.wait(5) close()
    right(420, 772) shot("timeline_regle") close()
end

local perf_scene = function()
    dbg.open_demo("demo_vj_full") T.wait(60) dbg.toast_clear()
    dbg.trigger_set_action(0, 0, "chord:Intro") dbg.trigger_set_action(0, 1, "chord:Chorus") dbg.trigger_set_action(0, 2, "enable:confetti")
    dbg.trigger_set_action(0, 3, "disable:galaxy") dbg.trigger_set_action(0, 4, "preset:kaleidoscope")
    dbg.trigger_set_macro(0, 5, { "enable:confetti", "wait:4", "disable:confetti" })
    dbg.trigger_set_action(0, 6, "set_param:perlin.displacement=0.8") dbg.trigger_set_action(0, 7, "reset:perlin.displacement")
    dbg.fader_assign(0, "perlin", "displacement") dbg.fader_assign(1, "hue", "hue_shift") dbg.fader_assign(2, "geosphere", "scale.x") dbg.fader_assign(3, "light_key", "power")
    dbg.performance_mode(true) T.wait(25)
end

function S.performance()
    perf_scene()
    dbg.trigger_fire(0, 2) T.wait(20) shot("performance")
    local L = {} for _, r in ipairs(dbg.perf_layout()) do L[r.name] = r print("PLACE", r.name, r.x0, r.y0, r.x1, r.y1) end
    local function mid(n) local r = L[n] return (r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2 end
    for _, r in ipairs(dbg.perf_layout()) do
        if r.name:find("rigger") or r.name:find("pad") then L.pad = L.pad or r end
        if r.name:find("fader") and not r.name:find("cross") then L.fad = L.fad or r end
    end
    if L.pad then right(mid("pad")) shot("performance_menu_pad") close() end
    if L.fad then right(mid("fad")) shot("performance_menu_fader") close() end
end

-- Ouvre un panneau flottant, le photographie, le referme.
local function panel(name, file, wait)
    dbg.show_panel(name, true) T.wait(wait or 14) shot(file, name)
end
local function hide(name) dbg.show_panel(name, false) T.wait(3) end

function S.sorties()
    dbg.open_demo("demo_projection_mapping") T.wait(50) dbg.toast_clear()
    local a, b = dbg.output_add(1280, 720), dbg.output_add(1280, 720) T.wait(15)
    dbg.output_warp(a, 0.05, 0.08, 0.95, 0, 0, 1, 0.92, 0.95) dbg.output_blend(a, 0, 0.2, 0, 0, 2.2) dbg.output_blend(b, 0.2, 0, 0, 0, 2.2) T.wait(8)
    dbg.zone_add("Mur gauche", 0.03, 0.15, 0.36, 0.7) dbg.zone_add("Mur droit", 0.55, 0.15, 0.42, 0.7) T.wait(4)
    dbg.zone_assign(0, a) dbg.zone_assign(1, b) T.wait(4)
    panel("Output Manager", "p_output_manager", 20) hide("Output Manager")
    dbg.show_panel("Surface Editor", true) T.wait(14)
    click(490, 470) hover(1300, 985) shot("p_surface_editor", "Surface Editor") hide("Surface Editor")   -- une zone choisie, ses réglages à droite
    panel("Master View", "p_master_view", 20) hide("Master View")
    dbg.output_remove(a) dbg.output_remove(b) T.wait(6)
end

function S.midi()
    dbg.open_demo("demo_vj_full") T.wait(50) dbg.toast_clear()
    dbg.midi_ports({ "Launch Control" }, { "Launch Control" }) T.wait(140)
    dbg.midi_open(0) dbg.midi_activity(true) T.wait(6)
    panel("MIDI Activity", "p_midi_activity_vide", 4)
    for i = 0, 10 do dbg.midi_in(0, 0.05, 0xB0, 21 + i % 3, 10 * i) T.wait(1) end
    dbg.midi_in(0, 0.05, 0x90, 36, 110) dbg.midi_in(0, 0.05, 0x80, 36, 0) T.wait(6)
    shot("p_midi_activity", "MIDI Activity") hide("MIDI Activity")
    dbg.midi_learn_fader(0) T.wait(2) dbg.midi_in(0, 0.05, 0xB0, 21, 64) T.wait(4)
    dbg.midi_learn_trigger(0) T.wait(2) dbg.midi_in(0, 0.05, 0x90, 36, 100) T.wait(4)
    dbg.midi_learn_port("perlin", "displacement") T.wait(2) dbg.midi_in(0, 0.05, 0xB0, 22, 64) T.wait(4)
    print("LIAISONS", dbg.midi_bindings_json())
    panel("MIDI Mapping", "p_midi_mapping") hide("MIDI Mapping")
    panel("Learn Panel", "p_learn_panel") hide("Learn Panel")
    panel("Effect Rack", "p_effect_rack") hide("Effect Rack")
end

function S.osc()
    fresh()
    dbg.create("OscInputNode", "osc") T.wait(10)
    local port = dbg.get_param("osc", "port")
    for _, m in ipairs({ { "/bbfx/set/osc/enabled", 1 }, { "/live/track/1/volume", 0.8 }, { "/live/track/2/volume", 0.4 }, { "/bbfx/bpm", 128 } }) do
        bbfx.osc.send("127.0.0.1:" .. port, m[1], m[2]) T.wait(3)
    end
    T.wait(10) print("BPM", dbg.tempo())
    panel("OSC Browser", "p_osc_browser") hide("OSC Browser")
end

function S.set_editor()
    fresh()
    dbg.set_list('{"version":1,"segments":[{"name":"Ouverture","source":"","duration_bars":8,"bpm":120,"transition":"fade_in","transition_beats":4,"notes":"Lumières basses"},' ..
        '{"name":"Refrain","source":"","duration_bars":16,"bpm":128,"transition":"crossfade","transition_beats":8,"notes":"Boule au centre"},' ..
        '{"name":"Final","source":"","duration_bars":8,"bpm":128,"transition":"fade_out","transition_beats":8,"notes":""}]}') T.wait(6)
    panel("Set Editor", "p_set_editor") click(560, 372) T.wait(4) shot("p_set_editor_segment", "Set Editor")
    dbg.set_play() T.wait(40) shot("p_set_editor_lecture", "Set Editor") dbg.set_stop() hide("Set Editor")
end

function S.outils()
    dbg.open_demo("demo_mesh_morph") T.wait(50) dbg.toast_clear()
    dbg.create("PostProcessNode", "flou") dbg.create("PostProcessNode", "bords") T.wait(6)
    dbg.ui_param("flou", "compositor", "Kaleidoscope") T.wait(4) dbg.ui_param("bords", "compositor", "ChromaticAberration") T.wait(12)
    panel("Compositor Stack", "p_compositor_stack") hide("Compositor Stack")
    dbg.ui_set("geosphere", "position.y", 10) dbg.ui_set("geosphere", "position.x", 5) T.wait(4)
    panel("Undo History", "p_undo_history") hide("Undo History")
    panel("Scene Hierarchy", "p_scene_hierarchy") hide("Scene Hierarchy")
    panel("Shader Gallery", "p_shader_gallery", 40) hide("Shader Gallery")
    panel("Plugin Manager", "p_plugin_manager") hide("Plugin Manager")
end

function S.asset_browser()
    dbg.open_demo("demo_mesh_morph") T.wait(50) dbg.toast_clear()
    dbg.focus_panel("Asset Browser") T.wait(8) shot("asset_browser")
    -- Dans l'ordre : Meshes, Textures, Presets.
    for i, y in ipairs({ 792, 812, 932 }) do click(240, y) T.wait(15) shot("asset_browser_" .. i) end
    dbg.focus_panel("Timeline")
end

function S.dialogues()
    dbg.open_demo("demo_mesh_morph") T.wait(40) dbg.toast_clear()
    dbg.ui_set("geosphere", "position.y", 10) T.wait(4)
    dbg.request("new") T.wait(10) shot("dialogue_non_enregistre", "Unsaved changes") dbg.answer_leave("cancel") T.wait(6)
    click(28, 10) click(60, 235) T.wait(10) shot("dialogue_export", "Export") close()
        dbg.press("P", "ctrl shift") release() T.wait(8) shot("palette_commandes", "Command Palette##bbfx_palette") close()
end

-- Le pas à pas « premier visuel », dans l'ordre où la page le raconte.
function S.premier()
    fresh() T.wait(150) shot("premier_1_vide")
    double(1010, 680) T.wait(8) type_text("objet") shot("premier_2_recherche") close()
    dbg.create("SceneObjectNode", "ogre") T.wait(8) dbg.select("ogre") T.wait(6)
    click(1495, 105) T.wait(10) shot("premier_3_maillage") close()
    dbg.ui_param("ogre", "mesh_file", "ogrehead.mesh") dbg.ui_param("ogre", "material", "") T.wait(16)
    dbg.create("LightNode", "lampe") T.wait(6) comme_ajoutee(dbg.ui_set, "lampe") T.wait(10)
    pose({ time = { 0, 0 }, lampe = { 0, 240 }, ogre = { 280, 0 } })
    dbg.select("lampe") T.wait(6) shot("premier_3_lampe") dbg.clear_selection() T.wait(3)
    dbg.select("ogre") T.wait(6) shot("premier_4_objet")
    click(1426, 630) T.wait(8) shot("premier_5_ajouter_effet") click(1470, 650) T.wait(30)
    local effects = 0 for _, n in ipairs(T.nodes()) do if dbg.node_type(n) == "PerlinFxNode" then effects = effects + 1 end end
    T.check("premier visuel : le clic a posé un PerlinFxNode", effects == 1, effects) dbg.clear_selection() T.wait(4) shot("premier_6_bosses")
    dbg.load_preset("mirror_kaleidoscope") T.wait(30) shot("premier_7_kaleidoscope")
    dbg.performance_mode(true) T.wait(20) shot("premier_8_performance") dbg.performance_mode(false) T.wait(6)
end

function S.creation()
    dbg.open_demo("demo_mesh_morph") T.wait(60) dbg.toast_clear()
    right(960, 420) hover(1000, 681) T.wait(20) shot("graphe_creer_scene") close()
end

-- L'assistant, avec une réponse écrite d'avance : aucun abonnement n'est consommé.
function S.assistant()
    local A = dbg.assistant
    fresh() dbg.create("SceneObjectNode", "cristal") T.wait(6) dbg.set_param("cristal", "mesh_file", "crystal.mesh") dbg.set_param("cristal", "material", "Matter/Chrome")
    dbg.create("LightNode", "lampe") T.wait(6) comme_ajoutee(dbg.set, "lampe") dbg.select("cristal") T.wait(20)
    A.settings { enabled = true, provider = "claude", choice = "claude", checked = true, warned = true } A.new() A.show(true) T.wait(20)
    A.play { { tool = "node", args = { node = "cristal" } }, { say = "Je relie un oscillateur à sa rotation." },
        { tool = "build", args = { nodes = { { name = "vague", type = "LFONode" } }, links = { { from = "vague.out", to = "cristal.rotation.y" } } } }, { tool = "picture", args = {} },
        { say = "C'est fait : le cristal **tourne** au rythme du nœud [vague](node:vague).\n\n- Sa vitesse se règle sur **Fréquence**, dans l'[Inspecteur](panel:Inspector).\n- Pour l'arrêter, éteins le nœud avec **Allumé**.\n\nPour aller plus loin : [les liens](page:guide/graphe)." } }
    A.ask("Fais tourner le cristal, et dis-moi où régler sa vitesse.") T.wait(4)
    T.check("la réponse est finie", T.wait_until(function() return not A.state().answering end, 900))
    dbg.toast_clear() hover(1300, 985) T.wait(20) shot("p_assistant", "Assistant")
    A.show(false) A.show_settings() T.wait(40) hover(1300, 985) shot("p_settings_assistant", "Settings") close()
    for _, one in ipairs(A.list()) do A.remove(one.id) end
    A.settings { enabled = false, provider = "", choice = "claude", checked = false, warned = false }
end

function S.console()
    fresh() dbg.create("SceneObjectNode", "cube") dbg.create("LightNode", "lampe") dbg.create("CameraNode", "camera") T.wait(20) dbg.toast_clear()
    dbg.show_panel("Console", true) T.wait(12)
    click(700, 692) type_text("graph()") dbg.press("Return") T.wait(8) click(700, 692) type_text("return dbg.fps()") dbg.press("Return") T.wait(10)
    shot("p_console", "Console") dbg.show_panel("Console", false)
end

function S.fondu()
    dbg.open_demo("demo_mesh_morph") T.wait(60) dbg.toast_clear()
    dbg.performance_mode(true) T.wait(20)
    dbg.crossfade_capture("A") dbg.crossfade_preset("B", "perlin_sphere") T.wait(6)
    dbg.fader_auto() T.wait(4) dbg.crossfade_set(0.35) T.wait(50) shot("performance_fondu")
    right(1370, 285) shot("performance_menu_fader") close()
    if not dbg.performance_mode() then dbg.performance_mode(true) end T.wait(4) dbg.performance_mode(false) T.wait(6)
end

-- Les exemples du guide des développeurs : un preset, un plugin et un shader écrits à la main.
function S.developpeur()
    fresh()
    local function write(path, text) bbfx.fs.writeFile(path, text) end
    write(os.getenv("BBFX_USER_DIR") .. "/documents/presets/ma_boule.lua", [[
return {
    name = "ma_boule", version = 2, category = "Geometry",
    description = "Une boule qui respire",
    tags = { "boule" },
    build = function()
        return {
            primary = "vague",
            nodes = {
                { name = "boule",   type = "SceneObjectNode", params = { mesh_file = "geosphere4500.mesh" } },
                { name = "bosses",  type = "PerlinFxNode" },
                { name = "vague",   type = "LFONode" },
                { name = "echelle", type = "MapperNode" },
            },
            links = {
                { from = "boule",   fromPort = "entity", to = "bosses",  toPort = "entity" },
                { from = "vague",   fromPort = "out",    to = "echelle", toPort = "in" },
                { from = "echelle", fromPort = "out",    to = "bosses",  toPort = "displacement" },
            },
        }
    end,
}
]])
    dbg.load_preset("ma_boule") T.wait(30) shot("dev_preset")
    T.check("le preset écrit à la main crée 4 nœuds", dbg.get("vague", "frequency") ~= nil and #dbg.graph_links() >= 3)
    print("LIENS", table.concat(dbg.graph_links(), " ; "))
    fresh()
    dbg.plugin_new_wizard("mon-nom.essai", "node_fx") T.wait(4)
    dbg.plugin_new_wizard("mon-nom.anneaux", "shader") T.wait(4)
    bbfx.plugin.scan() bbfx.plugin.enable("mon-nom.essai") bbfx.plugin.enable("mon-nom.anneaux") T.wait(10)
    print("PLUGINS", bbfx.plugin.info("mon-nom.essai").state, bbfx.plugin.info("mon-nom.anneaux").state)
    dbg.create("mon-nom.essai.my-fx", "double") T.wait(8) dbg.set("double", "in", 3) dbg.set("double", "gain", 2) T.wait(6)
    T.check("le nœud du plugin calcule 3 x 2", math.abs(dbg.get("double", "out") - 6) < 0.001)
    dbg.load_preset("mon-nom.anneaux.my-shader") T.wait(30) dbg.show_panel("Plugin Manager", true) T.wait(10) shot("dev_plugin", "Plugin Manager")
    dbg.show_panel("Plugin Manager", false)
    for _, id in ipairs({ "mon-nom.essai", "mon-nom.anneaux" }) do bbfx.plugin.disable(id) end
end

-- Tous les éléments qu'un plugin peut mettre dans son panneau, et un réglage de l'Inspector remplacé
S.dev_elements = function()
    fresh()
    local ui, vu = bbfx.ui, 0
    local photo = bbfx.images.load("resources/materials/textures/Water01.jpg")
    ui.registerPanel("Mon panneau", function()
        ui.text("text") ui.sameLine() ui.textColored(1, 0.5, 0, 1, "textColored") ui.sameLine() ui.textDisabled("textDisabled")
        ui.textWrapped("textWrapped passe à la ligne quand la place manque.") ui.bulletText("bulletText")
        ui.button("button") ui.sameLine() ui.smallButton("smallButton") ui.sameLine() ui.radioButton("radioButton", true) ui.checkbox("checkbox", true)
        ui.sliderFloat("sliderFloat", 0.5, 0, 1) ui.sliderFloat3("sliderFloat3", 0.1, 0.2, 0.3, 0, 1) ui.sliderInt("sliderInt", 3, 0, 10)
        ui.inputFloat("inputFloat", 1.5, 0.1) ui.inputInt("inputInt", 4, 1) ui.inputText("inputText", "mot")
        ui.combo("combo", 0, { "un", "deux", "trois" }) ui.listBox("listBox", 1, { "un", "deux", "trois" }, 3) ui.colorEdit3("colorEdit3", 1, 0.3, 0)
        ui.separator()
        ui.plotLines("plotLines", { 0, 1, 0.5, 0.8, 0.2 }, "", 0, 1, 200, 40) ui.plotHistogram("plotHistogram", { 0.2, 1, 0.5, 0.7 }, "", 0, 1, 200, 40)
        ui.progressBar(0.4, "progressBar 40 %", 200, 18) ui.image(photo.getTextureName(), 48, 48) ui.sameLine() ui.text("image")
        ui.collapsingHeader("collapsingHeader") ui.treeNode("treeNode")
        if ui.beginTabBar("onglets") then
            if ui.beginTabItem("beginTabItem") then ui.text("Un onglet") ui.endTabItem() end
            ui.endTabBar()
        end
    end)
    T.wait(4) dbg.show_panel("Mon panneau", true) T.wait(12) shot("dev_elements", "Mon panneau")
    ui.unregisterPanel("Mon panneau")
    ui.registerInspectorWidget("decay", function(_, _, v) vu = vu + 1 return ui.sliderFloat("decay à moi", v, 0, 1) end)
    dbg.create("TextureFeedbackNode", "trace") T.wait(6) dbg.select("trace") T.wait(10)
    T.check("le réglage remplacé est dessiné", vu > 0)
end

-- Les trois genres de fond du SkyboxNode, avec la même couleur
S.ciels = function()
    fresh()
    dbg.create_with_param("SceneObjectNode", "ogre", "mesh_file", "ogrehead.mesh") dbg.create("LightNode", "lampe") T.wait(6)
    comme_ajoutee(dbg.ui_set, "lampe") T.wait(6)
    for _, genre in ipairs({ "color", "gradient", "skybox" }) do
        dbg.create_with_param("SkyboxNode", "ciel", "sky_type", genre) T.wait(4)
        dbg.set_param("ciel", "bg_color", "0.2,0.6,1") T.wait(8) dbg.screenshot(OUT .. "/ciel_" .. genre .. ".png") T.wait(4)
        dbg.delete("ciel") T.wait(5)
    end
end

T.run((function()
    local list = {}
    local function add(name)
        table.insert(list, { name, function() dbg.window_size(1600, 1000) T.wait(12) S[name]() T.check("scène " .. name, true) end })
    end
    if ONLY then for name in ONLY:gmatch("[%w_]+") do add(name) end
    else for name in pairs(S) do add(name) end end
    return list
end)())
