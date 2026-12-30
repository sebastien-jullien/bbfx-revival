-- Un mot part en fumée à chaque coup, puis revient, lisible.
local fx = require("show").new("Burning Word", { about = "A word goes up in smoke on the kick, then comes back. Write yours in the fluid node" })
fx:knobs { { "Burn", 0.15 }, { "Rise", 0.5 }, { "Swirl", 0.6 }, { "Smoke", 0.5 }, { "Kick", 0.7 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.45 })
fx:add("FluidNode", "fluid", { look = "smoke", fineness = 1280, thickness = 0, borders = "open", arrangement = "row", y = -0.9, spread = 0.9, width = 0.08, amount = 0, words = "FIRE", words_size = 0.72, stir = 0.5, see_through = true })
fx:swell("controls.burn", "fluid.melt", 1, 0, "music.kick", "controls.kick", 1)
fx:drive("controls.rise", "fluid.rise", 2)
fx:drive("controls.swirl", "fluid.swirl")
fx:drive("controls.smoke", "fluid.fade", -1.5, 1.8)
for _, jet in ipairs({ 1, 3, 5 }) do fx:hit("music.kick", "controls.kick", "fluid.jet_" .. jet, 1.4) end
fx:add("FullscreenOverlayNode", "air", { mode = "camera_locked", distance = 600 })
fx:link("fluid.texture_ready", "air.material_source")
fx:colors({ "ember", "ice", "violet", "acid" }, { main = { "fluid.color" }, accent = { "fluid.second" } })
return fx:pack("Fluids", { "smoke", "text", "word", "fire" })
