local ParamSpec = require "paramspec"
return {
    name = "monochrome_fade", version = 2, category = "Color",
    description = "The whole picture fades to black and white, then back to color",
    tags = {"color", "bw", "fade", "monochrome"},
    params = ParamSpec.declare({
        ParamSpec.float("speed", 0.1, {min=0.01, max=2, label="Fades per second"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "look",
            nodes = {
                {name="look", type="PostProcessNode", params={compositor="ColorLUT", saturation=-1, contrast=0, temperature=0, tint=0}},
                {name="fade", type="LFONode",         params={frequency=params.speed or 0.1, amplitude=0.5, offset=0.5, waveform=0}},
            },
            links = {
                {from="fade", fromPort="out", to="look", toPort="lut_intensity"},
            },
        }
    end
}
