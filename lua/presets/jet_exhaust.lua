local ParamSpec = require "paramspec"
return {
    name = "jet_exhaust", version = 2, category = "Particle",
    description = "Jet engine flame",
    tags = {"jet", "flame"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "Examples/JetEngine1", {label="Template"}),
        ParamSpec.float("emission_rate",100,{min=20,max=300,label="Rate"}),
        ParamSpec.float("velocity",1.0,{min=0.2,max=3,label="Speed of the flame"}),
    }),
    build = function(params) return {type="ParticleNode", params=params} end
}
