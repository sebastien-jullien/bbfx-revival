-- vignettes.lua — une image de la vue 3D pour chaque preset, modèle ou démo livré.
-- Variables : BBFX_DOC_SHOTS = dossier des images ; BBFX_DOC_KIND = presets | templates | demos | objets | particules | matieres | ciels (ces deux derniers avec BBFX_DOC_NAMES) ;
-- BBFX_DOC_SLICE = "i/n" pour ne faire que la tranche i sur n ; BBFX_DOC_FRAMES = images d'attente.
-- BBFX_DOC_NAMES = noms à refaire, séparés par des virgules.
-- Les caméras, les couleurs et les effets d'image ne montrent rien seuls : ils sont posés sur une tête d'ogre éclairée.
-- Le nom rendu blanc ou vide est signalé par « VIDE » dans la sortie.
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local dir = os.getenv("BBFX_DOC_SHOTS") or "."
local kind = os.getenv("BBFX_DOC_KIND") or "presets"
local slice, slices = (os.getenv("BBFX_DOC_SLICE") or "1/1"):match("(%d+)/(%d+)")
local frames = tonumber(os.getenv("BBFX_DOC_FRAMES") or 150)

local only = os.getenv("BBFX_DOC_NAMES")
local function set(list) local s = {} for n in list:gmatch("%S+") do s[n] = true end return s end
-- Presets montrés sur un objet, particules photographiées avant qu'elles ne remplissent la vue, et presets qui écoutent le son.
local ON_OBJECT = set("auto_track bloom_dream bw_high_contrast color_grade_cinematic color_lut_cinematic color_shift depth_of_field desaturate dolly_zoom " ..
    "feedback_tunnel flash_strobe fly_through halftone_comic hue_cycle material_cycle mirror_kaleidoscope monochrome_fade oil_painting old_film " ..
    "orbit_slow radial_zoom shake_beat sketch_mode split_tone_warm")
local EARLY = set("aureola bubbles confetti electric_arc fire fireflies galaxy jet_exhaust laser_beam magic_dust matrix_rain neon_trail particle_tunnel " ..
    "rain_drops smoke_rise snowfall spark_burst star_field particle_symphony starwars_tribute tunnel_party particle_show")
local LATE = { video_mix = 600, video_scrub_loop = 330 }          -- leur vidéo commence dans le noir
-- Exemples qui ont une caméra : montrés par elle, à cette image d'une partie rejouée depuis le début, toujours la même.
local REPLAY = { demo_anim_joystick = 40, demo_mesh_morph = 40, demo_particle_garden = 120, demo_shader_lab = 40, demo_vj_full = 120 }
local CAMERA = set("auto_track dolly_zoom fly_through orbit_slow shake_beat starwars_tribute")
-- Caméras qui passent tout près du centre : l'objet est réduit, ou placé sur leur route.
local ON_PATH = { auto_track = { 0.25, 0, 0 }, dolly_zoom = { 0.25, 0, 0 }, fly_through = { 0.4, 80, 180 } }
local SOUND = set("waveform_display spectrogram_displacement frequency_landscape demo_audio_reactive audio_reactive")
-- Le temps d'attente, en jouant un son si le preset l'écoute, puis l'instant qui suit un battement : c'est là que les effets au tempo se voient.
local function settle(n)
    for i = 1, EARLY[n] and 35 or LATE[n] or frames do
        if SOUND[n] then dbg.audio_feed(0.7, i % 24 < 12 and 90 or 900) end
        T.wait(1)
    end
    local beat = kind == "presets" and n .. "_beat"
    T.wait_until(function()
        if SOUND[n] then dbg.audio_feed(0.7, 90) end
        if beat and T.exists(beat) then return dbg.get(beat, "envelope") > 0.75 end
        local f = dbg.playhead() % 1 return f > 0.04 and f < 0.2
    end, 240)
end

-- Objets trop grands ou posés sur leur base : part de leur taille, décalage vertical, puis demi-tour s'ils tournent le dos.
local FRAMING = { cube = { 0.75, 0 }, knot = { 1, 0 }, ninja = { 0.8, -60, 180 }, robot = { 0.8, -38 }, athene = { 0.75, 0 },
                  column = { 0.45, -45 }, cone = { 0.65, -18 }, cylinder = { 0.7, 0 }, lissajous = { 0.75, 0 } }

