-- v390_shaders_1.lua — défauts d'avant la 3.9 corrigés dans les shaders et les effets d'image (FIX-3400 à FIX-3499).

local T = require "tests.harness"

local function reset() dbg.replay(); dbg.new(); T.wait(4); dbg.set("time", "bpm", 120) end
local function create(kind, name, params)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, value) end
    T.wait(4)
end
local function scene(effect)
    reset()
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe"); T.ready(8)
    if effect then create("PostProcessNode", "effet", { compositor = effect }) end
end
--- Un shader porté par l'objet d'office.
local function shader(vertex, fragment)
    reset()
    create("SceneObjectNode", "objet"); dbg.create_with_shader("peau", vertex, fragment); T.wait(4)
    dbg.link("objet", "entity", "peau", "entity"); T.wait(6)
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
--- Écart moyen d'une image à la suivante, sur `count` images ; `move(i)` agit avant chacune.
local function flow(count, move)
    local sum, most = 0, 0
    T.frames(2); dbg.image_change()
    for i = 1, count do
        if move then move(i) end
        T.frames(1)
        local change = dbg.image_change()
        sum, most = sum + change, math.max(most, change)
    end
    return sum / count, most
end

-- ── Traînées ──────────────────────────────────────────────────────────────

local function trails()
    for _, name in ipairs { "MotionTrailFB", "FeedbackZoom" } do
        scene(name)
        local still = name == "FeedbackZoom" and { "zoom", "rotation" } or {}
        for _, port in ipairs(still) do dbg.set("effet", port, 0) end
        create("PostProcessNode", "negatif", { compositor = "Invert" }); T.wait(40)
        T.check("FIX-3400 " .. name .. " : suivi d'une inversion, l'image ne clignote pas", select(2, flow(6)) < 0.5)
        local both = dbg.image_stats()
        dbg.set_enabled("effet", false); T.wait(6)
        T.near("FIX-3401 " .. name .. " : elle ne reprend pas ce que donne l'effet suivant", gap(both, dbg.image_stats()), 0, 0.5)

        scene(name)
        for _, port in ipairs(still) do dbg.set("effet", port, 0) end        -- un point clair du décor, agrandi, garde sa traînée
        dbg.set("tete", "position.x", 5000); T.wait(300)         -- un niveau par image au moins, sur 255
        local rested = dbg.image_stats().mean
        dbg.set_enabled("effet", false); T.wait(6)
        T.near("FIX-3402 " .. name .. " : la traînée finit par disparaître", rested, dbg.image_stats().mean, 0.1)
    end
end

