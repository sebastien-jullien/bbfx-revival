-- v353_reported.lua — défauts relevés en écrivant la documentation (OBJ-353-740)
--
-- Chaque constat est refait comme l'utilisateur l'a rencontré, puis vérifié à l'écran ou par la mesure.
local T = require 'tests.harness'

--- La couleur la plus vive de l'image : 0, rien que des gris.
local function vivid(thumb)
    local most = 0
    for i = 1, #thumb, 3 do
        most = math.max(most, math.max(thumb[i], thumb[i + 1], thumb[i + 2]) - math.min(thumb[i], thumb[i + 1], thumb[i + 2]))
    end
    return most
end

local function reset() dbg.new(); T.wait(4) end
--- Rien ne sort de ce PC, sur le port que la recette donne à cet essai : un autre essai en cours a le sien.
local function local_lamps() dbg.dmx.reach("local"); if not os.getenv("BBFX_DMX_PORT") then dbg.dmx.port(47610) end end
local function create(type, name, params)
    dbg.create(type, name); T.wait(4)
    for param, value in pairs(params or {}) do dbg.set_param(name, param, value) end
    T.wait(4)
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
--- Plus grand écart sur une case : une petite zone de l'image a changé.
local function sharpest(a, b)
    local most = 0
    for i = 1, #a.thumb do most = math.max(most, math.abs(a.thumb[i] - b.thumb[i])) end
    return most
end
--- Part de l'image occupée : cases de la vignette différentes du coin haut gauche.
local function filled()
    local thumb, count = dbg.image_stats().thumb, 0
    for i = 4, #thumb, 3 do
        if math.abs(thumb[i] - thumb[1]) + math.abs(thumb[i + 1] - thumb[2]) + math.abs(thumb[i + 2] - thumb[3]) > 24 then count = count + 1 end
    end
    return count / (#thumb / 3)
end

-- ── Vue 3D ──────────────────────────────────────────────────────────────────
local function view()
    -- Touche F : l'objet entier tient dans l'image, quelle que soit la taille de son fichier.
    for _, mesh in ipairs({ "cube_1m.mesh", "torus.mesh", "ogrehead.mesh", "knot.mesh", "sphere.mesh", "ninja.mesh" }) do
        reset()
        create("SceneObjectNode", "objet", { mesh_file = mesh })
        dbg.select("objet"); T.wait(3)
        dbg.press("F"); T.wait(6)
        local part = filled()
        T.check("RAP-001 F cadre " .. mesh, part > 0.05 and part < 0.75, string.format("%.0f %% de l'image, distance %.1f", part * 100, dbg.camera_state().distance))
    end
    -- Un objet neuf ne remplit pas la vue.
    for _, mesh in ipairs({ "cube.mesh", "knot.mesh", "ninja.mesh", "razor.mesh", "column.mesh", "robot.mesh" }) do
        reset()
        create("SceneObjectNode", "objet", { mesh_file = mesh }); create("LightNode", "lampe"); T.wait(6)
        local part = filled()
        T.check("RAP-002 " .. mesh .. " tient dans la vue à sa création", part > 0.02 and part < 0.6, string.format("%.0f %%", part * 100))
    end
    -- Poignées des lampes et des particules.
    reset()
    create("LightNode", "lampe"); create("ParticleNode", "poussiere", { template = "Examples/Smoke" }); create("SceneObjectNode", "objet")
    for _, name in ipairs({ "lampe", "poussiere", "objet" }) do
        dbg.select(name); T.wait(3)
        local before = dbg.node_state(name)
        T.check("RAP-003 " .. name .. " a des poignées", dbg.handle_drag("translate", 0, 60, 0)); T.wait(3)
        if name ~= "objet" then
            local x = dbg.get(name, "position.x")
            T.check("RAP-004 " .. name .. " se déplace", x ~= 0, x)
            T.check("RAP-005 mais ne tourne pas", not dbg.handle_drag("rotate", 1, 60, 0))
            dbg.undo(); T.wait(3)
            T.check("RAP-006 " .. name .. " revient en annulant", dbg.node_state(name) ~= nil and dbg.get(name, "position.x") ~= x, dbg.get(name, "position.x"))
        else
            T.check("RAP-007 un objet 3D tourne encore", dbg.handle_drag("rotate", 1, 60, 0))
        end
    end
    -- Une lampe déplacée se voit.
    reset()
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe"); T.wait(6)
    dbg.select("lampe"); T.wait(3)
    local lit = dbg.image_stats()
    dbg.handle_drag("translate", 0, 400, 0); T.wait(6)
    T.check("RAP-008 déplacer la lampe change l'éclairage", gap(lit, dbg.image_stats()) > 0.2, gap(lit, dbg.image_stats()))
end

-- ── Temps, son, réseau ──────────────────────────────────────────────────────
local function signals()
    -- Tête de lecture déplacée en pause.
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "cube.mesh" })
    dbg.keyframe("objet", "position.x", 0, 0); dbg.keyframe("objet", "position.x", 8, 40)
    dbg.timeline_paused(true); T.wait(3)
    dbg.seek(8); T.wait(3)
    T.near("RAP-010 en pause, la tête de lecture met la scène à jour", dbg.get("objet", "position.x"), 40, 0.5)
    dbg.set("objet", "position.x", 12); T.wait(5)
    T.near("RAP-011 un réglage fait ensuite est gardé", dbg.get("objet", "position.x"), 12, 0.01)
    dbg.seek(4); T.wait(3)
    T.near("RAP-012 revenir en arrière aussi", dbg.get("objet", "position.x"), 20, 0.5)
    dbg.timeline_paused(false); T.wait(3)

    -- Huit bandes à l'échelle de l'oreille.
    reset()
    create("AudioAnalyzerNode", "ana")
    for band, hertz in ipairs({ 40, 100, 250, 600, 1500, 4000, 8000, 15000 }) do
        for _ = 1, 4 do dbg.audio_feed(0.3, hertz); T.wait(1) end
        local loudest, level = -1, -1
        for i = 0, 7 do
            local v = dbg.get("ana", "band_" .. i)
            if v > level then loudest, level = i, v end
        end
        T.equal("RAP-020 un son de " .. hertz .. " Hz est dans sa bande", loudest, band - 1)
    end
    for _ = 1, 4 do dbg.audio_feed(0.5, 100); T.wait(1) end
    T.near("RAP-021 un son grave donne son niveau", dbg.get("ana", "band_1"), 0.5 / math.sqrt(2), 0.03)
    T.check("RAP-022 et rien dans les aigus", dbg.get("ana", "band_6") < 0.02, dbg.get("ana", "band_6"))

    -- Sensibilité : plus haute, plus de temps trouvés.
    local function beats(sensitivity)
        reset()
        create("BeatDetectorNode", "bd"); dbg.set("bd", "sensitivity", sensitivity)
        local count, before = 0, 0
        for i = 1, 240 do
            dbg.audio_feed(i % 24 < 3 and 0.30 or 0.18, 100); T.wait(1)
            local now = dbg.get("bd", "beat")
            if now > 0.5 and before <= 0.5 then count = count + 1 end
            before = now
        end
        return count
    end
    local deaf, keen = beats(0), beats(1)
    T.check("RAP-023 plus la sensibilité est haute, plus de temps sont trouvés", keen > deaf, deaf .. " puis " .. keen)

    -- OSC : trigger à chaque message.
    reset()
    create("OscInputNode", "osc", { port = "9141", address = "/essai" })
    local fired = 0
    bbfx.osc.listen(9142)
    bbfx.osc.send("127.0.0.1:9141", "/essai", 0.5)
    for _ = 1, 120 do T.wait(1); if dbg.get("osc", "trigger") > 0.5 then fired = fired + 1 end end
    T.equal("RAP-024 un message avec une valeur déclenche une fois", fired, 1)
    bbfx.osc.listen(0)

    -- Art-Net : quinze bits d'univers. Rien ne sort de ce PC.
    local_lamps(); bbfx.artnet.send("127.0.0.1", 300, 1, 0); dbg.light.allow(true)
    T.check("RAP-025 l'univers 300 part", bbfx.artnet.send("127.0.0.1", 300, 1, 200))
    T.check("RAP-026 l'univers 40000 est refusé", not bbfx.artnet.send("127.0.0.1", 40000, 1, 200))
    dbg.light.allow(false)
