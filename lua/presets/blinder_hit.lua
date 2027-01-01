-- Une arche de blinders : la grosse caisse part de la clé et descend les deux côtés, les filaments s'éteignent en rougissant.
local fx = require("show").new("Blinder Hit", { about = "An arch of audience blinders behind the subject: every kick runs down both sides, and the filaments die out in red" })
fx:knobs { { "Power", 0.85 }, { "Ember", 0.4 }, { "Speed", 0.5 } }
fx:add("MusicNode", "music")
fx:add("TrussNode", "arch", { shape = "arch", length = 7, height = 5.2, bend = 1, position = { 0, -24, -88 }, finish = "black" })
fx:add("LightPatternNode", "hit", { pattern = "run", grain = "fixture", direction = "one after the other", order = "outward", drive = "hit", hit_by = "kick", size = 0.25, tail = 0.45 })
fx:add("LightPatternNode", "embers", { pattern = "clouds", blend = "brightest", grain = "fixture", size = 0.4, speed = 0.25 })
fx:add("FixtureNode", "blinders", { profile = "bbfx/blinder-2", layout = "arch", facing = "down", tilt = 86, count = 13, position = { 0, 14, -80 }, spacing = 0.79, afterglow = 0.35, air = 0.35 })
fx:link("hit.light", "blinders.light")
fx:link("embers.light", "blinders.light")
fx:drive("controls.power", "blinders.dimmer")
fx:drive("controls.ember", "embers.level", 0.6)
fx:drive("controls.speed", "hit.speed", 3, 0.5)
return fx:pack("Light", { "light", "blinder", "kick", "warm" })
