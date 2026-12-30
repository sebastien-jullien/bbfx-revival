-- Un texte s'enroule tout autour de la vue.
local fx = require("show").new("Word Spiral", { about = "Your words wind all around the view and carry it away. Write them in the words node" })
fx:knobs { { "Speed", 0.35 }, { "Spiral", 0.4 }, { "Rows", 0.4 }, { "Light", 0.5 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TextNode", "words", { text = "ROUND AND ROUND", shown = "nowhere" })
fx:add("TunnelNode", "tube", { section = "round", size = 120, ring = 30, length = 34, path = "helix", bend = 0.4, bend_length = 28, scroll_around = 0.0625, material = "Matter/Black Mirror" })
fx:link("words.texture_ready", "tube.material_source")
fx:drive("controls.speed", "tube.speed", 4, 0.2)
fx:drive("controls.spiral", "tube.twist", 0.12)
fx:drive("controls.rows", "tube.across", 5, 1)
fx:swell("controls.light", "tube.screen", 3, 0.3, "music.kick", "controls.kick", 2)
fx:drive("controls.kick", "tube.hits", 1)
fx:colors({ "signal", "neon", "scarlet", "candy" }, { main = { "words.color" }, accent = { "tube.second" }, deep = { "words.ground" } })
return fx:pack("Tunnels", { "tunnel", "text", "words", "spiral" })
