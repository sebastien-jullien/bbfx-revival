-- Une boule d'aiguilles qui respire et se hérisse à chaque coup.
local fx = require("show").new("Sea Urchin", { about = "A ball of needles that bristles with every note" })
fx:knobs { { "Needles", 0.5 }, { "Kick", 0.35 }, { "Spin", 0.3 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.3 })
fx:add("SwarmNode", "urchin", {
    mesh = "cube.mesh", layout = "sphere", count = 1600, size = 30, copy_size = 0.7, copy_height = 3.5, variety = 0.35,
    order = "random", moves = "height", wave = 0.8, wave_repeats = 2, wave_speed = 0.25, material = "Matter/Obsidian", gradient = "movement", glow_moves = 1.5,
})
fx:drive("controls.needles", "urchin.sound", 16)
fx:hit("music.kick", "controls.kick", "urchin.burst", 26)
fx:drive("controls.spin", "urchin.spin_sound", 0.6)
fx:turn("urchin.rotation.y", 9)
fx:colors({ "violet", "acid", "ember", "ocean" }, { main = { "urchin.color" }, accent = { "urchin.second" } })
return fx:pack("Swarms", { "swarm", "spikes", "organic", "kick" })
