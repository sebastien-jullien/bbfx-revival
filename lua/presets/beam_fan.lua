-- Un éventail de lyres au sol, derrière le sujet, penché vers le public ; chaque coup de grosse caisse court du milieu vers les bords.
local fx = require("show").new("Beam Fan", { about = "Beams rise from the floor and open like a fan; every kick runs from the middle to the edges" })
fx:knobs { { "Open", 0.6 }, { "Swing", 0.4 }, { "Kick", 0.75 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("LFONode", "breath", { frequency = 0.0625, amplitude = 0.5, offset = 0.5, beat_sync = 1 })       -- une phrase
fx:add("LightPatternNode", "run", { pattern = "wave", drive = "hit", hit_by = "kick", direction = "one after the other", order = "outward", speed = 0.7, size = 0.5, tail = 0.8, fall = 2 })
fx:add("FixtureNode", "beams", { profile = "bbfx/beam-head", count = 16, layout = "line", facing = "up", position = { 0, -23.6, -72 }, spacing = 0.46, zoom = 0, tilt = 24, air = 4 })
fx:link("run.light", "beams.light")
fx:swell("controls.open", "beams.fan", 130, 0, "breath.out", "controls.swing", 60)
fx:drive("controls.kick", "run.level")
fx:colors({ "blood", "violet", "ice", "gold" }, { main = { "beams.color" } })
return fx:pack("Light", { "light", "beams", "fan", "moving head", "kick" })
