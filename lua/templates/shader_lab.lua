-- Template: Shader Lab
-- Description: An upright screen painted by a GPU shader
-- BPM: 120
-- Nodes: SceneObjectNode, ShaderFxNode, CameraNode
return {
    name = "Shader Lab",
    bpm = 120,
    description = "Explore GPU shaders",
    setup = function()
        dbg.create_with_param("SceneObjectNode", "mesh", "mesh_file", "bbfx_plane.mesh")
        dbg.create_with_shader("shader", "perlin_deform.glsl", "plasma.frag")
        dbg.create("CameraNode", "cam")
        _dbg_process_pending()  -- flush creates BEFORE set/link
        dbg.set("mesh", "rotation.x", 90)
        dbg.link("mesh", "entity", "shader", "entity")
    end
}
