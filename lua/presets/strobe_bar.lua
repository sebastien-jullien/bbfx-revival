-- Une rampe de stroboscopes au ras du sol : la caisse claire l'allume entière, le charleston saute d'une lampe à l'autre,
-- et entre les coups une petite lueur va et vient. « Strobe » les allume toutes et les fait clignoter.
-- Personne ne doit recevoir plus de quatre éclats par seconde : chaque caisse claire tient la rampe allumée 0,8 temps, si bien
-- qu'un roulement la laisse allumée au lieu de la faire clignoter (tenu jusqu'à 192 battements par minute) ; « Strobe » garde
-- une vitesse fixe et ne règle que sa force.
local fx = require("show").new("Strobe Bar", { about = "A bar of strobes low behind the subject: the snare lights them all, the hi-hat jumps from one to the next, and a drum roll keeps it lit instead of making it flicker" })
fx:knobs { { "Power", 0.6 }, { "Hats", 0.5 }, { "Strobe", 0 } }
fx:add("TriggerNode", "flashing", { threshold = 0.02 })
fx:add("TrussNode", "bar", { shape = "bridge", section = "ladder", length = 10.4, position = { 0, -14, -74 }, finish = "black" })
fx:add("LightPatternNode", "snare", { pattern = "run", grain = "fixture", direction = "along the fixture", number = 2, drive = "hit", hit_by = "snare", speed = 1, size = 0.8, tail = 0.35 })
fx:add("LightPatternNode", "hats", { pattern = "sparkle", grain = "fixture", drive = "hit", hit_by = "hat", blend = "brightest", amount = 0.15, fall = 0.3 })
fx:add("LightPatternNode", "glow", { pattern = "bounce", grain = "fixture", direction = "one after the other", blend = "brightest", speed = 0.125, size = 0.12, tail = 0.4, level = 0.3 })
fx:add("LightPatternNode", "all", { pattern = "fill", speed = 0, amount = 1, blend = "brightest" })
fx:add("FixtureNode", "strobes", { profile = "bbfx/strobe", layout = "line", facing = "front", count = 8, position = { 0, -4, -70 }, spacing = 1.3, tilt = 20, air = 0.35, shadow = true })
for _, layer in ipairs({ "snare", "hats", "glow", "all" }) do fx:link(layer .. ".light", "strobes.light") end
fx:drive("controls.power", "strobes.dimmer")
fx:drive("controls.hats", "hats.level")
fx:drive("controls.strobe", "all.level")
fx:link("controls.strobe", "flashing.in")
fx:drive("flashing.gate", "strobes.strobe", 4)
return fx:pack("Light", { "light", "strobe", "snare", "flash" })
