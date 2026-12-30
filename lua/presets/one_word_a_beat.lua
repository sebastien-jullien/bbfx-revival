-- Un mot par temps, aussi grand que l'image.
local fx = require("show").new("One Word a Beat", { about = "One huge word on every beat. Write your own list in the words node" })
fx:knobs { { "Size", 0.6 }, { "Slices", 0 }, { "Slant", 0.5 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("GraphicNode", "ground", { shown = "background", shape = "disc", size = 6 })
fx:add("TextNode", "words", { words = "MOVE; YOUR; BODY; NOW", beats = 1, come_in = 0.25, entrance = "grow", flat = true, depth = 0, bevel = 0, position = { 0, 0, 40 }, slices = 7 })
fx:swell("controls.size", "words.fit_width", 170, 30, "music.kick", "controls.kick", 45)
fx:drive("controls.size", "words.fit_height", 100, 15)
fx:drive("controls.slices", "words.slice_shift", 1.5)
fx:drive("controls.slant", "words.rotation.z", 30, -15)
fx:colors({ "signal", "chess", "scarlet", "cobalt" }, { main = { "words.color" }, deep = { "ground.color" } })
return fx:pack("Graphic", { "text", "words", "typography", "beat" })
