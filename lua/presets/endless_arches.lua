-- Des arcades de pierre à perte de vue.
local fx = require("show").new("Endless Arches", { about = "Stone arches as far as the eye can see, with veins of light that follow the notes" })
fx:knobs { { "Speed", 0.35 }, { "Pointed", 0.3 }, { "Light", 0.5 }, { "Lines", 0.5 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.3 })
fx:add("WorldNode", "arches", { world = "arches", size = 90, bend = 0.4, detail = 0.7, sight = 14, material = "Matter/Rock", mix = 0.3 })
fx:add("LightNode", "lantern", { light_type = "point", position = { 0, 20, 60 }, reach = 420 })
fx:drive("controls.speed", "arches.speed", 2)
fx:drive("controls.pointed", "arches.form", 1)
fx:swell("controls.light", "lantern.power", 14, 0.5, "music.kick", "controls.kick", 14)
fx:drive("controls.lines", "arches.shine", 4)
fx:drive("controls.lines", "arches.sound", 1.5)
fx:drive("controls.kick", "arches.runs", 6)
fx:colors({ "gold", "ocean", "violet", "forest" }, { main = { "arches.lights", "arches.runner" }, accent = { "lantern.diffuse", "arches.second" } })
return fx:pack("Worlds", { "arches", "stone", "travel", "endless" })
