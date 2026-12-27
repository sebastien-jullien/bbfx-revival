-- Un kaléidoscope qui tourne et zoome avec la grosse caisse.
local fx = require("show").new("Kaleidoscope Drop", { about = "The whole picture folds into a mandala that breathes with the kick" })
fx:knobs { { "Segments", 0.35 }, { "Zoom", 0.3 }, { "Kick", 0.4 } }
fx:add("MusicNode", "music", { kick_fall = 0.35 })
fx:add("PostProcessNode", "mandala", { compositor = "Kaleidoscope" })
fx:drive("controls.segments", "mandala.segments", 14, 2)
fx:add("MixerNode", "zoom", { mode = 3 })
fx:drive("controls.zoom", "zoom.in_1", 1.6, 0.4)
fx:hit("music.kick", "controls.kick", "zoom.in_2", 0.8)
fx:link("zoom.out", "mandala.zoom")
return fx:pack("Picture", { "picture", "kaleidoscope", "mandala", "kick" })
