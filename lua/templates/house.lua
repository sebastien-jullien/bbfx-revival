-- Template: House
-- Description: Warm pulsing visuals for house music
-- BPM: 124
-- Nodes: SceneObjectNode, PerlinFxNode, ColorShiftNode, PostProcessNode(Bloom), CameraNode, LightNode
return {
    name = "House",
    bpm = 124,
    description = "Warm pulsing visuals for house music",
    setup = function()
        dbg.create("SceneObjectNode", "mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create_with_param("PostProcessNode", "bloom", "compositor", "Bloom")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("perlin", "displacement", 0.25)
        dbg.set("perlin", "density", 4)
        dbg.set("color", "hue_shift", 32)   -- degrés
        dbg.set("color", "saturation", 0.75)
        dbg.set("color", "brightness", 0.6)  -- le halo éclaircit encore

        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
