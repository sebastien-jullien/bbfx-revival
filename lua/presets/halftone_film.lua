-- Une vidéo en gros points d'imprimerie, sur un fond clair.
local fx = require("show").new("Halftone Film", { about = "A film printed in big dots on a light ground, like an old magazine. Link your own video or a camera" })
fx:knobs { { "Dots", 0.4 }, { "Angle", 0.5 }, { "Ink", 0.75 }, { "Wave", 0 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TheoraClipNode", "film", { filename = "resources/pack/video/dancer.ogg" })
fx:add("GraphicNode", "print", { shown = "background", shape = "dots", size = 1, picture_as = "negative" })
fx:link("film.playing", "print.material_source")
fx:drive("controls.dots", "print.repeat", -46, 60)
fx:drive("controls.angle", "print.turn", 90)
fx:swell("controls.ink", "print.fill", 1, 0, "music.kick", "controls.kick", 0.7)
fx:drive("controls.wave", "print.wave")
fx:colors({ "paper", "peach", "poster", "print" }, { main = { "print.color" }, deep = { "print.ground" } })
return fx:pack("Graphic", { "film", "dots", "print", "halftone" })
