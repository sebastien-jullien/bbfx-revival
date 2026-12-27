-- tutoriels.lua — déroule les pas à pas du guide, vérifie leur résultat et le photographie.
-- Variables : BBFX_DOC_SHOTS = dossier des images ; BBFX_DOC_SCENE = pas à pas voulus, séparés par des virgules ;
-- BBFX_DOC_TOOLS = dossier de ce script.
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local OUT, ONLY = os.getenv("BBFX_DOC_SHOTS") or ".", os.getenv("BBFX_DOC_SCENE")
local list = {}
local pose = dofile((os.getenv("BBFX_DOC_TOOLS") or ".") .. "/pose.lua")(T, OUT)

local function shot(name) dbg.toast_clear() T.wait(2) dbg.window_shot(OUT .. "/" .. name .. ".png") T.wait(3) end
local function step(name, fn)
    if ONLY and not ("," .. ONLY .. ","):find("," .. name .. ",", 1, true) then return end
    table.insert(list, { name, function()
        dbg.window_size(1600, 1000) dbg.new() T.wait(10) dbg.toast_clear() dbg.mouse(1300, 985, false)
        fn()
        dbg.new() T.wait(6)
    end })
end
local function node(type_, name, ports, params)
    dbg.create(type_, name) T.wait(6)
    for k, v in pairs(params or {}) do dbg.ui_param(name, k, v) T.wait(3) end
    for k, v in pairs(ports or {}) do dbg.ui_set(name, k, v) end
    T.wait(3)
end
-- View > Use Editor Camera, à la souris : la caméra du graphe prend la main, puis la rend.
local function menu_camera()
    for _, p in ipairs({ { 124, 10 }, { 160, 342 } }) do
        dbg.mouse(p[1], p[2], false) T.wait(4) dbg.mouse(p[1], p[2], true) T.wait(2) dbg.mouse(p[1], p[2], false) T.wait(6)
    end
    dbg.mouse(1300, 985, false)
end
-- Un cube posé remplit la vue : la molette recule la caméra.
local function back(turns)
    dbg.mouse(500, 400, false) T.wait(2) for _ = 1, turns do dbg.mouse_wheel(-1) T.wait(2) end
end
-- La vue 3D et le graphe, en grand : les panneaux des deux côtés sont fermés le temps de la photo.
local function wide(name, places, reduced)
    dbg.show_panel("Presets", false) dbg.show_panel("Inspector", false) T.wait(10)
    pose(places, reduced) T.wait(30) shot(name)
    dbg.show_panel("Presets", true) dbg.show_panel("Inspector", true) T.wait(10)
end
local function linked(text) return table.concat(dbg.graph_links(), "\n"):find(text, 1, true) ~= nil end
local function lamp() node("LightNode", "lampe", { ["position.x"] = 60, ["position.y"] = 80, ["position.z"] = 120 }) end

step("tour", function()
    node("SceneObjectNode", "cube", nil, { mesh_file = "cube_1m.mesh", material = "" }) lamp()
    dbg.keyframe("cube", "rotation.y", 0, 0) dbg.keyframe("cube", "rotation.y", 4, 360) T.wait(4)
    dbg.mouse(500, 400, false) for _ = 1, 6 do dbg.mouse_wheel(-1) T.wait(2) end dbg.mouse(1300, 985, false)
    -- La tête est placée juste avant la mi-course, puis la lecture s'arrête au battement 2.
    local function halfway()
        dbg.seek(1.8) T.wait_until(function() local b = dbg.playhead() return b >= 2 and b < 3 end, 120) dbg.press("Space") T.wait(4)
    end
    halfway()
    T.near("à mi-course, le cube a fait un demi-tour", dbg.get("cube", "rotation.y"), 180, 25)
    dbg.press("Space") pose({ time = { 0, 0 }, cube = { 300, 0 }, lampe = { 0, 240 } }) halfway() dbg.select("cube") dbg.focus_panel("Timeline") T.wait(8) shot("tuto_tour")
end)

