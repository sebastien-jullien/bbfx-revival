-- Un nœud de soie parcouru de grains de lumière.
local fx = require("show").new("Silk Knot", { about = "A knot of silk with grains of light running along it" })
fx:knobs { { "Speed", 0.25 }, { "Width", 0.35 }, { "Grains", 0.7 }, { "Sound", 0.3 }, { "Color", 0 } }
fx:add("RibbonNode", "silk", { path = "knot", count = 28, size = 84, spread = 0.3, length = 6, taper = 0.5, opacity = 0.45, glow = 0.7 })
fx:drive("controls.speed", "silk.speed", 0.6)
fx:drive("controls.width", "silk.width", 1.6, 0.08)
fx:drive("controls.grains", "silk.pulse")
fx:drive("controls.sound", "silk.sound", 4)
fx:turn("silk.rotation.y", 11.25)
fx:colors({ "candy", "gold", "ocean", "violet" }, { main = { "silk.color" }, accent = { "silk.second" } })
return fx:pack("Ribbons and Text", { "ribbons", "knot", "silk", "abstract" })
