local ParamSpec = require "paramspec"
return {
    name = "wave_gpu_morph", version = 2, category = "Shader",
    description = "Waves run through the shape of an object",
    tags = {"shader", "wave", "gpu", "deformation", "geometry"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "wave_gpu.vert"),
        ParamSpec.shader("frag_shader", "plasma.frag"),
        ParamSpec.float("amplitude", 12, {min=0, max=60, label="Amplitude"}),
        ParamSpec.float("frequency", 0.08, {min=0.01, max=0.5, label="Frequency"}),
        ParamSpec.float("speed", 6.0, {min=0, max=30, label="Speed"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="fx",   type="ShaderFxNode",    params={amplitude=params.amplitude, frequency=params.frequency, speed=params.speed}},
            },
            links = {
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
