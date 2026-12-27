-- Template: Full Performance
-- Description: Complete VJ set with all node types
-- BPM: 128
-- Nodes: SceneObjectNode, PerlinFxNode, ColorShiftNode, ParticleNode, PostProcessNode, CameraNode, LightNode, ShaderFxNode
return {
    name = "Full Performance",
    bpm = 128,
    description = "Complete VJ set pre-configured",
    setup = function()
        dbg.create("SceneObjectNode", "mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create("ParticleNode", "particles")
        dbg.create_with_param("PostProcessNode", "bloom", "compositor", "Bloom")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light1")
        dbg.create("LightNode", "light2")
        dbg.set("light1", "position.x", -80); dbg.set("light1", "position.y", 60); dbg.set("light1", "position.z", 90)
        dbg.set("light2", "position.x", 80);  dbg.set("light2", "position.y", 20); dbg.set("light2", "position.z", 90)
        dbg.set("perlin", "displacement", 0.3)
        dbg.set("perlin", "density", 4)
        dbg.set("color", "hue_shift", 180)   -- degrés
        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
