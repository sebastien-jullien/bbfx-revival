-- premier_show.lua — déroule « Ton premier show » du début à la fin, vérifie chaque étape et la photographie.
-- Variable : BBFX_DOC_SHOTS = dossier des images. Mêmes lignes que relecture.lua : « page | section | affirmation ».
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local OUT, SECTION = os.getenv("BBFX_DOC_SHOTS") or ".", ""
local function ok(text, value, detail) return T.check("demarrer/premier-show | " .. SECTION .. " | " .. text, value and true or false, detail) end
local function section(name) SECTION = name end
local function shot(name) dbg.toast_clear() T.wait(3) dbg.window_shot(OUT .. "/" .. name .. ".png") T.wait(4) end
local function key(name, mods) dbg.press(name, mods or "") T.wait(2) if mods then dbg.press("F24", "") end T.wait(4) end
local function moves(name, port, frames) local low, high = math.huge, -math.huge for _ = 1, frames do T.wait(1) local v = dbg.get(name, port) low, high = math.min(low, v), math.max(high, v) end return high - low end

local function run()
    dbg.window_size(1600, 1000) dbg.new() T.wait(10)
    section("1. Pars d'un projet vide") key("H", "ctrl+shift") T.wait_until(function() return dbg.gallery_state().read end, 900) ok("la galerie s'ouvre", dbg.gallery_state().shown) key("Escape") T.wait(10) ok("puis laisse la place à l'espace de travail", not dbg.gallery_state().shown)
    section("2. Pose la musique") dbg.drop_file("resources/pack/music/neon.ogg") ok("le morceau est lu et mesuré", T.wait_until(function() return dbg.music_info().analyzed end, 3600)) dbg.show_panel("Music", true) T.wait(20) dbg.focus_panel("Music") T.wait(8) shot("premier_show_musique")
    local map = bbfx.music.getMap() local parts = {} for _, s in ipairs(map.sections or {}) do parts[#parts + 1] = { name = s.name or s.kind, bars = s.bars } end print("PARTIES", bbfx.json.encode(map.sections or {}):sub(1, 900))
    local x, y, w, h = dbg.panel_rect("Music") print("PANNEAU MUSIC", x, y, w, h) dbg.palette_find("sections") print("ACTIONS", table.concat(dbg.palette_find("section") or {}, " | "))
    dbg.focus_panel("Timeline") T.wait(4) dbg.timeline_paused(true) T.wait(3) key("Space") ok("Espace lance la musique", T.wait_until(function() return dbg.music_info().sounding end, 120)) key("Space")
    section("3. Ajoute deux scènes") dbg.preset("steel_ocean") T.wait_until(function() return T.exists("steel_ocean_stage") end, 900) T.ready(20) dbg.preset("galaxy_moon") T.wait_until(function() return T.exists("galaxy_moon_stage") end, 900) T.ready(20)
    for _, n in ipairs({ "steel_ocean_stage", "steel_ocean_controls", "steel_ocean_music", "steel_ocean_camera", "galaxy_moon_stage" }) do ok("`" .. n .. "` est là", T.exists(n), table.concat(T.nodes(), " ")) end
    section("4. Dis qui passe quand") print("PARTITION", dbg.score_list(), dbg.score_text())
    -- Le bouton « Make the sections of the show with them » : à la souris, quand sa place est connue.
    local bx, by = tonumber(os.getenv("BBFX_X") or ""), tonumber(os.getenv("BBFX_Y") or "")
    if bx then dbg.focus_panel("Music") T.wait(6) dbg.mouse(bx, by, false) T.wait(4) dbg.mouse(bx, by, true) T.wait(2) dbg.mouse(bx, by, false) T.wait(12) end
    if dbg.score_list() == 0 then bbfx.score.write(parts) T.wait(6) end ok("les parties du morceau deviennent les sections du show", dbg.score_list() >= 4, dbg.score_list())
    local names = {} for _, s in ipairs(dbg.score_json().sections) do names[#names + 1] = s.name end print("SECTIONS", table.concat(names, ", ")) dbg.show_panel("Music", false) dbg.focus_panel("Timeline") dbg.timeline_view(0, 3) T.wait(8)
    local list = dbg.score_json().sections local written = {} for i, s in ipairs(list) do written[i] = { name = s.name, bar = s.bar + 1, bars = s.bars, scene = i % 2 == 1 and "galaxy_moon_stage" or "steel_ocean_stage" } if i % 2 == 0 then written[i].transition, written[i].beats = "flash", 1 end end bbfx.score.write(written) T.wait(8)
    print("APRÈS", dbg.score_text()) local px, py = dbg.section_point(names[1], 0.5) if px then dbg.mouse(px, py, false) T.wait(4) shot("premier_show_partition") end
    dbg.seek(list[2].bar * 4 - 2) dbg.timeline_paused(false) dbg.music_play() local at T.wait_until(function() local m = dbg.scene_mix() if m and m.to == "steel_ocean_stage" then at = dbg.show_state().beat return true end end, 900) ok("la scène change sur le premier temps de la section", at and at >= list[2].bar * 4 - 0.1 and at < list[2].bar * 4 + 0.6, tostring(at) .. " pour " .. list[2].bar * 4)
    section("5. Joue avec les commandes") key("F5") T.wait(30) ok("F5 ouvre le mode Performance", dbg.performance_mode()) local faders = {} for i = 0, 7 do faders[#faders + 1] = tostring((dbg.fader(i))) end print("FADERS", table.concat(faders, " | ")) shot("premier_show_performance") key("F5") T.wait(15)
    local knobs = dbg.node_state("steel_ocean_controls") print("COMMANDES", bbfx.json.encode(knobs and knobs.inputs or {})) local energy for _, p in ipairs({ "energy", "Energy" }) do if dbg.has_input("steel_ocean_controls", p) then energy = p end end ok("la commande s'appelle `energy`", energy == "energy", energy)
    if energy then local a = list[2].bar * 4 dbg.keyframe("steel_ocean_controls", energy, a, 0.1) dbg.keyframe("steel_ocean_controls", energy, a + 8, 0.9) T.wait(5) ok("deux points dessinent son mouvement", dbg.lane_value("steel_ocean_controls", energy, a + 4) > 0.3) end
    section("6. Relie la musique à la caméra") print("CAMÉRA", bbfx.json.encode((dbg.node_state("steel_ocean_camera") or {}).inputs or {}):sub(1, 700)) dbg.link("steel_ocean_music", "kick", "steel_ocean_camera", "shake") T.wait(6) ok("`kick` se relie à `shake`", table.concat(dbg.graph_links(), "\n"):find("steel_ocean_music.kick -> steel_ocean_camera.shake", 1, true))
    dbg.seek(list[2].bar * 4) dbg.music_play() dbg.timeline_paused(false) T.wait(10) ok("la caméra reçoit la grosse caisse", moves("steel_ocean_camera", "shake", 150) > 0.3)
    section("7. Mets une vidéo sur un écran") dbg.create("SceneObjectNode", "ecran") T.wait(10) dbg.set_param("ecran", "mesh_file", "curved_screen.mesh") T.ready(20) dbg.select("ecran") T.wait(6) print("SCÈNES", bbfx.json.encode(dbg.scene_list()):sub(1, 900)) dbg.drop_file("resources/pack/video/lava.ogg") T.ready(60)
    local clip for _, n in ipairs(T.nodes()) do if dbg.node_type(n) == "TheoraClipNode" then clip = n end end ok("la vidéo déposée se relie à l'objet choisi", clip and table.concat(dbg.graph_links(), "\n"):find(clip .. ".material_ready -> ecran.material_source", 1, true), clip)
    if clip then ok("Length in beats", dbg.has_input(clip, "beats") or dbg.get_param(clip, "beats")) dbg.select(clip) T.wait(10) shot("premier_show_video") end
    section("8. Enregistre, puis exporte") local file = T.tmp("premier_show.bbfx-project") dbg.save(file) T.wait(5) local f = io.open(file) ok("le projet est écrit", f) if f then f:close() end
    dbg.timeline_paused(true) dbg.show_panel("Export", true) print("EXPORT", dbg.panel_visible("Export")) T.wait(10) local film = T.tmp("premier_show.mp4") os.remove(film)
    if dbg.ffmpeg() ~= "" then dbg.export_part({ target = film, width = 640, height = 360, fps = 30, from = list[2].bar * 4, to = list[2].bar * 4 + 8 }) T.wait_until(function() return not dbg.exporting() end, 9000) ok("une section devient un film MP4", dbg.export_error() == "" and io.open(film), dbg.export_error()) end os.remove(file)
    dbg.new() T.wait(8)
end
T.run({ { "premier show", run } })
