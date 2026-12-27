-- Un mot écrit en étincelles, que la musique défait et refait.
local fx = require("show").new("Word of Sparks", { about = "A word written in sparks. Change 'words' to write your own" })
fx:knobs { { "Hold", 0.8 }, { "Flow", 0.25 }, { "Size", 0.4 }, { "Color", 0 } }
fx:add("MusicNode", "music")
fx:add("GpuParticleNode", "word", {
    count = 140000, birth = "shape", shape = "text", words = "BBFX", shape_size = 90, life = 3, speed = 1, flow_size = 18, drag = 2,
    blow_force = 45, grain = 0.24, trail = 0.02, look = "light", color_by = "chance", glow = 2.6, opacity = 0.85,
})
fx:link("music.kick", "word.blow")
fx:drive("controls.hold", "word.hold")
fx:drive("controls.flow", "word.flow", 40)
fx:drive("controls.size", "word.shape_size", 130, 40)
fx:colors({ "gold", "neon", "ember", "ice" }, { main = { "word.color" }, accent = { "word.second" } })
return fx:pack("Particles", { "particles", "text", "sparks", "title" })
