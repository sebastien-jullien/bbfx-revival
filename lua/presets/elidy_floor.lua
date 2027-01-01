-- Un sol de dalles ELIDY : un cercle sous le sujet, et à chaque coup des dalles s'allument en colonnes de lumière.
local fx = require("show").new("ELIDY Floor", { about = "A floor of LED panels: a warm circle under the subject, and columns of light that rise from its tiles on every kick" })
fx:knobs { { "Power", 0.85 }, { "Circle", 0.5 }, { "Tiles", 0.35 }, { "Kick", 0.8 } }
fx:add("MusicNode", "music")
fx:add("LightPatternNode", "circle", { pattern = "discs", plane = "top", ring = true, tail = 0.14, amount = 0.15, speed = 0.0625 })
fx:add("LightPatternNode", "tiles", { pattern = "sparkle", grain = "fixture", drive = "hit", hit_by = "kick", blend = "add", fall = 1.4 })
fx:add("FixtureNode", "floor", { profile = "ereimul/elidy-big", layout = "grid", facing = "up", count = 40, columns = 8, position = { 0, -33, -8 }, spacing = 0.96, row_spacing = 0.96, air = 1.6, shadow = true })
fx:link("circle.light", "floor.light")
fx:link("tiles.light", "floor.light")
fx:drive("controls.power", "floor.dimmer")
fx:drive("controls.circle", "circle.size", 1.4, 0.02)
fx:drive("controls.tiles", "tiles.amount", 0.8, 0.02)
fx:drive("controls.kick", "tiles.level")
return fx:pack("Light", { "light", "elidy", "led floor", "columns" })
