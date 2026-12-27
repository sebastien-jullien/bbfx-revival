local ParamSpec = require "paramspec"
return {
    name = "star_field", version = 2, category = "Particle",
    description = "Star field traversal",
    tags = {"stars", "space"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "BBFx/StarField", {label="Template"}),
    }),
    build = function(params) return {type="ParticleNode", params=params} end
}