end

-- ── Matières ────────────────────────────────────────────────────────────────
local function materials()
    reset()
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe"); dbg.set("lampe", "position.z", 80); T.wait(6)
    local own = dbg.object_material("tete")
    T.check("RAP-030 un objet neuf porte la matière de son maillage", own ~= "" and own ~= "BaseWhiteNoLighting", own)
    T.equal("RAP-031 et l'Inspector n'en annonce pas d'autre", (dbg.node_state("tete").params.material or ""):gsub('"', "") .. "", "")
    dbg.set_param("tete", "material", "BaseWhiteNoLighting"); T.wait(4)
    T.equal("RAP-032 en choisir une l'applique", dbg.object_material("tete"), "BaseWhiteNoLighting")
    dbg.set_param("tete", "mesh_file", "robot.mesh"); T.wait(6)
    T.equal("RAP-033 elle reste quand le maillage change", dbg.object_material("tete"), "BaseWhiteNoLighting")
    dbg.set_param("tete", "mesh_file", "ogrehead.mesh"); T.wait(6)
    dbg.set_param("tete", "material", ""); T.wait(4)
    T.equal("RAP-034 et le vide rend celle du maillage", dbg.object_material("tete"), own)

    -- Une matière réglée dans l'éditeur suit le projet, et ne le suit pas hors de lui.
    local delivered = dbg.material_look(own)
    local before = dbg.image_stats()
    dbg.material_edit(own, "diffuse", 1, 0, 0); T.wait(6)
    local edited = sharpest(before, dbg.image_stats())        -- cette matière est celle des yeux
    T.check("RAP-035 modifier une matière change l'image", edited > 3, edited)
    T.check("RAP-036 une matière se crée", dbg.material_create("essai/bleue"))
    T.check("RAP-037 pas deux fois", not dbg.material_create("essai/bleue"))
    dbg.material_edit("essai/bleue", "diffuse", 0, 0, 1)
    create("SceneObjectNode", "bleu", { mesh_file = "cube.mesh", material = "essai/bleue" })
    local path = T.tmp("matieres.bbfx-project")
    dbg.save(path); T.wait(2)
    reset()
    local back = dbg.material_look(own)
    T.check("RAP-038 un nouveau projet retrouve la matière livrée", back.r == delivered.r and back.g == delivered.g, back.r .. " " .. back.g)
    T.check("RAP-039 et n'a pas la matière créée", dbg.material_look("essai/bleue") == nil)
    dbg.load(path); T.wait(8); os.remove(path)
    local kept = dbg.material_look(own)
    T.check("RAP-040 le projet rouvert garde la matière modifiée", kept.r == 1 and kept.g == 0, kept.r .. " " .. kept.g)
    T.equal("RAP-041 et l'objet porte la matière créée", dbg.object_material("bleu"), "essai/bleue")
    T.near("RAP-042 avec sa couleur", (dbg.material_look("essai/bleue") or {}).b or -1, 1, 1e-4)
    reset()

    -- Particules : les couleurs du modèle s'affichent.
    for _, template in ipairs({ "Examples/PurpleFountain", "Examples/GreenyNimbus", "Examples/JetEngine1" }) do
        reset()
        create("ParticleNode", "part", { template = template })
        local coloured = 0
        -- Les particules naissent au fil du temps réel, pas des images : un PC rapide doit attendre plus d'images.
        T.wait_until(function()
            coloured = math.max(coloured, vivid(dbg.image_stats().thumb))
            return coloured > 12
        end, 900)
        T.check("RAP-043 " .. template .. " est en couleurs", coloured > 12, coloured)
    end
end

