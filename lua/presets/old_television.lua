-- Un vieux téléviseur : seul l'écran montre la vidéo.
local fx = require("show").new("Old Television", { about = "A fifties television set. The video plays on its tube only" })
fx:knobs { { "Light", 0.5 }, { "Lines", 0.35 }, { "Jolt", 0.4 }, { "Turn", 0.5 } }
fx:add("MusicNode", "music", { kick_fall = 0.2 })
fx:add("TheoraClipNode", "video", { filename = "resources/pack/video/sunset_grid.ogg", screen = "tube" })
fx:add("SceneObjectNode", "television", { mesh_file = "crt_tv.mesh", picture_part = 4, scale = { 9, 9, 9 } })
fx:link("video.material_ready", "television.material_source")
fx:drive("controls.light", "television.screen", 4, 0.3)
fx:drive("controls.lines", "video.screen_lines", 400, 60)
fx:hit("music.kick", "controls.jolt", "television.rotation.z", 14)
fx:drive("controls.turn", "television.rotation.y", 120, -60)
return fx:pack("Video", { "video", "television", "retro", "object" })