step("son", function()
    node("SceneObjectNode", "boule", nil, { mesh_file = "geosphere4500.mesh", material = "" }) lamp()
    node("AudioAnalyzerNode", "analyse")
    T.check("la capture est créée et reliée toute seule", linked("analyse_capture.audio -> analyse.audio"))
    node("MapperNode", "echelle")
    local base = dbg.get("boule", "scale.x")
    dbg.ui_set("echelle", "in_max", 0.4) dbg.ui_set("echelle", "out_min", base) dbg.ui_set("echelle", "out_max", base * 2)
    dbg.link("analyse", "band_1", "echelle", "in")
    for _, axis in ipairs({ "x", "y", "z" }) do dbg.link("echelle", "out", "boule", "scale." .. axis) end T.wait(6)
    local top = 0
    for _ = 1, 40 do dbg.audio_feed(0.8, 90) T.wait(1) top = math.max(top, dbg.get("boule", "scale.x")) end
    print("ECHELLE", base, top, dbg.get("analyse", "band_0"), dbg.get("analyse", "band_1"), dbg.get("analyse", "band_2"))
    for _, hz in ipairs({ 440, 2000, 4000, 9000 }) do
        for _ = 1, 8 do dbg.audio_feed(0.8, hz) T.wait(1) end
        print("BANDES", hz, dbg.get("analyse", "band_1"), dbg.get("analyse", "band_3"), dbg.get("analyse", "band_6"))
    end
    T.check("un son grave fait grossir la boule", top > base * 1.1, base .. " puis " .. top)
    for _ = 1, 60 do dbg.audio_feed(0, 90) T.wait(1) end back(6)
    dbg.show_panel("Presets", false) dbg.show_panel("Inspector", false) T.wait(10)
    pose({ analyse_capture = { 0, 0 }, analyse = { 320, 0 }, echelle = { 640, 60 }, boule = { 940, 0 }, time = { 0, 200 }, lampe = { 0, 270 } }, { "time", "lampe" })
    for _ = 1, 40 do dbg.audio_feed(0.8, 90) T.wait(1) end
    dbg.toast_clear() dbg.window_shot(OUT .. "/tuto_son.png") for _ = 1, 3 do dbg.audio_feed(0.8, 90) T.wait(1) end
    dbg.show_panel("Presets", true) dbg.show_panel("Inspector", true) T.wait(10)
    for _ = 1, 60 do dbg.audio_feed(0, 90) T.wait(1) end
    T.near("le silence la ramène à sa taille", dbg.get("boule", "scale.x"), base, base * 0.1)
end)

step("shader_midi", function()
    node("SceneObjectNode", "plan", { ["rotation.x"] = 0 }, { mesh_file = "bbfx_plane.mesh" })
    dbg.shader_apply("plasma.frag", "plan") T.wait(12)
    local fx for _, n in ipairs(T.nodes()) do if n ~= "plan" and n ~= "time" then fx = n end end
    print("SHADER", fx, table.concat(dbg.graph_links(), " ; "))
    print("ENTREES", dbg.get(fx, "scale"), dbg.get(fx, "speed"), dbg.get(fx, "complexity"))
    dbg.midi_clear_bindings() dbg.midi_learn_port(fx, "speed") T.wait(3)
    dbg.midi_inject(1, 0xB0, 21, 0) T.wait(3) dbg.midi_inject(1, 0xB0, 21, 127) T.wait(6)
    T.equal("une liaison est créée", dbg.midi_bindings(), 1)
    print("LIAISON", dbg.midi_bindings_json(), dbg.get(fx, "speed"))
    dbg.midi_inject(1, 0xB0, 21, 64) T.wait(6) print("MILIEU", dbg.get(fx, "speed"))
    pose({ time = { 0, 0 }, [fx] = { 280, 0 }, plan = { 560, 0 } }) dbg.show_panel("MIDI Mapping", true) T.wait(10)
    -- La fenêtre s'ouvre sur l'image : on la descend par son titre, sur la Timeline.
    dbg.mouse(800, 300, false) T.wait(3) dbg.mouse(800, 300, true) T.wait(2) for i = 1, 10 do dbg.mouse(800, 300 + 41 * i, true) T.wait(1) end dbg.mouse(800, 710, false) T.wait(3)
    dbg.mouse(1300, 985, false) T.wait(4) shot("tuto_shader_midi") dbg.show_panel("MIDI Mapping", false) dbg.midi_clear_bindings()
end)

