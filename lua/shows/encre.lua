-- encre.lua — « Encre », hip-hop lent, 92 BPM, 48 mesures
--
-- Une goutte sur une feuille. L'encre prend le rythme, un visage s'y dessine, on l'imprime, on entre dans ses points ; tout
-- retombe en encre, et la feuille redevient blanche.
--
--   mesures  1-4   Papier    une feuille sur une table ; une goutte à chaque note du piano
--            5-16  Taches    l'encre répond à la batterie ; un visage paraît dans les taches
--           17-28  Affiches  une affiche par mesure, trois couleurs, des mots qui changent sur les cuivres
--           29-32  Trame     l'affiche en gros plan : des points d'imprimerie
--           33-40  Points    ces points ont une profondeur : on les traverse
--           41-48  Lavis     les points tombent en pluie d'encre sur la feuille, qui se vide
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Encre", {
    music = "resources/pack/music/encre.ogg", bpm = 92,
    about = "One drop of ink on a white sheet. It finds the beat, a face, the printing press, and washes away.",
    look = { exposure = 1.0, bloom = 0.12, bloom_radius = 0.5, vignette = 0.18, grain = 0.10, occlusion = 0.6, contrast = 1.06, saturation = 1.05 },
})
local PAPER, INK, CORAL, YELLOW = { 0.96, 0.94, 0.89 }, { 0.03, 0.05, 0.20 }, { 1, 0.27, 0.16 }, { 1, 0.74, 0.08 }

show:add("MusicNode", "music", { kick_fall = 0.16, snare_fall = 0.14 })
show:add("TheoraClipNode", "portrait", { filename = "resources/pack/video/portrait.ogg" })

