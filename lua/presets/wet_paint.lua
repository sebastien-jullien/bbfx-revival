-- Une peinture épaisse, que les basses poussent d'un bord à l'autre.
local fx = require("show").new("Wet Paint", { about = "Thick wet paint, pushed around by the bass" })
fx:knobs { { "Paint", 0.5 }, { "Thick", 0.5 }, { "Force", 0.5 }, { "Turn", 0.5 }, { "Kick", 0.6 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.35 })
fx:add("FluidNode", "fluid", { look = "paint", fineness = 1280, swirl = 0.15, borders = "endless", arrangement = "ring", spread = 0.75, width = 0.09, stir = 0.25, fade = 0.12 })
for jet, signal in ipairs({ "kick", "low", "kick", "low", "snare", "low" }) do fx:hit("music." .. signal, "controls.kick", "fluid.jet_" .. jet, 1.6) end
fx:drive("controls.paint", "fluid.amount", 2, 0.2)
fx:drive("controls.thick", "fluid.thickness", 0.7, 0.1)
fx:drive("controls.force", "fluid.force", 2.4, 0.2)
fx:drive("controls.turn", "fluid.direction", 360, -180)
fx:add("FullscreenOverlayNode", "canvas", { mode = "camera_locked", distance = 600 })
fx:link("fluid.texture_ready", "canvas.material_source")
fx:colors({ "poster", "candy", "print", "sunset" }, { main = { "fluid.color" }, accent = { "fluid.second" }, deep = { "fluid.paper" } })
return fx:pack("Fluids", { "paint", "thick", "colors", "bass" })
