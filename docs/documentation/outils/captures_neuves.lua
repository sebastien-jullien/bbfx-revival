-- captures_neuves.lua — les photos des pages écrites depuis la 3.6.1 : galerie, musique, partition, plans, rendu, lumières, essaims, réseau,
-- puis, pour la 3.8.0, tunnels, mondes, fluides, nuages de points, formes, volumes et silhouette.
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
-- La page « Les appareils de lumière » : un chanteur de 1,80 m donne l'échelle, le sol est à -20.
local function plateau(strength) dbg.hdr(true) dbg.reset_look() dbg.tempo(120) dbg.timeline_paused(false) add("EnvironmentNode", "lieu", { floor = "Polished Concrete" }, { strength = strength or 0.3 }) add("SceneObjectNode", "chanteur", { mesh_file = "stage_singer.mesh" }, { ["scale.x"] = 20, ["scale.y"] = 20, ["scale.z"] = 20, ["position.y"] = -20 }) T.ready(10) end
local function place(x, y, z, ax, ay, az, lens) if not T.exists("plan") then add("ShotNode", "plan", { kind = "fixed" }) end set("plan", {}, { ["from.x"] = x, ["from.y"] = y, ["from.z"] = z, ["look.x"] = ax, ["look.y"] = ay, ["look.z"] = az, lens = lens, wobble = 0 }) dbg.free_camera(false) dbg.editor_camera(false) dbg.shot_play("plan") T.wait(8) end
scene("appareils_premier", function()
    plateau(0.15) add("FixtureNode", "lyre", { count = 1 }) dbg.focus_panel("Node Editor") dbg.select("lyre") T.wait(20) dbg.mouse(1000, 640, false) T.wait(5) dbg.press("F") T.wait(40) away() shot("appareils_premier")
end)
scene("appareils_brume", function()
    plateau(0.3) add("FixtureNode", "lyre", { count = 1 }, { zoom = 0.3 }) add("FogNode", "brume") dbg.performance_mode(true) T.wait(10) place(0, 22, 140, 0, 22, 0, 42)
    for i, dust in ipairs({ 0, 1, 3 }) do dbg.set("brume", "dust", dust) T.wait(20) image("appareils_brume_" .. i) end
end)
scene("appareils_sortes", function()
    plateau(0.3) set("chanteur", {}, { ["position.x"] = -32, ["position.z"] = -5 }) dbg.performance_mode(true) T.wait(10) place(0, 25, 150, 0, 22, 0, 42)
    for i, one in ipairs({
        { { profile = "bbfx/beam-head", color = "0.4,0.7,1" }, { zoom = 0.1 } }, { { profile = "bbfx/spot-head", color = "1,0.8,0.5" }, { zoom = 0.5, gobo = 3 } },
        { { profile = "bbfx/wash-head", color = "1,0.2,0.6" }, { zoom = 0.7 } }, { { profile = "bbfx/par-led", color = "0.2,0.5,1" }, { zoom = 0.6 } }, { { profile = "bbfx/profile" }, { zoom = 0.3 } },
        { { profile = "bbfx/bar-18", color = "0.2,1,0.7" }, { zoom = 0, tilt = 30, air = 4 } }, { { profile = "bbfx/tube-1m", color = "1,0.5,0.1", on_end = "1", facing = "front", count = 3 }, { ["position.y"] = 30, spacing = 0.6 } },
        { { profile = "bbfx/blinder-2", facing = "front" }, { ["position.y"] = 40, dimmer = 0.5 } }, { { profile = "bbfx/strobe", facing = "front" }, { ["position.y"] = 40, dimmer = 0.4 } },
        { { profile = "ereimul/elidy-wall", facing = "front", count = 4, columns = 2, layout = "wall" }, { ["position.y"] = 25, spacing = 0, dimmer = 0.35, air = 0.3 } } }) do
        local params, ports = { count = 1 }, { ["position.x"] = 12, ["position.y"] = 62 } for k, v in pairs(one[1]) do params[k] = v end for k, v in pairs(one[2]) do ports[k] = v end
        add("FixtureNode", "lampe", params, ports) if i == 10 then add("LightPatternNode", "motif", { pattern = "drawing", drawing = "heart" }) dbg.link("motif", "light", "lampe", "light") end
        T.wait(25) image(("appareils_sorte_%02d"):format(i)) dbg.delete("lampe") T.wait(5)
    end
end)
scene("appareils_rangs", function()
    plateau(0.3) dbg.performance_mode(true) T.wait(10) place(-90, 95, 215, 0, 22, 0, 40) add("FixtureNode", "lyres", { count = 8, color = "0.35,0.65,1" }, { zoom = 0.1 })
    for i, one in ipairs({ { {} , {} }, { { layout = "circle" }, {} }, { { layout = "grid", columns = 4 }, { spacing = 1.8 } }, { { layout = "fan" }, {} }, { { layout = "arch" }, { ["position.y"] = 25 } },
        { { layout = "wall", facing = "front", columns = 4 }, { ["position.y"] = 30, spacing = 1.2, tilt = -20 } }, { { layout = "column", facing = "front" }, { ["position.y"] = 45, tilt = -20 } }, { { layout = "circle", facing = "inward" }, { ["position.y"] = 60, tilt = -30 } } }) do
        set("lyres", { layout = "line", facing = "down", columns = 0 }, { spacing = 1, ["position.y"] = 80, tilt = 0 }) set("lyres", one[1], one[2]) T.wait(60) image("appareils_rang_" .. i)
    end
end)
scene("appareils_pont", function()
    plateau(0.12) add("TrussNode", "pont", { shape = "arch" }, { length = 9, height = 5, ["position.y"] = -20 }) add("FixtureNode", "lyres", { count = 6, color = "0.1,0.35,1", figure = "wave" }, { ["position.y"] = 76.7, spacing = 1.4, zoom = 0.1 })
    add("FixtureNode", "face", { profile = "bbfx/profile", count = 1 }, { ["position.y"] = 90, ["position.z"] = 110, tilt = -53, zoom = 0.2, air = 0.2, ["color.g"] = 0.85, ["color.b"] = 0.65 }) dbg.performance_mode(true) T.wait(10) place(-55, 6, 205, 0, 31, 0, 45) T.wait(90) image("appareils_pont")
end)
scene("appareils_motifs", function()
    plateau(0.12) set("chanteur", {}, { ["position.x"] = -45 }) add("FixtureNode", "mur", { profile = "ereimul/elidy-wall", count = 24, layout = "wall", columns = 8, facing = "front" }, { spacing = 0, ["position.y"] = 18, ["position.z"] = -40, air = 0.2, dimmer = 0.3 }) dbg.performance_mode(true) T.wait(10) place(-20, 12, 150, -3, 13, -20, 45)
    add("LightPatternNode", "motif") dbg.link("motif", "light", "mur", "light")
    for i, one in ipairs({ { { pattern = "wave" }, { number = 3 } }, { { pattern = "drops" }, { number = 1 } }, { { pattern = "fire" }, {} }, { { pattern = "drawing" }, {} } }) do set("motif", one[1], one[2]) T.wait(60) image("appareils_motif_" .. i) end
    dbg.delete("motif") add("TheoraClipNode", "film", { filename = PACK .. "video/dancer.ogg" }) add("PictureLightsNode", "image", { fit = "contain" }, { contrast = 1.5 }) dbg.link("film", "material_ready", "image", "picture") dbg.link("image", "light", "mur", "light") dbg.set("mur", "dimmer", 0.6) T.ready(20) T.wait(120) image("appareils_film")
end)
scene("appareils_panneau", function()
    plateau(0.2) dbg.light.show_tab("library") T.wait(30) shot("appareils_bibliotheque") dbg.press("Escape") T.wait(6)
    add("FixtureNode", "Lyres de fond", { count = 6, color = "0.15,0.4,1" }, { tilt = 20 }) add("FixtureNode", "Washes", { profile = "bbfx/wash-head", count = 4, color = "1,0.3,0.1" }, { ["position.z"] = -40, spacing = 2, dimmer = 0 }) T.wait(20) dbg.light.store_look("Couplet") T.wait(6)
    dbg.set("Washes", "dimmer", 1) dbg.set("Lyres de fond", "fan", 60) dbg.set("Lyres de fond", "color.r", 1) T.wait(20) dbg.light.store_look("Refrain") T.wait(10)
    panel("Lights", "appareils_etats", 20)
end)
scene("sol", function() stage("Black Mirror", -32) add("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh", material = "Matter/Chrome" }) look("tete", 200, 30) T.wait(30) image("sol_miroir") end)
scene("essaim", function() stage() add("SwarmNode", "essaim", { mesh = "cube.mesh", layout = "sphere", count = 1600, order = "random", moves = "height", material = "Matter/Chrome", color = "0,0.6,1", second = "1,0.1,0.6", gradient = "movement" }, { size = 30, copy_size = 0.7, copy_height = 3.5, variety = 0.35, wave = 0.8, wave_repeats = 2, glow_moves = 1.5 }) look(nil, 105, 20) T.wait(80) image("essaim") end)
scene("particules", function() stage() add("GpuParticleNode", "grains", { count = 200000, birth = "spiral", look = "light", color_by = "age", color = "0.45,0.15,1", second = "0.2,0.8,1" }, { birth_size = 130, life = 5, speed = 0.8, ["rotation.x"] = 38, ["rotation.z"] = 14, pull = 1.5, flow = 1.5, flow_size = 22, drag = 0.8, grain = 0.2, opacity = 0.7, swirl = 6, glow = 4 }) T.wait(400) image("galaxie") end)
scene("titre", function() stage("Black Mirror", -26, "studio_softbox") add("TextNode", "titre", { text = "BBFX", font = "Orbitron.ttf", material = "Matter/Gold" }, { size = 45, depth = 0.35 }) look(nil, 340, 30) T.wait(60) image("titre") end)
scene("rubans", function() stage() add("RibbonNode", "rubans", { path = "knot" }, { count = 12, size = 90 }) T.wait(200) image("rubans") end)
scene("sculpture", function() stage() add("SculptNode", "forme", { shape = "drops", material = "Matter/Chrome" }) look(nil, 62, 5) T.wait(80) image("sculpture") end)
scene("deforme", function() stage() add("SceneObjectNode", "tete", { mesh_file = "marble_bust.mesh", material = "Matter/White Marble" }) add("DeformNode", "torsion", { kind = "slices" }, { amount = 0.6 }) dbg.link("tete", "entity", "torsion", "entity") look("tete", 262, 5, -25) T.wait(60) image("deforme") end)
-- Trois exemples de la page « Écrire un effet, une scène ou un show », tels que le lecteur les recopie. BBFX_DOC_PAGES = dossier docs/documentation.
for file, title in pairs({ mon_essaim = "Mon essaim", ma_grotte = "Ma grotte", mes_lyres = "Mes lyres" }) do scene(file, function()
    local page = assert(io.open(os.getenv("BBFX_DOC_PAGES") .. "/developpeurs/ecrire-preset.md", "rb")) local text = page:read("a"):gsub("\r\n", "\n") page:close()
    for code in text:gmatch("```lua\n(.-)\n```") do if code:find('"' .. title .. '"', 1, true) then
        local out = assert(io.open(os.getenv("BBFX_USER_DIR") .. "/documents/presets/" .. file .. ".lua", "wb")) out:write(code) out:close()
    end end
    dbg.hdr(true) dbg.reset_look() dbg.load_preset(file) T.wait(8) T.ready(60) dbg.performance_mode(true) if file ~= "mon_essaim" then dbg.free_camera(false) dbg.editor_camera(false) end
    if file == "mon_essaim" then dbg.music_load(PACK .. "music/neon.ogg") T.wait_until(function() return dbg.music_info().analyzed end, 3600) dbg.seek(128) dbg.music_play() dbg.timeline_paused(false) end
    T.wait(120) image(file)
end) end
-- Un effet ou une scène du pack, au battement voulu de « Régie » : l'image est la même à chaque fois.
local function content(picture, key, beat, controls)
    scene(picture, function()
        dbg.hdr(true) dbg.reset_look() dbg.performance_mode(true)
        dbg.music_load(PACK .. "music/regie.ogg") T.wait(2) dbg.music_wait() T.wait(2)
        dbg.preset(key) T.wait(14) T.ready(300)
        for name, value in pairs(controls or {}) do dbg.set(key .. "_controls", name, value) end
        dbg.replay(beat) T.frames(20) image(picture) dbg.replay()
    end)