-- ── Contenus et interface ───────────────────────────────────────────────────
local function contents()
    for _, preset in ipairs({ "fractal_explorer", "video_scrub_loop" }) do
        reset(); dbg.preset(preset); T.wait(60)
        local first = dbg.image_stats()
        T.check("RAP-050 " .. preset .. " montre une image", first.busy > 0.1 and first.colors >= 6, string.format("%.2f, %d teintes", first.busy, first.colors))
        T.wait(90)
        T.check("RAP-051 et elle bouge", gap(first, dbg.image_stats()) > 0.5, gap(first, dbg.image_stats()))
    end
    -- Un programme d'image choisi seul se raccorde à n'importe quel programme de sommets.
    for _, vertex in ipairs({ "perlin_deform.glsl", "twist.vert", "audio_pulse.vert" }) do
        reset(); create("SceneObjectNode", "boule"); T.wait(4)
        local plain = dbg.image_stats()
        dbg.create_with_shader("shader", vertex, "mandelbrot.frag"); T.wait(4); dbg.link("boule", "entity", "shader", "entity"); T.wait(10)
        local painted = dbg.image_stats()
        T.check("RAP-054 " .. vertex .. " et mandelbrot.frag s'affichent ensemble", vivid(plain.thumb) < 20 and vivid(painted.thumb) > 30, vivid(plain.thumb) .. " puis " .. vivid(painted.thumb))
    end
    -- Les modèles livrés montrent ce qu'ils annoncent.
    for _, template in ipairs({ "shader_lab", "video_mix" }) do
        reset(); dbg.open_template(template); T.wait(60)
        local first, most = dbg.image_stats(), 0
        for _ = 1, 6 do T.wait(30); most = math.max(most, dbg.image_stats().colors) end   -- une vidéo a des moments sombres
        T.check("RAP-055 le modèle " .. template .. " est en couleurs", most >= 12, most .. " teintes")
        T.wait(60)
        T.check("RAP-056 et il bouge", gap(first, dbg.image_stats()) > 0.5, gap(first, dbg.image_stats()))
    end
    -- Une matière déjà affichée par un objet, employée aussi par une incrustation : son opacité agit.
    reset(); create("SceneObjectNode", "mur", { material = "Examples/Rockwall" }); T.wait(6)
    create("FullscreenOverlayNode", "voile", { material = "Examples/Rockwall" }); T.wait(6)
    local covered = dbg.image_stats(); dbg.set("voile", "alpha", 0); T.wait(6)
    T.check("RAP-057 une matière déjà affichée garde son opacité réglable", covered.busy > 0.9 and dbg.image_stats().busy < 0.6, covered.busy .. " puis " .. dbg.image_stats().busy)
    reset(); dbg.tempo(120)
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe"); dbg.set("lampe", "position.z", 80); T.wait(6)
    local plain = dbg.image_stats()
    create("PostProcessNode", "effet", { compositor = "GridWarp" }); T.wait(6)
    local warped = dbg.image_stats()
    T.check("RAP-052 GridWarp garde la scène", warped.busy > plain.busy * 0.8 and gap(plain, warped) > 0.1, plain.busy .. " puis " .. warped.busy)
    T.equal("RAP-053 et se règle", table.concat(dbg.effect_settings("effet"), " "), "bulge ripple twist")

    -- Palette de commandes.
    reset()
    local function first(text) return dbg.palette_find(text)[1] or "" end
    T.equal("RAP-060 la palette trouve un preset", first("add perlin_pulse"), "Add perlin_pulse")
    T.equal("RAP-061 un nœud", first("node light"), "Add LightNode")
    T.equal("RAP-062 un panneau", first("toggle timeline"), "Toggle Timeline")
    T.equal("RAP-063 une démo", first("demo mesh morph"), "Open demo_mesh_morph")
    dbg.palette_run("node lightnode"); T.wait(6)
    T.equal("RAP-064 et lance ce qu'elle trouve", #T.nodes(), 1)
    local lamp = T.nodes()[1]
    local function spot(name) return string.format("%g %g %g", dbg.get(name, "position.x"), dbg.get(name, "position.y"), dbg.get(name, "position.z")) end
    T.equal("RAP-203 une lampe ajoutée arrive devant l'objet", spot(lamp), "60 80 120")
    dbg.undo() T.wait(4) dbg.redo() T.wait(4)
    T.equal("RAP-203 et y revient après Ctrl+Z puis Ctrl+Y", spot(lamp), "60 80 120")
    -- Quelle que soit sa sorte, elle éclaire l'objet posé au centre.
    dbg.create("SceneObjectNode", "tete") T.wait(3) dbg.set_param("tete", "mesh_file", "ogrehead.mesh") T.wait(10) T.ready()
    dbg.set(lamp, "enabled", 0) T.wait(8)
    local dark = dbg.image_stats().mean
    dbg.set(lamp, "enabled", 1)
    for _, kind in ipairs { "point", "spot", "directional" } do
        dbg.set_param(lamp, "light_type", kind) T.wait(8)
        T.check("RAP-204 elle éclaire l'objet : " .. kind, dbg.image_stats().mean > dark + 3, dark .. " puis " .. dbg.image_stats().mean)
    end
    dbg.create("LightNode", "ecrite") T.wait(4)
    T.equal("RAP-205 un script garde la place d'office", spot("ecrite"), "0 10 0")
    reset()
    dbg.palette_run("add perlin_pulse"); T.wait(10)
    T.check("RAP-065 un preset aussi", #T.nodes() > 1, #T.nodes())
    for _, name in ipairs(dbg.visible_nodes()) do T.check("RAP-066 " .. name .. " n'est pas un nœud interne", not name:match("^shell/")) end
end

-- ── Un nœud éteint retire son effet ─────────────────────────────────────────
local function switched_off()
    --- Allumé, éteint, rallumé : l'image change, revient, change de nouveau.
    local function follows(label, name)
        local on = dbg.image_stats()
        dbg.set(name, "enabled", 0); T.wait(6)
        local off = dbg.image_stats()
        dbg.set(name, "enabled", 1); T.wait(6)
        local again = dbg.image_stats()
        return on, off, gap(on, off), gap(on, again)
    end
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "cube.mesh" }); create("LightNode", "lampe"); T.wait(6)
    local bare = dbg.image_stats()
    create("FogNode", "brume", { fog_type = "exp", color = "1,0,0" }); dbg.set("brume", "density", 0.05); T.wait(8)
    local _, off, change, back = follows("brume", "brume")
    T.check("RAP-070 éteindre la brume la retire", change > 2 and gap(bare, off) < 1, string.format("%.1f, reste %.1f", change, gap(bare, off)))
    T.check("RAP-071 la rallumer la remet", back < 1, back)

    create("SkyboxNode", "ciel", { sky_type = "color", bg_color = "0,1,0" }); dbg.delete("brume"); T.wait(8)
    _, off, change, back = follows("ciel", "ciel")
    T.check("RAP-072 éteindre le ciel le retire", change > 20 and gap(bare, off) < 1, string.format("%.1f, reste %.1f", change, gap(bare, off)))
    T.check("RAP-073 le rallumer le remet", back < 1, back)
    local green = dbg.image_stats()
    create("SkyboxNode", "autre", { sky_type = "color", bg_color = "0,0,1" }); T.wait(6)
    T.check("RAP-074 un deuxième ciel remplace le premier", gap(green, dbg.image_stats()) > 20)
    dbg.set("autre", "enabled", 0); T.wait(6)
    T.check("RAP-075 l'éteindre rend sa place au premier", gap(green, dbg.image_stats()) < 1, gap(green, dbg.image_stats()))

    reset()
    create("SceneObjectNode", "objet", { mesh_file = "cube.mesh" }); create("LightNode", "lampe")
    dbg.editor_camera(false); T.wait(8)
    local free = dbg.image_stats()
    create("CameraNode", "oeil"); dbg.set("oeil", "orbit_speed", 0); dbg.set("oeil", "orbit_radius", 150); dbg.set("oeil", "orbit_height", 60); T.wait(8)
    _, off, change, back = follows("caméra", "oeil")
    T.check("RAP-076 éteindre la caméra rend le cadrage d'avant", change > 2 and gap(free, off) < 1, string.format("%.1f, reste %.1f", change, gap(free, off)))
    T.check("RAP-077 la rallumer le reprend", back < 1, back)
    dbg.editor_camera(true)
    dbg.performance_mode(false); T.wait(6)

    reset()
    local id = dbg.output_add(640, 480); T.wait(4)
    dbg.output_warp(id, 0.05, 0.02, 0.95, 0, 0, 1, 1, 0.98); dbg.output_blend(id, 0.1, 0.2, 0, 0, 1.8); T.wait(4)
    local function settings() return dbg.output_state(id) end
    local before = settings()
    create("WarpNode", "calage"); create("BlendNode", "fondu")
    for _, name in ipairs({ "calage", "fondu" }) do dbg.set(name, "output_id", id) end
    dbg.set("calage", "tl_x", 0.3); dbg.set("fondu", "left", 0.4); T.wait(6)
    T.check("RAP-078 le calage et le fondu suivent leur nœud", settings() ~= before, settings())
    dbg.set("calage", "enabled", 0); dbg.set("fondu", "enabled", 0); T.wait(6)
    T.equal("RAP-079 les éteindre rend les réglages de la sortie", settings(), before)
    dbg.set("calage", "enabled", 1); T.wait(6)
    T.check("RAP-080 les rallumer les reprend", settings() ~= before)
    dbg.delete("calage"); dbg.delete("fondu"); T.wait(6)
    T.equal("RAP-081 les supprimer aussi rend ces réglages", settings(), before)
    dbg.output_remove(id); T.wait(4)
