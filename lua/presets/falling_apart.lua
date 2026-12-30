-- Un buste s'effondre en grains au début de chaque mesure, et se relève.
local fx = require("show").new("Falling Apart", { about = "A marble bust collapses into grains at the start of every bar, then stands up again" })
fx:knobs { { "Fall", 0.8 }, { "Grains", 0.35 }, { "Glow", 0.4 }, { "Wind", 0 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("BeatTriggerNode", "bar", { subdivision = "bar", attack = 0.05, decay = 0.7 })
fx:add("LightNode", "lamp", { light_type = "point", position = { 90, 70, 110 }, power = 5, reach = 400 })
fx:add("GpuParticleNode", "bust", { count = 220000, shape = "model", model = "marble_bust.mesh", birth = "shape", shape_size = 105, life = 0, speed = 0, hold = 14, flow_size = 30, look = "beads", trail = 0.02, undo_as = "fall", drag = 3, color_by = "speed" })
fx:hit("bar.envelope", "controls.fall", "bust.undo", 1)
fx:drive("controls.grains", "bust.grain", 0.5, 0.12)
fx:swell("controls.glow", "bust.glow", 2, 0.05, "music.kick", "controls.kick", 1.6)
fx:drive("controls.wind", "bust.flow", 25)
fx:colors({ "white", "ember", "ice", "gold" }, { main = { "bust.color" }, accent = { "bust.second" } })
return fx:pack("Point Clouds", { "points", "bust", "collapse", "grains" })
