-- Un buste de marbre qui fond comme une bougie.
local fx = require("show").new("Melting Bust", { about = "A marble bust melts like a candle, and comes back" })
fx:knobs { { "Melt", 0.35 }, { "Drips", 0.4 }, { "Kick", 0.3 }, { "Turn", 0.5 } }
fx:add("SceneObjectNode", "bust", { mesh_file = "marble_bust.mesh", scale = { 6, 6, 6 } })
fx:add("DeformNode", "melt", { kind = "melt", speed = 0.25 })
fx:link("bust.entity", "melt.entity")
fx:drive("controls.melt", "melt.amount")
fx:drive("controls.drips", "melt.detail", 16, 1)
fx:drive("controls.kick", "melt.hits", 3)
fx:drive("controls.turn", "bust.rotation.y", 360, -180)
return fx:pack("Deformations", { "deform", "marble", "melt", "surreal" })
