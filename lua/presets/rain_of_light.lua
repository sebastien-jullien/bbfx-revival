-- Une pluie de traits de lumière.
local fx = require("show").new("Rain of Light", { about = "Streaks of light fall from the sky, heavier with the music" })
fx:knobs { { "Fall", 0.45 }, { "Streaks", 0.4 }, { "Wind", 0.15 }, { "Color", 0 } }
fx:add("GpuParticleNode", "rain", {
    count = 60000, birth = "box", birth_size = 170, position = { 0, 20, 0 }, life = 3.5, speed = 0, flow_size = 60, drag = 0.35,
    grain = 0.17, look = "light", color_by = "chance", glow = 1.5, opacity = 0.6, sound = 1.5,
})
fx:drive("controls.fall", "rain.gravity", 80, 4)
fx:drive("controls.streaks", "rain.trail", 0.2, 0.01)
fx:drive("controls.wind", "rain.flow", 60)
fx:colors({ "ice", "acid", "rose", "white" }, { main = { "rain.color" }, accent = { "rain.second" } })
return fx:pack("Particles", { "particles", "rain", "light", "calm" })
