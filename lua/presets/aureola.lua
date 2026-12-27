local ParamSpec = require "paramspec"
return {
    name = "aureola", version = 2, category = "Particle",
    description = "Luminous halo",
    tags = {"halo", "aureola"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "Examples/Aureola", {label="Template"}),
        ParamSpec.float("emission_rate",5,{min=1,max=20,label="Rate"}),
    }),
    build = function(params) return {type="ParticleNode", params=params} end
}
