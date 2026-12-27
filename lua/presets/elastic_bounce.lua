local ParamSpec = require "paramspec"
return {
    name = "elastic_bounce", version = 2, category = "Geometry",
    description = "An object squashes and stretches on every beat",
    tags = {"bounce", "elastic", "beat"},
    params = ParamSpec.declare({
        ParamSpec.float("displacement", 0.4, {min=0, max=5, label="Displacement"}),
        ParamSpec.float("density", 1.0, {min=0.1, max=10, label="Density"}),
        ParamSpec.float("timeDensity", 2.67, {min=0.1, max=20, label="Bounce Slowness"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh",  type="SceneObjectNode", params={mesh_file="ogrehead.mesh"}},
                {name="fx",    type="PerlinFxNode",    params={density=params.density, timeDensity=params.timeDensity}},
                {name="beat",  type="BeatTriggerNode", params={attack=0.03, decay=0.4}},
                {name="light", type="LightNode",       params={["position.y"]=60, ["position.z"]=120}},
                {name="level", type="MapperNode",      params={out_max=params.displacement}},
            },
            links = {
                {from="time", fromPort="beat", to="beat", toPort="beat"},
                {from="beat", fromPort="envelope", to="level", toPort="in"},
                {from="level", fromPort="out", to="fx", toPort="displacement"},
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
