-- Une nef relevée en points : une onde la balaie et la défait un instant.
local fx = require("show").new("Scanned Nave", { about = "A nave drawn in points. A wave sweeps through it and pulls it apart for a moment" })
fx:knobs { { "Undone", 0 }, { "Size", 0.4 }, { "Glow", 0.5 }, { "Sound", 0.4 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.6 })
fx:add("GpuParticleNode", "nave", { count = 300000, shape = "cloud", cloud = "resources/pack/clouds/nave.ply", birth = "shape", shape_size = 320, hold = 1, life = 0, speed = 0, flow = 2, flow_size = 60, look = "points", opacity = 1, undo_as = "wind", drag = 3 })
fx:swell("controls.undone", "nave.undo", 1, 0, "music.kick", "controls.kick", 0.5)
fx:drive("controls.size", "nave.point_size", 4, 1)
fx:drive("controls.glow", "nave.glow", 1.6, 0.1)
fx:drive("controls.sound", "nave.sound", 2)
fx:colors({ "gold", "ice", "neon", "aurora" }, { main = { "nave.color" }, accent = { "nave.second" } })
return fx:pack("Point Clouds", { "points", "scan", "church", "wave" })
