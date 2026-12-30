-- Des gouttes d'encre éclatent sur du papier blanc, à chaque coup.
local fx = require("show").new("Ink Drops", { about = "Drops of ink burst on white paper with every hit of the drums" })
fx:knobs { { "Ink", 0.5 }, { "Swirl", 0.45 }, { "Stay", 0.5 }, { "Force", 0.45 }, { "Kick", 0.7 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.12, snare_fall = 0.12, hat_fall = 0.08 })
fx:add("FluidNode", "fluid", { look = "ink", fineness = 1280, thickness = 0.03, borders = "open", arrangement = "chance", spread = 0.8, width = 0.07 })
for jet, signal in ipairs({ "kick", "snare", "kick", "hat", "snare" }) do fx:hit("music." .. signal, "controls.kick", "fluid.jet_" .. jet, 1.8) end
fx:drive("controls.ink", "fluid.amount", 3, 0.3)
fx:drive("controls.swirl", "fluid.swirl")
fx:drive("controls.stay", "fluid.fade", -1.6, 1.7)
fx:drive("controls.force", "fluid.force", 3.4, 0.4)
fx:add("FullscreenOverlayNode", "paper", { mode = "camera_locked", distance = 600 })
fx:link("fluid.texture_ready", "paper.material_source")
fx:colors({ "blood", "ocean", "violet", "copper" }, { deep = { "fluid.color" }, main = { "fluid.second" } })
return fx:pack("Fluids", { "ink", "paper", "drops", "white" })
