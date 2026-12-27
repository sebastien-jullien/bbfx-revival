-- Un coup de zoom flou sur chaque grosse caisse.
local fx = require("show").new("Zoom Hit", { about = "Every kick pulls the picture towards the audience" })
fx:knobs { { "Force", 0.5 }, { "Left Right", 0.5 }, { "Up Down", 0.5 } }
fx:add("MusicNode", "music", { kick_fall = 0.28 })
fx:add("PostProcessNode", "zoom", { compositor = "RadialBlur" })
fx:hit("music.kick", "controls.force", "zoom.intensity", 160)
fx:link("controls.left_right", "zoom.center_x")
fx:link("controls.up_down", "zoom.center_y")
return fx:pack("Picture", { "picture", "zoom", "kick", "blur" })
