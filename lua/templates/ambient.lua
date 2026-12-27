-- Template: Ambient
-- Description: Slow organic visuals for ambient music
-- BPM: 70
-- Nodes: SceneObjectNode, PerlinFxNode, ColorShiftNode, CameraNode, LightNode
return {
    name = "Ambient",
    bpm = 70,
    description = "Slow organic visuals for ambient music",
    setup = function()
        dbg.create_with_param("SceneObjectNode", "mesh", "mesh_file", "geosphere8000.mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create("MathNode", "drift")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("perlin", "displacement", 0.15)
        dbg.set("perlin", "density", 8)
        dbg.set("perlin", "timeDensity", 5.56)
        -- La teinte dérive d'un tour en vingt secondes.
        dbg.set_param("drift", "operation", "multiply")
        dbg.set("drift", "b", 18)
        dbg.link("time", "total", "drift", "a")
        dbg.link("drift", "out", "color", "hue_shift")

        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
