-- Une vidéo jouée par des panneaux ELIDY : chaque LED est un petit projecteur, l'image se prolonge dans la brume.
local fx = require("show").new("Picture in the Haze", { about = "A film, or your own video, played by LED panels: every point is a small beam, so the picture comes out into the haze" })
fx:knobs { { "Power", 0.7 }, { "Haze", 0.45 }, { "Contrast", 0.4 }, { "Kick", 0.5 } }
fx:add("MusicNode", "music", { kick_fall = 0.3 })
fx:add("TheoraClipNode", "film", { filename = "resources/pack/video/dancer.ogg" })
fx:add("TrussNode", "bridge", { shape = "bridge", length = 7.4, position = { 0, 85, -96 }, finish = "black" })
fx:add("PictureLightsNode", "picture", { takes = "brightness", fit = "cover" })
fx:add("FixtureNode", "panels", { profile = "ereimul/elidy-big", layout = "wall", facing = "front", count = 24, columns = 6, position = { 0, 48, -96 }, spacing = 0.91, row_spacing = 0.96, shadow = true })
fx:link("film.playing", "picture.picture")
fx:link("picture.light", "panels.light")
fx:swell("controls.power", "panels.dimmer", 1, 0, "music.kick", "controls.kick", 0.6)
fx:drive("controls.haze", "panels.air", 3)
fx:drive("controls.contrast", "picture.contrast", 2, 0.8)
return fx:pack("Light", { "light", "elidy", "video", "haze" })