--- La même demi-seconde de traînée, à 30 et à 60 images par seconde.
local function pace()
    for _, name in ipairs { "MotionTrailFB", "FeedbackZoom" } do
        scene(name)
        local left = {}
        for _, rate in ipairs { 30, 60 } do
            dbg.set("tete", "position.x", 0)
            dbg.replay(8, rate); T.frames(rate)
            dbg.set("tete", "position.x", 5000); T.frames(rate // 2)
            left[#left + 1] = dbg.image_stats().mean
        end
        dbg.replay()
        T.near("FIX-3403 " .. name .. " : même longueur à 30 et 60 images par seconde", left[1], left[2], math.max(left[2] * 0.1, 0.3))
    end
end

-- ── Longue soirée ─────────────────────────────────────────────────────────

local function evening()
    for _, name in ipairs { "FilmGrain", "VHS", "Glitch" } do
        scene(name)
        if name == "Glitch" then dbg.set("effet", "intensity", 0.6) end
        dbg.replay(0); local early = flow(30)
        dbg.replay(28800); local late = flow(30)        -- quatre heures à 120 battements par minute
        T.check("FIX-3404 " .. name .. " : aussi vif après quatre heures", late > early * 0.5, early .. " puis " .. late)
    end
    dbg.replay()
    shader("passthrough.vert", "fire.frag")
    local early = dbg.image_stats().mean
    dbg.set("peau", "time", 14400); T.wait(6)
    T.check("FIX-3405 les flammes brûlent encore après quatre heures", dbg.image_stats().mean > early * 0.5, early .. " puis " .. dbg.image_stats().mean)

    scene("OldTV")
    dbg.set("effet", "distortionScale", 0); dbg.set("effet", "interference", 0)
    dbg.replay(236)
    local usual, most = flow(180)                       -- de 118 à 124 secondes
    T.check("FIX-3406 la vieille télévision ne saute pas au bout de deux minutes", most < usual * 3 + 0.05, usual .. ", au plus " .. most)
    dbg.replay()
end

--- Dix minutes après le départ, la vitesse monte pendant une seconde.
local function speeds()
    for name, port in pairs { Glass = "speed", HeatDistort = "speed", OldTV = "distortionRoll" } do
        scene(name)
        if name == "OldTV" then dbg.set("effet", "distortionScale", 0); dbg.set("effet", "interference", 0) end
        local start = dbg.get("effet", port)
        dbg.replay(1200)
        local before = flow(30)
        local during = flow(30, function(i) dbg.set("effet", port, start * (1 + i / 60)) end)
        T.check("FIX-3407 " .. name .. " : changer sa vitesse ne brouille pas l'image", during < before * 3 + 0.05, before .. " puis " .. during)
        dbg.replay()
    end
    shader("landscape.vert", "passthrough.frag")
    dbg.set("peau", "time", 600)
    local before = flow(30)
    local during = flow(30, function(i) dbg.set("peau", "drift", 0.4 + i / 100) end)
    T.check("FIX-3408 landscape.vert : ni un relief qui avance", during < before * 3 + 0.05, before .. " puis " .. during)
end

-- ── Formes et réglages ────────────────────────────────────────────────────

local function shapes()
    scene("Kaleidoscope")
    dbg.replay(8); dbg.set("effet", "segments", 6); T.frames(3); local whole = dbg.image_stats()
    dbg.replay(8); dbg.set("effet", "segments", 6.4); T.frames(3)
    T.near("FIX-3409 un nombre de parts compte en entier : pas de couture", gap(whole, dbg.image_stats()), 0, 0.05)
    dbg.replay()

    -- Les points sont ronds ; avant la 3.9, l'image les étirait.
    scene("Halftone")
    local current = dbg.image_stats()
    dbg.set_param("effet", "calculation", "before_3_9"); T.wait(6)
    T.check("FIX-3410 l'ancien calcul donne une autre trame", gap(current, dbg.image_stats()) > 0.05, gap(current, dbg.image_stats()))

    scene("ChromaticAberration")
    local shots = {}
    for i, pair in ipairs { { 10, 2 }, { 5, 4 } } do
        dbg.set("effet", "intensity", pair[1] * 4); dbg.set("effet", "falloff", pair[2]); T.wait(6)
        shots[i] = dbg.image_stats()
    end
    T.check("FIX-3411 la progression des franges a son propre effet", gap(shots[1], shots[2]) > 0.05, gap(shots[1], shots[2]))
    dbg.set_param("effet", "calculation", "before_3_9"); T.wait(6); local second = dbg.image_stats()
    dbg.set("effet", "intensity", 40); dbg.set("effet", "falloff", 2); T.wait(6)
    T.near("FIX-3412 avant la 3.9, elle ne changeait que leur force", gap(second, dbg.image_stats()), 0, 0.05)

    shader("passthrough.vert", "truchet.frag")
    dbg.set("peau", "line_width", 0.1); T.wait(4); local lines = dbg.image_stats().mean
    dbg.set("peau", "line_width", 0); T.wait(4)
    T.check("FIX-3413 des courbes sans épaisseur n'allument pas tout", dbg.image_stats().mean <= lines, dbg.image_stats().mean .. ", " .. lines)

    shader("perlin_gpu.vert", "passthrough.frag")
    dbg.set("objet", "enabled", 0); T.wait(6); local empty = dbg.image_stats(); dbg.set("objet", "enabled", 1)
    dbg.set("peau", "density", 0); T.wait(6)
    T.check("FIX-3414 un bruit de densité 0 ne fait pas disparaître l'objet", gap(empty, dbg.image_stats()) > 1, gap(empty, dbg.image_stats()))
end

--- Un nœud tourné degré par degré : aucune cassure de la forme.
local function knot()
    reset()
    create("SculptNode", "noeud", { shape = "knot" }); dbg.set("noeud", "speed", 0); T.ready(6)
    for detail = 0, 1, 0.34 do
        dbg.set("noeud", "detail", detail); dbg.set("noeud", "rotation.y", 80)
        local usual, most = flow(20, function(i) dbg.set("noeud", "rotation.y", 80 + i) end)
        T.check("FIX-3415 le nœud se referme, detail " .. detail, most < usual * 3 + 0.05, usual .. ", au plus " .. most)
    end
end

--- La couleur retirée est un blanc : les autres restent justes.
local function white_key()
    reset()
    create("TheoraClipNode", "film"); T.wait_until(function() return dbg.video_blitted_index("film") > 10 end, 3000)
    dbg.set("film", "play", 0)
    create("FullscreenOverlayNode", "ecran"); dbg.link("film", "material_ready", "ecran", "material_source"); T.wait(12)
    dbg.set("film", "key_reach", 0); dbg.set("film", "key_soft", 0)
    for _, part in ipairs { "r", "g", "b" } do dbg.set("film", "key_color." .. part, 1) end
    local plain = dbg.image_stats()
    dbg.set_param("film", "key", "color"); T.wait(8)
    T.near("FIX-3416 retirer un blanc ne change pas les autres couleurs", gap(plain, dbg.image_stats()), 0, 2)
end

-- ── Plages et projets d'avant ─────────────────────────────────────────────

local function ranges()
    reset()
    create("PostProcessNode", "effet")
    for _, one in ipairs { { "Kaleidoscope", "rotation", -180, 180 }, { "Halftone", "dot_size", 0.002, 0.05 }, { "GridWarp", "bulge", -1, 1 },
                           { "OilPaint", "radius", 1, 8 }, { "RadialBlur", "samples", 4, 32 }, { "ColorLUT", "contrast", -1, 1 } } do
        dbg.set_param("effet", "compositor", one[1]); T.wait(6)
        dbg.keyframe("effet", one[2], 0, (one[3] + one[4]) / 2); T.wait(2)
        local low, high = dbg.lane_range("effet", one[2])
        T.check("FIX-3417 plage de " .. one[1] .. "." .. one[2], low and math.abs(low - one[3]) < 1e-4 and math.abs(high - one[4]) < 1e-4,
            tostring(low) .. " à " .. tostring(high))
    end
end

local function older()
    reset()
    local path = T.tmp("shaders_avant.bbfx-project")
    local f = assert(io.open(path, "wb"))
    f:write('{"version":"3.8.0","graph":{"nodes":[{"id":"trame","type":"PostProcessNode","params":{"compositor":"Halftone"}},'
        .. '{"id":"bords","type":"PostProcessNode","params":{"compositor":"Vignette"}}],"links":[]}}')
    f:close()
    dbg.load(path); T.wait_until(function() return T.exists("bords") end, 200); T.wait(4)
    T.equal("FIX-3418 un projet d'avant garde l'ancien calcul", dbg.get_param("trame", "calculation"), "before_3_9")
    T.equal("FIX-3419 là où il a changé seulement", dbg.get_param("bords", "calculation"), "current")
    os.remove(path)
    reset()
end

return T.parts({
    { "Traînées", trails },
    { "Cadence des traînées", pace },
    { "Longue soirée", evening },
    { "Vitesse changée en direct", speeds },
    { "Formes et réglages", shapes },
    { "Nœud sculpté", knot },
    { "Blanc retiré", white_key },
    { "Plages", ranges },
    { "Projets d'avant", older },
})
