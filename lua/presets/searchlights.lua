-- Quatre poursuites qui balaient la nuit et se croisent sur la scène.
local fx = require("show").new("Searchlights", { about = "Strong beams rise from the ground, sweep the night and cross" })
fx:knobs { { "Power", 0.5 }, { "Sweep", 0.55 }, { "Speed", 0.25 }, { "Width", 0.25 }, { "Kick", 0.4 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("LightRigNode", "beams", { layout = "line", count = 6, position = { 0, -28, -64 }, size = 190, tilt = 165, softness = 0.3, reach = 420, beam = 2.4, spread = 1.7, gradient = 0.7, lamp_size = 5 })
fx:swell("controls.power", "beams.power", 12, 0, "music.kick", "controls.kick", 14)
fx:drive("controls.sweep", "beams.sweep", 60)
fx:drive("controls.speed", "beams.speed", 1)
fx:drive("controls.width", "beams.angle", 24, 2)
fx:colors({ "white", "ocean", "sunset", "acid" }, { main = { "beams.color" }, accent = { "beams.second" } })
return fx:pack("Light", { "light", "searchlight", "night", "beams" })
