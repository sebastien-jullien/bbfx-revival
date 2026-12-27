-- Un astre noir hérissé de pointes.
local fx = require("show").new("Black Star", { about = "A dark star whose spikes shoot out with the drums" })
fx:knobs { { "Spikes", 0.5 }, { "Sound", 0.5 }, { "Kick", 0.6 }, { "Glow", 0.4 }, { "Color", 0 } }
fx:add("SculptNode", "star", { shape = "spikes", size = 70, detail = 0.55, speed = 0.5, material = "Matter/Obsidian", gradient = 0.55 })
fx:drive("controls.spikes", "star.form")
fx:drive("controls.sound", "star.sound", 2)
fx:drive("controls.kick", "star.hits")
fx:drive("controls.glow", "star.glow", 4, 0.4)
fx:turn("star.rotation.y", 11.25)
fx:colors({ "ember", "violet", "ice", "acid" }, { accent = { "star.second" } })
return fx:pack("Sculpted Shapes", { "sculpt", "spikes", "dark", "kick" })
