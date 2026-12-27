local ParamSpec = require "paramspec"
return {
    name = "spark_burst", version = 2, category = "Particle",
    description = "A burst of sparks on every beat",
    tags = {"sparks", "beat"},
    params = ParamSpec.declare({
        ParamSpec.particle("template", "BBFx/SparkBurst", {label="Template"}),
        ParamSpec.float("velocity", 1.0, {min=0.1, max=4, label="Speed of the sparks"}),
        ParamSpec.float("emission_rate", 1500, {min=100, max=5000, label="Sparks per second"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "sparks",
            nodes = {
                {name="sparks", type="ParticleNode",    params={template=params.template, velocity=params.velocity}},
                {name="beat",   type="BeatTriggerNode", params={attack=0.005, decay=0.12}},
                {name="level",  type="MapperNode",      params={out_min=1, out_max=params.emission_rate}},
            },
            links = {
                {from="time", fromPort="beat", to="beat", toPort="beat"},
                {from="beat", fromPort="envelope", to="level", toPort="in"},
                {from="level", fromPort="out", to="sparks", toPort="emission_rate"},
            },
        }
    end
}
