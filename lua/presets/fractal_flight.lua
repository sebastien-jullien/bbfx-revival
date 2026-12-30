-- Un vol au fond d'un canyon fractal.
local fx = require("show").new("Fractal Flight", { about = "A flight along the bottom of a canyon that repeats itself down to the smallest stone" })
fx:knobs { { "Speed", 0.35 }, { "Walls", 0.5 }, { "Detail", 0.6 }, { "Light", 0.5 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.3 })
fx:add("WorldNode", "canyon", { world = "canyon", size = 80, bend = 0.6, bend_length = 10, sight = 12, material = "BBFx/PlainMatter", color = { 0.7, 0.66, 0.62 }, mix = 0.8 })
fx:add("LightNode", "lamp", { light_type = "point", position = { 0, 10, 40 }, reach = 420 })
fx:drive("controls.speed", "canyon.speed", 1.8)
fx:drive("controls.walls", "canyon.form", 1)
fx:drive("controls.detail", "canyon.detail", 1)
fx:swell("controls.light", "lamp.power", 7, 0.3, "music.kick", "controls.kick", 6)
fx:drive("controls.light", "canyon.shine", 1.6)
fx:drive("controls.kick", "canyon.runs", 6)
fx:colors({ "ember", "aurora", "neon", "gold" }, { main = { "canyon.lights", "canyon.runner" }, accent = { "lamp.diffuse", "canyon.second" } })
return fx:pack("Worlds", { "canyon", "fractal", "flight", "rock" })
