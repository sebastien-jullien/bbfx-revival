-- Une planète de vidéo dont la surface se soulève avec le son.
local fx = require("show").new("Video Planet", { about = "The video wraps a globe whose surface swells with the sound" })
fx:knobs { { "Light", 0.45 }, { "Swell", 0.4 }, { "Repeat", 0.1 }, { "Kick", 0.4 } }
fx:add("TheoraClipNode", "video", { filename = "resources/pack/video/lava.ogg" })
fx:add("SceneObjectNode", "globe", { mesh_file = "geosphere8000.mesh", picture_place = "wrapped" })
fx:link("video.material_ready", "globe.material_source")
fx:add("DeformNode", "swell", { kind = "breathe", amount = 0.1, detail = 5 })
fx:link("globe.entity", "swell.entity")
fx:drive("controls.light", "globe.screen", 3, 0.2)
fx:drive("controls.swell", "swell.sound", 2.5)
fx:drive("controls.repeat", "globe.picture_repeat", 6, 0.6)
fx:drive("controls.kick", "swell.hits", 2.5)
fx:turn("globe.rotation.y", 11.25)
return fx:pack("Video", { "video", "sphere", "planet", "object" })
