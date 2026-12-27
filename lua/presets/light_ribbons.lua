-- Des rubans de lumière qui dérivent comme une aurore.
local fx = require("show").new("Light Ribbons", { about = "Ribbons of light drift through the air, each widening with its own note" })
fx:knobs { { "Speed", 0.3 }, { "Sound", 0.4 }, { "Length", 0.4 }, { "Spread", 0.4 }, { "Color", 0 } }
fx:add("RibbonNode", "ribbons", { path = "drift", count = 24, size = 80, width = 1.1, opacity = 0.75, glow = 1.6, pulse = 0.3 })
fx:drive("controls.speed", "ribbons.speed", 1)
fx:drive("controls.sound", "ribbons.sound", 4)
fx:drive("controls.length", "ribbons.length", 10, 0.3)
fx:drive("controls.spread", "ribbons.spread", 1.4, 0.02)
fx:colors({ "aurora", "sunset", "neon", "ice" }, { main = { "ribbons.color" }, accent = { "ribbons.second" } })
return fx:pack("Ribbons and Text", { "ribbons", "light", "calm", "aurora" })
