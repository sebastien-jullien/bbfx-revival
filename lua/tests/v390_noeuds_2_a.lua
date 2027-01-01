-- v390_noeuds_2_a.lua — défauts d'avant la 3.9 corrigés dans les nœuds : particules, matières animées, plans, silhouette,
-- MIDI reçu, export sourd à la salle (FIX-3100 à FIX-3149).

local T = require "tests.harness"

local NOTE_ON, NOTE_OFF, CC = 0x90, 0x80, 0xB0

local function reset() dbg.replay(); dbg.performance_mode(false); dbg.new(); T.wait(6); dbg.set("time", "bpm", 120) end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
    T.wait(2)
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
local function mean(picture)
    local sum = 0
    for i = 1, #picture.thumb do sum = sum + picture.thumb[i] end
    return sum / #picture.thumb
end
local function look() T.wait(6); return dbg.image_stats() end
--- L'image finit par s'éloigner de celle-ci, ou par y revenir.
local function leaves(from, least) return T.wait_until(function() return gap(from, dbg.image_stats()) > (least or 1) end, 400), gap(from, dbg.image_stats()) end
local function returns(to, most) return T.wait_until(function() return gap(to, dbg.image_stats()) < (most or 0.6) end, 200), gap(to, dbg.image_stats()) end

-- ── Particules ────────────────────────────────────────────────────────────

local function carried()
    reset(); T.ready(12)
    local empty = dbg.image_stats()
    add("SceneObjectNode", "boite", { mesh_file = "cube_1m.mesh" }); T.ready(8)
    local box = dbg.image_stats()
    add("ParticleNode", "fumee"); dbg.link("boite", "entity", "fumee", "entity")
    T.check("FIX-3100 reliées à un objet, les particules se voient", leaves(box))
    dbg.set("fumee", "enabled", 0)
    T.check("FIX-3101 éteintes, elles quittent l'image", returns(box))
    dbg.set("fumee", "enabled", 1)
    T.check("FIX-3102 rallumées, elles reviennent", leaves(box))
    dbg.delete("boite"); T.wait(60)
    T.check("FIX-3103 l'objet supprimé, elles restent à l'image", leaves(empty))

    add("SceneObjectNode", "seconde", { mesh_file = "cube_1m.mesh" }); dbg.link("seconde", "entity", "fumee", "entity"); T.wait(4)
    dbg.set("seconde", "visible", 0)
    T.check("FIX-3104 un objet caché cache ses particules", returns(empty))
    dbg.unlink("seconde", "entity", "fumee", "entity")
    T.check("FIX-3105 le lien retiré, elles reparaissent", leaves(empty))
end

local function deformed()
    reset(); T.ready(8)
    add("SceneObjectNode", "boite", { mesh_file = "cube_1m.mesh" })
    add("PerlinFxNode", "houle", { displacement = 0 }); dbg.link("boite", "entity", "houle", "entity"); T.ready(8)
    local box = dbg.image_stats()
    add("ParticleNode", "fumee"); dbg.link("boite", "entity", "fumee", "entity")
    T.check("FIX-3106 un objet déformé garde ses particules", leaves(box))
end

--- L'œil fermé vit dans le projet : on l'y écrit, puis on rouvre.
local function closed_eye()
    reset(); T.ready(12)
    local empty = dbg.image_stats()
    add("ParticleNode", "fumee")
    local path = T.tmp("oeil_ferme.bbfx-project")
    dbg.save(path); T.wait(3)
    local at
    for i = 0, 40 do
        local ok, id = pcall(dbg.json_get, path, "/graph/nodes/" .. i .. "/id")
        if ok and tostring(id):find("fumee", 1, true) then at = i break end
    end
    T.check("FIX-3107 le nœud est dans le projet", at)
    dbg.json_set(path, "/graph/nodes/" .. at .. "/visible", "false")
    dbg.load(path); T.wait_until(function() return T.exists("fumee") end, 300); T.ready(40)
    T.check("FIX-3108 l'œil fermé : rien à l'image", returns(empty))
    dbg.set_param("fumee", "template", "Examples/PurpleFountain"); T.wait(40)
    T.check("FIX-3109 un autre modèle reste caché", returns(empty))
    dbg.replay(1); T.wait(40)
    local replayed = dbg.image_stats()
    dbg.replay()
    T.check("FIX-3110 un départ remis à neuf, celui d'un export, aussi", gap(empty, replayed) < 0.6, gap(empty, replayed))
