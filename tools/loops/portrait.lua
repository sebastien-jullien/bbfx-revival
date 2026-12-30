-- portrait.lua — la boucle « portrait » : un buste de marbre qui tourne la tête, seul dans le noir.
--
-- Copier ce fichier dans lua/shows, puis :
--   bbfx-studio --render portrait portrait.mp4 --size 1280x720 --fps 30
--   ffmpeg -i portrait.mp4 -t 8 -vf hqdn3d=7:5:4:4 -f rawvideo -pix_fmt yuv420p - | loops --write resources/pack/video/portrait.ogg 1280 720 30
--
-- Huit secondes, sans raccord : la tête va d'un côté, revient, et repart.
--
-- Auteur : Sébastien Jullien

local show = require("show").new("Portrait", {
    bpm = 120, about = "The marble bust turns its head in the dark",
    look = { exposure = 1.9, bloom = 0.0, vignette = 0.0, grain = 0.0, occlusion = 0.9, contrast = 1.25, saturation = 0.0 },
})
local room = show:scene("room")
room:add("EnvironmentNode", "dark", { surroundings = "studio_softbox", strength = 0.02, ambient = { 0, 0, 0 } })
room:add("SceneObjectNode", "bust", { mesh_file = "marble_bust.mesh", scale = { 11, 11, 11 }, position = { 0, -33, 0 } })
room:add("LightNode", "key", { light_type = "directional", direction = { -0.72, -0.42, -0.55 }, diffuse = { 1, 1, 1 }, power = 3.8, reach = 900, shadow = true })
room:add("LightNode", "rim", { light_type = "directional", direction = { 0.85, -0.1, 0.5 }, diffuse = { 1, 1, 1 }, power = 1.6, reach = 900 })
show:curve("bust.rotation.y", { { 1, -50, "smooth" }, { 3, 50, "smooth" }, { 5, -50 } })
room:add("ShotNode", "face", { kind = "fixed", from = { 0, 4, 210 }, look = { 0, -2, 0 }, lens = 21, avoid = false })
show:section { "Tour", bars = 4, scene = "room", hue = 0, shots = { { "face" } } }
return show:document()
