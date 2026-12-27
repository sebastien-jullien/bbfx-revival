-- Un corail qui respire au fond de l'eau.
local fx = require("show").new("Breathing Coral", { about = "A coral that opens and closes slowly, lit from its depths" })
fx:knobs { { "Open", 0.5 }, { "Detail", 0.3 }, { "Sound", 0.5 }, { "Glow", 0.35 }, { "Color", 0 } }
fx:add("SculptNode", "coral", { shape = "coral", size = 100, speed = 0.5, material = "Matter/White Ceramic", gradient = 1 })
fx:drive("controls.open", "coral.form")
fx:drive("controls.detail", "coral.detail")
fx:drive("controls.sound", "coral.sound", 2)
fx:drive("controls.glow", "coral.glow", 0.8, 0.05)
fx:turn("coral.rotation.y", 5.625)
fx:colors({ "rose", "ocean", "violet", "gold" }, { main = { "coral.second" } })
return fx:pack("Sculpted Shapes", { "sculpt", "coral", "organic", "calm" })
