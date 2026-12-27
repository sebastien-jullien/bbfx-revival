local ParamSpec = require "paramspec"
return {
    name = "inflate_breath", version = 2, category = "Shader",
    description = "An object breathes: it swells, then shrinks back",
    tags = {"shader", "inflate", "vertex", "deformation", "geometry"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "inflate.vert"),
        ParamSpec.shader("frag_shader", "plasma.frag"),
        ParamSpec.float("amount", 40, {min=0, max=150, label="Swelling"}),
        ParamSpec.float("speed", 0.25, {min=0.02, max=4, label="Breaths per second"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh",   type="SceneObjectNode"},
                {name="fx",     type="ShaderFxNode",    params={vert_shader=params.vert_shader}},
                {name="breath", type="LFONode",         params={frequency=params.speed, amplitude=(params.amount or 40) / 2, offset=(params.amount or 40) / 2, waveform=0}},
            },
            links = {
                {from="breath", fromPort="out", to="fx", toPort="amount"},
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
