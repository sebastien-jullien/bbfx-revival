local ParamSpec = require "paramspec"
return {
    name = "split_tone_warm", version = 2, category = "PostProcess",
    description = "Warm look: golden light, soft contrast, rich colors",
    tags = {"color", "warm", "postprocess"},
    params = ParamSpec.declare({
        ParamSpec.compositor("compositor", "ColorLUT"),
        ParamSpec.float("lut_intensity", 1.0, {min=0, max=1}),
        ParamSpec.float("temperature", 0.8, {min=-1, max=1}),
        ParamSpec.float("tint", 0.15, {min=-1, max=1}),
        ParamSpec.float("contrast", 0.1, {min=-1, max=1}),
        ParamSpec.float("saturation", 0.2, {min=-1, max=1}),
    }),
    build = function(params) return {type="PostProcessNode", params=params} end
}
