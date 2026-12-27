local ParamSpec = require "paramspec"
return {
    name = "texture_sweep", version = 2, category = "Shader",
    description = "Sphere tracing shader with morphing geometry",
    tags = {"shader", "sphere_trace", "morph", "gpu"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "passthrough.vert"),
        ParamSpec.shader("frag_shader", "sphere_trace.frag"),
        ParamSpec.float("morph", 0.5, {min=0, max=1, label="Morph"}),
        ParamSpec.float("rotation_speed", 3.0, {min=0, max=15, label="Rotation Speed"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="fx",   type="ShaderFxNode"},
            },
            links = {
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
            params = params,
        }
    end
}
