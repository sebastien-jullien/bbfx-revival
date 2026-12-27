-- Une statue de marbre que la musique essore.
local fx = require("show").new("Twisted Statue", { about = "A stone statue wrung by the music, height by height" })
fx:knobs { { "Twist", 0.25 }, { "Sound", 0.4 }, { "Kick", 0.4 }, { "Turn", 0.5 } }
fx:add("SceneObjectNode", "statue", { mesh_file = "gothic_statue.mesh", scale = { 7, 7, 7 } })
fx:add("DeformNode", "twist", { kind = "twist", speed = 0.125 })
fx:link("statue.entity", "twist.entity")
fx:drive("controls.twist", "twist.amount", 1.6)
fx:drive("controls.sound", "twist.sound", 2)
fx:drive("controls.kick", "twist.hits", 2)
fx:drive("controls.turn", "statue.rotation.y", 360, -180)
return fx:pack("Deformations", { "deform", "statue", "twist", "stone" })
