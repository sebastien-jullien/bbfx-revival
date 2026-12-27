local ParamSpec = require "paramspec"
return {
    name = "flash_strobe", version = 2, category = "Color",
    description = "White flash on every beat, by a lamp in front of the scene",
    tags = {"flash", "strobe", "beat", "vj", "light"},
    params = ParamSpec.declare({
        ParamSpec.float("power", 8.0, {min=0, max=20, label="Light Power"}),
        ParamSpec.float("decay", 0.12, {min=0.01, max=2, label="Fall (s)"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "light",
            nodes = {
                {name="light", type="LightNode",       params={["position.y"]=60, ["position.z"]=120, ["diffuse.b"]=0.9}},
                {name="beat",  type="BeatTriggerNode", params={attack=0.005, decay=params.decay}},
                {name="level", type="MapperNode",      params={out_max=params.power}},
            },
            links = {
                {from="time", fromPort="beat", to="beat", toPort="beat"},
                {from="beat", fromPort="envelope", to="level", toPort="in"},
                {from="level", fromPort="out", to="light", toPort="power"},
            },
        }
    end
}
