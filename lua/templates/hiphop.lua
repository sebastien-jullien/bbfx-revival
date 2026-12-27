-- Template: Hip-Hop
-- Description: Cool flowing visuals for hip-hop
-- BPM: 90
-- Nodes: SceneObjectNode, WaveVertexShader, ColorShiftNode, CameraNode, LightNode
return {
    name = "Hip-Hop",
    bpm = 90,
    description = "Cool flowing visuals for hip-hop",
    setup = function()
        dbg.create_with_param("SceneObjectNode", "mesh", "mesh_file", "torus.mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("perlin", "displacement", 0.2)
        dbg.set("perlin", "density", 5.33)
        dbg.set("color", "hue_shift", 108)   -- degrés

        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
