-- Un rayon qui passe par une rosace et dessine ses pétales sur la scène.
local fx = require("show").new("Rose Light", { about = "One wide beam cut by a stained-glass pattern, full of dust" })
fx:knobs { { "Power", 0.5 }, { "Beam", 0.5 }, { "Width", 0.4 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("LightNode", "sun", { light_type = "spot", position = { 46, 92, 58 }, direction = { -0.42, -0.78, -0.46 }, softness = 0.2, reach = 320, pattern = "rose", shadow = true })
fx:add("FogNode", "dust", { dust = 1.6 })
fx:swell("controls.power", "sun.power", 16, 0, "music.kick", "controls.kick", 20)
fx:drive("controls.beam", "sun.beam", 3)
fx:drive("controls.width", "sun.angle", 60, 12)
fx:colors({ "gold", "ice", "rose", "violet" }, { main = { "sun.diffuse" } })
return fx:pack("Light", { "light", "pattern", "stained glass", "dust" })
