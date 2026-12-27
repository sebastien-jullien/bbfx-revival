local ParamSpec = require "paramspec"
return {
    name = "fireflies", version = 2, category = "Particle",
    description = "Luminous firefly swarm",
    tags = {"fireflies", "glow"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "Examples/GreenyNimbus", {label="Template"}),
    }),
    build = function(params) return {type="ParticleNode", params=params} end
}