step("video", function()
    node("SceneObjectNode", "cube", nil, { mesh_file = "cube_1m.mesh" })
    node("TheoraClipNode", "clip") T.wait(6)
    dbg.link("clip", "material_ready", "cube", "material_source") T.wait_until(function() return not dbg.waiting() end, 600) T.wait(20)
    T.check("la vidéo joue", dbg.get("clip", "playing") == 1)
    dbg.image_change() T.wait(20) T.check("et se voit sur le cube", dbg.image_change() > 0.2)
    dbg.ui_set("cube", "rotation.y", 30) back(3) wide("tuto_video", { clip = { 0, 0 }, cube = { 400, 0 }, time = { 0, 460 } }, { "time" })
end)

step("particules", function()
    node("SceneObjectNode", "socle", nil, { mesh_file = "cube_1m.mesh", material = "" }) lamp()
    node("ParticleNode", "fumee", nil, { template = "Examples/PurpleFountain" })
    dbg.link("socle", "entity", "fumee", "entity") back(5) T.wait(60)
    print("PORTEUR", dbg.get_param("fumee", "target_entity"))
    wide("tuto_particules", { socle = { 0, 0 }, fumee = { 400, 0 }, time = { 0, 430 }, lampe = { 400, 430 } }, { "time", "lampe" })
end)

step("effet", function()
    node("SceneObjectNode", "ogre", nil, { mesh_file = "ogrehead.mesh", material = "" }) lamp()
    node("PostProcessNode", "kaleido", nil, { compositor = "Kaleidoscope" }) T.wait(6)
    node("LFONode", "vague", { waveform = 0, frequency = 0.2 }) node("MapperNode", "cadrage", { in_min = -1, in_max = 1, out_min = 0.5, out_max = 1.5 })
    dbg.link("vague", "out", "cadrage", "in") dbg.link("cadrage", "out", "kaleido", "zoom") T.wait(10)
    local a = dbg.get("kaleido", "zoom") T.wait(40) local b = dbg.get("kaleido", "zoom")
    T.check("le kaléidoscope respire", a ~= b, a .. " puis " .. b)
    wide("tuto_effet", { vague = { 0, 0 }, cadrage = { 300, 0 }, kaleido = { 600, 0 }, time = { 0, 330 }, ogre = { 300, 330 }, lampe = { 600, 330 } }, { "time", "ogre", "lampe" })
end)

step("camera", function()
    dbg.open_demo("demo_mesh_morph") T.wait(60) dbg.toast_clear()
    dbg.set_param("cam_orbit", "mode", "orbit") T.wait(4) shot("tuto_camera_editeur")
    menu_camera() T.wait(40) shot("tuto_camera_scene") menu_camera() T.wait(4)
end)

step("osc", function()
    node("OscInputNode", "tablette", nil, { address = "/salon/*" }) node("SceneObjectNode", "cube", nil, { mesh_file = "cube_1m.mesh", material = "" }) lamp()
    dbg.link("tablette", "value1", "cube", "rotation.y") T.wait(4)
    dbg.osc_send("127.0.0.1:9000", "/salon/bouton", 45) T.wait(20)
    T.near("le message tourne le cube", dbg.get("cube", "rotation.y"), 45, 0.01)
    node("OscInputNode", "commandes") dbg.osc_send("127.0.0.1:9000", "/bbfx/set/cube/position.y", 12) T.wait(20)
    T.near("la commande directe le monte", dbg.get("cube", "position.y"), 12, 0.01)
end)

step("concert", function()
    dbg.open_template("bonneballe_basic") T.wait(60) dbg.toast_clear()
    print("NOEUDS", table.concat(T.nodes(), ", "))
    dbg.wheel_add("fire") dbg.wheel_add("galaxy") dbg.wheel_add("tunnel_infinite")
    local first = T.nodes()[1]
    for _, n in ipairs(T.nodes()) do if n ~= "time" then first = n break end end
    dbg.trigger_set_macro(0, 12, { "disable:" .. first, "wait:1", "enable:" .. first })
    dbg.performance_mode(true) T.wait(20) dbg.trigger_fire(0, 12) T.wait(6)
    T.equal("la macro éteint d'abord " .. first, dbg.get(first, "enabled"), 0)
    T.wait(70) T.equal("puis le rallume un battement plus tard", dbg.get(first, "enabled"), 1)
    shot("tuto_concert") dbg.performance_mode(false) T.wait(6)
    for _, p in ipairs({ "fire", "galaxy", "tunnel_infinite" }) do dbg.wheel_remove(p) end
end)

T.run(list)
