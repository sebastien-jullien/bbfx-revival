-- Une vieille cassette vidéo.
local fx = require("show").new("Analog Tape", { about = "An old video tape: bleeding colors, noise and tracking errors on the kick" })
fx:knobs { { "Noise", 0.3 }, { "Bleed", 0.4 }, { "Tracking", 0.4 } }
fx:add("MusicNode", "music", { kick_fall = 0.2 })
fx:add("PostProcessNode", "tape", { compositor = "VHS" })
fx:drive("controls.noise", "tape.noise_amount", 0.5)
fx:drive("controls.bleed", "tape.color_bleed", 4)
fx:hit("music.kick", "controls.tracking", "tape.tracking", 6, 0.2)
return fx:pack("Picture", { "picture", "tape", "retro", "analog" })
