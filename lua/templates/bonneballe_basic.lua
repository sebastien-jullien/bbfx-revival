-- Template: BonneBalle Basic
-- Description: Geosphere + Perlin deformation + color shift + orbit camera + light
-- BPM: 120
-- Nodes: SceneObjectNode, PerlinFxNode, ColorShiftNode, CameraNode, LightNode
return {
    name = "BonneBalle Basic",
    bpm = 120,
    description = "Geosphere + Perlin + orbit camera",
    setup = function()
        dbg.create("SceneObjectNode", "mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("perlin", "displacement", 0.3)
        dbg.set("perlin", "density", 4)
        dbg.set("color", "hue_shift", 180)   -- degrés

        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
