-- v390_mend_console.lua — défauts d'avant la 3.9 corrigés dans la console, les sorties enregistrées, le fondu, les faders, les
-- questions de la caméra et la mise en forme des réponses (FIX-2250 à FIX-2399).

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.toast_clear() end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end
local function open(path) dbg.load(path); T.wait(10); T.ready() end

-- ── Fichiers : un nombre manquant, une ligne abîmée ───────────────────────

local function numbers()
    reset()
    local file = tmp("nombres.bbfx-project")
    local one, two = dbg.output_add(640, 360), dbg.output_add(320, 180)
    dbg.output_blend(two, 0.1, 0.1, 0, 0, 2.2); T.wait(2)
    local before = { dbg.output_state(one), dbg.output_state(two) }
    dbg.save(file)
    local text, count = read(file):gsub('("pts"%s*:%s*%[%s*)[%d%.%-]+', "%1null", 1)
    T.equal("FIX-2250 un point de la grille manque dans le fichier", count, 1)
    write(file, text); open(file)
    T.equal("FIX-2251 la première sortie revient entière", dbg.output_state(one), before[1])
    T.equal("FIX-2252 la seconde aussi", dbg.output_state(two), before[2])
    text, count = read(file):gsub('("width"%s*:%s*)%d+', '%1"large"', 1)
    T.equal("FIX-2253 une largeur illisible", count, 1)
    write(file, text); open(file)
    T.check("FIX-2254 le reste revient, et le compte rendu le dit", dbg.output_state(two) ~= "" and #dbg.load_problems() > 0, #dbg.load_problems())
    os.remove(file)
end

-- ── Un réglage tapé à la console ──────────────────────────────────────────

local function typed()
    reset()
    local file = tmp("console.bbfx-project")
    add("MathNode", "calcul", { operation = "multiply" })
    dbg.set("calcul", "a", 3); dbg.set("calcul", "b", 4); T.wait(3)
    T.near("FIX-2255 le choix écrit à la console vaut dans le calcul", dbg.get("calcul", "out"), 12, 0.001)
    dbg.save(file)
    T.check("FIX-2256 un choix inconnu est refusé", not dbg.set_param("calcul", "operation", "nexiste_pas"))
    T.equal("FIX-2257 la valeur d'avant reste", dbg.get_param("calcul", "operation"), "multiply")
    T.check("FIX-2258 le projet n'est pas dit modifié", not dbg.project_modified())
    for name, edit in pairs {
        ["allumage"] = function() dbg.set_enabled("calcul", false) end,
        ["réglage"] = function() dbg.set_param("calcul", "operation", "add") end,
    } do
        dbg.save(file); edit()
        T.check("FIX-2259 « " .. name .. " » : le projet est modifié", dbg.project_modified())
    end
    add("SceneObjectNode", "objet"); dbg.save(file); dbg.transform("objet", 10, 0, 0)
    T.check("FIX-2260 « place » : le projet est modifié", dbg.project_modified())
    dbg.create_with_param("MathNode", "autre", "operation", "multiply")
    T.wait_until(function() return T.exists("autre") end); dbg.set("autre", "a", 3); dbg.set("autre", "b", 4); T.wait(3)
    T.near("FIX-2261 créé avec son choix", dbg.get("autre", "out"), 12, 0.001)
    dbg.grayscale("gris", "Water01.jpg", 0.5); T.wait_until(function() return T.exists("gris") end)
    T.near("FIX-2262 créé avec son dosage", dbg.get("gris", "mix"), 0.5, 0.001)
    os.remove(file)
end

-- ── Le fondu et les faders ────────────────────────────────────────────────

local function fade()
    reset()
    add("MathNode", "cible"); add("LFONode", "onde")
    dbg.set("cible", "b", 0); dbg.set("onde", "waveform", 0); dbg.tempo(120); T.wait(2); dbg.crossfade_capture("A")
    dbg.set("cible", "b", 10); dbg.set("onde", "waveform", 3); dbg.tempo(128); T.wait(2); dbg.crossfade_capture("B")
    dbg.crossfade_set(0.4); T.wait(4)
    T.near("FIX-2263 une valeur se mélange", dbg.get("cible", "b"), 4, 0.05)
    T.equal("FIX-2264 un choix ne passe pas par un autre", dbg.get("onde", "waveform"), 0)
    T.near("FIX-2265 le tempo n'est pas pris dans le fondu", dbg.tempo(), 128, 0.01)
    dbg.crossfade_set(0.6); T.wait(4)
    T.equal("FIX-2266 il bascule au milieu", dbg.get("onde", "waveform"), 3)
    dbg.crossfade_set(0); T.wait(2)

    add("SceneObjectNode", "cube")
    T.check("FIX-2267 un fader prend une entrée", dbg.fader_assign(0, "cube", "position.x"))
    dbg.fader(0, 1); T.wait(3)
    T.near("FIX-2268 avec sa vraie course", dbg.get("cube", "position.x"), 100, 0.5)
    T.check("FIX-2269 une entrée inconnue est refusée", not dbg.fader_assign(1, "cube", "nexiste_pas"))
    T.equal("FIX-2270 le fader d'avant ne bouge pas", dbg.fader_get(0), "cube.position.x")
end

--- Une piste de la timeline garde la main sur son entrée pendant un fondu.
local function driven()
    reset()
    add("MathNode", "cible")
    dbg.set("cible", "b", 0); T.wait(2); dbg.crossfade_capture("A")
    dbg.set("cible", "b", 10); T.wait(2); dbg.crossfade_capture("B")
    dbg.keyframe("cible", "b", 0, 42)
    dbg.crossfade_set(0); T.wait(2); dbg.timeline_paused(false); dbg.crossfade_auto(1)
    local steady = true
    T.wait_until(function() steady = steady and math.abs(dbg.get("cible", "b") - 42) < 0.01; return dbg.crossfade_pos() > 0.99 end, 300)
    T.check("FIX-2291 la piste tient sa valeur pendant tout le fondu", steady and dbg.crossfade_pos() > 0.99, dbg.crossfade_pos())
    dbg.timeline_paused(true); T.wait(2)
end

--- L'accord de la caméra est retenu dès la réponse, et sa question attend celle du code Lua. Caméra d'essai seulement.
local function camera()
    local C = dbg.camera
    reset(); C.pretend(true)
    local file = tmp("camera_retenue.bbfx-project")
    add("LiveCameraNode", "camera")
    C.answer(false); dbg.save(file); T.wait(3)
    C.answer(true); T.wait(3)
    dbg.new(); T.wait(6); open(file)
    T.check("FIX-2292 l'accord tient sans avoir enregistré", C.state().allowed and not C.state().asking)

    reset()
    add("LuaAnimationNode", "code"); add("LiveCameraNode", "camera")
    local text = 'return function(node) node:setOutput("out", 1) end -- ' .. dbg.steady()
    dbg.write_code("code", text); T.wait(4)
    local other = tmp("camera_et_code.bbfx-project")
    dbg.save(other); T.wait(2)
    local whole, count = read(other):gsub("%-%- " .. tostring(text:match("%-%- (.*)$")):gsub("%p", "%%%0"), "-- venu d'ailleurs " .. os.time(), 1)
    T.check("FIX-2293 le code du fichier n'est pas connu de ce PC", count == 1)
    write(other, whole); dbg.new(); T.wait(4); dbg.load(other)
    T.check("FIX-2294 la question du code est posée", T.wait_until(function() return dbg.asking_about_code() end, 300))
    T.wait(20)
    T.check("FIX-2295 elle reste, celle de la caméra attend", dbg.asking_about_code() and C.state().asking)
    dbg.press("Escape"); T.wait(10)
    T.check("FIX-2296 puis vient celle de la caméra", not dbg.asking_about_code() and C.state().asking and dbg.popup_open())
    C.answer(false); C.pretend(false); T.wait(4)
    os.remove(file); os.remove(other); reset()
end

-- ── Liens et suppressions ─────────────────────────────────────────────────

local function links()
    reset()
    add("MathNode", "a1"); add("MathNode", "a2")
    dbg.scene_make("Rouge", { "a1", "a2" }); T.wait(6)
    local whole = table.concat((T.nodes()), " ")
    dbg.delete("Rouge"); T.wait(8)
    T.check("FIX-2271 supprimer une scène emporte ses nœuds", not T.exists("Rouge") and not T.exists("a1") and not T.exists("a2"))
    dbg.undo(); T.wait(8)
    T.equal("FIX-2272 tout revient d'un coup", table.concat((T.nodes()), " "), whole)
    T.check("FIX-2273 un nom inconnu est refusé", not dbg.delete("absent"))

    add("TheoraClipNode", "un"); add("TheoraClipNode", "deux")
    dbg.video_crossfade("fondu", "un", "deux"); T.wait_until(function() return T.exists("fondu") end); T.wait(4)
    T.check("FIX-2274 le fondu de vidéos est relié aux deux", T.link_count("un", "playing", "fondu", "clip_a") == 1
        and T.link_count("deux", "playing", "fondu", "clip_b") == 1)

    add("SceneObjectNode", "L'objet")
    dbg.shader_apply("hexagonal.frag", "L'objet"); T.wait(8)
    local effect
    for _, name in ipairs((T.nodes())) do if name:find("shader_apply", 1, true) then effect = name end end
    T.check("FIX-2275 une apostrophe dans un nom ne gêne pas", effect and T.link_count("L'objet", "entity", effect, "entity") == 1)
end

local function order()
    reset()
    add("LightNode", "lampe"); add("SceneObjectNode", "boule", { mesh_file = "cube_1m.mesh" })
    for _, axis in ipairs { "x", "y", "z" } do dbg.set("boule", "scale." .. axis, 90) end
    add("TextureNode", "eau", { texture = "Water01.jpg" }); add("TextureNode", "marbre", { texture = "BumpyMetal.jpg" })
    dbg.link("boule", "entity", "eau", "entity"); T.wait(2); dbg.link("boule", "entity", "marbre", "entity"); T.wait(10); T.ready()
    local first = dbg.image_stats().mean
    dbg.fx_reorder("boule", { "marbre", "eau" }); T.wait(10)
    local second = dbg.image_stats().mean
    T.check("FIX-2276 ranger les effets change l'image", math.abs(first - second) > 0.001, ("%.4f puis %.4f"):format(first, second))
    dbg.undo(); T.wait(10)
    T.near("FIX-2277 annulable", dbg.image_stats().mean, first, 0.001)
end

-- ── Divers ────────────────────────────────────────────────────────────────

local function small()
    reset()
    T.check("FIX-2278 dbg.scene_list rend une table", type(dbg.scene_list()) == "table")
    T.equal("FIX-2279 un nom de scène devient un nom de fichier", dbg.file_name("Intro: brume"), "Intro- brume")
    T.equal("FIX-2280 sans barre", dbg.file_name("A/B"), "A-B")
    dbg.midi_ports({ "Clavier" }, {}); T.wait(10)
    dbg.midi_in(0, 0.001, 0x90, 60, 100); T.frames(1)
    local heard = false
    for _, line in ipairs(dbg.midi_poll()) do heard = heard or line:find("0x90", 1, true) ~= nil end
    T.check("FIX-2281 le genre d'un message MIDI s'écrit en hexadécimal", heard)
    dbg.midi_ports(); T.wait(3)
    T.check("FIX-2282 une photo sans dossier va dans screenshots", dbg.screenshot("essai_seul.png"))
    local folder = (os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/")
    T.check("FIX-2283 elle y est", read(folder .. "/documents/screenshots/essai_seul.png") ~= nil)
    os.remove(folder .. "/documents/screenshots/essai_seul.png")
end

local function answers()
    local pieces, cells = dbg.assistant.pieces, dbg.assistant.cells
    local function joined(list) return table.concat(list, "|") end
    T.equal("FIX-2284 une note entre crochets n'est pas un lien", joined(pieces("Le calque [facultatif] est dans la [Timeline](panel:Timeline).")),
        joined { "Le calque [facultatif] est dans la ", dbg.tr("Timeline") .. "<panel:Timeline>", "." })
    T.equal("FIX-2285 un tiret bas dans un mot en italique", joined(pieces("_fog_density_")), "_fog_density_")
    T.equal("FIX-2286 et entre étoiles", joined(pieces("*fog_density*")), "_fog_density_")
    T.equal("FIX-2287 deux italiques sur une ligne", joined(pieces("*a* et *b*")), "_a_| et |_b_")
    T.equal("FIX-2288 le titre d'un lien n'entre pas dans l'adresse", joined(pieces('[a](https://x.fr "titre")')), "a<https://x.fr>")
    T.equal("FIX-2289 des parenthèses dans une adresse", joined(pieces("[a](https://x.fr/b_(c))")), "a<https://x.fr/b_(c)>")
    T.equal("FIX-2290 une barre protégée reste dans sa case", joined(cells("| a \\| b | c |")), "a | b|c")
end

return T.parts({
    { "Nombres manquants", numbers },
    { "Réglages tapés", typed },
    { "Fondu et faders", fade },
    { "Piste pendant un fondu", driven },
    { "Accord de la caméra", camera },
    { "Liens et suppressions", links },
    { "Ordre des effets", order },
    { "Petites commandes", small },
    { "Réponses mises en forme", answers },
})
