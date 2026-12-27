-- Une tête de lion d'or qui respire.
local fx = require("show").new("Breathing Lion", { about = "A golden lion head that swells and breathes with the bass" })
fx:knobs { { "Breath", 0.3 }, { "Sound", 0.5 }, { "Kick", 0.4 }, { "Turn", 0.5 } }
fx:add("SceneObjectNode", "lion", { mesh_file = "lion_head.mesh", scale = { 6, 6, 6 }, material = "Matter/Gold" })
fx:add("DeformNode", "breath", { kind = "breathe", speed = 0.25, detail = 5 })
fx:link("lion.entity", "breath.entity")
fx:drive("controls.breath", "breath.amount", 1)
fx:drive("controls.sound", "breath.sound", 2)
fx:drive("controls.kick", "breath.hits", 2)
fx:drive("controls.turn", "lion.rotation.y", 360, -180)
return fx:pack("Deformations", { "deform", "gold", "breath", "bass" })
