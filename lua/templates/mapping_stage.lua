-- Template: Mapping a Stage
-- Description: Seven panels and a DJ booth, lit by a projector on each side of the stage
-- BPM: 126
-- Nodes: SceneObjectNode, FacesNode, TheoraClipNode, GraphicNode, CameraNode, EnvironmentNode
return {
    name = "Mapping a Stage",
    bpm = 126,
    description = "Seven panels and a DJ booth, lit by a projector on each side of the stage: only the corners are left to adjust",
    setup = function()
        -- The support. To use your own: choose your 3D file in its Mesh setting, everything else stays.
        dbg.create_with_param("SceneObjectNode", "support", "mesh_file", "support_panels.mesh")
        dbg.create("FacesNode", "faces")
        dbg.create_with_param("TheoraClipNode", "film", "filename", "resources/pack/video/lava.ogg")
        dbg.create("GraphicNode", "drawing")
        dbg.create("GraphicNode", "stripes")
        dbg.create("CameraNode", "audience")
        dbg.create("EnvironmentNode", "dark")
        _dbg_process_pending()  -- flush creates BEFORE set/link
        -- Only the pictures are projected: black around, no light and no reflection on the support, colors as they are.
        dbg.hdr(true)
        dbg.look("exact", 1)
        dbg.set("dark", "strength", 0)
        for _, part in ipairs({ "r", "g", "b" }) do dbg.set("dark", "ambient." .. part, 0) end
        for _, one in ipairs({ "drawing", "stripes" }) do
            dbg.set_param(one, "shown", "nowhere")
            dbg.set_param(one, "format", "9:16")
            dbg.set(one, "sound", 0.5)
        end
        dbg.set("drawing", "renew", 4)
        dbg.set_param("stripes", "shape", "stripes")
        dbg.set("stripes", "size", 1)
        dbg.set("stripes", "repeat", 12)
        dbg.set("stripes", "turn", 45)
        dbg.set("stripes", "speed", 0.5)
        -- Panels 1 to 7 from left to right, then the booth. Every bar, the pictures move one panel to the left.
        dbg.link("support", "entity", "faces", "entity")
        dbg.link("film", "material_ready", "faces", "face_1")
        dbg.link("drawing", "texture_ready", "faces", "face_2")
        dbg.link("stripes", "texture_ready", "faces", "face_3")
        dbg.set("faces", "beats", 4)
        dbg.set("faces", "sound", 0.6)
        dbg.set_param("audience", "look_at", "scene")
        dbg.set("audience", "orbit_speed", 0)
        dbg.set("audience", "orbit_radius", 160)
        dbg.set("audience", "orbit_height", 10)
        dbg.set("audience", "fov", 30)
        -- One projector on each side, each with its own point of view. They share the middle panels, where each fades out.
        local outputs = dbg.outputs()      -- outputs already there are used again
        for i, one in ipairs({ { "Left projector", -22 }, { "Right projector", 22 } }) do
            local zone, output = dbg.zone_add(one[1], i == 1 and 0 or 0.45, 0, 0.55, 1), outputs[i] and outputs[i].id or dbg.output_add(1920, 1080)
            dbg.zone_camera(zone, true, one[2], 0, 160, 0, 0, 17)
            dbg.zone_assign(zone, output)
            dbg.output_blend(output, i == 1 and 0 or 0.45, i == 1 and 0.45 or 0, 0, 0, 2.2)
        end
    end
}
