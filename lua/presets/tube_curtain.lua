-- Un rideau de tubes lumineux : deux rangées dont les plis avancent en sens contraire, qui s'ouvrent par le milieu
-- et que la grosse caisse fait frissonner depuis le sujet.
local fx = require("show").new("Tube Curtain", { about = "A curtain of light tubes with slow folds behind the subject: it opens in the middle and shivers on every kick" })
fx:knobs { { "Power", 0.85 }, { "Open", 0 }, { "Speed", 0.4 }, { "Kick", 0.7 }, { "Color", 0 } }
fx:add("MusicNode", "music")
fx:add("TrussNode", "bridge", { shape = "bridge", length = 9.6, position = { 0, 72, -76 }, finish = "black" })
fx:add("LightPatternNode", "tint", { pattern = "fill", direction = "height", speed = 0, amount = 1, colors = "place" })
fx:add("LightPatternNode", "gap", { pattern = "fill", mirror = "halves", direction = "width", speed = 0, tail = 0.1, invert = true })
fx:add("LightPatternNode", "shiver", { pattern = "wave", direction = "from an axis", plane = "top", drive = "hit", hit_by = "kick", blend = "brightest", speed = 0.75, size = 0.3, tail = 0.45, fall = 0.5 })
for i, side in ipairs({ 1, -1 }) do
    local folds = i == 1 and "front folds" or "back folds"
    fx:add("LightPatternNode", folds, { pattern = "wave", direction = "width", number = i + 1, size = 0.7, tail = 0.4 })
    fx:drive("controls.speed", folds .. ".speed", 0.3 * side)
    for _, floor in ipairs({ "top", "bottom" }) do
        local row = (i == 1 and "front " or "back ") .. floor
        fx:add("FixtureNode", row, { profile = "bbfx/tube-2m", layout = "column", facing = "front", count = 22, position = { 4 * side, floor == "top" and 44.4 or 3.6, -76 + 10 * side }, rotation = { 0, 0, 90 }, spacing = 0.42, air = 2.5 })
        for _, layer in ipairs({ "tint", folds, "shiver", "gap" }) do fx:link(layer .. ".light", row .. ".light") end
        fx:drive("controls.power", row .. ".dimmer")
    end
end
fx:drive("controls.open", "gap.amount")
fx:drive("controls.kick", "shiver.level")
fx:colors({ "ocean", "ember", "neon", "white" }, { main = { "tint.color" }, accent = { "tint.second", "shiver.color" } })
return fx:pack("Light", { "light", "tubes", "curtain", "pixels" })
