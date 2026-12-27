local ParamSpec = require "paramspec"
return {
    name = "snowfall", version = 2, category = "Particle",
    description = "Gentle snowfall with wind",
    tags = {"snow", "winter"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "BBFx/Snowfall", {label="Template"}),
    }),
    build = function(params) return {type="ParticleNode", params=params} end
}
