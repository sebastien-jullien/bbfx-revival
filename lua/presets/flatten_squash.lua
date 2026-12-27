local ParamSpec = require "paramspec"
return {
    name = "flatten_squash", version = 2, category = "Shader",
    description = "Squashes an object toward a disc: 0 is its own shape, 1 is flat",
    tags = {"shader", "flatten", "vertex", "deformation", "geometry"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "flatten.vert"),
        ParamSpec.shader("frag_shader", "plasma.frag"),
        ParamSpec.float("flatness", 0.7, {min=0, max=1, label="Flatness"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="fx",   type="ShaderFxNode",    params={flatness=params.flatness}},
            },
            links = {
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
