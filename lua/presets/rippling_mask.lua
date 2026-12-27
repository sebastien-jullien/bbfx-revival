-- Un masque traversé d'ondes, comme une surface d'eau.
local fx = require("show").new("Rippling Mask", { about = "Rings of sound travel over a mask as if it were water" })
fx:knobs { { "Ripples", 0.4 }, { "Rings", 0.3 }, { "Speed", 0.4 }, { "Sound", 0.4 }, { "Turn", 0.5 } }
fx:add("SceneObjectNode", "mask", { mesh_file = "gas_mask.mesh", scale = { 6, 6, 6 } })
fx:add("DeformNode", "ripple", { kind = "ripple" })
fx:link("mask.entity", "ripple.entity")
fx:drive("controls.ripples", "ripple.amount", 1.6)
fx:drive("controls.rings", "ripple.detail", 12, 1)
fx:drive("controls.speed", "ripple.speed", 2)
fx:drive("controls.sound", "ripple.sound", 2)
fx:drive("controls.turn", "mask.rotation.y", 360, -180)
return fx:pack("Deformations", { "deform", "ripple", "mask", "wave" })