end
content("tunnel", "film_tunnel", 98)
content("tunnel_dalles", "slab_corridor", 97)
content("fluide", "ink_drops", 105)
content("fluide_mot", "burning_word", 98.9, { kick = 0.2 })
content("nuage", "scanned_nave", 98.9, { kick = 0, size = 0 })
content("nuage_film", "film_in_relief", 98)
content("formes", "op_art", 98)
content("formes_film", "halftone_film", 98)
content("volume_piece", "living_cube", 98)
content("monde", "endless_arches", 98)
for world, tint in pairs({ arches = "0.9,0.75,0.55", stairs = "0.8,0.8,0.85", canyon = "0.8,0.45,0.25", caves = "0.45,0.5,0.6", towers = "0.25,0.3,0.4", dunes = "0.9,0.65,0.4" }) do scene("monde_" .. world, function()
    dbg.hdr(true) dbg.reset_look() dbg.performance_mode(true) add("WorldNode", "monde", { world = world, color = tint }, { ["position.z"] = 200 }) add("LightNode", "lampe")
    add("ShotNode", "plan", { kind = "fixed" }, { ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = 200, ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0, lens = 70, wobble = 0 }) dbg.free_camera(false) dbg.shot_play("plan")
    T.ready(60) dbg.replay(121) T.frames(12) image("monde_" .. world) dbg.replay()
end) end
scene("volume", function()
    stage() add("SceneObjectNode", "cube", { mesh_file = "support_cube.mesh", material = "BBFx/PlainMatter" }, { ["rotation.y"] = -40, ["scale.x"] = 0.75, ["scale.y"] = 0.75, ["scale.z"] = 0.75 }) add("FacesNode", "faces", {}, { screen = 1.2 })
    dbg.link("cube", "entity", "faces", "entity")
    for i, film in ipairs({ "kaleido", "sunset_grid", "liquid", "city", "sparks", "stripes" }) do add("TheoraClipNode", film, { filename = PACK .. "video/" .. film .. ".ogg" }) dbg.link(film, "material_ready", "faces", "face_" .. i) end
    look("cube", 230, 62) T.wait(80) image("volume")
end)
scene("silhouette", function()
    stage() add("LiveCameraNode", "danseur")      -- sans caméra, le film du danseur joue
    for i, show in ipairs({ "silhouette", "outline" }) do
        add("SilhouetteNode", show, { show = show, softness = 0.3, color = i == 1 and "1,0.35,0.15" or "0.2,0.8,1", see_through = "1" }) dbg.link("danseur", "texture_ready", show, "material_source")
        add("BillboardLayerNode", "panneau_" .. i, { width = 124, height = 70 }, { ["position.x"] = (i * 2 - 3) * 27, ["position.z"] = i }) dbg.link(show, "texture_ready", "panneau_" .. i, "material_source")
    end
    look(nil, 170, 0) T.wait(120) image("silhouette")
end)
scene("reseau", function() dbg.link_name("Regie") dbg.link_lead() T.wait(40) panel("Network", "p_network", 30) dbg.link_stop() end)
scene("mesure", function() dbg.preset("laser_fan") T.ready(60) panel("Performance Meter", "p_performance_meter", 200) end)
scene("code", function()
    local file = T.tmp("recu.bbfx-project") dbg.create("LuaAnimationNode", "code") T.wait(5) dbg.save(file) local f = io.open(file, "rb") local text = f:read("a") f:close()
    text = text:gsub('"id"%s*:%s*"code"', function(id) return id .. ', "source": ' .. bbfx.json.encode("-- " .. os.time()) end) f = io.open(file, "wb") f:write(text) f:close() dbg.new() T.wait(6) dbg.load(file) T.wait(20) away() shot("dialogue_code") frame("dialogue_code", "Lua Code in This Project") dbg.press("Escape") T.wait(6) os.remove(file)
end)
T.run(list)
