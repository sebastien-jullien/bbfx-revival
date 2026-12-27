-- Un éventail de rayons fins comme des lasers.
local fx = require("show").new("Laser Fan", { about = "Thin beams that open and close like a fan, one lamp after the other" })
fx:knobs { { "Power", 0.5 }, { "Open", 0.6 }, { "Speed", 0.4 }, { "Chase", 0.4 }, { "Kick", 0.4 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("LightRigNode", "lasers", { layout = "line", count = 16, position = { 0, 4, -80 }, size = 10, tilt = 96, angle = 1.6, softness = 0.1, reach = 420, beam = 4, sweep = 16, gradient = 0.6, chase_width = 0.4, lamp_size = 1.2 })
fx:swell("controls.power", "lasers.power", 10, 0, "music.kick", "controls.kick", 12)
fx:drive("controls.open", "lasers.fan", 118)
fx:drive("controls.speed", "lasers.speed", 1)
fx:drive("controls.chase", "lasers.chase")
fx:colors({ "acid", "neon", "blood", "ice" }, { main = { "lasers.color" }, accent = { "lasers.second" } })
return fx:pack("Light", { "light", "laser", "club", "beams" })