end

-- ── Matières animées ──────────────────────────────────────────────────────

local function matter(name, lines)
    dbg.material_script("material " .. name .. "\n{\ntechnique\n{\npass\n{\n" .. lines .. "\ntexture_unit\n{\ntexture RustySteel.jpg\n}\n}\n}\n}\n")
end
--- Une boule dans cette matière, puis son image.
local function ball(material)
    reset(); dbg.hdr(true)
    add("SceneObjectNode", "boule", { material = material }); T.ready(8)
    return look()
end

local function animated()
    matter("Essai/Lueur", "ambient 0.4 0.4 0.4\ndiffuse 0.8 0.8 0.8\nscene_blend add\ndepth_write off")
    matter("Essai/Voile", "ambient 1 1 1\ndiffuse 1 1 1 0.5\nscene_blend alpha_blend\ndepth_write off")
    matter("Essai/Pleine", "ambient 1 1 1\ndiffuse 1 1 1")
    matter("Essai/Noire", "ambient 0 0 0\ndiffuse 0 0 0")

    local glow = ball("Essai/Lueur")
    dbg.set("boule", "visible", 0); local empty = look(); dbg.set("boule", "visible", 1); T.wait(4)
    add("MaterialAnimNode", "anim", { target_material = "Essai/Lueur" })
    T.check("FIX-3111 une matière qui s'ajoute garde son allure à pleine opacité", returns(glow, 0.3))
    dbg.set("anim", "alpha", 0.5); local half = look()
    T.check("FIX-3112 à moitié, elle ajoute moins, sans cacher le fond", mean(half) < mean(glow) and mean(half) > mean(empty), string.format("%.2f < %.2f < %.2f", mean(empty), mean(half), mean(glow)))
    dbg.delete("anim")
    T.check("FIX-3113 le nœud retiré, elle revient", returns(glow, 0.3))

    local full = ball("Essai/Pleine")
    add("MaterialAnimNode", "un", { target_material = "Essai/Pleine", alpha = 0.3 })
    add("MaterialAnimNode", "deux", { target_material = "Essai/Pleine" }); local first = look()
    dbg.set("un", "alpha", 1); dbg.set("deux", "alpha", 0.3); local second = look()
    T.check("FIX-3114 deux nœuds sur une matière : la plus basse opacité l'emporte, dans les deux sens", gap(full, first) > 0.5 and gap(first, second) < 0.3, gap(full, first) .. " ; " .. gap(first, second))
    for _, order in ipairs({ { "un", "deux" }, { "deux", "un" } }) do
        for _, name in ipairs(order) do dbg.set(name, "enabled", 1) end
        T.wait(4)
        for _, name in ipairs(order) do dbg.set(name, "enabled", 0); T.wait(3) end
        T.check("FIX-3115 éteints, « " .. order[1] .. " » d'abord : l'allure d'origine revient", returns(full, 0.3))
    end

    local veil = ball("Essai/Voile")
    add("MaterialAnimNode", "anim", { target_material = "Essai/Voile" })
    T.check("FIX-3116 une matière translucide le reste à pleine opacité", returns(veil, 0.3))

    local black = ball("Essai/Noire")
    ball("Essai/Pleine")
    add("MaterialAnimNode", "anim", { target_material = "Essai/Pleine", tex_scale_u = 0 }); local flat = look()
    T.check("FIX-3117 une échelle à 0 n'efface pas l'image", gap(black, flat) > 0.5 and gap(empty, flat) > 0.5, gap(black, flat) .. " ; " .. gap(empty, flat))
