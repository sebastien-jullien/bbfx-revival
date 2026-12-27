-- Une boule d'étincelles qui éclate à chaque grosse caisse.
local fx = require("show").new("Kick Burst", { about = "A ball of sparks that blows up on every kick drum" })
fx:knobs { { "Force", 0.45 }, { "Trails", 0.4 }, { "Gravity", 0.2 }, { "Color", 0 } }
fx:add("MusicNode", "music")
fx:add("GpuParticleNode", "sparks", {
    count = 90000, birth = "sphere", birth_size = 14, life = 1.8, speed = 6, flow = 10, flow_size = 22, drag = 1.6, pull = 2,
    grain = 0.24, look = "light", color_by = "speed", glow = 1.3, opacity = 0.6,
})
fx:link("music.kick", "sparks.blow")
fx:drive("controls.force", "sparks.blow_force", 200, 10)
fx:drive("controls.trails", "sparks.trail", 0.12)
fx:drive("controls.gravity", "sparks.gravity", 60)
fx:colors({ "ember", "ice", "neon", "acid" }, { main = { "sparks.color" }, accent = { "sparks.second" } })
return fx:pack("Particles", { "particles", "kick", "explosion", "sparks" })
