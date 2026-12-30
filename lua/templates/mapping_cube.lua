-- Template: Mapping a Cube
-- Description: A cube seen by its edge, one projector for each side
-- BPM: 120
-- Nodes: SceneObjectNode, FacesNode, TheoraClipNode, GraphicNode, CameraNode, EnvironmentNode
return {
    name = "Mapping a Cube",
    bpm = 120,
    description = "A cube seen by its edge, one projector for each side: only the corners are left to adjust",
    setup = function()
        -- The support. To use your own: choose your 3D file in its Mesh setting, everything else stays.
        dbg.create_with_param("SceneObjectNode", "support", "mesh_file", "support_cube.mesh")
        dbg.create("FacesNode", "faces")
        dbg.create_with_param("TheoraClipNode", "film", "filename", "resources/pack/video/kaleido.ogg")
        dbg.create("GraphicNode", "drawing")
        dbg.create("CameraNode", "audience")
        dbg.create("EnvironmentNode", "dark")
        _dbg_process_pending()  -- flush creates BEFORE set/link
        -- Only the pictures are projected: black around, no light and no reflection on the support, colors as they are.
        dbg.hdr(true)
        dbg.look("exact", 1)
        dbg.set("dark", "strength", 0)
        for _, part in ipairs({ "r", "g", "b" }) do dbg.set("dark", "ambient." .. part, 0) end
        dbg.set("support", "rotation.y", 45)                -- an edge faces the audience
        -- The picture for the faces: square, a new drawing every bar.
        dbg.set_param("drawing", "shown", "nowhere")
        dbg.set_param("drawing", "format", "square")
        dbg.set("drawing", "renew", 4)
        dbg.set("drawing", "sound", 0.4)
        dbg.link("support", "entity", "faces", "entity")
        dbg.link("film", "material_ready", "faces", "face_1")
        dbg.link("drawing", "texture_ready", "faces", "face_2")
        dbg.set("faces", "beats", 16)                       -- the two pictures change sides
        dbg.set("faces", "sound", 0.4)
        dbg.set_param("audience", "look_at", "scene")
        dbg.set("audience", "orbit_speed", 0)
        dbg.set("audience", "orbit_radius", 190)
        -- Each projector has its own point of view, square on to its side of the cube.
        local place = 190 * math.sqrt(0.5)
        local outputs = dbg.outputs()      -- outputs already there are used again
        for i, one in ipairs({ { "Left projector", 0, -place, -45 }, { "Right projector", 0.5, place, 45 } }) do
            local zone = dbg.zone_add(one[1], one[2], 0, 0.5, 1)
            dbg.zone_camera(zone, true, one[3], 0, place, one[4], 0, 34)
            dbg.zone_assign(zone, outputs[i] and outputs[i].id or dbg.output_add(1920, 1080))
        end
    end
}
