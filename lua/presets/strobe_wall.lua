-- Un mur de lampes face au public, qui s'allument avec la caisse claire. Deux éclats par temps au plus.
local fx = require("show").new("Strobe Wall", { about = "A wall of lamps facing the audience: the snare lights it, and a chase runs along it" })
fx:knobs { { "Power", 0.5 }, { "Chase", 0.5 }, { "Speed", 0.4 }, { "Color", 0 } }
fx:add("MusicNode", "music", { snare_fall = 0.22 })
fx:add("LightRigNode", "wall", { layout = "grid", count = 16, position = { 0, 12, -70 }, size = 110, tilt = 90, angle = 9, softness = 0.6, reach = 240, beam = 0.7, chase_width = 0.25, lamp_size = 12, gradient = 0.5 })
fx:hit("music.snare", "controls.power", "wall.power", 9, 0.4)
fx:drive("controls.chase", "wall.chase")
fx:drive("controls.speed", "wall.speed", 2)
fx:colors({ "white", "gold", "neon", "blood" }, { main = { "wall.color" }, accent = { "wall.second" } })
return fx:pack("Light", { "light", "strobe", "snare", "club" })
