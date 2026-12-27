-- Une statue faite de perles d'or, qui se défait en nuage et se refait.
local fx = require("show").new("Golden Swarm", { about = "A statue made of golden beads that dissolves into a cloud and comes back" })
fx:knobs { { "Dissolve", 0 }, { "Sound", 0.35 }, { "Beads", 0.3 }, { "Color", 0 } }
fx:add("SwarmNode", "statue", {
    mesh = "brick.mesh", layout = "model", second_layout = "cloud", surface = "horse_head.mesh", count = 14000, size = 78, copy_size = 0.95, variety = 0.4,
    order = "rows", moves = "size", noise = 0.5, noise_speed = 0.5, material = "Matter/Gold", gradient = "movement",
})
fx:drive("controls.dissolve", "statue.passage")
fx:drive("controls.sound", "statue.sound", 5)
fx:drive("controls.beads", "statue.copy_size", 2.6, 0.4)
fx:turn("statue.rotation.y", 11.25)
fx:colors({ "gold", "copper", "ice", "candy" }, { main = { "statue.color" }, accent = { "statue.second" } })
return fx:pack("Swarms", { "swarm", "statue", "gold", "dissolve" })
