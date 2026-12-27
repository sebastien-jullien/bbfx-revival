-- Des gouttes de mercure qui se rejoignent et se séparent.
local fx = require("show").new("Mercury Drops", { about = "Drops of liquid metal that melt into each other with the bass" })
fx:knobs { { "Melt", 0.35 }, { "Sound", 0.4 }, { "Kick", 0.4 }, { "Speed", 0.3 }, { "Color", 0 } }
fx:add("SculptNode", "drops", { shape = "drops", size = 96, form = 0.08, detail = 0.7, material = "Matter/Chrome", gradient = 0.25 })
fx:drive("controls.melt", "drops.melting", 0.8)
fx:drive("controls.sound", "drops.sound", 2)
fx:drive("controls.kick", "drops.hits")
fx:drive("controls.speed", "drops.speed", 3)
fx:colors({ "steel", "gold", "neon", "rose" }, { main = {}, accent = { "drops.second" } })
return fx:pack("Sculpted Shapes", { "sculpt", "liquid", "metal", "organic" })
