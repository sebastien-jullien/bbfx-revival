-- Une huile irisée glisse sur un objet.
local fx = require("show").new("Oil Slick", { about = "Iridescent oil slides over an object and swirls with the music" })
fx:knobs { { "Oil", 0.5 }, { "Swirl", 0.5 }, { "Light", 0.5 }, { "Kick", 0.6 }, { "Color", 0 } }
fx:add("MusicNode", "music", { kick_fall = 0.35 })
fx:add("FluidNode", "fluid", { look = "oil", format = "wide", fineness = 1280, borders = "endless", arrangement = "chance", spread = 0.9, width = 0.13, stir = 0.6, fade = 0.15, thickness = 0.1 })
for jet, signal in ipairs({ "kick", "snare", "low", "hat" }) do fx:hit("music." .. signal, "controls.kick", "fluid.jet_" .. jet, 1.4) end
fx:add("SceneObjectNode", "bust", { mesh_file = "marble_bust.mesh", material = "Matter/Obsidian" })
fx:add("FacesNode", "skin", { spread = "whole object" })
fx:link("bust.entity", "skin.entity")
fx:link("fluid.texture_ready", "skin.face_1")
fx:drive("controls.oil", "fluid.amount", 3, 0.4)
fx:drive("controls.swirl", "fluid.swirl")
fx:swell("controls.light", "skin.screen", 2.6, 0.3, "music.kick", "controls.kick", 1)
fx:turn("bust.rotation.y", 5.625)
fx:colors({ "candy", "aurora", "gold", "ice" }, { main = { "fluid.color" }, accent = { "fluid.second" } })
return fx:pack("Fluids", { "oil", "iridescent", "object", "fluid" })
