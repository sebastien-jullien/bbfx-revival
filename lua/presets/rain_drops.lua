local ParamSpec = require "paramspec"
return {
    name = "rain_drops", version = 2, category = "Particle",
    description = "Gentle rain",
    tags = {"rain", "weather"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "Examples/Rain", {label="Template"}),
    }),
    build = function(params) return {type="ParticleNode", params=params} end
}