end

-- ── Un nœud choisi dans la vue 3D peut disparaître ──────────────────────────
local function selected_goes()
    reset()
    for i, kind in ipairs({ "SceneObjectNode", "LightNode", "ParticleNode" }) do
        create(kind, "choisi"); dbg.editor_camera(true); T.wait(4)
        dbg.select("choisi"); T.wait(4)
        dbg.ui_delete("choisi"); T.wait(6)
        T.check("RAP-08" .. (i + 1) .. " supprimer un " .. kind .. " choisi relâche ses poignées", not T.exists("choisi"))
        dbg.undo(); T.wait(4)
        T.check("RAP-08" .. (i + 4) .. " et l'annulation le rend", T.exists("choisi"))
        dbg.select("choisi"); T.wait(4)
        dbg.clear(); T.wait(6)
    end
end

-- ── Une rotation remise à zéro redresse l'objet ─────────────────────────────
local function straight_again()
    reset()
    create("SceneObjectNode", "boite"); create("LightNode", "lampe")
    dbg.set_param("boite", "mesh_file", "cube_1m.mesh"); T.wait(10)
    local straight = dbg.image_stats()
    dbg.set("boite", "rotation.y", 40); dbg.set("boite", "rotation.x", 25); T.wait(6)
    local turned = dbg.image_stats()
    dbg.set("boite", "rotation.y", 0); dbg.set("boite", "rotation.x", 0); T.wait(6)
    local again = dbg.image_stats()
    T.check("RAP-088 l'objet tourne avec ses entrées", gap(straight, turned) > 1, gap(straight, turned))
    T.check("RAP-089 et revient droit quand elles reviennent à zéro", gap(straight, again) < 0.3, gap(straight, again))
end

-- ── La Timeline et les faders montrent et cachent un objet ──────────────────
local function shown_and_hidden()
    reset(); T.wait(12)
    local empty = dbg.image_stats()
    create("SceneObjectNode", "boite", { mesh_file = "cube_1m.mesh" }); T.wait(8)
    local function seen() return gap(empty, dbg.image_stats()) end
    local there = seen()
    dbg.set("boite", "visible", 0); T.wait(4)
    T.check("RAP-090 l'entrée « visible » cache l'objet", there > 1 and seen() < 0.3, string.format("%.1f puis %.1f", there, seen()))
    dbg.set("boite", "visible", 1); T.wait(4)
    T.check("RAP-091 et le montre de nouveau", seen() > 1, seen())
    dbg.set_param("boite", "visible", "false"); T.wait(4)
    local unticked = seen()
    dbg.set_param("boite", "visible", "true"); T.wait(4)
    T.check("RAP-092 la case de l'Inspecteur aussi", unticked < 0.3 and seen() > 1, string.format("%.1f puis %.1f", unticked, seen()))
    -- La case dit toujours ce que l'on voit ; lien retiré, elle reprend ce qui était coché.
    dbg.set("boite", "visible", 0); T.wait(4)
    T.check("RAP-200 la case suit l'entrée", dbg.get_param("boite", "visible") == false)
    dbg.set("boite", "visible", 1); T.wait(4)
    create("MathNode", "coupe"); T.wait(3)
    dbg.link("coupe", "out", "boite", "visible"); T.wait(4)
    T.check("RAP-201 et le lien", dbg.get_param("boite", "visible") == false and seen() < 0.3, seen())
    dbg.unlink("coupe", "out", "boite", "visible"); T.wait(4)
    T.check("RAP-202 lien retiré, la case et l'objet reviennent", dbg.get_param("boite", "visible") == true and seen() > 1, seen())
    dbg.keyframe("boite", "visible", 0, 0); T.wait(3)
    dbg.seek(0); T.wait(6)
    T.check("RAP-093 une piste de la Timeline le cache", seen() < 0.3, seen())
