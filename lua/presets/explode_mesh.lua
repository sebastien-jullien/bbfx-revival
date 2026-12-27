local ParamSpec = require "paramspec"
return {
    name = "explode_mesh", version = 2, category = "Shader",
    description = "The surface of an object bursts into spikes that never stop moving",
    tags = {"shader", "explode", "vertex", "deformation", "geometry"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "explode.vert"),
        ParamSpec.shader("frag_shader", "plasma.frag"),
        ParamSpec.float("intensity", 40, {min=0, max=200, label="Spikes"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="fx",   type="ShaderFxNode",    params={intensity=params.intensity}},
            },
            links = {
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
