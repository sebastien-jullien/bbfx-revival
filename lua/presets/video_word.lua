-- Un mot rempli de vidéo.
local fx = require("show").new("Video Word", { about = "A giant word used as a window on a video" })
fx:knobs { { "Light", 0.5 }, { "Sway", 0.3 }, { "Break Up", 0 }, { "Size", 0.45 }, { "Kick", 0.4 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TheoraClipNode", "video", { filename = "resources/pack/video/lava.ogg" })
fx:add("TextNode", "word", { text = "LIVE", size = 30, depth = 0.5, material = "Matter/Matte Black", wave_speed = 0.25 })
fx:link("video.material_ready", "word.material_source")
fx:swell("controls.light", "word.screen", 4, 0.2, "music.kick", "controls.kick", 5)
fx:drive("controls.sway", "word.sway", 60)
fx:drive("controls.break_up", "word.burst", 18)
fx:drive("controls.size", "word.size", 50, 8)
return fx:pack("Ribbons and Text", { "text", "video", "word", "title" })
