-- Une pierre taillée dont les facettes glissent.
local fx = require("show").new("Living Gem", { about = "A cut stone that keeps being cut again, facet after facet" })
fx:knobs { { "Cut", 0.4 }, { "Sound", 0.4 }, { "Kick", 0.4 }, { "Glow", 0.3 }, { "Color", 0 } }
fx:add("SculptNode", "gem", { shape = "gem", size = 84, detail = 0.3, speed = 0.5, material = "Matter/Ruby Glass", gradient = 0.7 })
fx:drive("controls.cut", "gem.form")
fx:drive("controls.sound", "gem.sound", 2)
fx:drive("controls.kick", "gem.hits")
fx:drive("controls.glow", "gem.glow", 4, 0.4)
fx:turn("gem.rotation.y", 22.5)
fx:colors({ "blood", "ice", "acid", "violet" }, { accent = { "gem.second" } })
return fx:pack("Sculpted Shapes", { "sculpt", "gem", "glass", "facets" })
