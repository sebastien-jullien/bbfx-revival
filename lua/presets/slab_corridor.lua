-- Un couloir de dalles de lumière : chacune s'allume sur sa note.
local fx = require("show").new("Slab Corridor", { about = "A square corridor of glowing slabs: each one lights up on its own note" })
fx:knobs { { "Speed", 0.4 }, { "Light", 0.5 }, { "Bend", 0.35 }, { "Missing", 0.15 }, { "Kick", 0.5 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
-- Deux couleurs unies, tirées au sort de dalle en dalle.
for i, name in ipairs({ "paint", "other" }) do
    fx:add("GraphicNode", name, { shown = "nowhere", format = "square", shape = "disc", size = 9, fineness = 256 })
end
fx:add("TunnelNode", "corridor", { section = "square", size = 100, ring = 34, length = 32, path = "coaster", bend_length = 24, slabs = "a picture of its own", slabs_around = 8, picture_order = "chance", gap = 0.09, slab_notes = "chance", slab_sound = 1, material = "Matter/Black Mirror", joints = 0 })
fx:link("paint.texture_ready", "corridor.material_source")
fx:link("other.texture_ready", "corridor.source_2")
fx:drive("controls.speed", "corridor.speed", 5, 0.3)
fx:swell("controls.light", "corridor.screen", 2.2, 0.2, "music.kick", "controls.kick", 2)
fx:drive("controls.bend", "corridor.bend")
fx:drive("controls.missing", "corridor.removed", 0.8)
fx:drive("controls.kick", "corridor.runs", 5)
fx:colors({ "neon", "sunset", "acid", "gold" }, { main = { "paint.color", "corridor.second" }, accent = { "other.color" } })
return fx:pack("Tunnels", { "tunnel", "corridor", "lights", "slabs" })
