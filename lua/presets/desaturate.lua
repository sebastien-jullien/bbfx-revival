local ParamSpec = require "paramspec"
return {
    name = "desaturate", version = 2, category = "Color",
    description = "Takes the color out of the whole picture: 0 keeps it, 1 is black and white",
    tags = {"color", "bw", "desaturate", "monochrome"},
    params = ParamSpec.declare({
        ParamSpec.float("amount", 1.0, {min=0, max=1, label="Amount"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "look",
            nodes = {
                {name="look", type="PostProcessNode", params={compositor="ColorLUT", saturation=-1, contrast=0, temperature=0, tint=0, lut_intensity=params.amount}},
            },
            links = {
            },
        }
    end
}
