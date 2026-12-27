-- Deux cent mille étoiles qui tournent autour d'un cœur brillant.
local fx = require("show").new("Spiral Galaxy", { about = "Two hundred thousand stars turning around a bright heart" })
fx:knobs { { "Swirl", 0.4 }, { "Sound", 0.3 }, { "Brightness", 0.4 }, { "Color", 0 } }
fx:add("GpuParticleNode", "stars", {
    count = 200000, birth = "spiral", birth_size = 130, life = 5, speed = 0.8, rotation = { 38, 0, 14 }, pull = 1.5, flow = 1.5, flow_size = 22, drag = 0.8,
    grain = 0.17, look = "light", color_by = "age", opacity = 0.4,
})
fx:drive("controls.swirl", "stars.swirl", 16)
fx:drive("controls.sound", "stars.sound", 4)
fx:drive("controls.brightness", "stars.glow", 3, 0.2)
fx:colors({ "violet", "ice", "sunset", "aurora" }, { main = { "stars.color" }, accent = { "stars.second" } })
return fx:pack("Particles", { "particles", "space", "galaxy", "swirl" })
