-- Un nuage de cristaux de glace que chaque coup de grosse caisse fait voler.
local fx = require("show").new("Crystal Storm", { about = "Ice crystals hang in the air; the kick throws them outwards" })
fx:knobs { { "Blow", 0.5 }, { "Tumble", 0.3 }, { "Size", 0.35 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.35 })
fx:add("SwarmNode", "storm", {
    mesh = "brilliant.mesh", layout = "cloud", count = 900, size = 110, copy_size = 3, variety = 0.75, order = "random", moves = "size",
    sound = 2, spin = 0.06, spin_offset = 1, noise = 0.4, material = "Matter/Chrome", gradient = "order", glow = 0.05, glow_moves = 0.8,
})
fx:hit("music.kick", "controls.blow", "storm.burst", 70)
fx:drive("controls.tumble", "storm.spin", 0.5)
fx:drive("controls.size", "storm.copy_size", 7, 1)
fx:turn("storm.rotation.y", 4)
fx:colors({ "ice", "violet", "rose", "gold" }, { main = { "storm.color" }, accent = { "storm.second" } })
return fx:pack("Swarms", { "swarm", "crystal", "ice", "explosion" })
