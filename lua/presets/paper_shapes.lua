-- Des formes découpées en trois couleurs franches, un autre arrangement à chaque mesure.
local fx = require("show").new("Paper Shapes", { about = "Cut-out shapes in three bold colors: a new arrangement every bar, and on the snare when Change is up" })
fx:knobs { { "Zoom", 0.4 }, { "Speed", 0.3 }, { "Change", 0 }, { "Wave", 0 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25, snare_fall = 0.2 })
fx:add("GraphicNode", "shapes", { shown = "background", renew = 4, renew_colors = "take turns" })
fx:swell("controls.zoom", "shapes.zoom", 1.5, 0.4, "music.kick", "controls.kick", 0.4)
fx:drive("controls.speed", "shapes.speed", 1)
fx:drive("controls.speed", "shapes.spin_2", 22.5)
fx:hit("music.snare", "controls.change", "shapes.redraw", 2)
fx:drive("controls.wave", "shapes.wave")
fx:colors({ "poster", "print", "peach", "cobalt" }, { main = { "shapes.color" }, accent = { "shapes.second" }, deep = { "shapes.ground" } })
return fx:pack("Graphic", { "shapes", "flat", "poster", "colors" })
