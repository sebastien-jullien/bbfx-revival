-- Un champ de colonnes : chaque rangée est une note, du grave à l'aigu.
local fx = require("show").new("Spectrum Field", { about = "Thousands of steel columns, each one playing its own note" })
fx:knobs { { "Height", 0.5 }, { "Swell", 0.25 }, { "Width", 0.45 }, { "Color", 0 } }
fx:add("SwarmNode", "field", {
    mesh = "brick.mesh", layout = "grid", count = 2304, columns = 48, size = 110, copy_size = 1.75, copy_height = 0.6, position = { 0, -26, 0 },
    order = "columns", moves = "height", noise_size = 26, noise_speed = 0.25, material = "Matter/Brushed Steel", color = { 0.1, 0.11, 0.14 }, gradient = "movement", glow_moves = 9, glow_place = "their tips", shadow = true,
})
fx:drive("controls.height", "field.sound", 60)
fx:drive("controls.swell", "field.noise", 24)
fx:drive("controls.width", "field.size", 130, 50)
fx:colors({ "ice", "ember", "neon", "acid" }, { main = { "field.second" } })
return fx:pack("Swarms", { "swarm", "equalizer", "spectrum", "metal" })
