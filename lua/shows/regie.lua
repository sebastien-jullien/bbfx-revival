-- regie.lua — « Régie », le show que vous jouez : 126 BPM, ou n'importe quelle musique
--
-- Huit scènes sur les pads 1 à 8, huit commandes sur les faders. Rien n'est écrit d'avance : une scène
-- se choisit d'une touche et entre à la mesure ; les commandes sont les mêmes partout.
--
--   Au clavier    1 à 8 : les scènes ; flèches gauche et droite : choisir une commande ; haut et bas : la pousser
--   Au contrôleur des pads et des faders appris par « M »
--   La musique    le morceau livré, le vôtre (glissez un fichier sur la fenêtre) ou le micro (panneau Music, « Listen »)
--
-- Le morceau livré garde ses sections, comme repères : elles ne commandent aucune scène. À l'export, où personne
-- n'est aux commandes, la partition du bas joue à votre place.
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Régie", {
    music = "resources/pack/music/regie.ogg", bpm = 126,
    about = "Eight scenes on the pads, eight controls on the faders: this one is yours to play, on any music.",
    look = { exposure = 1.1, bloom = 0.5, bloom_radius = 0.72, grade = "neutre", vignette = 0.35, grain = 0.1, occlusion = 0.7, contrast = 1.08 },
})

show:add("MusicNode", "music", {})

local SCENES = {
    { "night_city", "Night City", 0.55 }, { "crystal_cave", "Crystal Cave", 0.75 }, { "gold_rain", "Gold Rain", 0.12 }, { "laser_nave", "Laser Nave", 0.33 },
    { "black_sun", "Black Sun", 0.05 }, { "liquid_chrome", "Liquid Chrome", 0.6 }, { "video_temple", "Video Temple", 0.85 }, { "mandala_machine", "Mandala Machine", 0.92 },
}
local pads, stages = {}, {}
for i, line in ipairs(SCENES) do
    local name, title, hue = line[1], line[2], line[3]
    stages[name] = show:include(name)
    pads[i] = { title, "scene:" .. stages[name], hue = hue }
    show:group(title, "Pad " .. i .. ". Its eight controls are on the faders.", { stages[name], name .. "/controls", name .. "/colors", name .. "/camera" })
end
show:pads(pads)
show:try("In Performance mode, press 1 to 8: every scene waits for the next bar to come in.", stages.night_city, stages.crystal_cave)
show:try("Drop your own track on the window: the eight scenes follow it, no setting needed.", "music")
show:try("Left and Right choose a control, Up and Down push it. Start with Surprise, on the snare.", "black_sun/controls")

if not bbfx.unattended then
    for _, s in ipairs({ { "Ouverture", 8 }, { "Pulse", 8 }, { "Montée", 8 }, { "Plein", 16 }, { "Pause", 8 }, { "Relance", 16 } }) do
        show:section { s[1], bars = s[2], hue = 0.55, scene = s[1] == "Ouverture" and stages.night_city or nil }
    end
    return show:document()
end

-- ── Personne aux commandes ── Une main imaginaire : une scène toutes les huit mesures, des faders qui bougent.
local function hand(scene, control, points) show:curve(scene .. "/controls." .. control, points) end
show:section { "Ouverture", bars = 8, scene = stages.night_city, hue = 0.55 }
show:section { "Pulse", bars = 8, scene = stages.crystal_cave, hue = 0.75, transition = "wipe", beats = 2 }
show:section { "Montée", bars = 8, scene = stages.liquid_chrome, hue = 0.6, transition = "crossfade", beats = 4 }
show:section { "Plein", bars = 8, scene = stages.black_sun, hue = 0.05, transition = "flash", beats = 1 }
show:section { "Plein, suite", bars = 8, scene = stages.laser_nave, hue = 0.33, transition = "glitch", beats = 1 }
show:section { "Pause", bars = 8, scene = stages.gold_rain, hue = 0.12, transition = "crossfade", beats = 4 }
show:section { "Relance", bars = 8, scene = stages.mandala_machine, hue = 0.92, transition = "zoom", beats = 2 }
show:section { "Final", bars = 8, scene = stages.video_temple, hue = 0.85, transition = "flash", beats = 1 }

hand("night_city", "energy", { { 1, 0.1, "smooth" }, { 6, 0.6 } })
hand("night_city", "camera", { { 1, 0.1, "smooth" }, { 8.9, 0.8 } })
hand("night_city", "light", { { 1, 0.15, "smooth" }, { 5, 0.6 } })
hand("crystal_cave", "energy", { { 9, 0.45, "smooth" }, { 16, 0.8 } })
hand("crystal_cave", "color", { { 9, 0, "step" }, { 13, 0.33 } })
hand("liquid_chrome", "deform", { { 17, 0.2, "ease_in" }, { 24.9, 0.9 } })
hand("liquid_chrome", "speed", { { 17, 0.3, "ease_in" }, { 24.9, 0.8 } })
hand("liquid_chrome", "camera", { { 17, 0.1, "smooth" }, { 24.9, 0.5 } })
hand("black_sun", "energy", { { 25, 0.9 } })
hand("black_sun", "surprise", { { 25, 0.6 }, { 28.9, 0.6 }, { 29, 0.9 } })
hand("black_sun", "color", { { 25, 0, "step" }, { 29, 0.33 } })
hand("laser_nave", "density", { { 33, 0.4, "smooth" }, { 40, 1 } })
hand("laser_nave", "energy", { { 33, 0.7, "smooth" }, { 40, 1 } })
hand("laser_nave", "color", { { 33, 0, "step" }, { 37, 0.33 } })
hand("gold_rain", "camera", { { 41, 0.1, "smooth" }, { 48.9, 0.9 } })
hand("gold_rain", "energy", { { 41, 0.25, "smooth" }, { 48.9, 0.6 } })
hand("mandala_machine", "speed", { { 49, 0.4, "smooth" }, { 56.9, 0.8 } })
hand("mandala_machine", "color", { { 49, 0, "step" }, { 53, 0.67 } })
hand("mandala_machine", "energy", { { 49, 0.8 } })
hand("video_temple", "energy", { { 57, 0.9, "smooth" }, { 63, 0.6, "smooth" }, { 64.9, 0.1 } })
hand("video_temple", "surprise", { { 57, 0.5, "smooth" }, { 63, 0.2 } })
hand("video_temple", "light", { { 57, 0.7 }, { 63, 0.7, "smooth" }, { 64.9, 0 } })

return show:document()
