-- Une couronne de lampes qui tourne au-dessus de la scène.
local fx = require("show").new("Halo Ring", { about = "A crown of lamps over the scene; the light runs around it" })
fx:knobs { { "Power", 0.5 }, { "Run", 0.7 }, { "Speed", 0.3 }, { "Lean", 0.35 }, { "Kick", 0.4 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("LightRigNode", "halo", { layout = "circle", count = 16, position = { 0, 58, 0 }, size = 90, angle = 16, softness = 0.6, reach = 240, beam = 1.6, chase_width = 0.45, lamp_size = 4, gradient = 1 })
fx:swell("controls.power", "halo.power", 12, 0, "music.kick", "controls.kick", 14)
fx:drive("controls.run", "halo.chase")
fx:drive("controls.speed", "halo.speed", 1)
fx:drive("controls.lean", "halo.tilt", 90, -30)
fx:colors({ "gold", "ice", "candy", "aurora" }, { main = { "halo.color" }, accent = { "halo.second" } })
return fx:pack("Light", { "light", "ring", "crown", "chase" })
