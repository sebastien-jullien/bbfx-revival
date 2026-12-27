-- La vidéo projetée sur une statue, comme avec un vrai projecteur.
local fx = require("show").new("Projected Statue", { about = "A projector throws the video onto a sculpture" })
fx:knobs { { "Light", 0.5 }, { "Size", 0.35 }, { "Beam", 0.4 }, { "Turn", 0.5 } }
fx:add("TheoraClipNode", "video", { filename = "resources/pack/video/kaleido.ogg" })
fx:add("LightNode", "projector", { light_type = "spot", position = { 40, 30, 110 }, direction = { -0.35, -0.26, -0.9 }, power = 2, angle = 34, reach = 320, shadow = true })
fx:add("SceneObjectNode", "statue", { mesh_file = "gothic_statue.mesh", scale = { 7, 7, 7 }, picture_place = "projected" })
fx:link("video.material_ready", "statue.material_source")
fx:link("statue.entity", "projector.target")
fx:link("projector.entity", "statue.projector")
fx:drive("controls.light", "statue.screen", 1.2, 0.1)
fx:drive("controls.size", "statue.picture_size", 160, 30)
fx:drive("controls.beam", "projector.beam", 2)
fx:drive("controls.turn", "statue.rotation.y", 360, -180)
return fx:pack("Video", { "video", "projection", "statue", "mapping" })
