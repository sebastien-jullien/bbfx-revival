-- L'image se casse sur la caisse claire, puis se répare.
local fx = require("show").new("Glitch Snare", { about = "The picture breaks on the snare and mends itself" })
fx:knobs { { "Damage", 0.5 }, { "Blocks", 0.35 }, { "Always", 0 } }
fx:add("MusicNode", "music", { snare_fall = 0.2 })
fx:add("PostProcessNode", "glitch", { compositor = "Glitch" })
fx:add("MixerNode", "amount", { mode = 1 })
fx:hit("music.snare", "controls.damage", "amount.in_1")
fx:link("controls.always", "amount.in_2")
fx:link("amount.out", "glitch.intensity")
fx:drive("controls.blocks", "glitch.block_size", 120, 10)
return fx:pack("Picture", { "picture", "glitch", "snare", "digital" })
