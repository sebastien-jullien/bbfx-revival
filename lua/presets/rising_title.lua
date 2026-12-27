-- Un titre en relief dont les lettres montent l'une après l'autre.
local fx = require("show").new("Rising Title", { about = "A solid title; the letters rise one by one. Type yours in 'text'" })
fx:knobs { { "Appear", 1 }, { "Sway", 0.2 }, { "Kick", 0.15 }, { "Glow", 0.2 }, { "Size", 0.4 } }
fx:add("MusicNode", "music", { kick_fall = 0.3 })
fx:add("TextNode", "title", { text = "BBFX", size = 26, depth = 0.4, entrance = "rise", material = "Matter/Chrome", wave_speed = 0.25 })
fx:drive("controls.appear", "title.appeared")
fx:drive("controls.sway", "title.sway", 60)
fx:hit("music.kick", "controls.kick", "title.burst", 12)
fx:drive("controls.glow", "title.glow", 4, 0.5)
fx:drive("controls.size", "title.size", 50, 6)
return fx:pack("Ribbons and Text", { "text", "title", "metal", "logo" })
