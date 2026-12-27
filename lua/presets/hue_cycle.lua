local ParamSpec = require "paramspec"
return {
    name = "hue_cycle", version = 2, category = "Color",
    description = "Runs an object through every color of the rainbow, over and over",
    tags = {"color", "hue", "hsv", "cycle", "rainbow"},
    params = ParamSpec.declare({
        ParamSpec.float("speed", 0.1, {min=0.01, max=2, label="Turns per second"}),
        ParamSpec.float("saturation", 1.0, {min=0, max=2, label="Saturation"}),
        ParamSpec.float("brightness", 1.0, {min=0, max=2, label="Brightness"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "color",
            nodes = {
                {name="color", type="ColorShiftNode", params={saturation=params.saturation, brightness=params.brightness}},
                {name="sweep", type="LFONode",        params={frequency=params.speed or 0.1, amplitude=180, offset=180, waveform=3}},
            },
            links = {
                {from="sweep", fromPort="out", to="color", toPort="hue_shift"},
            },
        }
    end
}
