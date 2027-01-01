-- Un cercle de lyres au-dessus du sujet : ses rayons se referment sur lui comme une cage, ou s'ouvrent en couronne.
-- Une vague de lumière fait le tour du cercle, et la grosse caisse élargit les rayons.
local fx = require("show").new("Light Halo", { about = "A turning ring of moving heads above the subject: its beams close on it like a cage or open like a crown, and widen on the kick" })
fx:knobs { { "Power", 0.85 }, { "Open", 0.25 }, { "Twist", 0.4 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.3 })
fx:add("TrussNode", "ring", { shape = "circle", length = 3.6, position = { 0, 60, -10 }, finish = "black" })
fx:add("LightPatternNode", "round", { pattern = "wave", grain = "fixture", direction = "one after the other", number = 2, speed = 0.25, size = 0.5, tail = 0.6, level = 0.8 })
fx:add("FixtureNode", "heads", { profile = "bbfx/beam-head", layout = "circle", facing = "down", count = 16, position = { 0, 57, -10 }, spacing = 0.64, air = 3.5, figure = "sweep", figure_size = 5, speed = 0.125, shadow = true })
fx:link("round.light", "heads.light")
fx:turn("heads.rotation.y", 2.8125)
fx:drive("controls.power", "heads.dimmer")
fx:hit("music.kick", "controls.kick", "heads.zoom", 0.7, 0)
fx:drive("controls.open", "heads.tilt", 100, -36)
fx:drive("controls.twist", "heads.pan", 90)
fx:colors({ "ice", "ember", "violet", "white" }, { main = { "heads.color" } })
return fx:pack("Light", { "light", "moving heads", "halo", "beams" })
