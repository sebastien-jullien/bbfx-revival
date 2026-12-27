local ParamSpec = require "paramspec"
return {
    name = "audio_pulse_deform", version = 2, category = "Shader",
    description = "An object swells with the bass, the mids and the highs, or with the tempo when nothing is linked to them",
    tags = {"shader", "vertex", "deformation", "geometry", "pulse"},
    params = ParamSpec.declare({
        ParamSpec.shader("vert_shader", "audio_pulse.vert"),
        ParamSpec.shader("frag_shader", "plasma.frag"),
        ParamSpec.float("amount", 60, {min=0, max=200, label="Swelling"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="fx",   type="ShaderFxNode",    params={amount=params.amount}},
            },
            links = {
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
