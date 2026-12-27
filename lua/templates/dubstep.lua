-- Template: Dubstep
-- Description: Heavy bass-driven visuals with VHS effect
-- BPM: 140
-- Nodes: SceneObjectNode, PerlinFxNode, ColorShiftNode, PostProcessNode, CameraNode, LightNode
return {
    name = "Dubstep",
    bpm = 140,
    description = "Heavy bass drop visuals for dubstep",
    setup = function()
        dbg.create("SceneObjectNode", "mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create_with_param("PostProcessNode", "vhs", "compositor", "VHS")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("perlin", "displacement", 0.5)
        dbg.set("perlin", "density", 3.2)
        dbg.set("color", "hue_shift", 216)   -- degrés
        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
