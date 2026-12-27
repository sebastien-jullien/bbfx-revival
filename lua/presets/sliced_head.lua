-- Une tête de cheval coupée en tranches qui changent de place à chaque temps.
local fx = require("show").new("Sliced Head", { about = "A sculpture cut into slices that slide to a new place on every beat" })
fx:knobs { { "Shift", 0.3 }, { "Slices", 0.35 }, { "Sound", 0.3 }, { "Turn", 0.5 } }
fx:add("SceneObjectNode", "head", { mesh_file = "horse_head.mesh", scale = { 6, 6, 6 } })
fx:add("DeformNode", "slices", { kind = "slices", speed = 1, hits = 0.3 })
fx:link("head.entity", "slices.entity")
fx:drive("controls.shift", "slices.amount", 1.2)
fx:drive("controls.slices", "slices.detail", 14, 1)
fx:drive("controls.sound", "slices.sound", 1.5)
fx:drive("controls.turn", "head.rotation.y", 360, -180)
return fx:pack("Deformations", { "deform", "slices", "glitch", "beat" })
