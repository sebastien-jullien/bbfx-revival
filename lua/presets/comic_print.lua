-- L'image imprimée comme une bande dessinée.
local fx = require("show").new("Comic Print", { about = "The picture is printed like a comic book: flat colors, dots and ink. The dots swell and the paper lights up on the kick" })
fx:knobs { { "Dots", 0.35 }, { "Tones", 0.35 }, { "Ink", 1 }, { "Paper", 0 }, { "Kick", 0.5 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("PostProcessNode", "print", { compositor = "Comic" })
fx:swell("controls.dots", "print.dot_size", 18, 3, "music.kick", "controls.kick", 14)
fx:drive("controls.tones", "print.levels", 6, 2)
fx:drive("controls.ink", "print.ink")
fx:swell("controls.paper", "print.paper", 1, 0, "music.kick", "controls.kick", 0.5)
return fx:pack("Picture", { "picture", "comic", "print", "dots" })
