-- L'image s'enfonce dans son propre écho.
local fx = require("show").new("Endless Echo", { about = "The picture falls into its own echo, wider with the bass" })
fx:knobs { { "Echo", 0.6 }, { "Zoom", 0.3 }, { "Twist", 0.5 }, { "Bass", 0.5 } }
fx:add("MusicNode", "music")
fx:add("PostProcessNode", "echo", { compositor = "FeedbackZoom" })
fx:drive("controls.echo", "echo.decay", -5.6, 6)
fx:swell("controls.zoom", "echo.zoom", 4, 0, "music.low", "controls.bass", 8)
fx:drive("controls.twist", "echo.rotation", 4, -2)
return fx:pack("Picture", { "picture", "echo", "feedback", "hypnotic" })
