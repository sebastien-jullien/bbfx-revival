-- Une fumée épaisse qui se tord et s'éclaire de l'intérieur.
local fx = require("show").new("Living Smoke", { about = "Thick smoke that curls, rises and catches color" })
fx:knobs { { "Curl", 0.4 }, { "Rise", 0.35 }, { "Thickness", 0.35 }, { "Color", 0 } }
fx:add("MusicNode", "music")
fx:add("GpuParticleNode", "smoke", {
    count = 60000, birth = "disc", birth_size = 60, position = { 0, -46, 0 }, life = 4, speed = 7, flow_size = 34, flow_speed = 0.5, drag = 0.6,
    blow_force = 10, grain = 5, look = "dust", color_by = "age", glow = 1,
})
fx:link("music.kick", "smoke.blow")
fx:drive("controls.curl", "smoke.flow", 50)
fx:drive("controls.rise", "smoke.gravity", -70)
fx:drive("controls.thickness", "smoke.opacity", 0.1, 0.01)
fx:colors({ "violet", "ember", "ocean", "white" }, { main = { "smoke.color" }, accent = { "smoke.second" } })
return fx:pack("Particles", { "particles", "smoke", "organic", "calm" })
