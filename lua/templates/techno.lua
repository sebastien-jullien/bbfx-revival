-- Template: Techno
-- Description: Multi-mesh aggressive visuals for techno
-- BPM: 135
-- Nodes: 3x SceneObjectNode, PerlinFxNode, ColorShiftNode, CameraNode, LightNode
return {
    name = "Techno",
    bpm = 135,
    description = "Hard geometric visuals for techno",
    setup = function()
        dbg.create_with_param("SceneObjectNode", "mesh1", "mesh_file", "cube.mesh")
        dbg.create_with_param("SceneObjectNode", "mesh2", "mesh_file", "torus.mesh")
        dbg.create("SceneObjectNode", "mesh3")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create("CameraNode", "cam")
        dbg.set_param("cam", "look_at", "scene")
        dbg.create("LightNode", "light")
        -- Le cube au centre, l'anneau et la boule de part et d'autre.
        dbg.set("mesh2", "position.x", -95); dbg.set("mesh2", "position.z", -60); dbg.set("mesh2", "rotation.x", 60)
        dbg.set("mesh3", "position.x", 95);  dbg.set("mesh3", "position.z", -60)
        dbg.set("perlin", "displacement", 0.4)
        dbg.set("perlin", "density", 2.67)
        dbg.set("perlin", "timeDensity", 0.83)
        dbg.set("color", "hue_shift", 288)   -- degrés
        dbg.link("mesh1", "entity", "perlin", "entity")
        dbg.link("mesh1", "entity", "color", "entity")
    end
}
