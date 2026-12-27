local ParamSpec = require "paramspec"
return {
    name = "frequency_landscape", version = 2, category = "Composition",
    description = "Hills raised by the bass, the mids and the highs of the microphone",
    tags = {"composition", "audio", "shader", "landscape"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "landscape.vert"),
        ParamSpec.float("relief", 0.3, {min=0, max=1, label="Relief"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "shader",
            nodes = {
                {name="plane",    type="SceneObjectNode",   params={mesh_file="terrain_1m.mesh", ["scale.x"]=170, ["scale.y"]=170, ["scale.z"]=170, ["position.y"]=-20, ["rotation.x"]=12}},
                {name="shader",   type="ShaderFxNode",      params={vert_shader=params.vert_shader, frag_shader="passthrough.frag", relief=params.relief}},
                {name="mic",      type="AudioCaptureNode"},
                {name="analyzer", type="AudioAnalyzerNode"},
                {name="low",      type="MapperNode",        params={in_max=0.2}},
                {name="mids",     type="MapperNode",        params={in_max=0.2}},
                {name="highs",    type="MapperNode",        params={in_max=0.2}},
                {name="cam",      type="CameraNode"},
                {name="light",    type="LightNode"},
            },
            links = {
                {from="plane", fromPort="entity", to="shader", toPort="entity"},
                {from="mic", fromPort="audio", to="analyzer", toPort="audio"},
                {from="analyzer", fromPort="band_1", to="low", toPort="in"},
                {from="analyzer", fromPort="band_3", to="mids", toPort="in"},
                {from="analyzer", fromPort="band_6", to="highs", toPort="in"},
                {from="low", fromPort="out", to="shader", toPort="bass"},
                {from="mids", fromPort="out", to="shader", toPort="mid"},
                {from="highs", fromPort="out", to="shader", toPort="high"},
            },
        }
    end
}
