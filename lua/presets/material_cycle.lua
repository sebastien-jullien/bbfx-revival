local ParamSpec = require "paramspec"
return {
    name = "material_cycle", version = 2, category = "Color",
    description = "Fast run through very saturated colors",
    tags = {"color", "hue", "cycle", "saturated"},
    params = ParamSpec.declare({
        ParamSpec.float("speed", 0.4, {min=0.01, max=4, label="Turns per second"}),
        ParamSpec.float("saturation", 1.2, {min=0, max=2, label="Saturation"}),
        ParamSpec.float("brightness", 1.0, {min=0, max=2, label="Brightness"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "color",
            nodes = {
                {name="color", type="ColorShiftNode", params={saturation=params.saturation, brightness=params.brightness}},
                {name="sweep", type="LFONode",        params={frequency=params.speed or 0.4, amplitude=180, offset=180, waveform=3}},
            },
            links = {
                {from="sweep", fromPort="out", to="color", toPort="hue_shift"},
            },
        }
    end
}
