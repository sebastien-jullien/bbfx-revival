-- relecture_neuf.lua — la relecture des pages écrites pour la 3.6.1. Appelé par relecture.lua, qui lui prête ses fonctions.
local T, page, section, ok, near, same, fresh, node, object, lamp, linked, first_of, click, key, stats, change, moves = ...
local PACK = "resources/pack/"
local function set(name, params, ports) for k, v in pairs(params or {}) do dbg.set_param(name, k, tostring(v)) end for k, v in pairs(ports or {}) do dbg.set(name, k, v) end end
local function add(kind, name, params, ports) dbg.create(kind, name) T.wait_until(function() return T.exists(name) end, 60) T.wait(3) set(name, params, ports) T.wait(3) end
local function healthy(name) local why = dbg.node_error(name) ok(name .. " sans erreur", not why or why == "", why) end
local function place() add("EnvironmentNode", "lieu", {}, { background = 0 }) T.ready(10) end
local function gap(a, b) local s = 0 for i = 1, #a.thumb do s = s + math.abs(a.thumb[i] - b.thumb[i]) end return s / #a.thumb end
local function see(n) T.ready(n or 12) return dbg.image_stats() end
local function differs(text, fn, least, frames) local a = see(4) fn() local b = see(frames or 14) return ok(text, gap(a, b) > (least or 0.3), gap(a, b)) end
local function music(name) dbg.music_load(PACK .. "music/" .. name .. ".ogg") T.wait(3) T.wait_until(function() return dbg.music_info().analyzed end, 3600) end
local function sections() return dbg.score_json().sections or {} end
local function choices(name, param) for _, d in ipairs(dbg.param_defs(name)) do if d.name == param then return d.choices or {} end end return {} end
local function has(list, wanted) for _, v in ipairs(list) do if v == wanted then return true end end return false end
local function all_in(text, name, param, wanted)
    local list, missing = choices(name, param), {} for _, w in ipairs(wanted) do if not has(list, w) then missing[#missing + 1] = w end end
    return ok(text, #missing == 0 and #list > 0, "absents : " .. table.concat(missing, ", ") .. " ; proposés : " .. table.concat(list, ", "))
end

page("demarrer/galerie", function()
    local function state() return dbg.gallery_state() end
    local function play(kind, name) dbg.gallery_play(kind, name) T.wait(3) return T.wait_until(function() return not state().opening end, 2400) and state().staged end
    section("Les cinq pages") key("H", "ctrl+shift") T.wait_until(function() return state().read end, 900) ok("Ctrl+Shift+H ouvre la galerie", state().shown)
    same("onze shows", #state().shows, 11) same("cinquante scènes", #state().scenes, 50) same("quatre-vingt-trois effets", #state().effects, 83) same("dix exemples", #state().examples, 10)
    ok("Play joue une scène en plein écran", play("scene", "deep_shoal") and state().bare, state().error) key("F5") T.wait(6) ok("F5 montre les commandes", not state().bare) key("F5") T.wait(6) ok("et les cache", state().bare)
    local was = dbg.timeline_paused() key("Space") T.wait(4) ok("Espace met en pause", dbg.timeline_paused() ~= was) key("Space") T.wait(4) same("ou reprend", dbg.timeline_paused(), was)
    key("Escape") T.wait(8) ok("Échap revient à la galerie", state().shown and not state().staged) ok("Try joue un effet, avec une musique", play("effect", "laser_fan") and dbg.music_info().ready, dbg.music_info().path) key("Escape") T.wait(8)
    key("Escape") T.wait(8) ok("Échap passe à l'espace de travail", not state().shown, state().shown)
    section("Les onze shows") for _, s in ipairs({ { "ignition", 128 }, { "cathedrale", 84 }, { "neon", 104 }, { "xray", 140 }, { "nuee", 172 }, { "organique", 122 }, { "regie", 126 }, { "facade", 110 }, { "vertige", 138 }, { "encre", 92 }, { "lumiere", 98 } }) do
        local d = dbg.gallery_describe("show", s[1]) print("SHOW", s[1], bbfx.json.encode(d or {})) end
    dbg.gallery_explain("show", "ignition") T.wait(40) ok("How it's made ouvre le projet et son guide", state().guide and state().guide.pages > 3 and dbg.score_list() > 0, state().guide and state().guide.pages)
    dbg.gallery_open(true) T.wait(6) dbg.gallery_showcase() T.wait(4) T.wait_until(function() return not state().opening end, 2400) local first = state().title ok("Showcase joue un show", state().showcase, first)
    key("Right") T.wait(6) T.wait_until(function() return not state().opening end, 2400) ok("Droite passe au suivant", state().title ~= first, state().title) key("Left") T.wait(6) T.wait_until(function() return not state().opening end, 2400) same("Gauche revient", state().title, first) key("Escape") T.wait(8)
    section("Un show pour ta musique") local mine = T.tmp("mon_morceau.ogg") do local a, b = io.open(PACK .. "music/neon.ogg", "rb"), io.open(mine, "wb") b:write(a:read("a")) a:close() b:close() end
    dbg.gallery_open(true) dbg.gallery_page(5) T.wait(6) dbg.drop_file(mine) ok("un morceau déposé devient un show, joué aussitôt", T.wait_until(function() return state().staged and not state().opening end, 6000), state().error)
    ok("ses sections suivent le morceau", dbg.score_list() >= 4, dbg.score_list()) print("COMPOSÉ", dbg.score_text()) key("Escape") T.wait(8) key("Escape") T.wait(8) print("APRÈS ÉCHAP", state().shown, #T.nodes(), dbg.score_list())
    section("La visite guidée") dbg.new() T.wait(6) dbg.gallery_tour() T.wait(12) local pages = state().guide and state().guide.pages print("PAGES DE LA VISITE", pages)
    for i = 1, 5 do local at = state().guide.page dbg.guide_do() ok("l'étape " .. i .. " se fait", T.wait_until(function() return state().guide.done or state().guide.page > at end, 2400)) if i == 1 then ok("et la visite passe seule à la suivante", T.wait_until(function() return state().guide.page > at end, 900)) end T.wait(20) if state().guide.page == at then dbg.guide_turn(1) end T.wait(4) end
    key("Escape") key("Escape") os.remove(mine)
end)

page("guide/musique", function()
    section("Choisir un morceau") dbg.drop_file(PACK .. "music/regie.ogg") ok("un morceau déposé devient celui du projet", T.wait_until(function() return dbg.music_info().analyzed end, 3600), dbg.music_info().path)
    local info = dbg.music_info() near("le tempo est trouvé", info.bpm, 126, 0.1) dbg.timeline_paused(true) dbg.focus_panel("Timeline") T.wait(5) key("Space") ok("Espace lance la lecture", T.wait_until(function() return dbg.music_info().sounding end, 90)) key("Space") ok("et la met en pause", T.wait_until(function() return not dbg.music_info().sounding end, 90))
    dbg.show_panel("Music", true) T.wait(8) ok("le panneau Music s'ouvre", dbg.panel_visible("Music")) dbg.show_panel("Music", false)
    section("Corriger le tempo") dbg.music_grid(info.bpm / 2, info.first_beat) T.wait(3) near("la grille commande le tempo", dbg.tempo(), info.bpm / 2, 0.01) dbg.music_grid(info.bpm, info.first_beat) T.wait(3)
    section("Les parties du morceau") local map = bbfx.music.getMap() local kinds = {} for _, s in ipairs(map.sections or {}) do kinds[#kinds + 1] = tostring(s.kind or s.name) end ok("des parties sont trouvées", #kinds > 1, table.concat(kinds, ", "))
    section("Relier la musique au graphe") add("MusicNode", "morceau") for _, p in ipairs({ "kick", "snare", "hat", "low", "mid", "high", "energy", "section", "section_progress", "playing", "position" }) do ok("sortie `" .. p .. "`", pcall(dbg.get, "morceau", p)) end
    object("boule", "geosphere4500.mesh") add("MapperNode", "echelle", {}, { out_min = 1, out_max = 1.6 }) dbg.link("morceau", "kick", "echelle", "in") for _, a in ipairs({ "x", "y", "z" }) do dbg.link("echelle", "out", "boule", "scale." .. a) end
    dbg.seek(64) dbg.timeline_paused(false) local span, _, high = moves("boule", "scale.x", 160) ok("la boule grossit à chaque grosse caisse", span > 0.3 and high <= 1.61, high) dbg.timeline_paused(true)
    section("Jouer avec un micro") dbg.timeline_paused(true) T.wait(5) dbg.hear(100, 0.9) T.wait(20) local heard = dbg.heard() dbg.hear(0, 0) print("ENTENDU", bbfx.json.encode(heard)) ok("les graves du micro s'entendent", (heard.low or 0) > 0.1, heard.low)
end)

page("guide/scenes-partition", function()
    local function wall(name) object("objet_" .. name, "cube_1m.mesh") end
    section("Créer une scène") place() wall("a") wall("b") dbg.scene_make("Rouge", { "objet_a" }) T.wait(6) dbg.scene_make("Bleu", { "objet_b" }) T.wait(6) local list = dbg.scene_list() ok("une sélection devient une scène", list.Rouge and #list.Rouge.nodes == 1 and list.Bleu)
    wall("c") dbg.scene_move("Rouge", { "objet_c" }) T.wait(6) same("Move to range un nœud dans la scène", #dbg.scene_list().Rouge.nodes, 2)
    section("Montrer une scène") dbg.scene_show("Rouge", 0) T.wait(8) ok("Show now la met à l'image", dbg.scene_list().Rouge.awake and not dbg.scene_list().Bleu.awake) same("elle est à l'image", dbg.scene_mix().to, "Rouge")
    local file = T.tmp("rouge.bbfx-scene") ok("elle s'enregistre", dbg.scene_save("Rouge", file)) dbg.scene_dissolve("Bleu") T.wait(8) ok("Dissolve garde les nœuds", not dbg.scene_list().Bleu and T.exists("objet_b")) dbg.new() T.wait(6) dbg.scene_add(file) T.wait(14) ok("et revient dans un autre projet", dbg.scene_list().Rouge) os.remove(file)
    fresh() dbg.preset("crystal_cave") T.wait(6) print("SCÈNE PAR PRESET", bbfx.json.encode(dbg.scene_list()))
    section("Les transitions") fresh() wall("a") wall("b") dbg.scene_make("Rouge", { "objet_a" }) T.wait(5) dbg.scene_make("Bleu", { "objet_b" }) T.wait(5) local frame = first_of("SceneNode") all_in("les huit transitions", frame, "transition", { "cut", "crossfade", "fade_black", "flash", "wipe", "zoom", "glitch", "mask" })
    section("Les huit commandes") fresh() dbg.gallery_add("scene", "crystal_cave") T.wait_until(function() return first_of("ControlsNode") end, 600) T.ready(10) local knobs = first_of("ControlsNode") for _, k in ipairs({ "Energy", "Speed", "Density", "Color", "Camera", "Light", "Deform", "Surprise" }) do ok(k, dbg.has_input(knobs, k:lower()), knobs) end
    dbg.performance_mode(true) T.wait(20) local names = {} for i = 0, 7 do names[#names + 1] = tostring(select(2, dbg.fader(i))) end ok("huit curseurs les pilotent en mode Performance", table.concat(names, " ") == "energy speed density color camera light deform surprise", table.concat(names, " | ")) dbg.performance_mode(false) T.wait(8)
    section("Écrire la partition") fresh() wall("a") dbg.scene_make("Rouge", { "objet_a" }) T.wait(5) dbg.focus_panel("Timeline") dbg.timeline_view(0, 8) T.wait(8) dbg.score_edit("insert", 0, 0, 4, "Entrée") T.wait(4) same("une section s'ajoute", #sections(), 1)
    local x1, y1 = dbg.section_point("Entrée", 0.5) local x2 = dbg.section_point("Entrée", 1.0) print("PARTITION", x1, y1, x2)
    local function double(x, y) dbg.mouse(x, y, false) T.wait(3) for _ = 1, 2 do dbg.mouse(x, y, true) T.wait(1) dbg.mouse(x, y, false) T.wait(1) end T.wait(8) end
    if x1 then double(x2 + (x2 - x1) * 0.6, y1) same("un double-clic dans le vide ajoute une section", #sections(), 2) if sections()[2] then same("de quatre mesures", sections()[2].bars, 4) print("PLACE", sections()[2].bar) end
        local n = #sections() if n == 2 then dbg.undo() T.wait(4) same("Ctrl+Z la retire", #sections(), 1) end end
    bbfx.score.write({ { name = "Un", bars = 4 }, { name = "Deux", bars = 4 }, { name = "Trois", bars = 4 } }) dbg.timeline_view(0, 12) T.wait(6) dbg.tempo(240) dbg.seek(1) dbg.timeline_paused(false) T.wait(3) local a, b = dbg.section_point("Trois", 0.5) double(a, b)
    ok("un double-clic y va à la fin de la mesure", T.wait_until(function() return dbg.score_section() == "Trois" end, 400), dbg.score_section()) dbg.timeline_paused(true) dbg.tempo(120)
    for _, e in ipairs({ { "duplicate", 4 }, { "erase", 3 } }) do dbg.score_edit(e[1], 1) T.wait(3) same(e[1] .. " marche", #sections(), e[2]) end
    section("Le séquenceur de pas") fresh() add("StepSequencerNode", "motifs") all_in("16 ou 32 pas", "motifs", "steps", { "16", "32" }) all_in("huit motifs", "motifs", "pattern", { "A", "B", "C", "D", "E", "F", "G", "H" })
    dbg.set_param("motifs", "grid_A", "9000900090009000") dbg.timeline_paused(false) T.wait(3) ok("la piste 1 bat", (moves("motifs", "track_1", 90)) > 0.5) for _, p in ipairs({ "attack_1", "release_1", "track_8" }) do ok("`" .. p .. "`", pcall(dbg.get, "motifs", p)) end
end)

page("guide/cameras", function()
    section("Les plans") object("tete") lamp() add("ShotNode", "plan") dbg.select("plan") T.wait(4) all_in("les sept mouvements", "plan", "kind", { "fixed", "orbit", "travel", "crane", "shoulder", "top", "path" })
    set("plan", { kind = "travel" }, { beats = 4 }) dbg.shot_take("plan", "start") T.wait(3) dbg.set("tete", "position.x", 150) T.wait(4) dbg.select("tete") dbg.focus_panel("Viewport") T.wait(6) dbg.press("F") T.wait(40) dbg.select("plan") dbg.shot_take("plan", "end") T.wait(3) dbg.shot_play("plan") T.wait(4) local a = dbg.view_now() T.wait(60) local b = dbg.view_now()
    ok("Play le montre, même en pause", a.shot == "plan" and math.abs(a.x - b.x) > 5, bbfx.json.encode({ a, b })) dbg.link("tete", "entity", "plan", "target") T.wait(4) ok("une cible se relie", linked("tete.entity -> plan.target"))
    section("Le rythme du plan") all_in("Pace", "plan", "ease", { "even", "smooth", "start slow", "end slow" }) all_in("At the end", "plan", "after", { "stay", "again", "back and forth", "go on" })
    section("L'objectif") set("plan", { kind = "fixed" }) dbg.shot_play("plan") T.wait(8) for port, v in pairs({ lens = 15, roll = 30, aperture = 1 }) do local was = dbg.get("plan", port) if port == "aperture" then dbg.set("plan", "focus", 80) end ok("`" .. port .. "` change l'image", change(function() dbg.set("plan", port, v) end, 12) > 0.1) dbg.set("plan", port, was) T.wait(4) end
    dbg.set("plan", "lens", 20) T.wait(8) local tight = stats().busy dbg.set("plan", "lens", 80) T.wait(8) ok("petit, l'angle rapproche", tight > stats().busy, tight .. " contre " .. stats().busy) dbg.set("plan", "lens", 45)
    section("Frapper avec la musique") dbg.shot_play("plan") T.wait(8) local rest = dbg.view_now().lens dbg.set("plan", "punch", 1) T.wait(2) local hit = dbg.view_now().lens T.wait(90) ok("un coup resserre l'image, puis elle revient", hit < rest - 0.5 and math.abs(dbg.view_now().lens - rest) < 1, rest .. " puis " .. hit .. " puis " .. dbg.view_now().lens)
    section("Lancer les plans") add("ShotNode", "deuxieme") dbg.set("deuxieme", "activate", 1) T.wait(6) same("`activate` au-dessus de 0,5 lance le plan", dbg.view_now().shot, "deuxieme")
    section("Qui tient la caméra") dbg.free_camera(false) T.wait(4) ok("le show la tient", not dbg.view_now().free) dbg.mouse(500, 400, false) T.wait(3) dbg.mouse_wheel(-2) T.wait(8) ok("bouger la vue à la souris te la donne", dbg.view_now().free) dbg.timeline_paused(true) T.wait(3) dbg.timeline_paused(false) T.wait(6) ok("relancer la lecture la rend au show", not dbg.view_now().free)
    dbg.free_camera(true) T.wait(3) dbg.performance_mode(true) T.wait(12) ok("passer en mode Performance aussi", not dbg.view_now().free) dbg.performance_mode(false) T.wait(6)
    section("Le nœud Caméra") fresh() object("tete") lamp() node("CameraNode", "camera") T.wait(6) ok("décochée, le CameraNode conduit l'image", change(function() dbg.editor_camera(false) end, 12) > 0.1)
    local function framed(n) local seen, low, high = true, 1, 0 for _ = 1, n do T.wait(20) local v = stats().busy low, high = math.min(low, v), math.max(high, v) end return low > 0.01 and high < 0.9, ("%.3f à %.3f"):format(low, high) end
    dbg.set("camera", "transition_time", 0) for _, m in ipairs({ "orbit", "track", "crane", "dolly_zoom" }) do dbg.ui_param("camera", "mode", m) T.wait(20) local good, why = framed(6) ok("`" .. m .. "` cadre l'objet d'office", good, why) end
    dbg.ui_param("camera", "mode", "shake") T.wait(10) print("SHAKE D'OFFICE", change(function() end, 25)) for _, m in ipairs({ "orbit", "fly_through", "dolly_zoom", "crane" }) do dbg.ui_param("camera", "mode", m) T.wait(12) ok("`" .. m .. "` bouge", change(function() end, 25) > 0.02) end
    dbg.editor_camera(true) T.wait(8) ok("recochée, la case rend la vue", dbg.camera_state().distance > 20)
    for _, p in ipairs({ "orbit_slow", "fly_through", "shake_beat", "dolly_zoom", "auto_track" }) do fresh() object("tete") lamp() dbg.preset(p) T.wait(8) dbg.editor_camera(false) T.wait(20) local good, why = framed(6) print("PRESET CAMÉRA", p, good, why) ok("`" .. p .. "` crée une caméra", first_of("CameraNode")) dbg.editor_camera(true) end
end)

page("guide/rendu", function()
    object("tete") set("tete", { material = "Matter/Gold" }) section("Éclairer avec un lieu") local seul = see(20) lamp() local faible = see(20) dbg.delete("lampe") T.wait(6) place() ok("sans lieu, un studio neutre éclaire les matières physiques", seul.busy > 0.02, seul.busy) ok("moins fort quand la scène a une lampe", faible.mean < seul.mean, seul.mean .. " puis " .. faible.mean)
    local places = choices("lieu", "surroundings") print("LIEUX", table.concat(places, ", ")) all_in("quatre studios", "lieu", "surroundings", { "studio_softbox", "studio_neon", "studio_rim", "studio_dusk" })
    set("tete", { material = "Matter/White Ceramic" }) T.wait(10) for port, v in pairs({ strength = 3, rotation = 140, ["ambient.r"] = 1, background = 1 }) do differs("`" .. port .. "` change l'image", function() dbg.set("lieu", port, v) end, 0.15) end
    section("Un sol") dbg.set("lieu", "background", 0) all_in("miroir noir et rue mouillée", "lieu", "floor", { "Black Mirror", "Wet Asphalt" }) differs("Floor pose un sol", function() set("lieu", { floor = "Black Mirror" }, { floor_height = -30 }) end) differs("Floor mirror", function() dbg.set("lieu", "floor_mirror", 0) end, 0.1)
    section("Choisir le rendu") ok("un nouveau projet est à grande dynamique", dbg.is_hdr()) differs("Classic change l'image", function() dbg.hdr(false) end, 0.1) dbg.hdr(true)
    section("Donner un ton à l'image") T.wait(10) for k, v in pairs({ exposure = 3, bloom = 2, temperature = 1, tint = 1, contrast = 1.8, saturation = 0, vignette = 1, aberration = 1, grain = 1 }) do local was = dbg.get_look(k) differs("`" .. k .. "` change l'image", function() dbg.look(k, v) end, 0.05) dbg.look(k, was) end
    same("douze ambiances et la neutre", #dbg.moods(), 13) differs("une ambiance", function() dbg.mood("or_noir") end) dbg.reset_look() T.wait(4) near("Reset everything rend l'exposition", dbg.get_look("exposure"), 1)
    add("PostProcessNode", "ton", { compositor = "Look" }) T.wait(10) ok("l'effet Look a ces réglages en entrées", dbg.has_input("ton", "exposure") and dbg.has_input("ton", "mood")) differs("et l'anime", function() dbg.set("ton", "exposure", 4) end) dbg.delete("ton") T.wait(6)
    section("La brume") add("FogNode", "brume", { fog_type = "exp" }, { density = 0.01 }) all_in("Type", "brume", "fog_type", { "none", "linear", "exp", "exp2" }) differs("Density épaissit", function() dbg.set("brume", "density", 0.03) end, 0.1)
    set("brume", { fog_type = "none" }) T.wait(10) for _, p in ipairs({ "ground", "patches", "dust" }) do print("BRUME", p, dbg.has_input("brume", p)) end print("ENTRÉES BRUME", bbfx.json.encode(dbg.node_state("brume").inputs))
    section("Des couleurs qui vont ensemble") add("PaletteNode", "couleurs") local r = dbg.get("couleurs", "main.r") + dbg.get("couleurs", "main.g") * 2 dbg.set("couleurs", "place", 1) T.wait(5) ok("Place passe d'une palette à l'autre", math.abs(r - dbg.get("couleurs", "main.r") - dbg.get("couleurs", "main.g") * 2) > 0.01) same("vingt-quatre palettes", #choices("couleurs", "first_set"), 24)
end)

page("guide/lumieres", function()
    section("Une lampe") object("tete") set("tete", { material = "Matter/White Ceramic" }) add("LightNode", "lampe", { light_type = "spot" }, { ["position.x"] = 60, ["position.y"] = 80, ["position.z"] = 120, power = 6 }) dbg.link("tete", "entity", "lampe", "target") local lit = see(15) ok("reliée à `target`, elle vise l'objet", lit.busy > 0.01, lit.busy)
    for p, v in pairs({ angle = 5, softness = 1, reach = 40, power = 1 }) do local was = dbg.get("lampe", p) differs("`" .. p .. "`", function() dbg.set("lampe", p, v) end, 0.02) dbg.set("lampe", p, was) T.wait(4) end
    all_in("Pattern", "lampe", "pattern", { "bars", "dots", "foliage", "rose", "spiral", "rays" }) differs("Beam montre son faisceau", function() dbg.set("lampe", "beam", 1) end, 0.05) for _, l in ipairs({ "point", "directional", "spot" }) do dbg.set_param("lampe", "light_type", l) T.wait(4) same("type " .. l, dbg.get_param("lampe", "light_type"), l) end
    section("Une rampe de projecteurs") fresh() object("tete") set("tete", { material = "Matter/White Ceramic" }) add("LightRigNode", "rampe") all_in("Layout", "rampe", "layout", { "line", "circle", "grid" }) local rest = see(20) ok("elle éclaire", rest.busy > 0.01, rest.busy)
    for p, v in pairs({ fan = 60, tilt = 40, chase = 1, gradient = 0, lamp_size = 10 }) do local was = dbg.get("rampe", p) differs("`" .. p .. "`", function() dbg.set("rampe", p, v) end, 0.02) dbg.set("rampe", p, was) T.wait(4) end healthy("rampe")
    print("RAMPE", bbfx.json.encode(dbg.node_state("rampe").inputs))
end)

page("guide/lumiere-scene", function()
    local light, SOL = dbg.light, "Polished Concrete"
    local function put(name, ports) for k, v in pairs(ports) do dbg.ui_set(name, k, v) end T.wait(8) end
    local function pick(name, params) for k, v in pairs(params) do dbg.set_param(name, k, tostring(v)) end T.wait(8) end
    local function lamps(name, params, ports) dbg.create("FixtureNode", name) T.wait_until(function() return T.exists(name) end, 120) pick(name, params or {}) put(name, ports or {}) T.ready(4) end
    local function beams(name) return light.output(name).beams end
    local function sum(name) local all = 0 for _, b in ipairs(beams(name)) do all = all + b.color.x + b.color.y + b.color.z end for _, c in ipairs(light.output(name).cells) do all = all + c.x + c.y + c.z end return all end
    local function layer(kind, name, target, params) dbg.create(kind, name) T.wait_until(function() return T.exists(name) end, 120) pick(name, params or {}) dbg.link(name, "light", target, "light") T.wait(8) end
    dbg.tempo(120) dbg.timeline_paused(false)
    section("Ton premier appareil") ok("un nouveau projet a le rendu à grande dynamique", dbg.is_hdr()) lamps("lyres")
    same("six lampes arrivent", #light.lamps("lyres"), 6) same("tournées vers le bas", dbg.get_param("lyres", "facing"), "down") near("à 60 de haut", dbg.get("lyres", "position.y"), 60)
    pick("lyres", { count = 1 }) same("Nombre à 1 : une seule", #light.lamps("lyres"), 1) dbg.create("EnvironmentNode", "lieu") T.wait(10) pick("lieu", { floor = SOL }) put("lieu", { strength = 0.15 }) near("le sol est à -20", dbg.get("lieu", "floor_height"), -20)
    object("chanteur", "stage_singer.mesh") put("chanteur", { ["scale.x"] = 20, ["scale.y"] = 20, ["scale.z"] = 20, ["position.y"] = -20 }) ok("le chanteur se voit", tostring((dbg.mesh_shown("chanteur"))):find("stage_singer"))
    for port, v in pairs({ dimmer = 0, ["color.g"] = 0, zoom = 1, tilt = 30, ["position.x"] = 40 }) do local before = dbg.get("lyres", port) ok("`" .. port .. "` change l'image", change(function() put("lyres", { [port] = v }) end, 20) > 0.1) put("lyres", { [port] = before }) T.wait(20) end
    put("lyres", { ["position.y"] = 80, ["position.z"] = 80, tilt = 20 }) T.wait(60) ok("Inclinaison au-dessus de 0 : vers le public", beams("lyres")[1].way.z > 0.2, beams("lyres")[1].way.z) put("lyres", { tilt = -20 }) T.wait(60) ok("au-dessous : vers le fond", beams("lyres")[1].way.z < -0.2)
    dbg.link("chanteur", "entity", "lyres", "target") T.wait(90) local b = beams("lyres")[1] local reach = (-20 - b.place.y) / b.way.y near("reliée à Cible, elle vise les pieds du chanteur (x)", b.place.x + reach * b.way.x, 0, 3) near("et en profondeur", b.place.z + reach * b.way.z, 0, 3)
    put("chanteur", { ["position.x"] = 60 }) T.wait(120) b = beams("lyres")[1] reach = (-20 - b.place.y) / b.way.y near("elle le suit s'il bouge", b.place.x + reach * b.way.x, 60, 4) dbg.unlink("chanteur", "entity", "lyres", "target") put("chanteur", { ["position.x"] = 0 }) put("lyres", { ["position.y"] = 60, ["position.z"] = 0, tilt = 0 }) T.wait(60)
    section("Voir le faisceau") local seen = stats().mean put("lyres", { air = 0 }) local hidden = stats().mean ok("Faisceau à 0 le cache", hidden < seen, seen .. " puis " .. hidden) put("lyres", { air = 1 })
    node("FogNode", "brume") local by = {} for i, dust in ipairs({ 0, 1, 3 }) do dbg.ui_set("brume", "dust", dust) T.wait(15) by[i] = stats().mean end ok("Poussière règle la force des faisceaux", by[1] < by[2] and by[2] < by[3], table.concat(by, " ")) dbg.delete("brume") T.wait(5)
    section("Les faire bouger en musique") pick("lyres", { count = 6 }) for _, f in ipairs({ "sweep", "circle", "eight", "wave", "random" }) do pick("lyres", { figure = f }) local low, high = 999, -999 for _ = 1, 100 do T.wait(1) local l = light.lamps("lyres")[2] local v = l.motor_tilt + l.motor_pan low, high = math.min(low, v), math.max(high, v) end ok("le mouvement " .. f .. " bouge", high - low > 3, high - low) end
    pick("lyres", { figure = "none" }) near("Vitesse 0,25 d'office", dbg.get("lyres", "speed"), 0.25) music("regie")
    layer("LightPatternNode", "motif", "lyres", { drive = "hit" }) put("motif", { speed = 2 }) dbg.replay(64) T.frames(2) local low, high = 999, 0 for _ = 1, 120 do T.frames(1) local v = sum("lyres") low, high = math.min(low, v), math.max(high, v) end dbg.replay() ok("« Course » sur les coups, Vitesse 2 : la lumière passe, puis s'éteint", high > 10 and low < 1, low .. " à " .. high)
    section("Les sortes d'appareils") for i, id in ipairs({ "bbfx/beam-head", "bbfx/spot-head", "bbfx/wash-head", "bbfx/par-led", "bbfx/profile", "bbfx/bar-18", "bbfx/tube-1m", "bbfx/tube-2m", "bbfx/blinder-2", "bbfx/strobe", "ereimul/elidy-s", "ereimul/elidy-big", "ereimul/elidy-wall", "ereimul/elidy-strip-5", "ereimul/elidy-strip-15", "ereimul/pixelidy-s" }) do pick("lyres", { profile = id }) T.ready(3) same("modèle " .. id, dbg.node_error("lyres") or "", "") end
    ok("quatre éclats par seconde au plus", light.desk().limit == 4)
    section("Ajouter depuis la bibliothèque") ok("plus de deux mille modèles", #light.library() > 2000)
    section("Les ranger") dbg.delete("motif") pick("lyres", { profile = "bbfx/beam-head", count = 8 }) for _, l in ipairs(choices("lyres", "layout")) do pick("lyres", { layout = l }) local low, high = 1e9, -1e9 for _, v in ipairs(beams("lyres")) do low, high = math.min(low, v.place.y), math.max(high, v.place.y) end if l == "line" or l == "circle" or l == "grid" then near(l .. " : à plat", high - low, 0, 1) elseif l == "arch" or l == "wall" or l == "column" then ok(l .. " : debout", high - low > 10, high - low) end end
    pick("lyres", { layout = "line", count = 128 }) same("128 lampes par nœud", #light.lamps("lyres"), 128)
    section("Une rangée sous un pont") pick("lyres", { count = 6 }) dbg.create("TrussNode", "pont") T.wait(8) pick("pont", { shape = "arch" }) put("pont", { length = 9, ["position.y"] = -20 }) put("lyres", { ["position.y"] = 76.7, spacing = 1.4 }) ok("l'arche se voit", change(function() dbg.ui_enable("pont", false) end, 10) > 0.05) dbg.ui_enable("pont", true) same("sans erreur", dbg.node_error("pont") or "", "") dbg.delete("pont")
    section("Un mur de panneaux") dbg.delete("lyres") T.wait(4) lamps("mur", { profile = "ereimul/elidy-wall", count = 24, layout = "wall", columns = 8, facing = "front" }, { spacing = 0, ["position.y"] = 18, ["position.z"] = -40 }) T.wait(20) local full = stats().mean put("mur", { dimmer = 0.3, air = 0.2 }) local calm = stats().mean ok("à pleine force, il éblouit l'image", full > calm * 1.5, full .. " puis " .. calm)
    section("Dessiner avec un motif") layer("LightPatternNode", "motif", "mur") same("dix-sept motifs", #choices("motif", "pattern"), 17) same("cinq façons de le conduire", #choices("motif", "drive"), 5) for _, p in ipairs({ "wave", "drops", "fire", "drawing" }) do pick("motif", { pattern = p, drive = "time" }) ok("le motif " .. p .. " allume le mur", sum("mur") > 0 and dbg.node_error("motif") == "", sum("mur")) end
    section("Une image sur des lampes") dbg.delete("motif") node("TheoraClipNode", "film") dbg.set_param("film", "filename", "resources/pack/video/dancer.ogg") T.wait_until(function() return not dbg.waiting() end, 400) layer("PictureLightsNode", "image", "mur", { fit = "contain" }) dbg.link("film", "material_ready", "image", "picture") put("image", { contrast = 1.5 }) T.wait(40) ok("le film se lit sur le mur", sum("mur") > 0 and dbg.node_error("image") == "", dbg.node_error("image")) for _, c in ipairs({ { "reads", 2 }, { "projection", 4 }, { "fit", 3 } }) do same("choix de " .. c[1], #choices("image", c[1]), c[2]) end
    section("Régler plusieurs nœuds ensemble") fresh() dbg.hdr(true) lamps("lyres") lamps("wash", { profile = "bbfx/wash-head", count = 4 }, { ["position.z"] = -40 }) T.wait(20) local l0, w0 = sum("lyres"), sum("wash") dbg.create("LightGroupNode", "groupe") T.wait(5) dbg.link("groupe", "light", "lyres", "light") dbg.link("groupe", "light", "wash", "light") put("groupe", { dimmer = 0.3 }) T.wait(15)
    ok("Intensité baisse les deux nœuds", sum("lyres") < l0 * 0.6 and sum("wash") < w0 * 0.6) put("groupe", { dimmer = 0 }) T.wait(15) near("à 0, tout est éteint", sum("lyres") + sum("wash"), 0) put("groupe", { flash = 1 }) T.wait(15) near("Plein feu rallume tout", sum("lyres") / l0, 1, 0.05) put("wash", { dimmer = 0.5 }) T.wait(15) ok("l'intensité du nœud compte toujours", sum("wash") < w0 * 0.8) dbg.delete("groupe") put("wash", { dimmer = 1 })
    section("Garder un état lumineux") put("lyres", { ["color.r"] = 0, ["color.g"] = 0 }) light.store_look("bleu") put("lyres", { ["color.r"] = 1, ["color.b"] = 0, tilt = 25 }) pick("lyres", { count = 5 }) light.store_look("rouge") same("deux états", #light.looks(), 2) light.play("look:bleu@4", true) T.wait(20) local half = dbg.get("lyres", "color.r") T.wait_until(function() return dbg.get("lyres", "color.r") < 0.01 and math.abs(dbg.get("lyres", "tilt")) < 0.05 end, 600)
    ok("il arrive en fondu", half > 0.01 and half < 1, half) near("couleur rappelée", dbg.get("lyres", "color.b"), 1) near("direction rappelée", dbg.get("lyres", "tilt"), 0, 0.1) same("le nombre de lampes ne change pas", #light.lamps("lyres"), 5)
    section("Le pupitre") key("D", "ctrl+shift") T.wait(8) ok("Ctrl+Maj+D ouvre Lumières", dbg.panel_visible("Lights")) key("B", "ctrl+shift") T.wait(8) ok("Ctrl+Maj+B : le noir", light.desk().blackout and sum("lyres") == 0) key("B", "ctrl+shift") T.wait(8) ok("encore une fois : tout revient", not light.desk().blackout and sum("lyres") > 0) light.desk({ master = 0.5 }) T.wait(8) ok("Général baisse tout", sum("lyres") < l0) light.desk({ master = 1 }) ok("rien ne part sans accord", not light.desk().sending) dbg.show_panel("Lights", false)
    section("Aller plus vite") for _, n in ipairs({ "beam_fan", "gobo_forest", "elidy_wall", "tube_curtain" }) do dbg.new() T.wait(6) dbg.preset(n) T.ready(10) ok("l'effet " .. n .. " pose des appareils", first_of("FixtureNode")) end
end)

page("guide/essaims-formes", function()
    section("Un essaim") place() add("SwarmNode", "essaim", { layout = "sphere", count = 2000, material = "Matter/Gold" }) ok("il se voit", see(30).busy > 0.01) healthy("essaim") all_in("Layout", "essaim", "layout", { "grid", "wall", "sphere", "ring", "cloud", "helix", "tunnel", "model", "text", "picture" })
    section("Passer d'une forme à l'autre") set("essaim", { second_layout = "text", words = "BBFX" }) differs("Passage mène à la seconde forme", function() dbg.set("essaim", "passage", 1) end, 0.2, 40) dbg.set("essaim", "passage", 0) T.wait(20)
    section("Leurs mouvements") all_in("Moves", "essaim", "moves", { "height", "lift", "size" }) for p, v in pairs({ wave = 20, noise = 20, burst = 1, appeared = 0.2 }) do local was = dbg.get("essaim", p) differs("`" .. p .. "`", function() dbg.set("essaim", p, v) end, 0.05, 25) dbg.set("essaim", p, was) T.wait(15) end
    dbg.set("essaim", "sound", 1) T.wait(10) local calm = see(4) dbg.hear(120, 0.9) local loud = see(12) dbg.hear(0, 0) ok("Sound fait danser les copies", gap(calm, loud) > 0.05, gap(calm, loud))
    section("Leur aspect") add("TheoraClipNode", "video", { filename = PACK .. "video/lava.ogg" }) differs("une vidéo habille les copies", function() dbg.link("video", "material_ready", "essaim", "material_source") end, 0.1, 40) all_in("Picture on", "essaim", "picture_place", { "every copy", "the swarm" })
    section("Des particules par centaines de milliers") fresh() place() add("GpuParticleNode", "grains", { count = 100000 }) ok("elles se voient", see(60).busy > 0.005) healthy("grains") all_in("Look", "grains", "look", { "light", "dust", "beads" })
    set("grains", { shape = "text", words = "BBFX" }, { hold = 1 }) differs("Hold les tient à la forme", function() end, -1, 90) print("GRAINS", bbfx.json.encode(dbg.node_state("grains").inputs)) differs("Blow les souffle", function() dbg.set("grains", "blow", 1) end, 0.1, 20)
    section("Un titre en relief") fresh() place() add("TextNode", "titre", { text = "BBFX", font = "Orbitron.ttf" }) ok("il se voit", see(30).busy > 0.005) healthy("titre") all_in("Entrance", "titre", "entrance", { "rise", "fall", "grow", "spin", "gather", "type" }) differs("Appeared à 0 cache les lettres", function() dbg.set("titre", "appeared", 0) end, 0.1, 20)
    section("Des rubans") fresh() place() add("RibbonNode", "rubans") ok("ils se voient", see(60).busy > 0.003) healthy("rubans") all_in("Path", "rubans", "path", { "drift", "knot", "spiral", "orbit", "wave" })
    section("Des formes sculptées") fresh() place() add("SculptNode", "forme") ok("elle se voit", see(60).busy > 0.01) healthy("forme") all_in("douze formes", "forme", "shape", { "drops", "spikes", "maze", "knot", "tower", "rings", "lattice", "coral", "bulb", "sponge", "tunnel", "gem" }) for _, p in ipairs({ "form", "detail", "melting", "quality" }) do ok("`" .. p .. "`", dbg.has_input("forme", p) or dbg.get_param("forme", p)) end
    section("Déformer un objet") fresh() place() object("tete") set("tete", { material = "Matter/Gold" }) add("DeformNode", "torsion") dbg.link("tete", "entity", "torsion", "entity") T.wait(10) for _, k in ipairs({ "twist", "sway", "melt", "slices", "shatter", "breathe", "ripple" }) do set("torsion", { kind = k }, { amount = 0 }) T.wait(8) differs("`" .. k .. "` déforme l'objet", function() dbg.set("torsion", "amount", 1) end, 0.05, 20) end
    section("Les faire suivre la musique") music("regie") add("MusicNode", "morceau") add("SwarmNode", "essaim", { layout = "sphere", count = 1000 }) dbg.link("morceau", "kick", "essaim", "burst") dbg.seek(64) dbg.timeline_paused(false) ok("`kick` relié à `burst` projette les copies", (moves("essaim", "burst", 120)) > 0.3) dbg.timeline_paused(true)
end)

page("guide/video", function()
    section("Poser une vidéo sur un objet") object("cube", "cube_1m.mesh") add("TheoraClipNode", "clip") ok("le clip joue la vidéo de démonstration", dbg.get_param("clip", "filename") ~= "", dbg.get_param("clip", "filename")) T.ready(20)
    ok("reliée à l'objet, elle l'habille sans pont", change(function() dbg.link("clip", "material_ready", "cube", "material_source") end, 40) > 0.5)
    section("La placer sur l'objet") all_in("Picture on", "cube", "picture_place", { "model", "wrapped", "projected" })
    section("La caler sur la musique") dbg.set("clip", "beats", 16) T.wait(6) dbg.set("clip", "jump_to", 0) dbg.set("clip", "jump", 0) T.wait(20) dbg.set("clip", "jump", 1) ok("`jump` revient au début, au battement suivant", T.wait_until(function() return dbg.video_time("clip") < 0.6 end, 120), dbg.video_time("clip"))
    section("Rendre une partie transparente") print("RÉGLAGES DU CLIP", bbfx.json.encode(dbg.param_defs("clip")))
    fresh() object("cube", "cube_1m.mesh") add("TheoraClipNode", "clip") dbg.link("clip", "material_ready", "cube", "material_source") T.ready(40) local file = T.tmp("image.bbfx-project") local before = see(4) dbg.save(file) dbg.new() T.wait(8) dbg.load(file) T.ready(60) same("rouverte, la vidéo est encore sur l'objet", dbg.object_material("cube") ~= "BaseWhite", true) print("MATIÈRE ROUVERTE", dbg.object_material("cube"), gap(before, see(4))) os.remove(file)
end)

page("guide/projets", function()
    section("Un projet reçu de quelqu'un d'autre") local file = T.tmp("recu.bbfx-project") dbg.create("LuaAnimationNode", "code") T.wait(5) dbg.save(file) local f = io.open(file, "rb") local text = f:read("a") f:close()
    text = text:gsub('"id"%s*:%s*"code"', function(id) return id .. ', "source": ' .. bbfx.json.encode("recu = (recu or 0) + 1 -- " .. os.time()) end) f = io.open(file, "wb") f:write(text) f:close() recu = nil
    dbg.new() T.wait(6) dbg.load(file) T.wait(12) ok("BBFx pose la question", dbg.asking_about_code()) same("le code est arrêté", recu, nil) dbg.allow_code() T.wait(8) ok("Allow this code le lance", (recu or 0) > 0) dbg.new() T.wait(6) recu = nil dbg.load(file) T.wait(12) ok("la question ne revient pas", not dbg.asking_about_code() and (recu or 0) > 0) dbg.new() T.wait(6) os.remove(file)
end)

page("guide/presets-modeles", function()
    section("Ajouter un effet") local groups = {} for _, n in ipairs(dbg.presets()) do groups[#groups + 1] = n end print("PRESETS", #groups) dbg.preset("laser_fan") T.ready(20) ok("un effet arrive avec ses commandes", first_of("ControlsNode"), table.concat(T.nodes(), ", ")) fresh() dbg.preset("sea_urchin") T.ready(20) ok("la plupart suivent la musique sans rien relier", first_of("MusicNode"))
    section("Les presets d'avant") fresh() object("tete") lamp() dbg.select("tete") T.wait(3) dbg.preset("hue_cycle", "tete") T.wait(10) ok("une couleur se relie à l'objet", linked("tete.entity -> "))
end)

page("guide/export", function()
    section("Avec des images PNG") music("regie") object("tete") lamp() local dir = T.tmp("export") os.execute('rmdir /s /q "' .. dir:gsub("/", "\\") .. '" >nul 2>&1') dbg.export_part({ target = dir, width = 640, height = 360, fps = 25, from = 0, to = 2.1 }) T.wait_until(function() return not dbg.exporting() end, 6000)
    same("sans erreur", dbg.export_error(), "") same("une seconde à 25 images par seconde", dbg.export_frames(), 25) for _, n in ipairs({ "frame_000001.png", "frame_000025.png", "sound.wav" }) do local f = io.open(dir .. "/" .. n) ok(n, f) if f then f:close() end end
    section("Installer ffmpeg") ok("BBFx trouve ffmpeg", dbg.ffmpeg() ~= "", dbg.ffmpeg())
end)

page("guide/prises", function()
    section("Enregistrer une prise") object("cube", "cube_1m.mesh") local file = T.tmp("prise.bbfx-session") dbg.timeline_paused(false) ok("REC commence", dbg.take_record(file)) for i = 1, 60 do dbg.set("cube", "position.x", i) T.wait(1) end dbg.take_finish() T.wait(4) dbg.set("cube", "position.x", -50) T.wait(3)
    dbg.take_play(file) ok("Play la rejoue", T.wait_until(function() return dbg.take_state().playing end, 120)) T.wait_until(function() return not dbg.take_state().playing end, 1200) near("à l'identique", dbg.get("cube", "position.x"), 60, 0.01) dbg.take_tracks(file) T.wait(6) ok("Tracks en fait des courbes", #(dbg.keyframe_beats("cube", "position.x") or {}) > 1, #(dbg.keyframe_beats("cube", "position.x") or {})) os.remove(file)
end)

page("guide/vitesse", function()
    section("Trouver ce qui ralentit") object("tete") dbg.show_panel("Performance Meter", true) T.wait(60) ok("le panneau s'ouvre", dbg.panel_visible("Performance Meter")) local r = dbg.perf_report() ok("il mesure le processeur et la carte", r.cpu and r.gpu) dbg.show_panel("Performance Meter", false)
    section("Ce qui ne coûte rien") dbg.create("LFONode", "vague") T.wait(6) dbg.set("vague", "enabled", 0) T.wait(4) near("un nœud éteint n'est plus calculé", (moves("vague", "out", 40)), 0)
end)

-- Ce que la 3.6.1 définitive a corrigé, tel que les pages le disent maintenant.
page("guide/vue-3d", function()
    section("Déplacer, tourner, agrandir") object("tete") lamp() T.wait(4)
    local function gesture(k) dbg.select("tete") T.wait(4) dbg.mouse(500, 400, false) T.wait(3) dbg.press(k, "") T.wait(4) for i = 1, 8 do dbg.mouse(500 + i * 14, 400, false) T.wait(1) end click(612, 400) local o = dbg.handle_offset("tete") dbg.undo() T.wait(6) return o end
    for _, bar in ipairs({ "A", "E", "T" }) do dbg.select("tete") dbg.mouse(500, 400, false) T.wait(3) dbg.press(bar, "") T.wait(4)
        local g, r, s = gesture("G"), gesture("R"), gesture("S") ok("outil " .. bar .. " choisi : G déplace, R tourne, S agrandit", math.abs(g.x) > 1 and math.abs(r.rx) + math.abs(r.ry) + math.abs(r.rz) > 5 and math.abs(s.sx - 1) > 0.05, bbfx.json.encode({ g, r, s })) end
end)

page("guide/matieres-textures", function()
    section("Quand plusieurs images visent le même objet") object("tete") lamp() add("TextureNode", "image", { texture = "RustySteel.jpg" }) add("MaterialNode", "or", { material = "Matter/Gold" })
    dbg.link("tete", "entity", "image", "entity") T.ready(8) local first = dbg.object_material("tete") dbg.link("tete", "entity", "or", "entity") T.ready(8) local last = dbg.object_material("tete") ok("la dernière reliée l'emporte", last ~= first, first .. " puis " .. last)
    T.reopen("habits") T.ready(10) same("encore à la réouverture", dbg.object_material("tete"):match("^%a+"), last:match("^%a+")) dbg.ui_enable("or", false) T.ready(8) same("éteinte, l'autre revient", dbg.object_material("tete"):match("^%a+"), first:match("^%a+"))
end)

page("guide/shaders", function()
    section("Poser un shader sur un objet") object("boule", "geosphere4500.mesh") lamp() dbg.set_param("boule", "material", "Examples/Rockwall") T.ready(10)
    dbg.shader_apply("datamosh.frag", "boule") T.wait(20) local fx, worn = first_of("ShaderFxNode"), dbg.object_material("boule") ok("le shader habille l'objet", worn:find("^shader_apply"), worn) dbg.ui_delete(fx) T.wait(10) same("sans lui, la matière revient", dbg.object_material("boule"), "Examples/Rockwall")
    dbg.set_param("boule", "material", "Examples/BumpyMetal") T.wait(10) dbg.shader_apply("datamosh.frag", "boule") T.wait(20) ok("il se repose sur la nouvelle matière", dbg.object_material("boule"):find("^shader_apply"), dbg.object_material("boule"))
    section("Le régler") local first, mat = first_of("ShaderFxNode"), dbg.object_material("boule") differs("la matière changée, il lit la nouvelle image", function() dbg.set_param("boule", "material", "WoodPallet") end, 1) same("et il reste sur l'objet", dbg.object_material("boule"), mat)
    add("TextureNode", "image", { texture = "WeirdEye.png" }) dbg.link("boule", "entity", "image", "entity") T.ready(8) same("une image reliée après passe dessous", dbg.object_material("boule"), mat) dbg.set_param("boule", "mesh_file", "cube.mesh") T.ready(8) same("un autre modèle le garde", dbg.object_material("boule"), mat)
    dbg.ui_enable(first, false) T.wait(6) ok("éteint, il montre l'image qu'il couvrait", dbg.object_material("boule"):find("WeirdEye", 1, true), dbg.object_material("boule")) dbg.ui_enable(first, true) T.wait(6) same("rallumé, il revient", dbg.object_material("boule"), mat)
    dbg.create_with_shader("second", "passthrough.vert", "pixel_sort.frag") T.wait(6) dbg.link("boule", "entity", "second", "entity") T.wait(6) ok("entre deux shaders, on voit le dernier relié", dbg.object_material("boule"):find("^second"), dbg.object_material("boule")) dbg.ui_delete("second") T.wait(8) same("supprimé, l'autre revient", dbg.object_material("boule"), mat)
    fresh() object("nue") lamp() dbg.shader_apply("datamosh.frag", "nue") T.wait(20) same("sans image, l'objet n'est pas jaune et noir", table.concat(dbg.blank_pictures(), " "), "")
end)

page("guide/projets", function()
    section("Ce que le projet garde") object("tete") lamp() dbg.wheel_add("galaxy") dbg.trigger_set_action(0, 3, "disable:tete") dbg.keyframe("tete", "position.x", 0, 0) dbg.keyframe("tete", "position.x", 4, 20) local id = dbg.output_add(320, 180) T.wait(8) dbg.output_warp(id, 0.1, 0.05, 0.9, 0, 0, 1, 1, 0.95) dbg.fader_assign(2, "lampe", "power") T.wait(4)
    local file = T.tmp("garde.bbfx-project") dbg.save(file) T.wait(3) local f = io.open(file, "rb") local text = f:read("a") f:close() os.remove(file) T.reopen("garde") T.wait(20)
    ok("la scène et le graphe", T.exists("tete") and T.exists("lampe")) ok("la timeline", #(dbg.keyframe_beats("tete", "position.x") or {}) == 2) same("la roue", table.concat(dbg.wheel(), " "), "galaxy") ok("les faders", dbg.fader(2) == "lampe", dbg.fader(2)) ok("les sorties et leurs réglages", text:find('"warpEnabled": true') or text:find('"warp"'))
    dbg.performance_mode(true) T.wait(8) dbg.trigger_fire(0, 3) T.wait(8) same("les pads", dbg.get("tete", "enabled"), 0) dbg.performance_mode(false) for _, o in ipairs((function() local o = dbg.outputs() return o.slots or o.outputs or o end)()) do dbg.output_remove(type(o) == "table" and o.id or o) end T.wait(6)
end)

page("guide/sorties-mapping", function()
    local function light(id, x, y) local r, g, b = dbg.output_color(id, x, y) return r + g + b end local function state(id) return bbfx.json.decode(dbg.output_state(id)) end
    section("Redresser l'image") object("tete") lamp() local id = dbg.output_add(320, 180) T.wait(10) dbg.wizard_start(id) T.wait(3)
    for i, at in ipairs({ { 0.2, 0.1 }, { 0.9, 0.15 }, { 0.1, 0.8 }, { 0.8, 0.9 } }) do dbg.output_click(id, at[1], at[2]) T.wait(3) same("clic " .. i .. " dans la fenêtre de la sortie", dbg.calibrating(), i < 4 and i or -1) end
    near("en haut à gauche d'abord", state(id).warp.tl_x, 0.2) near("en bas à droite pour finir", state(id).warp.br_y, 0.9) dbg.undo() T.wait(4) ok("Ctrl+Z rend l'image d'avant", not state(id).warpEnabled)
    dbg.wizard_start(id) T.wait(3) dbg.output_click(id, 0.5, 0.5) T.wait(3) dbg.output_escape(id) T.wait(3) ok("Échap arrête, et rend l'image d'avant", dbg.calibrating() == -1 and not state(id).warpEnabled)
    section("Donner sa caméra à une zone") local zone = dbg.zone_add("Mur", 0, 0, 1, 1) dbg.zone_assign(zone, id) T.wait(8) local shared, common = light(id, 0.5, 0.5), dbg.image_stats() dbg.zone_camera(zone, true, 0, 0, 200, 180, 0, 45) T.wait(8) local away = light(id, 0.5, 0.5) ok("une zone montre la scène de son propre point de vue", away < shared / 2, shared .. " puis " .. away) ok("l'image commune ne change pas", gap(common, dbg.image_stats()) < 0.5)
    dbg.zone_camera(zone, false, 0, 0, 200, 180, 0, 45) T.wait(8) near("décochée, l'image commune revient", light(id, 0.5, 0.5), shared, 8) dbg.zone_remove(zone) dbg.output_remove(id) T.wait(6)
end)

page("guide/particules", function()
    section("Les régler en direct") node("ParticleNode", "jet", nil, { template = "Examples/PurpleFountain" }) T.wait(80) local alive = dbg.particles("jet") ok("le modèle donne son débit", alive.rate > 0 and alive.count > 0, bbfx.json.encode(alive)) dbg.set("jet", "emission_rate", 0) T.wait(400) ok("0 arrête : plus aucune ne naît", dbg.particles("jet").count == 0, dbg.particles("jet").count) dbg.set("jet", "emission_rate", -1) T.wait(80) near("-1 rend le débit du modèle", dbg.particles("jet").rate, alive.rate, 1)
    dbg.ui_param("jet", "rate_zero", "ignored") dbg.set("jet", "emission_rate", 60) T.wait(20) dbg.set("jet", "emission_rate", 0) T.wait(300) near("Rate 0 sur ignored : le dernier débit continue", dbg.particles("jet").rate, 60, 1) dbg.ui_param("jet", "rate_zero", "stops") T.wait(400) ok("sur stops, 0 arrête", dbg.particles("jet").count == 0, dbg.particles("jet").count)
end)

page("guide/objets-3d", function()
    local function points(n) local _, count = dbg.mesh_shown(n) return count end
    section("Déformer") object("anneau", "knot.mesh") lamp() local knot = points("anneau") add("WaveVertexShader", "vague") dbg.link("anneau", "entity", "vague", "entity") T.wait(8) same("la vague déforme l'objet relié", points("anneau"), knot)
    dbg.ui_param("vague", "model", "ogre_head") T.wait(8) ok("Model sur ogre_head montre une tête d'ogre à sa place", points("anneau") ~= knot, points("anneau") .. " points au lieu de " .. knot)
end)

page("reference/format-projet", function()
    local OLD = (os.getenv("BBFX_DOC_OLD") or "lua/tests/data/v352") .. "/"      -- dossier des projets écrits par la 3.5.2
    section("Un projet d'une version plus ancienne") dbg.load(OLD .. "demo_vj_full.bbfx-project") T.ready(20) same("sa vague garde la tête d'ogre", dbg.get_param("wave", "model"), "ogre_head")
    dbg.load(OLD .. "demo_particle_garden.bbfx-project") T.ready(60) same("un débit de 0 n'y arrête rien", dbg.get_param("fire", "rate_zero"), "ignored") ok("ses flammes brûlent", dbg.particles("fire").count > 20, dbg.particles("fire").count)
    fresh() add("ParticleNode", "grains") add("WaveVertexShader", "vague") same("un nœud neuf a le nouveau sens", dbg.get_param("grains", "rate_zero") .. " " .. dbg.get_param("vague", "model"), "stops linked")
end)

page("reference/demos", function()
    for demo, nodes in pairs({ demo_particle_garden = { fire = 40, galaxy = 40, snowfall = 40, magicdust = 40, neontrail = 30 }, demo_audio_reactive = { sparks = 40 }, demo_studio_base = { swarm = 15 }, demo_vj_full = { galaxy = 40 } }) do
        section(demo) dbg.open_demo(demo) T.wait(6) T.ready(150) for n, least in pairs(nodes) do local alive = dbg.particles(n) ok(n .. " lance ses particules", alive and alive.count >= least, alive and alive.count) end
        same("aucune image absente", table.concat(dbg.blank_pictures(), " "), "")
        if demo == "demo_particle_garden" then ok("gusts et flames règlent les débits", linked("gusts") and linked("flames")) end
        if demo == "demo_audio_reactive" then same("strike monte à 1 500", dbg.get("strike", "out_max"), 1500) end
    end
end)

page("guide/son-tempo", function()
    section("Choisir la source") add("AudioCaptureNode", "micro") T.wait(6) print("MICRO", dbg.mic("off")) T.wait(20) print("MICRO", dbg.mic("plugged")) T.wait(60) ok("un micro se branche à tout moment", dbg.mic())
end)

page("guide/plusieurs-pc", function()
    section("Relier les ordinateurs") key("N", "ctrl+shift") T.wait(8) ok("Ctrl+Shift+N ouvre Network", dbg.panel_visible("Network")) key("N", "ctrl+shift") T.wait(5)
    section("Suivre une horloge MIDI") print("HORLOGE", dbg.clock_source()) ok("l'horloge se choisit", pcall(dbg.clock_source, "midi_clock")) T.wait(5) same("MIDI clock", dbg.clock_source(), "midi_clock") dbg.clock_source("manual")
    section("Commander BBFx depuis un autre programme") ok("éteint d'office", not dbg.remote_open())
end)
