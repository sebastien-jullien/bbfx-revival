-- La vidéo découpée sur un mur de cubes qui bougent avec le son.
local fx = require("show").new("Video Mosaic", { about = "The video lies on a wall of cubes; each cube follows its own note" })
fx:knobs { { "Relief", 0.4 }, { "Light", 0.45 }, { "Break Up", 0 }, { "Spin", 0 } }
fx:add("TheoraClipNode", "video", { filename = "resources/pack/video/liquid.ogg" })
fx:add("SwarmNode", "wall", {
    mesh = "brick.mesh", layout = "wall", second_layout = "sphere", count = 1296, columns = 48, size = 112, copy_size = 2.1, order = "columns", moves = "lift",
    picture_place = "the swarm", material = "Matter/Matte Black",
})
fx:link("video.material_ready", "wall.material_source")
fx:drive("controls.relief", "wall.sound", 9)
fx:drive("controls.light", "wall.screen", 3, 0.2)
fx:drive("controls.break_up", "wall.passage")
fx:drive("controls.spin", "wall.spin_sound", 1)
return fx:pack("Video", { "video", "wall", "mosaic", "swarm" })