end

-- ── MIDI reçu ─────────────────────────────────────────────────────────────

local function plug()
    dbg.midi_ports({ "Pad" }, {})
    T.wait_until(function() return #dbg.midi_devices() == 1 end, 600); T.wait(2)
end
local function midi(status, d1, d2) return dbg.midi_in(0, 0.001, status, d1, d2) end

local function struck()
    reset(); plug()
    add("MidiInputNode", "un", { cc1_number = 11 })
    midi(NOTE_ON, 40, 100); midi(NOTE_OFF, 40, 0)
    local gate, trigger = 0, 0
    for _ = 1, 8 do T.frames(1); gate = gate + dbg.get("un", "gate"); trigger = trigger + dbg.get("un", "trig1") end
    T.equal("FIX-3118 une frappe plus courte qu'une image : la porte s'ouvre une image", gate, 1)
    T.equal("FIX-3119 son déclencheur aussi", trigger, 1)
    midi(NOTE_ON, 40, 100); midi(NOTE_OFF, 40, 0); midi(NOTE_ON, 40, 100); T.wait(5)
    T.equal("FIX-3120 relâchée puis rejouée dans l'image, la note reste tenue", dbg.get("un", "gate"), 1)

    midi(CC, 11, 10); T.wait(3)
    dbg.set("un", "enabled", 0); T.wait(3)
    midi(NOTE_OFF, 40, 0); midi(CC, 11, 100); T.wait(3)
    dbg.set("un", "enabled", 1); T.wait(3)
    T.check("FIX-3121 relâchée pendant que le nœud était éteint : la porte se ferme au retour", dbg.get("un", "gate") == 0 and dbg.get("un", "trig1") == 0)
    T.near("FIX-3122 le dernier bouton bougé est relu", dbg.get("un", "cc_value"), 100 / 127)
    T.near("FIX-3123 un bouton choisi aussi", dbg.get("un", "cc1"), 100 / 127)
    midi(NOTE_ON, 41, 100); T.wait(3)
    dbg.set("un", "enabled", 0); T.wait(3); dbg.set("un", "enabled", 1); T.wait(3)
    T.equal("FIX-3124 une note encore tenue le reste", dbg.get("un", "gate"), 1)
    midi(NOTE_OFF, 41, 0); T.wait(2)
    dbg.midi_ports()
end

local function deaf()
    reset(); plug()
    add("MathNode", "cible"); add("MidiInputNode", "un", { cc1_number = 20 }); add("OscInputNode", "osc", { port = 9124 })
    dbg.midi_learn_port("cible", "a"); T.wait(1)
    midi(CC, 20, 32); T.wait(3)
    local before, tempo = dbg.get("cible", "a"), dbg.tempo()
    dbg.export_part { target = dbg.user_folder("exports") .. "/sourd_" .. os.time(), width = 160, height = 90, fps = 30, from = 0, to = 4 }
    T.wait_until(function() return dbg.export_frames() > 3 end, 3000)
    T.check("FIX-3125 l'export est en cours", dbg.exporting())
    midi(CC, 20, 127); bbfx.osc.send("127.0.0.1:9124", "/bbfx/bpm", 97.0)
    local moved = false
    T.wait_until(function() moved = moved or dbg.get("cible", "a") ~= before or dbg.get("un", "cc1") > 0.5 or dbg.tempo() ~= tempo; return not dbg.exporting() end, 6000)
    T.check("FIX-3125 ni bouton ni message OSC n'entrent dans le film", not moved)
    T.wait(5)
    T.near("FIX-3126 le film fini, le nœud relit le bouton", dbg.get("un", "cc1"), 1)
    midi(CC, 20, 64); bbfx.osc.send("127.0.0.1:9124", "/bbfx/bpm", 98.0)
    T.check("FIX-3127 et la salle est de nouveau entendue", T.wait_until(function() return math.abs(dbg.get("cible", "a") - 64 / 127) < 1e-3 and math.abs(dbg.tempo() - 98) < 0.01 end, 300))
    dbg.midi_clear_bindings(); dbg.midi_ports()
end

-- ── Plan de caméra ────────────────────────────────────────────────────────

local function rising()
    reset(); dbg.performance_mode(true); dbg.timeline_paused(false)
    add("SceneObjectNode", "sujet", { mesh_file = "cube_1m.mesh" })
    add("ShotNode", "grue", { kind = "crane", beats = 4, radius = 100, angle = 90, turn = 0, wobble = 0, height = 60, height_end = 500 })
    dbg.link("sujet", "entity", "grue", "target"); T.wait(3)
    dbg.shot_play("grue"); T.wait(4)
    local worst, steepest = 0, 0
    T.wait_until(function()
        local v = dbg.view_now()
        worst, steepest = math.max(worst, math.abs(v.side_x)), math.max(steepest, math.abs(v.dy))
        return steepest > 0.997
    end, 600)
    T.check("FIX-3128 la grue monte presque à la verticale", steepest > 0.99, steepest)
    T.check("FIX-3129 et l'image ne pivote pas", worst < 0.02, worst)
    dbg.performance_mode(false)
end

-- ── Silhouette ────────────────────────────────────────────────────────────

local C = dbg.camera

local function silhouette()
    reset(); C.pretend(true); C.person()
    add("LiveCameraNode", "camera", { mirror = false })
    T.wait_until(function() return C.state().listed end, 300); C.answer(true)
    local function shows(what) return T.wait_until(function() return C.node("camera").showing == what end, 900) end
    T.check("FIX-3130 la caméra filme", shows("camera"))
    add("SilhouetteNode", "forme", { wait = 0 }); dbg.link("camera", "texture_ready", "forme", "material_source")
    add("FullscreenOverlayNode", "ecran"); dbg.link("forme", "texture_ready", "ecran", "material_source"); T.wait(6)
    local function cells() return dbg.texture_cells(dbg.get_param("forme", "texture_out"), 160, 90) end
    local function covered() local all, sum = cells(), 0; for i = 4, #all, 4 do sum = sum + all[i] end; return sum / (#all / 4) end
    for _, value in ipairs({ 0, 1, 0 }) do dbg.set("forme", "learn", value); T.frames(2) end
    T.wait_until(function() return dbg.get("forme", "learning") == 0 end, 400); T.wait(6)
    T.check("FIX-3131 la scène vide est apprise", covered() < 0.002, covered())

    dbg.export_part { target = dbg.user_folder("exports") .. "/silhouette_" .. os.time(), width = 160, height = 90, fps = 30, from = 0, to = 1 }
    T.wait_until(function() return not dbg.exporting() end, 6000)
    T.check("FIX-3132 l'export fini, la caméra revient", shows("camera")); T.wait(10)
    T.check("FIX-3132 et la scène est encore connue", covered() < 0.002, covered())

    C.person(0.5, 0.5, 1.3); dbg.set_param("forme", "show", "silhouette"); dbg.set("forme", "softness", 1); T.wait(20)
    local edge, bright = 0, 0
    local all = cells()
    for i = 1, #all, 4 do
        if all[i + 3] > 0.3 and all[i + 3] < 0.7 then edge = edge + 1; if all[i] > 0.9 then bright = bright + 1 end end
    end
    T.check("FIX-3133 les bords adoucis gardent la pleine couleur", edge > 10 and bright > edge * 0.6, bright .. " sur " .. edge)
    reset(); C.pretend(false)
end

return T.parts({
    { "Particules portées", carried },
    { "Objet déformé", deformed },
    { "Œil fermé", closed_eye },
    { "Matières animées", animated },
    { "Frappe brève", struck },
    { "Export sourd", deaf },
    { "Grue", rising },
    { "Silhouette", silhouette },
})