-- Particules : hauteur de départ, durée d'attente en secondes, puis avancée vers la caméra, pour voir leur forme entière.
local PARTICLES = {
    { "BBFx/Bubbles", -40, 5 }, { "BBFx/Confetti", 0, 2.5 }, { "BBFx/ElectricArc", -60, 1.5 }, { "BBFx/Fire", -50, 2.5 }, { "BBFx/Galaxy", 0, 5 },
    { "BBFx/LaserBeam", -25, 1.5, 130 }, { "BBFx/MagicDust", 0, 5 }, { "BBFx/MatrixRain", 90, 3 }, { "BBFx/NeonTrail", -35, 2, 90 }, { "BBFx/ParticleTunnel", -15, 3, 100 },
    { "BBFx/Snowfall", 70, 13 }, { "BBFx/SparkBurst", 0, 1.5 }, { "BBFx/StarField", 0, 8 }, { "Examples/Aureola", -60, 5 }, { "Examples/Aureola_tweak", -60, 6 },
    { "Examples/GreenyNimbus", -50, 3 }, { "Examples/JetEngine1", 70, 1.5 }, { "Examples/JetEngine2", 70, 1.5 }, { "Examples/PurpleFountain", -70, 3 },
    { "Examples/Rain", 0, 3 }, { "Examples/Smoke", -70, 3 }, { "Examples/Snow", 0, 22 }, { "Examples/Swarm", 0, 10 }, { "Examples/Water/Rain", 0, 7, -500 },
}
local PARTICLE = {}
for _, p in ipairs(PARTICLES) do PARTICLE[p[1]] = p end

local function names()
    if only then
        local list = {}
        for n in only:gmatch("[^,]+") do table.insert(list, n) end
        return list
    end
    if kind == "templates" then return dbg.list_files("lua/templates", ".lua") end
    if kind == "objets" then
        local list = dbg.list_files("resources/models", ".mesh")
        for _, n in ipairs({ "bbfx_plane", "cone", "cube_1m", "cylinder", "diamond", "helix", "lissajous", "mobius", "plane_1m", "star3d", "terrain_1m", "torus", "torusknot" }) do
            table.insert(list, n)
        end
        return list
    end
    if kind == "particules" then
        local list = {}
        for _, p in ipairs(PARTICLES) do table.insert(list, p[1]) end
        return list
    end
    if kind == "demos" then return dbg.list_files("lua/demos/projects", "_builder.lua") end
    return dbg.presets()
end

