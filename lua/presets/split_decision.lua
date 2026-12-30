-- Le tunnel se divise, et la musique choisit la branche : les graves à gauche, les aigus à droite.
local fx = require("show").new("Split Decision", { about = "The tunnel keeps dividing and the music picks the way: bass to the left, treble to the right" })
fx:knobs { { "Speed", 0.45 }, { "Forks", 0.6 }, { "Shape", 0 }, { "Light", 0.5 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TunnelNode", "tube", { section = "hexagon", second_section = "star", size = 110, ring = 34, length = 38, path = "chance", bend = 0.5, bend_length = 18, fork_by = "music", slabs = "whole picture", slabs_around = 6, gap = 0.05, material = "Matter/Black Mirror" })
fx:add("LightNode", "torch", { light_type = "point", reach = 240 })
for _, axis in ipairs({ "x", "y", "z" }) do fx:link("tube.ahead." .. axis, "torch.position." .. axis) end
fx:drive("controls.speed", "tube.speed", 6, 0.4)
fx:drive("controls.forks", "tube.fork_every", -72, 96)
fx:drive("controls.shape", "tube.passage", 1)
fx:swell("controls.light", "tube.joints", 5, 0.3, "music.kick", "controls.kick", 4)
fx:drive("controls.light", "torch.power", 10)
fx:drive("controls.kick", "tube.runs", 8)
fx:colors({ "neon", "acid", "ember", "violet" }, { main = { "tube.color" }, accent = { "tube.second", "torch.diffuse" } })
return fx:pack("Tunnels", { "tunnel", "fork", "neon", "travel" })
