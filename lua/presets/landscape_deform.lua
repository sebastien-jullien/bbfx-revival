local ParamSpec = require "paramspec"
return {
    name = "landscape_deform", version = 2, category = "Composition",
    description = "Hills that rise with the tempo and slowly change color",
    tags = {"composition", "shader", "landscape", "deformation"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "landscape.vert"),
        ParamSpec.float("relief", 0.3, {min=0, max=1, label="Relief"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "shader",
            nodes = {
                {name="plane",  type="SceneObjectNode", params={mesh_file="terrain_1m.mesh", ["scale.x"]=170, ["scale.y"]=170, ["scale.z"]=170, ["position.y"]=-20, ["rotation.x"]=12}},
                {name="shader", type="ShaderFxNode",    params={vert_shader=params.vert_shader, frag_shader="passthrough.frag", relief=params.relief}},
                {name="color",  type="ColorShiftNode"},
                {name="sweep",  type="LFONode",         params={frequency=0.05, amplitude=180, offset=180, waveform=3}},
                {name="cam",    type="CameraNode"},
                {name="light",  type="LightNode"},
            },
            links = {
                {from="plane", fromPort="entity", to="shader", toPort="entity"},
                {from="sweep", fromPort="out", to="color", toPort="hue_shift"},
                {from="plane", fromPort="entity", to="color", toPort="entity"},
            },
        }
    end
}
