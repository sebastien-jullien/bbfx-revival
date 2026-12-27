-- Un couloir de barres lumineuses parcouru par une onde calée sur le tempo.
local fx = require("show").new("Neon Corridor", { about = "A tunnel of light bars with a wave racing through it on the beat" })
fx:knobs { { "Rush", 0.5 }, { "Sound", 0.4 }, { "Width", 0.35 }, { "Color", 0 } }
fx:add("SwarmNode", "corridor", {
    mesh = "brick.mesh", layout = "tunnel", count = 1920, columns = 40, size = 90, length = 520, copy_size = 1.5, copy_height = 1, position = { 0, 0, -150 },
    order = "rows", moves = "height", wave = 3, wave_repeats = 5, material = "Matter/Neon Cyan", gradient = "movement", glow = 0.05, glow_moves = 0.9,
})
fx:drive("controls.rush", "corridor.wave_speed", 2)
fx:drive("controls.sound", "corridor.sound", 14)
fx:drive("controls.width", "corridor.size", 140, 60)
fx:turn("corridor.rotation.z", 5.625)
fx:colors({ "neon", "ember", "acid", "violet" }, { main = { "corridor.color" }, accent = { "corridor.second" } })
return fx:pack("Swarms", { "swarm", "tunnel", "neon", "speed" })
