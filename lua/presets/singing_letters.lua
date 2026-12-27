-- Chaque lettre grandit avec sa note.
local fx = require("show").new("Singing Letters", { about = "Every letter grows with its own note, like an equalizer you can read" })
fx:knobs { { "Sound", 0.5 }, { "Wave", 0.25 }, { "Spacing", 0.2 }, { "Glow", 0.4 } }
fx:add("TextNode", "letters", { text = "MUSIC", size = 17, depth = 0.6, font = "Orbitron.ttf", material = "Matter/Neon Magenta", wave_speed = 0.5 })
fx:drive("controls.sound", "letters.sound", 2)
fx:drive("controls.wave", "letters.wave", 1.4)
fx:drive("controls.spacing", "letters.spacing", 1.2, 0.3)
fx:drive("controls.glow", "letters.glow", 1.4, 0.1)
return fx:pack("Ribbons and Text", { "text", "equalizer", "neon", "letters" })
