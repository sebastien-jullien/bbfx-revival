-- Le Mandelbulb, un monde dans chaque pli.
local fx = require("show").new("Fractal Bulb", { about = "A three-dimensional fractal that keeps unfolding" })
fx:knobs { { "Unfold", 0.5 }, { "Detail", 0.5 }, { "Speed", 0.2 }, { "Depth", 0.7 }, { "Color", 0 } }
fx:add("SculptNode", "bulb", { shape = "bulb", size = 78, sound = 0.5, hits = 0.2, material = "Matter/Hammered Bronze" })
fx:drive("controls.unfold", "bulb.form")
fx:drive("controls.detail", "bulb.detail")
fx:drive("controls.speed", "bulb.speed", 2)
fx:drive("controls.depth", "bulb.gradient")
fx:turn("bulb.rotation.y", 5.625)
fx:colors({ "copper", "aurora", "violet", "ice" }, { accent = { "bulb.second" } })
return fx:pack("Sculpted Shapes", { "sculpt", "fractal", "abstract", "detail" })
