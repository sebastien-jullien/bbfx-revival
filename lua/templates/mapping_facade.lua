-- Template: Mapping a Building
-- Description: The front of a building, shared between two projectors whose pictures melt together
-- BPM: 120
-- Nodes: SceneObjectNode, FacesNode, TheoraClipNode, GraphicNode, CameraNode, EnvironmentNode
return {
    name = "Mapping a Building",
    bpm = 120,
    description = "The front of a building, shared between two projectors whose pictures melt together: only the corners are left to adjust",
    setup = function()
        -- The support. To use your own: choose your 3D file in its Mesh setting, everything else stays.
        dbg.create_with_param("SceneObjectNode", "support", "mesh_file", "support_modern.mesh")
        dbg.create("FacesNode", "faces")
        dbg.create_with_param("TheoraClipNode", "film", "filename", "resources/pack/video/liquid.ogg")
        dbg.create_with_param("TheoraClipNode", "windows", "filename", "resources/pack/video/stripes.ogg")
        dbg.create("GraphicNode", "drawing")
        dbg.create("CameraNode", "projector")
        dbg.create("EnvironmentNode", "dark")
        _dbg_process_pending()  -- flush creates BEFORE set/link
        -- Only the pictures are projected: black around, no light and no reflection on the support, colors as they are.
        dbg.hdr(true)
        dbg.look("exact", 1)
        dbg.set("dark", "strength", 0)
        for _, part in ipairs({ "r", "g", "b" }) do dbg.set("dark", "ambient." .. part, 0) end
        dbg.set_param("drawing", "shown", "nowhere")
        dbg.set("drawing", "renew", 4)
        dbg.set("drawing", "sound", 0.4)
        -- Tower, block, attic, ground floor, bays, strips, side, underside: the pictures come round in that order.
        dbg.link("support", "entity", "faces", "entity")
        dbg.link("drawing", "texture_ready", "faces", "face_1")
        dbg.link("film", "material_ready", "faces", "face_2")
        dbg.link("windows", "material_ready", "faces", "face_3")
        dbg.set("faces", "sound", 0.5)
        -- Where the projectors stand: straight in front, the building fills the picture.
        dbg.set_param("projector", "look_at", "scene")
        dbg.set("projector", "orbit_speed", 0)
        dbg.set("projector", "orbit_height", 0)
        dbg.set("projector", "orbit_radius", 200)
        dbg.set("projector", "fov", 15)
        -- Two halves that overlap by a tenth of the picture, each fading out towards the other.
        local share = 0.1 / 0.55
        local outputs = dbg.outputs()      -- outputs already there are used again
        for i, name in ipairs({ "Left projector", "Right projector" }) do
            local zone, output = dbg.zone_add(name, i == 1 and 0 or 0.45, 0, 0.55, 1), outputs[i] and outputs[i].id or dbg.output_add(1920, 1080)
            dbg.zone_assign(zone, output)
            dbg.output_blend(output, i == 1 and 0 or share, i == 1 and share or 0, 0, 0, 2.2)
        end
    end
}
