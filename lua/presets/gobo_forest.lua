-- Une forêt de rayons : tous penchés du même côté comme le soleil à travers les arbres, des lyres découpent des
-- feuillages dans la brume ; le vent les balance et leurs ombres courent au sol.
local fx = require("show").new("Gobo Forest", { about = "Slanted shafts of light cut by leaves, like the sun through a forest: the wind sways them and their shadows run on the floor" })
fx:knobs { { "Power", 0.7 }, { "Wind", 0.35 }, { "Width", 0.35 }, { "Kick", 0.4 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.35 })
for i, row in ipairs({ { "far trees", -78, 7, 1.75, 27, 2.3 }, { "near trees", -26, 5, 2.1, 23, 1.1 } }) do
    local name, z = row[1], row[2]
    fx:add("TrussNode", name .. " bridge", { shape = "bridge", length = 11, position = { -40, 96, z }, finish = "black" })
    fx:add("FixtureNode", name, { profile = "bbfx/spot-head", layout = "line", facing = "down", count = row[3], position = { -40, 93, z }, spacing = row[4], pan = 70, tilt = row[5], fan = 7, gobo = 3, figure = "eight", speed = 0.0625, spread = row[6], order = "random", air = i == 1 and 2.4 or 1.4, shadow = i == 1 })
    fx:swell("controls.power", name .. ".dimmer", 1, 0, "music.kick", "controls.kick", 0.5)
    fx:drive("controls.wind", name .. ".figure_size", 14)
    fx:drive("controls.wind", name .. ".gobo_turn", i == 1 and 0.12 or -0.12)
    fx:drive("controls.width", name .. ".zoom", 0.7)
end
fx:colors({ "gold", "forest", "ice", "rose" }, { main = { "far trees.color" }, accent = { "near trees.color" } })
return fx:pack("Light", { "light", "gobo", "forest", "shadows" })
