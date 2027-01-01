-- La vidéo jouée comme un instrument : la caisse claire la fait repartir ailleurs, le charleston la hache.
local fx = require("show").new("Beat Scratch", { about = "The snare makes the video jump, the hi-hat chops it. A curved screen shows it" })
fx:knobs { { "Light", 0.5 }, { "Jump To", 0.4 }, { "Chop", 0 }, { "Length", 0.4 } }
fx:add("MusicNode", "music", { hat_fall = 0.2 })
fx:add("TheoraClipNode", "video", { filename = "resources/pack/video/stripes.ogg", quantize = "none", screen = "diodes", screen_lines = 220 })
fx:add("SceneObjectNode", "screen", { mesh_file = "curved_screen.mesh", picture_part = 2, scale = { 11, 11, 11 } })
fx:link("video.material_ready", "screen.material_source")
fx:link("music.snare", "video.jump")
fx:link("controls.jump_to", "video.jump_to")
fx:hit("music.hat", "controls.chop", "video.repeat", 2)
fx:drive("controls.length", "video.repeat_beats", 1, 0.0625)
fx:drive("controls.light", "screen.screen", 4, 0.3)
return fx:pack("Video", { "video", "scratch", "beat", "screen" })
