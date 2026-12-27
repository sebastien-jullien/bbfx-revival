local ParamSpec = require "paramspec"
return {
    name = "perlin_gpu_deform", version = 2, category = "Shader",
    description = "Moving noise swells and digs the surface of an object",
    tags = {"shader", "perlin", "gpu", "deformation", "geometry"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "perlin_gpu.vert"),
        ParamSpec.shader("frag_shader", "plasma.frag"),
        ParamSpec.float("displacement", 30, {min=0, max=150, label="Displacement"}),
        ParamSpec.float("density", 90, {min=5, max=200, label="Size of the bumps"}),
        ParamSpec.float("speed", 1.0, {min=0, max=15, label="Speed"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="fx",   type="ShaderFxNode",    params={displacement=params.displacement, density=params.density, speed=params.speed}},
            },
            links = {
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
