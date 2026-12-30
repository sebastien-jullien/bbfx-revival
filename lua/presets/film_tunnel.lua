-- Une vidéo descend les parois d'un tunnel, anneau après anneau.
local fx = require("show").new("Film Tunnel", { about = "A film runs down the walls of a tunnel, one ring after the other. Link your own video" })
fx:knobs { { "Speed", 0.4 }, { "Bend", 0.4 }, { "Twist", 0.25 }, { "Light", 0.5 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TheoraClipNode", "film", { filename = "resources/pack/video/kaleido.ogg" })
fx:add("TunnelNode", "tube", { section = "round", size = 110, ring = 36, length = 34, path = "curve", bend_length = 20, across = 4, mirror = true, cascade = 0.25, recolor = 0.75, joints = 0.4, material = "Matter/Black Mirror" })
fx:link("film.playing", "tube.material_source")
fx:drive("controls.speed", "tube.speed", 6, 0.3)
fx:drive("controls.bend", "tube.bend", 1)
fx:drive("controls.twist", "tube.twist", 0.06)
fx:swell("controls.light", "tube.screen", 2.4, 0.2, "music.kick", "controls.kick", 1.6)
fx:drive("controls.kick", "tube.hits", 1)
fx:colors({ "ember", "neon", "ocean", "acid" }, { main = { "tube.lights" }, accent = { "tube.second", "tube.color" }, deep = { "tube.darks" } })
return fx:pack("Tunnels", { "tunnel", "video", "travel", "walls" })
