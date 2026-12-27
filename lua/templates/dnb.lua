-- Template: Drum & Bass
-- Description: Fast nervous visuals with chromatic aberration
-- BPM: 172
-- Nodes: SceneObjectNode, PerlinFxNode, ParticleNode, ColorShiftNode, PostProcessNode, CameraNode, LightNode
return {
    name = "Drum & Bass",
    bpm = 172,
    description = "Fast nervous visuals for D&B",
    setup = function()
        dbg.create("SceneObjectNode", "mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ParticleNode", "particles")
        dbg.create("ColorShiftNode", "color")
        dbg.create_with_param("PostProcessNode", "chromatic", "compositor", "ChromaticAberration")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("perlin", "displacement", 0.35)
        dbg.set("perlin", "density", 2)
        dbg.set("perlin", "timeDensity", 0.56)
        dbg.set("color", "hue_shift", 252)   -- degrés
        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
