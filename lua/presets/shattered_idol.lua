-- Un masque qui vole en éclats à chaque coup et se recompose.
local fx = require("show").new("Shattered Idol", { about = "A sculpture breaks into pieces on the kick and pulls itself together" })
fx:knobs { { "Break", 0.15 }, { "Kick", 0.5 }, { "Pieces", 0.35 }, { "Turn", 0.5 } }
fx:add("SceneObjectNode", "idol", { mesh_file = "bull_head.mesh", scale = { 6, 6, 6 } })
fx:add("DeformNode", "shatter", { kind = "shatter", speed = 0.25, sound = 0.2 })
fx:link("idol.entity", "shatter.entity")
fx:drive("controls.break", "shatter.amount", 1.5)
fx:drive("controls.kick", "shatter.hits", 2.5)
fx:drive("controls.pieces", "shatter.detail", 18, 2)
fx:drive("controls.turn", "idol.rotation.y", 360, -180)
return fx:pack("Deformations", { "deform", "explosion", "kick", "stone" })
