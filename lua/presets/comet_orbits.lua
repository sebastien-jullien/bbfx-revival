-- Des comètes en orbite serrée.
local fx = require("show").new("Comet Orbits", { about = "Comets race around each other and leave long tails" })
fx:knobs { { "Speed", 0.4 }, { "Tails", 0.3 }, { "Spread", 0.5 }, { "Sound", 0.4 }, { "Color", 0 } }
fx:add("RibbonNode", "comets", { path = "orbit", count = 18, size = 84, width = 1.6, taper = 1, opacity = 0.9, glow = 2.6 })
fx:drive("controls.speed", "comets.speed", 1.5)
fx:drive("controls.tails", "comets.length", 5, 0.2)
fx:drive("controls.spread", "comets.spread", 1.6, 0.05)
fx:drive("controls.sound", "comets.sound", 3)
fx:colors({ "ice", "ember", "neon", "acid" }, { main = { "comets.color" }, accent = { "comets.second" } })
return fx:pack("Ribbons and Text", { "ribbons", "orbit", "comet", "speed" })
