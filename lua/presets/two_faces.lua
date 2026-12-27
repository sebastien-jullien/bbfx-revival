-- Deux statues en poussière d'étoiles : l'une devient l'autre.
local fx = require("show").new("Two Faces", { about = "A bust made of dust turns into another sculpture, grain by grain" })
fx:knobs { { "Passage", 0 }, { "Hold", 0.85 }, { "Flow", 0.15 }, { "Color", 0 } }
fx:add("MusicNode", "music")
fx:add("GpuParticleNode", "dust", {
    count = 220000, birth = "shape", shape = "model", second_shape = "model", model = "marble_bust.mesh", second_model = "lion_head.mesh", shape_size = 74, life = 5, speed = 0.4,
    flow_size = 16, drag = 2.2, blow_force = 26, grain = 0.17, look = "light", color_by = "shape", glow = 1.1, opacity = 0.6, sound = 0.8,
})
fx:link("music.kick", "dust.blow")
fx:drive("controls.passage", "dust.passage")
fx:drive("controls.hold", "dust.hold")
fx:drive("controls.flow", "dust.flow", 50)
fx:turn("dust.rotation.y", 11.25)
fx:colors({ "white", "ice", "gold", "neon" }, { main = { "dust.color" }, accent = { "dust.second" } })
return fx:pack("Particles", { "particles", "statue", "morph", "dust" })
