-- Des tubes suspendus en profondeur ; à chaque coup, une averse de lumière tombe et éclate en bas.
local fx = require("show").new("Falling Drops", { about = "Drops of light fall along hanging tubes, a shower for every kick, and splash at the bottom" })
fx:knobs { { "Rain", 0.8 }, { "Fall", 0.5 }, { "Kick", 0.7 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("TrussNode", "grid", { shape = "grid", section = "triangle", length = 9, depth = 3.6, inner = 0, finish = "black", position = { 0, 72, -62 } })
fx:add("LightPatternNode", "drizzle", { pattern = "drops", direction = "height", size = 0.12, tail = 0.5, variety = 0.6 })
fx:add("LightPatternNode", "shower", { pattern = "drops", direction = "height", drive = "hit", hit_by = "kick", blend = "brightest", size = 0.16, tail = 0.6, variety = 0.35, rebound = true })
for _, one in ipairs { { "near", 6, 1, 1.35, 48, -30 }, { "far", 9, 2, 0.95, 28, -94 } } do
    local name, wide, high, step, y, z = table.unpack(one)
    fx:add("FixtureNode", name, { profile = "bbfx/tube-2m", count = wide * high, layout = "wall", columns = high, facing = "front", rotation = { 0, 0, 90 }, position = { 0, y, z }, spacing = 2.06, row_spacing = step, air = 4 })
    fx:link("drizzle.light", name .. ".light")
    fx:link("shower.light", name .. ".light")
end
fx:drive("controls.rain", "drizzle.amount", 0.9)
fx:drive("controls.rain", "shower.amount")
fx:drive("controls.fall", "drizzle.speed", 0.4, 0.05)
fx:drive("controls.fall", "shower.speed", 0.9, 0.2)
fx:drive("controls.kick", "shower.level")
fx:colors({ "ocean", "gold", "aurora", "rose" }, { main = { "drizzle.color" }, accent = { "shower.color" } })
return fx:pack("Light", { "light", "tubes", "rain", "drops", "water" })