--- Une valeur qui saute à 1 à chaque moment, et retombe aussitôt.
local function strikes(moments, held)
    local points = { { 1, 0 } }
    for _, at in ipairs(moments) do
        if at > 1 then points[#points + 1] = { at - 0.002, 0 } else points = {} end
        points[#points + 1] = { at, 1 }
        points[#points + 1] = { at + held, 0 }
    end
    return points
end

-- ── La feuille ── Une vraie feuille, posée sur une table : le fluide est peint dessus, la lumière vient d'une fenêtre.
local desk = show:scene("desk")
desk:add("EnvironmentNode", "room", { surroundings = "photo_studio", strength = 0.55, ambient = { 0.16, 0.16, 0.18 } })
desk:add("LightNode", "window", { light_type = "directional", direction = { 0.5, -0.72, 0.42 }, diffuse = { 1, 0.97, 0.92 }, power = 0.9, reach = 900, shadow = true })
-- La table : un tapis de découpe bleu, avec sa grille.
desk:add("SceneObjectNode", "table", { mesh_file = "support_cube.mesh", material = "BBFx/PlainMatter", position = { 0, -11.2, 0 }, scale = { 17, 0.25, 17 } })
desk:add("GraphicNode", "mat", { shown = "nowhere", format = "square", shape = "grid", size = 1, ["repeat"] = 40, fill = 0.04, color = { 0.30, 0.42, 0.75 }, ground = { 0.05, 0.10, 0.34 }, fineness = 2048 })
desk:add("FacesNode", "cloth", { spread = "one per face", laid = "as the model says", fit = "stretch", screen = 0 })
show:link("table.entity", "cloth.entity")
show:link("mat.texture_ready", "cloth.face_1")
desk:add("SceneObjectNode", "sheet", { mesh_file = "support_cube.mesh", material = "BBFx/PlainMatter", position = { 0, 0.2, 0 }, scale = { 3, 0.015, 1.6875 } })
desk:add("FluidNode", "ink", {
    look = "ink", fineness = 1536, thickness = 0.02, swirl = 0.4, stir = 0.12, fade = 0.04, borders = "open", arrangement = "chance", spread = 0, width = 0.05, force = 1.4, amount = 1.6,
    color = INK, second = CORAL, paper = PAPER, picture_as = "dark parts", melt = 1, jet_colors = "own",
    jet_1_color = INK, jet_2_color = INK, jet_3_color = { 0.06, 0.13, 0.46 }, jet_7_color = CORAL, jet_8_color = CORAL,
})
desk:add("FacesNode", "print", { spread = "one per face", laid = "as the model says", fit = "stretch", screen = 0 })
show:link("sheet.entity", "print.entity")
show:link("ink.texture_ready", "print.face_1")
show:link("portrait.playing", "ink.material_source")

-- Les gouttes du piano, au début et à la fin ; la batterie entre les deux.
show:add("MathNode", "drum", { operation = "multiply" })
show:add("MathNode", "drop", { operation = "add" })
show:link("music.kick", "drum.a")
show:curve("drum.b", { { 1, 0 }, { 4.99, 0 }, { 5, 1.6 }, { 13, 1.6 }, { 14, 0.5 }, { 17, 0 }, { 40.99, 0 }, { 41, 1.3 }, { 44.9, 0.8 }, { 45, 0 } })
show:link("drum.out", "drop.a")
show:curve("drop.b", strikes({ 1, 2, 2.375, 3, 3.5, 4, 4.375, 4.75, 17, 41, 41.25, 45, 46, 47, 47.5 }, 0.07))
show:link("drop.out", "ink.jet_1", "ink.jet_2", "ink.jet_3")
show:add("MathNode", "slap", { operation = "multiply" })
show:link("music.snare", "slap.a")
show:curve("slap.b", { { 1, 0 }, { 4.99, 0 }, { 5, 1.6 }, { 13, 1.6 }, { 14, 0 }, { 40.99, 0 }, { 41, 1.2 }, { 45, 0 } })
show:link("slap.out", "ink.jet_7", "ink.jet_8")
show:curve("ink.spread", { { 1, 0 }, { 1.9, 0 }, { 2, 0.5 }, { 5, 0.85 }, { 8.5, 0.85, "smooth" }, { 9.5, 0.4 }, { 12, 0.4, "smooth" }, { 13, 0.85 } })
show:curve("ink.width", { { 1, 0.05 }, { 8.5, 0.05, "smooth" }, { 9.5, 0.085 }, { 12, 0.085, "smooth" }, { 13, 0.05 } })
show:curve("ink.force", { { 1, 1.2 }, { 5, 2.2 }, { 13, 1.4 }, { 41, 2.4 }, { 45, 0.9 } })
-- Le visage : le noir du film devient l'encre qui l'entoure. Il revient au Lavis, là où les points tombent, et se défait aussitôt.
show:curve("ink.melt", { { 12, 1, "smooth" }, { 13.5, 0 }, { 15.75, 0, "ease_in" }, { 16.9, 1 }, { 40.9, 1 }, { 40.95, 0 }, { 41.1, 0 }, { 41.6, 1 } })
show:curve("ink.fade", { { 1, 0.05 }, { 5, 0.25 }, { 8, 0.14 }, { 12, 0.14 }, { 41, 0.35 }, { 45, 0.5, "smooth" }, { 47.5, 1.6 } })
-- La pluie : les points de l'affiche, qui retombent.
desk:add("GpuParticleNode", "rain", {
    count = 24000, birth = "box", birth_size = 130, position = { 0, 170, 0 }, life = 3, speed = 2, gravity = 70, flow = 6, drag = 0.2, look = "points", point_size = 5, color_by = "chance",
    color = INK, second = CORAL, glow = 1, opacity = 1,
})
show:curve("rain.opacity", { { 1, 0 }, { 40.99, 0 }, { 41, 1 }, { 42, 1, "smooth" }, { 43, 0 } })
show:curve("rain.enabled", { { 1, 0, "step" }, { 40.5, 1, "step" }, { 43.1, 0, "step" } })

desk:add("ShotNode", "arriving", { kind = "travel", from = { -70, 230, 230 }, to = { 0, 150, 70 }, look = { 0, 0, 0 }, lens = 46, beats = 16, ease = "smooth", avoid = false })
desk:add("ShotNode", "above", { kind = "travel", from = { 0, 160, 30 }, to = { 0, 140, 16 }, look = { 0, 0, 2 }, lens = 44, roll = -4, beats = 16, punch_size = 0.07, avoid = false })
desk:add("ShotNode", "grazing", { kind = "travel", from = { -78, 34, 44 }, to = { 66, 28, 52 }, look = { 0, 0, 4 }, lens = 38, beats = 16, aperture = 0.35, punch_size = 0.07, avoid = false })
desk:add("ShotNode", "facing", { kind = "travel", from = { 0, 168, 12 }, to = { 0, 146, 12 }, look = { 0, 0, 1 }, lens = 44, beats = 16, avoid = false })
desk:add("ShotNode", "raining", { kind = "travel", from = { 40, 62, 112 }, to = { -30, 88, 104 }, look = { 0, 0, 4 }, lens = 42, beats = 16, punch_size = 0.06, avoid = false })
desk:add("ShotNode", "leaving", { kind = "travel", from = { 0, 140, 60 }, to = { -70, 230, 230 }, look = { 0, 0, 0 }, lens = 46, beats = 16, ease = "smooth", avoid = false })
show:link("music.kick", "above.punch", "grazing.punch", "raining.punch")

-- ── Les affiches ── Une par mesure. Les cuivres changent le mot, ou retournent les couleurs.
local press = show:scene("press")
press:add("ShotNode", "flat", { kind = "fixed", from = { 0, 0, 230 }, look = { 0, 0, 0 }, lens = 46, punch_size = 0.05, avoid = false })
show:link("music.kick", "flat.punch")
-- Les coups des cuivres dans la mesure : { 1re, 2e… }, en mesures. Une mesure sur deux en a trois, l'autre quatre.
local STABS = { { 0, 0.5, 0.6875 }, { 0, 0.375, 0.75, 0.875 } }
local FIRST = 17
--- `ground` : réglages du fond ; `letters` : réglages du mot, ses mots changent à chaque coup ; `flip` : les couleurs se retournent sur les coups.
local function poster(n, ground, letters, flip)
    local at, stabs = FIRST + n - 1, STABS[(n - 1) % 2 + 1]
    local shape, word = "poster_" .. n, "word_" .. n
    ground.shown = "background"
    press:add("GraphicNode", shape, ground)
    letters.flat, letters.depth, letters.bevel, letters.beats = true, 0, 0, 0
    letters.position = letters.position or { 0, 0, 0 }
    press:add("TextNode", word, letters)
    for _, name in ipairs({ shape, word }) do show:curve(name .. ".enabled", { { 1, 0, "step" }, { at, 1, "step" }, { at + 1, 0, "step" } }) end
    if letters.words then
        local turns = {}
        for i, stab in ipairs(stabs) do turns[i] = { at + stab, i - 1, "step" } end
        show:curve(word .. ".word", turns)
    end
    if flip then
        local turns = {}
        for i, stab in ipairs(stabs) do turns[i] = { at + stab, (i - 1) % 2, "step" } end
        show:curve(shape .. ".swap", turns)
    end
    return shape, word, at
end

poster(1, { shape = "disc", size = 1.5, color = INK, ground = PAPER, x = 0.25 }, { words = "INK", fit_width = 300, fit_height = 128, color = CORAL }, true)
poster(2, { shape = "stripes", size = 1, ["repeat"] = 5, fill = 0.5, turn = 45, speed = 0.5, color = INK, ground = CORAL }, { words = "ON; ON\\nPAPER; ON\\nPAPER; ON\\nPAPER", fit_width = 280, fit_height = 150, color = PAPER })
local rings = poster(3, { shape = "disc", size = 2.6, ["repeat"] = 7, speed = 1, color = YELLOW, ground = INK }, { words = "LOUD", fit_width = 310, fit_height = 120, color = PAPER, stretch = true })
poster(4, { shape = "disc", size = 1.7, color = CORAL, ground = PAPER, y = -0.55 }, { words = "AND; AND\\nSLOW; AND\\nSLOW; AND\\nSLOW", fit_width = 250, fit_height = 160, color = INK })
local _, cut = poster(5, { shape = "disc", size = 0, second_shape = "stripes", size_2 = 1.2, repeat_2 = 1, fill_2 = 0.18, turn_2 = 72, crossing = "cover", second = CORAL, color = YELLOW, ground = YELLOW },
    { words = "CUT", fit_width = 300, fit_height = 140, color = INK, slices = 9, slice_as = "alternate" })
poster(6, { shape = "disc", size = 0.95, color = CORAL, ground = INK }, { words = "PRESS", size = 26, rows = 7, columns = 5, scroll = 0.5, row_gap = 0.28, column_gap = 0.35, color = PAPER, rotation = { 0, 0, -8 } })
poster(7, { shape = "dots", size = 1, ["repeat"] = 11, fill = 0.35, sound = 1.4, turn = 30, color = CORAL, ground = PAPER }, { words = "PRINT", fit_width = 310, fit_height = 130, color = INK })
poster(8, { shape = "disc", size = 0, color = CORAL, ground = CORAL }, { words = "AGAIN; AGAIN AND; AGAIN; AGAIN AND", size = 22, rows = 8, columns = 3, scroll = 1, row_gap = 0.25, column_gap = 0.3, color = YELLOW })
poster(9, { shape = "ring", size = 1.75, fill = 0.12, color = PAPER, ground = CORAL }, { words = "ONE; ONE\\nCOLOR; ONE\\nCOLOR", fit_width = 200, fit_height = 120, color = PAPER })
poster(10, { shape = "disc", size = 1.15, x = -0.3, second_shape = "disc", size_2 = 1.15, x_2 = 0.3, crossing = "cover", color = CORAL, second = INK, ground = PAPER }, { words = "TWO; TWO\\nCOLORS; TWO\\nCOLORS; TWO\\nCOLORS", fit_width = 230, fit_height = 120, color = PAPER })
poster(11, { shape = "rays", size = 3, ["repeat"] = 12, spin = 7.5, color = YELLOW, ground = CORAL, second_shape = "disc", size_2 = 0.9, second = INK, crossing = "cover" }, { words = "THREE; THREE\\nCOLORS; THREE\\nCOLORS", fit_width = 190, fit_height = 90, color = PAPER })
show:curve(cut .. ".slice_shift", { { 21, 0, "step" }, { 21.5, 0.5, "step" }, { 21.6875, -0.8, "step" } })
show:curve(rings .. ".bulge", { { 19, 0 }, { 20, 0.6 } })

-- La douzième est le visage, en points d'imprimerie. On s'approche, les couleurs s'échangent, on recule.
press:add("GraphicNode", "face_dark", { shown = "background", shape = "dots", size = 1, ["repeat"] = 58, fill = 0.72, turn = 25, picture_as = "negative", color = INK, ground = PAPER })
press:add("GraphicNode", "face_light", { shown = "background", shape = "dots", size = 1, ["repeat"] = 58, fill = 0.74, turn = 25, picture_as = "size", color = PAPER, ground = INK })
show:link("portrait.playing", "face_dark.material_source", "face_light.material_source")
press:add("TextNode", "closer", { words = "LOOK; LOOK CLOSER; CLOSER", beats = 0, flat = true, depth = 0, bevel = 0, fit_width = 310, fit_height = 70, position = { 0, -52, 0 }, color = CORAL })
show:curve("closer.enabled", { { 1, 0, "step" }, { 28, 1, "step" }, { 29, 0, "step" } })
show:curve("closer.word", { { 28, 0, "step" }, { 28.375, 1, "step" }, { 28.75, 2, "step" } })
show:curve("face_dark.enabled", { { 1, 0, "step" }, { 28, 1, "step" }, { 31, 0, "step" } })
show:curve("face_light.enabled", { { 1, 0, "step" }, { 31, 1, "step" }, { 33, 0, "step" } })
show:curve("face_dark.zoom", { { 28, 1 }, { 29, 1, "ease_in" }, { 31, 9 } })
show:curve("face_light.zoom", { { 31, 9, "ease_out" }, { 33, 1 } })

-- ── Les points ── La même image, mais chaque point a sa place dans l'espace.
local cloud = show:scene("cloud")
cloud:add("GraphicNode", "night", { shown = "background", shape = "disc", size = 0, color = INK, ground = INK })
cloud:add("GpuParticleNode", "grains", {
    count = 160000, shape = "linked picture", birth = "shape", shape_size = 346, life = 0, speed = 0, leave_out = 0.10, look = "points", point_size = 4, color_by = "shape",
    glow = 1.2, opacity = 1, drag = 4, hold = 1, flow = 0, flow_size = 45, undo_as = "fall",
})
-- Les parties les plus claires lâchent des éclats de la seconde encre.
cloud:add("GpuParticleNode", "sparks", {
    count = 60000, shape = "linked picture", birth = "shape", shape_size = 346, life = 0, speed = 0, leave_out = 0.45, look = "points", point_size = 5, color_by = "chance", color = CORAL, second = { 1, 0.42, 0.22 },
    glow = 1.2, opacity = 0, drag = 4, hold = 1, flow = 0, flow_size = 45, undo_as = "fall",
})
show:link("portrait.playing", "grains.material_source", "sparks.material_source")
show:curve("sparks.opacity", { { 34.5, 0, "smooth" }, { 36, 1 } })
show:curve("sparks.relief", { { 34, 0, "smooth" }, { 37, 0.75 } })
show:curve("sparks.flow", { { 34, 0, "smooth" }, { 40, 40 } })
show:curve("sparks.undo", { { 39.25, 0, "ease_in" }, { 40.75, 1 } })
show:curve("grains.relief", { { 33, 0, "smooth" }, { 36, 0.4 } })
show:curve("grains.flow", { { 33, 0 }, { 36, 0, "smooth" }, { 40, 22 } })
show:curve("grains.sound", { { 33, 0 }, { 34, 0.8 } })
show:curve("grains.undo", { { 39.5, 0, "ease_in" }, { 41, 1 } })

cloud:add("ShotNode", "turning_round", { kind = "orbit", radius = 230, angle = 0, turn = 48, height = 0, height_end = 26, look = { 0, 0, 0 }, lens = 46, beats = 12, ease = "start slow", punch_size = 0.05, avoid = false })
cloud:add("ShotNode", "crossing", { kind = "travel", from = { 90, 20, 190 }, to = { -24, 4, 34 }, look = { 0, 0, -30 }, lens = 60, lens_end = 84, beats = 12, ease = "smooth", avoid = false })
cloud:add("ShotNode", "falling", { kind = "orbit", radius = 210, angle = -40, turn = 40, height = -10, height_end = 0, look = { 0, -6, 0 }, lens = 50, beats = 10, ease = "smooth", avoid = false })
show:link("music.kick", "turning_round.punch")

-- ── La partition ──
show:section { "Papier", bars = 4, scene = "desk", hue = 0.12, shots = { { "arriving" } } }
show:section { "Taches", bars = 12, scene = "desk", hue = 0.62, shots = { { "above" }, { "grazing", bar = 5 }, { "facing", bar = 9 } } }
show:section { "Affiches", bars = 12, scene = "press", hue = 0.02, shots = { { "flat" } } }
show:section { "Trame", bars = 4, scene = "press", hue = 0.08, shots = { { "flat" } } }
show:section { "Points", bars = 8, scene = "cloud", hue = 0.62, shots = { { "turning_round" }, { "crossing", bar = 4 }, { "falling", bar = 7 } } }
show:section { "Lavis", bars = 8, scene = "desk", hue = 0.12, shots = { { "raining" }, { "leaving", bar = 5 } } }

show:group("The sheet of paper", "A sheet on a table, painted by a fluid. The drums and the piano open its jets.", { "sheet", "table", "ink", "print", "window", "room", "rain" })
show:group("The posters", "One drawing and one word for each bar. They follow each other on the Timeline.", { "poster_1", "word_1", "poster_2", "word_2", "face_dark", "face_light" })
show:group("The points", "A film, one point of light at a time. 'relief' brings its light parts forward.", { "grains", "night" })
show:try("Write your own words: each poster has its text node, word_1 to word_11.", "word_1")
show:try("Put your own film, or a camera, in place of the portrait: the face, the print and the points all follow.", "portrait")
show:try("Change the ink: the colors of jets 1, 2 and 3 for the drops, 7 and 8 for the snare.", "ink")

return show:document()
