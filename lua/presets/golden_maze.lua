-- Une surface sans fin, pliée en labyrinthe.
local fx = require("show").new("Golden Maze", { about = "An endless folded surface, thin as gold leaf" })
fx:knobs { { "Thickness", 0.35 }, { "Folds", 0.5 }, { "Speed", 0.25 }, { "Sound", 0.4 }, { "Color", 0 } }
fx:add("SculptNode", "maze", { shape = "maze", size = 74, material = "Matter/Gold", gradient = 0.6 })
fx:drive("controls.thickness", "maze.form")
fx:drive("controls.folds", "maze.detail")
fx:drive("controls.speed", "maze.speed", 3)
fx:drive("controls.sound", "maze.sound", 1.6)
fx:turn("maze.rotation.y", 5.625)
fx:colors({ "ember", "ocean", "rose", "forest" }, { accent = { "maze.second" } })
return fx:pack("Sculpted Shapes", { "sculpt", "labyrinth", "gold", "abstract" })