T.run({ { "vignettes " .. kind, function()
    dbg.window_size(1000, 640) T.wait(6)
    dbg.performance_mode(true) T.wait(10)
    local done = 0
    for i, n in ipairs(names()) do
        if i % tonumber(slices) == tonumber(slice) % tonumber(slices) then
            if kind == "templates" then dbg.open_template(n)
            elseif kind == "demos" then
                dbg.open_demo(n) T.wait(10)
            elseif kind == "particules" then
                dbg.new() T.wait(3)
                dbg.create_with_param("ParticleNode", "particules", "template", n) T.wait(3)
                dbg.set("particules", "position.y", PARTICLE[n][2]) dbg.set("particules", "position.z", PARTICLE[n][4] or 0)
                local start = os.clock()
                T.wait_until(function() return os.clock() - start > PARTICLE[n][3] end, 2000)
            elseif kind == "matieres" then
                dbg.new() T.wait(2)
                dbg.create("SceneObjectNode", "objet") dbg.create("LightNode", "lampe") dbg.create("LightNode", "lampe2") T.wait(4)
                dbg.set_param("objet", "mesh_file", "knot.mesh") dbg.set_param("objet", "material", n) T.wait(3)
                dbg.set("objet", "rotation.y", 30)
                dbg.set("lampe", "position.x", 60) dbg.set("lampe", "position.y", 80) dbg.set("lampe", "position.z", 120)
                dbg.set("lampe2", "position.x", -80) dbg.set("lampe2", "position.z", 60) T.wait(20)
            elseif kind == "ciels" then
                dbg.new() T.wait(2)
                dbg.create("SkyboxNode", "ciel") T.wait(4)
                dbg.set_param("ciel", "sky_type", "skybox") dbg.set_param("ciel", "material", n) T.wait(30)
            elseif kind == "objets" then
                dbg.new() T.wait(3)
                dbg.create("SceneObjectNode", "objet") dbg.create("LightNode", "lampe") dbg.create("LightNode", "lampe2") T.wait(5)
                dbg.set_param("objet", "mesh_file", n .. ".mesh") dbg.set_param("objet", "material", "") T.wait(3)
                if FRAMING[n] then
                    for _, a in ipairs({ "x", "y", "z" }) do dbg.set("objet", "scale." .. a, dbg.get("objet", "scale." .. a) * FRAMING[n][1]) end
                    dbg.set("objet", "position.y", FRAMING[n][2])
                end
                dbg.set("objet", "rotation.y", 30 + (FRAMING[n] and FRAMING[n][3] or 0)) dbg.set("objet", "rotation.x", 12)
                dbg.set("lampe", "position.x", 60) dbg.set("lampe", "position.y", 80) dbg.set("lampe", "position.z", 120)
                dbg.set("lampe2", "position.x", -80) dbg.set("lampe2", "position.z", 60)
            else
                dbg.new() T.wait(3)
                if ON_OBJECT[n] then
                    dbg.create("SceneObjectNode", "objet") dbg.create("LightNode", "lampe") dbg.create("LightNode", "lampe2")
                    T.wait(5)
                    dbg.set_param("objet", "mesh_file", "ogrehead.mesh") dbg.set_param("objet", "material", "")
                    dbg.set("lampe", "position.x", 60) dbg.set("lampe", "position.y", 80) dbg.set("lampe", "position.z", 120)
                    dbg.set("lampe2", "position.x", -80) dbg.set("lampe2", "position.z", 60)
                    if ON_PATH[n] then
                        for _, a in ipairs({ "x", "y", "z" }) do dbg.set("objet", "scale." .. a, ON_PATH[n][1]) end
                        dbg.set("objet", "position.z", ON_PATH[n][2]) dbg.set("objet", "rotation.y", ON_PATH[n][3])
                        if ON_PATH[n][2] > 0 then dbg.set("lampe", "position.z", -40) dbg.set("lampe2", "position.z", 0) end
                    end
                    T.wait(4) dbg.preset(n, "objet")
                else dbg.preset(n) end
                if n == "wave_morph" then      -- ce preset n'a pas de lampe, la fiche conseille d'en ajouter une
                    dbg.create("LightNode", "lampe") dbg.create("LightNode", "lampe2") T.wait(6)
                    dbg.set("lampe", "position.x", 60) dbg.set("lampe", "position.y", 80) dbg.set("lampe", "position.z", 120)
                    dbg.set("lampe2", "position.x", -80) dbg.set("lampe2", "position.z", 60)
                end
                if n == "barrel_roll" then T.wait(6) for _, l in ipairs(T.nodes()) do      -- la lampe sort du tonneau, comme la fiche le conseille
                    if dbg.node_type(l) == "LightNode" then dbg.set(l, "position.y", 60) dbg.set(l, "position.z", 120) end
                end end
            end
            if kind == "presets" then dbg.editor_camera(not CAMERA[n]) end   -- une caméra de preset se voit quand celle de l'éditeur est coupée
            if REPLAY[n] then dbg.editor_camera(false) dbg.replay(0) T.wait(REPLAY[n])
            elseif kind ~= "particules" and kind ~= "matieres" and kind ~= "ciels" then settle(n) end
            dbg.screenshot(dir .. "/" .. n:gsub("/", "_") .. ".png") T.wait(2)
            local im = dbg.image_stats()
            print("VIGNETTE", n, im and string.format("%.1f %.0f", im.busy * 100, im.mean) or "?",
                  (im and im.busy < 0.003) and "VIDE" or "")
            if REPLAY[n] then dbg.replay() dbg.editor_camera(true) end
            done = done + 1
        end
    end
    dbg.editor_camera(true)
    T.check("au moins une image", done > 0)
end } })
