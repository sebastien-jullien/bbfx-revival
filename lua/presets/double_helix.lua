-- Deux brins de perles enroulés l'un autour de l'autre, qui se referment en anneau.
local fx = require("show").new("Double Helix", { about = "Two strands of glossy beads wound around each other, swelling with the music" })
fx:knobs { { "Sound", 0.5 }, { "Ring", 0 }, { "Twist", 0.4 }, { "Color", 0 } }
for i, name in ipairs { "first strand", "second strand" } do
    fx:add("SwarmNode", name, {
        mesh = "sphere.mesh", layout = "helix", second_layout = "ring", count = 150, size = 42, length = 104, turns = 2, copy_size = 4, variety = 0.1, rotation = { 0, i * 180, 0 },
        order = "one by one", moves = "size", wave = 0.7, wave_repeats = 5, wave_speed = 0.5, material = "Matter/Pearl",
    })
    fx:drive("controls.sound", name .. ".sound", 6)
    fx:drive("controls.ring", name .. ".passage")
    fx:drive("controls.twist", name .. ".turns", 3, 0.8)
end
fx:colors({ "candy", "ocean", "gold", "aurora" }, { main = { "first strand.color" }, accent = { "second strand.color" } })
return fx:pack("Swarms", { "swarm", "helix", "beads", "spiral" })
