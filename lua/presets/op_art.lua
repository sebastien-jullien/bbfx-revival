-- Des cercles et des rayures noirs et blancs : là où ils se croisent, les couleurs s'inversent.
local fx = require("show").new("Op Art", { about = "Black and white circles and stripes cross, and turn over where they meet. The kick swells the middle" })
fx:knobs { { "Lines", 0.35 }, { "Speed", 0.4 }, { "Wave", 0.25 }, { "Bulge", 0.3 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("GraphicNode", "print", { shown = "background", shape = "disc", size = 2.4, second_shape = "stripes", size_2 = 1, turn_2 = 20, wave_count = 2 })
fx:drive("controls.lines", "print.repeat", 26, 5)
fx:drive("controls.lines", "print.repeat_2", 24, 4)
fx:drive("controls.speed", "print.speed", 1)
fx:drive("controls.speed", "print.spin_2", 11.25)
fx:drive("controls.wave", "print.wave")
fx:swell("controls.bulge", "print.bulge", 0.8, 0, "music.kick", "controls.kick", 0.5)
fx:colors({ "chess", "signal", "cobalt", "scarlet" }, { main = { "print.color", "print.second" }, deep = { "print.ground" } })
return fx:pack("Graphic", { "op art", "stripes", "black and white", "flat" })
