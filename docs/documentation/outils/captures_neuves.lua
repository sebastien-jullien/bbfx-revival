-- captures_neuves.lua — les photos des pages écrites pour la 3.6.1 : galerie, musique, partition, plans, rendu, lumières, essaims, réseau.
-- Variables : BBFX_DOC_SHOTS = dossier des images ; BBFX_DOC_SCENE = scènes voulues, séparées par des virgules (toutes si absent).
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local OUT, ONLY = os.getenv("BBFX_DOC_SHOTS") or ".", os.getenv("BBFX_DOC_SCENE")
local PACK, list = "resources/pack/", {}
local function shot(name) dbg.toast_clear() T.wait(3) dbg.window_shot(OUT .. "/" .. name .. ".png") T.wait(5) end
-- La place d'une fenêtre, d'après son titre anglais : images.py recadre d'après elle.
local function frame(picture, title) local x, y, w, h = dbg.panel_rect(title) T.check("la fenêtre « " .. title .. " » est là", w > 0) local f = io.open(OUT .. "/cadres.txt", "a") f:write(("%s %d %d %d %d\n"):format(picture, x, y, w, h)) f:close() end
local function image(name) T.ready(4) dbg.screenshot(OUT .. "/" .. name .. ".png") T.wait(6) end
local function away() dbg.mouse(1300, 985, false) T.wait(6) end
local function set(name, params, ports) for k, v in pairs(params or {}) do dbg.set_param(name, k, tostring(v)) end for k, v in pairs(ports or {}) do dbg.set(name, k, v) end end
local function add(kind, name, params, ports) dbg.create(kind, name) T.wait_until(function() return T.exists(name) end, 90) T.wait(3) set(name, params, ports) T.wait(4) end
local function panel(name, picture, frames) dbg.show_panel(name, true) T.wait(frames or 30) dbg.focus_panel(name) T.wait(10) away() shot(picture) frame(picture, name) dbg.show_panel(name, false) T.wait(6) end
local function scene(name, fn)
    if ONLY and not ("," .. ONLY .. ","):find("," .. name .. ",", 1, true) then return end
    list[#list + 1] = { name, function() dbg.window_size(1600, 1000) dbg.performance_mode(false) dbg.new() T.wait(10) away() fn() dbg.performance_mode(false) dbg.new() T.wait(8) end }
end
-- Une image seule, sans interface : le mode Performance donne la vue la plus large.
local function stage(floor, height, place) dbg.hdr(true) dbg.reset_look() add("EnvironmentNode", "lieu", { surroundings = place or "studio_neon", floor = floor or "none" }, { background = 0, floor_height = height or -45 }) dbg.performance_mode(true) dbg.tempo(120) dbg.timeline_paused(false) T.wait(20) end
-- Un plan immobile, de face, à la bonne distance de l'objet.
local function look(object, distance, height, angle) add("ShotNode", "plan", { kind = "orbit" }, { turn = 0, distance = distance, height = height or 10, angle = angle or 0 }) if object then dbg.link(object, "entity", "plan", "target") end dbg.free_camera(false) dbg.shot_play("plan") T.wait(20) end

scene("galerie", function()
    dbg.gallery_open(true) T.wait_until(function() return dbg.gallery_state().read end, 900) T.wait(120) away()
    for i, n in ipairs({ "galerie_shows", "galerie_scenes", "galerie_effets", "galerie_exemples", "galerie_musique" }) do dbg.gallery_page(i) T.wait(60) shot(n) end
    dbg.gallery_page(1) T.wait(20) dbg.gallery_tour() T.wait(60) shot("visite_guidee") dbg.gallery_tour(false) T.wait(10)
end)
scene("musique", function()
    dbg.music_load(PACK .. "music/neon.ogg") T.wait_until(function() return dbg.music_info().analyzed end, 3600) dbg.music_play() dbg.timeline_paused(false) T.wait(200) panel("Music", "p_music", 40)
end)
scene("partition", function()
    dbg.show_open("ignition", true) T.wait(40) T.ready(120) dbg.gallery_open(false) T.wait(20) dbg.toast_clear() print("SECTIONS", dbg.score_text()) dbg.show_panel("Timeline", true) dbg.focus_panel("Timeline") dbg.timeline_view(0, 3) T.wait(20) away() shot("partition")
    dbg.focus_panel("Node Editor") dbg.press("F") T.wait(40) away() shot("scenes_graphe")
end)
scene("sequenceur", function()
    add("StepSequencerNode", "motifs", { grid_A = "9000900090009000/0000900000009000/9090909090909090" }) dbg.select("motifs") dbg.timeline_paused(false) T.wait(20) away() shot("inspector_sequenceur") print("GRILLE", dbg.get_param("motifs", "grid_A"))
end)
scene("plan", function()
    add("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh", material = "Matter/Gold" }) add("EnvironmentNode", "lieu", {}, { background = 0 }) add("ShotNode", "plan", { kind = "orbit" }) dbg.link("tete", "entity", "plan", "target") dbg.select("plan") T.wait(20) away() shot("inspector_plan")
end)
scene("look", function()
    add("SceneObjectNode", "tete", { mesh_file = "marble_bust.mesh", material = "Matter/White Marble" }) add("EnvironmentNode", "lieu", { surroundings = "studio_dusk" }, { background = 0.6 }) T.wait(20) panel("Look", "p_look", 30)
    dbg.show_panel("Look", false) dbg.performance_mode(true) T.wait(20) for _, m in ipairs({ "neutre", "or_noir", "neon", "pellicule" }) do local known for _, k in ipairs(dbg.moods()) do if k == m then known = true end end if known then dbg.mood(m) T.wait(20) image("ambiance_" .. m) end end print("AMBIANCES", table.concat(dbg.moods(), ", "))
end)
scene("lumieres", function()
    dbg.hdr(true) add("SceneObjectNode", "tete", { mesh_file = "marble_bust.mesh", material = "Matter/White Ceramic" }) add("EnvironmentNode", "lieu", { floor = "Black Mirror" }, { strength = 0.1, background = 0, floor_height = -45 }) add("FogNode", "brume", { fog_type = "exp" }, { density = 0.002, dust = 1 })
    add("LightRigNode", "rampe", { layout = "line", color = "1,0.15,0.55", second = "0.1,0.7,1" }, { ["position.y"] = 110, ["position.z"] = -40, count = 8, fan = 40, tilt = 18, size = 150, beam = 1.6, power = 9, reach = 260, angle = 13, gradient = 1, lamp_size = 5 }) dbg.performance_mode(true) look("tete", 290, 5) T.wait(60) image("rampe")
end)
scene("sol", function() stage("Black Mirror", -32) add("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh", material = "Matter/Chrome" }) look("tete", 200, 30) T.wait(30) image("sol_miroir") end)
scene("essaim", function() stage() add("SwarmNode", "essaim", { mesh = "cube.mesh", layout = "sphere", count = 1600, order = "random", moves = "height", material = "Matter/Chrome", color = "0,0.6,1", second = "1,0.1,0.6", gradient = "movement" }, { size = 30, copy_size = 0.7, copy_height = 3.5, variety = 0.35, wave = 0.8, wave_repeats = 2, glow_moves = 1.5 }) look(nil, 105, 20) T.wait(80) image("essaim") end)
scene("particules", function() stage() add("GpuParticleNode", "grains", { count = 200000, birth = "spiral", look = "light", color_by = "age", color = "0.45,0.15,1", second = "0.2,0.8,1" }, { birth_size = 130, life = 5, speed = 0.8, ["rotation.x"] = 38, ["rotation.z"] = 14, pull = 1.5, flow = 1.5, flow_size = 22, drag = 0.8, grain = 0.2, opacity = 0.7, swirl = 6, glow = 4 }) T.wait(400) image("galaxie") end)
scene("titre", function() stage("Black Mirror", -26, "studio_softbox") add("TextNode", "titre", { text = "BBFX", font = "Orbitron.ttf", material = "Matter/Gold" }, { size = 45, depth = 0.35 }) look(nil, 340, 30) T.wait(60) image("titre") end)
scene("rubans", function() stage() add("RibbonNode", "rubans", { path = "knot" }, { count = 12, size = 90 }) T.wait(200) image("rubans") end)
scene("sculpture", function() stage() add("SculptNode", "forme", { shape = "drops", material = "Matter/Chrome" }) look(nil, 62, 5) T.wait(80) image("sculpture") end)
scene("deforme", function() stage() add("SceneObjectNode", "tete", { mesh_file = "marble_bust.mesh", material = "Matter/White Marble" }) add("DeformNode", "torsion", { kind = "slices" }, { amount = 0.6 }) dbg.link("tete", "entity", "torsion", "entity") look("tete", 262, 5, -25) T.wait(60) image("deforme") end)
-- Les deux exemples de la page « Écrire un preset », tels que le lecteur les recopie. BBFX_DOC_PAGES = dossier docs/documentation.
for file, title in pairs({ mon_essaim = "Mon essaim", ma_grotte = "Ma grotte" }) do scene(file, function()
    local page = assert(io.open(os.getenv("BBFX_DOC_PAGES") .. "/developpeurs/ecrire-preset.md", "rb")) local text = page:read("a"):gsub("\r\n", "\n") page:close()
    for code in text:gmatch("```lua\n(.-)\n```") do if code:find('"' .. title .. '"', 1, true) then
        local out = assert(io.open(os.getenv("BBFX_USER_DIR") .. "/documents/presets/" .. file .. ".lua", "wb")) out:write(code) out:close()
    end end
    dbg.hdr(true) dbg.reset_look() dbg.load_preset(file) T.wait(8) T.ready(60) dbg.performance_mode(true) if file == "ma_grotte" then dbg.free_camera(false) dbg.editor_camera(false) end
    if file == "mon_essaim" then dbg.music_load(PACK .. "music/neon.ogg") T.wait_until(function() return dbg.music_info().analyzed end, 3600) dbg.seek(128) dbg.music_play() dbg.timeline_paused(false) end
    T.wait(120) image(file)
end) end
scene("reseau", function() dbg.link_name("Regie") dbg.link_lead() T.wait(40) panel("Network", "p_network", 30) dbg.link_stop() end)
scene("mesure", function() dbg.preset("laser_fan") T.ready(60) panel("Performance Meter", "p_performance_meter", 200) end)
scene("code", function()
    local file = T.tmp("recu.bbfx-project") dbg.create("LuaAnimationNode", "code") T.wait(5) dbg.save(file) local f = io.open(file, "rb") local text = f:read("a") f:close()
    text = text:gsub('"id"%s*:%s*"code"', function(id) return id .. ', "source": ' .. bbfx.json.encode("-- " .. os.time()) end) f = io.open(file, "wb") f:write(text) f:close() dbg.new() T.wait(6) dbg.load(file) T.wait(20) away() shot("dialogue_code") frame("dialogue_code", "Lua Code in This Project") dbg.press("Escape") T.wait(6) os.remove(file)
end)
T.run(list)
