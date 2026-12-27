local ParamSpec = require "paramspec"
return {
    name = "waveform_ring", version = 2, category = "Composition",
    description = "A ring that swells with the tempo, or with the sound once an AudioAnalyzerNode is linked to its shader",
    tags = {"composition", "audio", "shader", "geometry"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "audio_pulse.vert"),
        ParamSpec.float("amount", 0.35, {min=0, max=2, label="Swelling"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "shader",
            nodes = {
                {name="torus",  type="SceneObjectNode", params={mesh_file="torus.mesh", ["rotation.x"]=60}},
                {name="shader", type="ShaderFxNode",    params={vert_shader=params.vert_shader, amount=params.amount}},
                {name="color",  type="ColorShiftNode",  params={hue_shift=108}},
                {name="cam",    type="CameraNode"},
                {name="light",  type="LightNode"},
            },
            links = {
                {from="torus", fromPort="entity", to="shader", toPort="entity"},
                {from="torus", fromPort="entity", to="color", toPort="entity"},
            },
        }
    end
}
