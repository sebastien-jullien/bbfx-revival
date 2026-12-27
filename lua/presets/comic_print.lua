-- L'image imprimée comme une bande dessinée.
local fx = require("show").new("Comic Print", { about = "The picture is printed like a comic book: flat colors, dots and ink" })
fx:knobs { { "Dots", 0.35 }, { "Tones", 0.35 }, { "Ink", 1 }, { "Paper", 0 } }
fx:add("PostProcessNode", "print", { compositor = "Comic" })
fx:drive("controls.dots", "print.dot_size", 18, 3)
fx:drive("controls.tones", "print.levels", 6, 2)
fx:drive("controls.ink", "print.ink")
fx:drive("controls.paper", "print.paper", 1)
return fx:pack("Picture", { "picture", "comic", "print", "dots" })
