local ParamSpec = require "paramspec"
return {
    name = "tunnel_party", version = 2, category = "Composition",
    description = "Particle tunnel that rushes and flares on every beat",
    tags = {"composition", "particle", "tunnel", "beat"},
    params = ParamSpec.declare({}),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "tunnel",
            nodes = {
                {name="tunnel", type="ParticleNode",    params={template="BBFx/ParticleTunnel", ["position.z"]=125}},
                {name="cam",    type="CameraNode"},
                {name="beat",   type="BeatTriggerNode", params={attack=0.01, decay=0.3}},
                {name="rush",   type="MapperNode",      params={out_min=0.6, out_max=3}},
                {name="flare",  type="MapperNode",      params={out_min=0.35, out_max=0.9}},
            },
            links = {
                {from="time", fromPort="beat", to="beat", toPort="beat"},
                {from="beat", fromPort="envelope", to="rush", toPort="in"},
                {from="beat", fromPort="envelope", to="flare", toPort="in"},
                {from="rush", fromPort="out", to="tunnel", toPort="speed"},
                {from="flare", fromPort="out", to="tunnel", toPort="particle_size"},
            },
        }
    end
}