end

-- ── Commandes Lua : image, effets, réseau, noms ──────────────────────────────
local function scripts()
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); T.wait(6)
    local w, h = bbfx.frameBuffer.getResolution()
    local rw, rh = dbg.render_size()
    T.check("RAP-094 getResolution donne la taille de la scène", w == rw and h == rh, w .. "x" .. h .. " pour " .. rw .. "x" .. rh)
    local path = T.tmp("image.png")
    bbfx.frameBuffer.saveToFile(path); T.wait(6)
    local file = io.open(path, "rb"); local head = file and file:read(24) or ""; if file then file:close() end
    local pw = #head == 24 and string.unpack(">I4", head, 17) or 0
    T.equal("RAP-095 saveToFile enregistre cette image", pw, w)

    local plain = dbg.image_stats()
    T.check("RAP-096 un effet s'allume par script", bbfx.compositor.enable("Invert")); T.wait(4)
    local shown = gap(plain, dbg.image_stats())
    bbfx.compositor.disable("Invert"); T.wait(4)
    T.check("RAP-097 il se voit, puis s'éteint", shown > 20 and gap(plain, dbg.image_stats()) < 1, string.format("%.1f", shown))
    T.check("RAP-098 un effet inconnu est refusé", bbfx.compositor.enable("BBFx/Rien") == false)

    -- L'accord vaut pour les boîtiers déjà nommés quand la question est posée : le premier envoi nomme celui-ci.
    local_lamps(); bbfx.artnet.send("127.0.0.1", 3, 10, 0); dbg.light.allow(true)
    if T.check("RAP-099 l'écoute s'ouvre", bbfx.artnet.listen(), dbg.dmx.problem("artnet")) then
        bbfx.artnet.send("127.0.0.1", 3, 10, 200); T.wait(6); bbfx.artnet.send("127.0.0.1", 3, 11, 100); T.wait(6)
        T.wait_until(function() return bbfx.artnet.getChannels(3)[11] > 0 end, 60)
        local channels = bbfx.artnet.getChannels(3)
        T.near("RAP-099 un canal Art-Net garde sa valeur quand un autre change", channels[10], 200 / 255)
        bbfx.artnet.sendBulk("127.0.0.1", 3, 20, { 1.0, 0.5 }); T.wait(10)
        T.near("RAP-100 l'envoi groupé aussi", bbfx.artnet.getChannels(3)[11], 100 / 255)
        bbfx.artnet.stop()
    end
    dbg.light.allow(false)

    bbfx.osc.listen(9133)
    local heard = {}
    local handles = {}
    for _, address in ipairs({ "/groupe/un", "/groupe/deux", "/groupe/trois" }) do
        handles[#handles + 1] = bbfx.osc.on(address, function(_, v) heard[address] = v end)
    end
    dbg.osc_send_group(9133, { "/groupe/un", "/groupe/deux", "/groupe/trois" }, 0.5)
    T.wait_until(function() return heard["/groupe/trois"] end, 120)
    T.check("RAP-101 un groupe OSC est lu en entier, même imbriqué",
        heard["/groupe/un"] == 0.5 and heard["/groupe/deux"] == 0.5 and heard["/groupe/trois"] == 0.5)
    for _, handle in ipairs(handles) do bbfx.osc.off(handle) end

    T.equal("RAP-102 un identifiant garde les lettres accentuées", bbfx.authoring.slugify("Éclair été à Noël"), "eclair-ete-a-noel")
    local said
    bbfx.websocket.connect("ws://127.0.0.1/", { on_error = function(e) said = e end, onError = function(e) said = e end }); T.wait(3)
    T.check("RAP-103 le refus de WebSocket parle à l'utilisateur", said and said:find("not included", 1, true) and not said:find("vcpkg", 1, true), said)

    local function completed(line, text, atLeast)
        local got, count = dbg.console_complete(line)
        T.check("RAP-104 Tab après « " .. line .. " »", got == text and count >= atLeast, got .. " (" .. count .. ")")
    end
    completed("dbg.screens", "dbg.screens", 1)
    completed("dbg.screensh", "dbg.screenshot", 1)
    completed('dbg.select("ob', 'dbg.select("objet', 1)
    completed('dbg.create("Skyb', 'dbg.create("SkyboxNode', 1)
    completed('dbg.preset("hue_c', 'dbg.preset("hue_cycle', 1)
    completed("bbfx.osc.lis", "bbfx.osc.listen", 1)
    completed("", "", 0)
end

-- ── Timeline, pads, accords ─────────────────────────────────────────────────
local function playing()
    reset()
    dbg.timeline_paused(false); dbg.seek(6); T.wait(6)
    dbg.timeline_stop(); T.wait(10)
    T.check("RAP-105 [] s'arrête au début", dbg.timeline_paused() and dbg.playhead() < 0.01, dbg.playhead())
    dbg.timeline_stop(); T.wait(10)
    T.check("RAP-106 et n'en repart pas", dbg.timeline_paused() and dbg.playhead() < 0.01, dbg.playhead())

    create("MathNode", "calcul"); create("SceneObjectNode", "objet")
    for beat = 0, 8 do dbg.keyframe("calcul", "a", beat, 0.5) end
    T.wait(3)
    dbg.record_arm("calcul", "a", true); dbg.record_start()
    dbg.record_value("calcul", "a", 0.1, 2); dbg.record_value("calcul", "a", 0.9, 4)
    dbg.record_stop(); T.wait(3)
    local beats = table.concat(dbg.keyframe_beats("calcul", "a"), " ")
    T.check("RAP-107 RPL efface ce que la prise parcourt et garde le reste",
        beats:find("0.0 1.0 2.0 ", 1, true) and not beats:find(" 3.0 ", 1, true) and beats:find("4.0 5.0 6.0 7.0 8.0", 1, true), beats)
    dbg.undo(); T.wait(3)
    T.equal("RAP-108 la prise s'annule d'un coup", #dbg.keyframe_beats("calcul", "a"), 9)
    dbg.record_arm("calcul", "a", false); dbg.record_start()
    dbg.record_value("calcul", "a", 0.1, 2.5); dbg.record_value("calcul", "a", 0.9, 4.5)
    dbg.record_stop(); T.wait(3)
    T.check("RAP-109 OVR s'ajoute sans rien effacer", #dbg.keyframe_beats("calcul", "a") >= 9, #dbg.keyframe_beats("calcul", "a"))

    -- Un geste lent, relevé soixante fois par seconde : la piste garde sa forme.
    create("MathNode", "lent"); dbg.keyframe("lent", "a", 0, 0); T.wait(3)
    dbg.record_arm("lent", "a", true); dbg.record_start()
    local function gesture(beat) return 0.5 - 0.5 * math.cos(beat * math.pi / 4) end
    for i = 1, 480 do dbg.record_value("lent", "a", gesture(i / 30), i / 30) end
    dbg.record_stop(); T.wait(3)
    local worst, count = 0, #dbg.keyframe_beats("lent", "a")
    for i = 0, 160 do worst = math.max(worst, math.abs(dbg.lane_value("lent", "a", i / 10) - gesture(i / 10))) end
    T.check("RAP-131 un geste lent garde sa forme, en peu de points", worst < 0.02 and count < 60, string.format("écart %.3f, %d points", worst, count))

    dbg.performance_mode(true); T.wait(4)
    dbg.timeline_paused(true)
    dbg.set("calcul", "b", 0.2); T.wait(3)
    dbg.trigger_set_action(0, 2, "set_param:calcul.b=0.8")
    dbg.trigger_fire(0, 2); T.wait(3)
    local pushed = dbg.get("calcul", "b")
    dbg.trigger_fire(0, 2); T.wait(3)
    T.check("RAP-110 un pad « Set Param » rend la valeur au deuxième appui", math.abs(pushed - 0.8) < 1e-3 and math.abs(dbg.get("calcul", "b") - 0.2) < 1e-3,
        pushed .. " puis " .. dbg.get("calcul", "b"))
    dbg.trigger_set_action(0, 2, ""); dbg.performance_mode(false); T.wait(4)

    T.check("RAP-111 Capture Scene connaît les accords de la timeline", #dbg.surface_chords() > 0, #dbg.surface_chords())
end

-- ── Les liaisons de manette livrées ─────────────────────────────────────────
local function shipped_mappings()
    reset(); dbg.learn_clear()
    local before = dbg.gamepad_count()
    if before > 0 then return end         -- les liaisons suivent la première manette, celle du PC
    create("MathNode", "calcul")
    dbg.gamepad_plug(true); T.wait(6)
    for i, case in ipairs({ { "ps5_vj_default", "leftTrigger", 1, 1 }, { "xbox_dj_setup", "leftStickX", 1, 1 }, { "switchpro_performance", "leftStickX", 1, 1 } }) do
        local name, control, fader, push = table.unpack(case)
        dbg.gamepad_profile("resources/mappings/" .. name .. ".bbfx-gamepad-mapping")
        dbg.fader_assign(fader - 1, "calcul", "a"); T.wait(3)
        dbg.gamepad_move(control, push); T.wait(5)
        local high = dbg.get("calcul", "a")
        dbg.gamepad_move(control, -1); T.wait(5)         -- butée basse, ou gâchette relâchée
        T.check("RAP-112 " .. name .. " : " .. control .. " conduit un fader", high > 0.95 and dbg.get("calcul", "a") < 0.05,
            string.format("%.2f puis %.2f", high, dbg.get("calcul", "a")))
        if control:find("Stick") then dbg.gamepad_move(control, 0); T.wait(4) end
        dbg.trigger_set_action(0, 0, "disable:calcul")
        dbg.gamepad_move("buttonA", 1); T.wait(5); dbg.gamepad_move("buttonA", 0); T.wait(5)
        T.check("RAP-113 " .. name .. " : A allume le premier pad", dbg.trigger_active(0, 0) and not dbg.is_enabled("calcul"))
        dbg.gamepad_move("buttonA", 1); T.wait(5); dbg.gamepad_move("buttonA", 0); T.wait(5)
        T.check("RAP-114 " .. name .. " : A l'éteint", not dbg.trigger_active(0, 0) and dbg.is_enabled("calcul"))
        dbg.learn_clear()
    end
    dbg.trigger_set_action(0, 0, ""); dbg.gamepad_plug(false); T.wait(6)
end

-- ── Un nom introuvable se dit ───────────────────────────────────────────────
local function missing_names()
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" })
    dbg.set_param("objet", "material", "PasEncoreLa"); T.wait(6)
    T.check("RAP-115 une matière introuvable est signalée", dbg.node_error("objet"):find("PasEncoreLa", 1, true), dbg.node_error("objet"))
    dbg.material_create("PasEncoreLa"); T.wait(10)
    T.equal("RAP-116 elle est posée dès qu'elle existe", dbg.object_material("objet"), "PasEncoreLa")
    T.equal("RAP-117 et le message s'en va", dbg.node_error("objet"), "")
    dbg.set_param("objet", "mesh_file", "rien_du_tout.mesh"); T.wait(6)
    T.check("RAP-118 un maillage introuvable aussi", dbg.node_error("objet"):find("rien_du_tout", 1, true), dbg.node_error("objet"))
    dbg.set_param("objet", "mesh_file", "cube_1m.mesh"); T.wait(6)
    T.equal("RAP-119 un bon maillage efface le message", dbg.node_error("objet"), "")
end

-- ── Un preset fait ce que dit sa description ────────────────────────────────
local function presets_keep_their_word()
    --- Plus grand écart entre la première image et les suivantes ; regarde jusqu'à dépasser `least`, dix secondes au plus.
    local function moves(least)
        local first, most = dbg.image_stats(), 0
        for _ = 1, 120 do
            T.wait(5)
            most = math.max(most, sharpest(first, dbg.image_stats()))
            if most > least then break end
        end
        return most
    end
    local function dressed()
        reset()
        create("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }); create("LightNode", "lampe")
        dbg.set("lampe", "position.y", 60); dbg.set("lampe", "position.z", 100)
        create("TextureNode", "texture", { texture = "BeachStones.jpg" }); dbg.link("objet", "entity", "texture", "entity"); T.wait(10)
    end
    for _, name in ipairs({ "hue_cycle", "color_shift", "material_cycle" }) do
        dressed()
        dbg.preset(name, "objet"); T.wait(12)
        local most = moves(40)
        T.check("RAP-120 " .. name .. " fait tourner les couleurs de l'objet visé", most > 40, most)
    end
    for _, name in ipairs({ "desaturate", "monochrome_fade" }) do
        dressed()
        dbg.set("lampe", "diffuse.g", 0.3); dbg.set("lampe", "diffuse.b", 0.1); T.wait(6)
        dbg.preset(name); T.wait(12)
        local least = 255
        for _ = 1, name == "desaturate" and 1 or 70 do
            local thumb, most = dbg.image_stats().thumb, 0
            for i = 1, #thumb, 3 do most = math.max(most, math.max(thumb[i], thumb[i + 1], thumb[i + 2]) - math.min(thumb[i], thumb[i + 1], thumb[i + 2])) end
            least = math.min(least, most); T.wait(5)
        end
        T.check("RAP-121 " .. name .. " va jusqu'au noir et blanc", least < 6, least)
    end
    dressed()
    dbg.set("lampe", "power", 0.1); T.wait(6)
    dbg.preset("flash_strobe"); T.wait(12)
    local most = moves(40)
    T.check("RAP-122 flash_strobe clignote", most > 40, most)

    for name, least in pairs({ spark_burst = 60, texture_vjing = 30, cube_transform = 40, tunnel_party = 40, elastic_bounce = 20,
                               explode_mesh = 40, inflate_breath = 60, wave_gpu_morph = 40, perlin_gpu_deform = 40, audio_pulse_deform = 40,
                               waveform_ring = 40, landscape_deform = 40, starwars_tribute = 40 }) do
        reset()
        dbg.preset(name); T.wait(20)
        most = moves(least)
        T.check("RAP-123 " .. name .. " bouge à l'écran", most > least, most)
    end
    -- Celles qui suivent le micro : silence, puis son.
    for name, output in pairs({ waveform_display = "level", spectrogram_displacement = "level", frequency_landscape = "low" }) do
        reset()
        dbg.preset(name); T.wait(10)
        local node = name .. "_" .. output
        dbg.audio_feed(0, 90); T.wait(6)
        local quiet = dbg.get(node, "out")
        dbg.audio_feed(0.6, 90); T.wait(3)
        local loud = dbg.get(node, "out")
        T.check("RAP-124 " .. name .. " suit le micro", loud > quiet + 0.1, string.format("%.2f puis %.2f", quiet, loud))
    end

    -- Un preset de couleur sans objet le dit, et n'habille personne au hasard.
    reset()
    dbg.toast_clear(); dbg.preset("hue_cycle"); T.wait(8)
    T.check("RAP-125 sans objet, un message le dit", dbg.toast_showing("needs an object"))

    -- La teinte suit la matière que l'objet montre, même posée après elle.
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }); create("LightNode", "lampe"); dbg.set("lampe", "position.z", 100)
    create("ColorShiftNode", "teinte"); dbg.set("teinte", "hue_shift", 120); dbg.set("teinte", "saturation", 1)
    dbg.link("objet", "entity", "teinte", "entity"); T.wait(6)
    create("TextureNode", "texture", { texture = "BeachStones.jpg" }); dbg.link("objet", "entity", "texture", "entity"); T.wait(10)
    local thumb, red, green = dbg.image_stats().thumb, 0, 0
    for i = 1, #thumb, 3 do red = math.max(red, thumb[i] - 40); green = math.max(green, thumb[i + 1] - 40) end
    T.check("RAP-126 la teinte suit une matière posée après elle", green > 3 * math.max(red, 1), red .. " rouge, " .. green .. " vert")
end

-- ── Les modèles de projet règlent ce qu'ils créent ──────────────────────────
local function templates_are_set()
    for name, wanted in pairs({ dubstep = { "vhs", "VHS" }, dnb = { "chromatic", "ChromaticAberration" }, house = { "bloom", "Bloom" }, full_performance = { "bloom", "Bloom" } }) do
        reset(); dbg.open_template(name); T.wait(12)
        T.equal("RAP-127 " .. name .. " : l'effet attendu", dbg.get_param(wanted[1], "compositor"), wanted[2])
    end
    reset(); dbg.open_template("particle_show"); T.wait(12)
    local kinds, different = {}, 0
    for _, node in ipairs({ "fire", "sparks", "snow", "stars" }) do
        local kind = dbg.get_param(node, "template")
        if not kinds[kind] then kinds[kind] = true; different = different + 1 end
    end
    T.equal("RAP-128 particle_show : quatre particules différentes", different, 4)
    reset(); dbg.open_template("techno"); T.wait(12)
    T.check("RAP-129 techno : trois objets écartés", dbg.get("mesh2", "position.x") < -50 and dbg.get("mesh3", "position.x") > 50)
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); T.wait(6)
    local plain = dbg.image_stats()
    create("PostProcessNode", "grille", { compositor = "GridWarp" }); T.wait(6)
    T.check("RAP-130 GridWarp se voit dès qu'on le pose", sharpest(plain, dbg.image_stats()) > 40, sharpest(plain, dbg.image_stats()))
end

-- ── Caméras, horloge et cibles (constats 69 à 79) ───────────────────────────
--- Vrai si l'objet se voit en entier : le tour de l'image est vide, à une case près (la pointe d'un sabre).
--- Un objet qui effleure une case lui donne une vingtaine ; un objet coupé, plus de cent.
local function whole()
    local thumb = dbg.image_stats().thumb
    local function lit(x, y)
        local i = (y * 16 + x) * 3
        return math.abs(thumb[i + 1] - thumb[1]) + math.abs(thumb[i + 2] - thumb[2]) + math.abs(thumb[i + 3] - thumb[3]) > 40
    end
    local border = 0
    for x = 0, 15 do for _, y in ipairs({ 0, 8 }) do if lit(x, y) then border = border + 1 end end end
    for y = 1, 7 do for _, x in ipairs({ 0, 15 }) do if lit(x, y) then border = border + 1 end end end
    return filled() > 0.02 and border <= 1, string.format("%.0f %% de l'image, bord touché %d fois", filled() * 100, border)
end

local function cameras_frame_what_they_show()
    for _, mesh in ipairs({ "ogrehead.mesh", "ninja.mesh", "cube_1m.mesh" }) do
        for _, mode in ipairs({ "orbit", "track", "crane", "dolly_zoom", "shake" }) do
            reset(); dbg.performance_mode(true)
            create("SceneObjectNode", "objet", { mesh_file = mesh }); create("LightNode", "lampe"); dbg.set("lampe", "position.z", 100)
            dbg.editor_camera(false)
            create("CameraNode", "oeil", { mode = mode }); T.wait(80)
            local ok, seen = whole()
            T.check("RAP-132 " .. mode .. " cadre " .. mesh, ok, seen)
            dbg.editor_camera(true)
        end
    end
    for _, name in ipairs({ "auto_track", "dolly_zoom", "orbit_slow", "shake_beat" }) do
        reset(); dbg.performance_mode(true)
        create("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe"); dbg.set("lampe", "position.z", 100)
        dbg.editor_camera(false); dbg.preset(name); T.wait(80)
        local ok, seen = whole()
        T.check("RAP-133 le preset " .. name .. " cadre son objet", ok, seen)
        dbg.editor_camera(true)
    end

    -- « Vertigo » : la distance varie de trois fois, l'objet garde sa taille.
    reset(); dbg.performance_mode(true)
    create("SceneObjectNode", "boule", { mesh_file = "sphere.mesh" }); create("LightNode", "lampe"); dbg.set("lampe", "position.z", 100)
    dbg.editor_camera(false)
    create("CameraNode", "oeil", { mode = "dolly_zoom", dolly_speed = "4" }); T.wait(10)
    local low, high, near, away = 1, 0, 1e9, 0
    local over = dbg.steady() + 2                                   -- plus qu'un aller, à toute cadence d'image
    while dbg.steady() < over do
        T.wait(1)
        local size, distance = filled(), dbg.camera_node("oeil").distance
        low, high, near, away = math.min(low, size), math.max(high, size), math.min(near, distance), math.max(away, distance)
    end
    T.check("RAP-134 la caméra avance et recule", away > near * 2.5, string.format("%.0f à %.0f", near, away))
    T.check("RAP-135 et l'objet garde sa taille", low > 0 and high < low * 1.8, string.format("%.1f %% à %.1f %%", low * 100, high * 100))

    -- Une caméra qui change de mode garde l'horizon droit.
    for axis = 0, 2 do
        dbg.set_param("oeil", "mode", "orbit"); T.wait(90)
        dbg.set_param("oeil", "fly_axis", tostring(axis)); dbg.set_param("oeil", "mode", "fly_through"); T.wait(90)
        T.near("RAP-136 en vol sur l'axe " .. axis .. ", l'horizon est droit", dbg.camera_node("oeil").tilt, 0, 0.5)
    end
    dbg.set_param("oeil", "mode", "orbit"); dbg.set("oeil", "orbit_speed", 5); T.wait(300)
    T.near("RAP-137 après plusieurs tours aussi", dbg.camera_node("oeil").tilt, 0, 0.5)
    dbg.editor_camera(true); dbg.performance_mode(false); T.wait(4)

    -- Un ancien projet garde la distance qu'il avait.
    dbg.save(T.tmp("camera.bbfx-project"))
    local file = assert(io.open(T.tmp("camera.bbfx-project"), "rb")); local text = file:read("a"); file:close()
    text = text:gsub('"version"%s*:%s*"%d+%.%d+%.%d+"', '"version": "3.5.3"'):gsub(',%s*"track_distance"%s*:%s*[%d.]+', ""):gsub(',%s*"crane_radius"%s*:%s*[%d.]+', "")
        :gsub(',%s*"look_at"%s*:%s*"object"', "")
    file = assert(io.open(T.tmp("camera_353.bbfx-project"), "wb")); file:write(text); file:close()
    dbg.load(T.tmp("camera_353.bbfx-project")); T.wait(12)
    T.equal("RAP-138 ancien projet : distance de la caméra suiveuse", dbg.get("oeil", "track_distance"), 20)
    T.equal("RAP-139 et de la grue", dbg.get("oeil", "crane_radius"), 25)
    T.equal("RAP-143 et le centre du décor pour visée", dbg.get_param("oeil", "look_at"), "scene")
end

local function the_clock_stays()
    reset()
    dbg.delete("time"); dbg.ui_delete("time"); T.wait(6)
    local before = dbg.get("time", "total"); T.wait(10)
    T.check("RAP-140 l'horloge ne se supprime pas", dbg.get("time", "total") > before)
end

local function a_script_gets_the_same_clock()
    T.check("RAP-144 bbfx.RootTimeNode() rend l'horloge du projet", bbfx.RootTimeNode() == bbfx.RootTimeNode.instance())
    T.wait(4)
    T.check("RAP-145 et elle tourne toujours", dbg.get("time", "dt") > 0)
end

local function a_scripted_node_stays()
    reset()
    do bbfx.Animator.instance():addNode(bbfx.AccumulatorNode("cumul")) end
    for _ = 1, 5 do collectgarbage() T.wait(4) end
    T.check("RAP-146 un nœud créé par script reste dans le graphe", T.exists("cumul"))
    reset()
    T.check("RAP-147 et part avec le projet", not T.exists("cumul"))
end

local function targets_are_shown()
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" })
    for _, kind in ipairs({ "ParticleNode", "PerlinFxNode", "WaveVertexShader", "ShaderFxNode" }) do
        if kind == "ShaderFxNode" then dbg.create_with_shader("effet", "audio_pulse.vert", "waveform.frag"); T.wait(4) else create(kind, "effet") end
        dbg.link("objet", "entity", "effet", "entity"); T.wait(6)
        T.equal("RAP-141 " .. kind .. " montre l'objet relié", dbg.get_param("effet", "target_entity"), "objet")
        dbg.unlink("objet", "entity", "effet", "entity"); T.wait(6)
        T.equal("RAP-142 " .. kind .. " : plus de lien, plus de cible", dbg.get_param("effet", "target_entity"), "")
        dbg.delete("effet"); T.wait(6)
    end
end

local function all(...)
    local steps = { ... }
    return function() for _, step in ipairs(steps) do step() end T.clear() end
end

return T.parts({
    { "horloge", all(cameras_frame_what_they_show, the_clock_stays, a_script_gets_the_same_clock, a_scripted_node_stays, targets_are_shown) },
    { "vue", all(view, signals, materials) },
    { "contenu", all(contents, switched_off, selected_goes, straight_again, shown_and_hidden) },
    { "jeu", all(scripts, playing, shipped_mappings, missing_names, presets_keep_their_word, templates_are_set) },
})
