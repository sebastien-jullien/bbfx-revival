-- Une vidéo devient un relief de points.
local fx = require("show").new("Film in Relief", { about = "A film becomes a relief of points: what is bright comes forward. Link your own video or a camera" })
fx:knobs { { "Relief", 0.35 }, { "Size", 0.4 }, { "Glow", 0.2 }, { "Loose", 0.2 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TheoraClipNode", "film", { filename = "resources/pack/video/portrait.ogg" })
fx:add("GpuParticleNode", "dots", { count = 160000, shape = "linked picture", birth = "shape", shape_size = 190, life = 0, speed = 0, leave_out = 0.06, flow_size = 40, color_by = "shape", look = "points", opacity = 1, drag = 4 })
fx:link("film.playing", "dots.material_source")
fx:swell("controls.relief", "dots.relief", 0.8, 0, "music.kick", "controls.kick", 0.5)
fx:drive("controls.size", "dots.point_size", 6, 1)
fx:drive("controls.glow", "dots.glow", 3, 0.4)
fx:drive("controls.loose", "dots.flow", 30)
fx:drive("controls.loose", "dots.hold", -7, 9)
return fx:pack("Point Clouds", { "points", "film", "relief", "camera" })
