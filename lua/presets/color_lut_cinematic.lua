local ParamSpec = require "paramspec"
return {
    name = "color_lut_cinematic", version = 2, category = "PostProcess",
    description = "Cold cinema look: blue cast, deep contrast, muted colors",
    tags = {"color", "grading", "cinematic", "cold", "postprocess"},
    params = ParamSpec.declare({
        ParamSpec.compositor("compositor", "ColorLUT"),
        ParamSpec.float("lut_intensity", 1.0, {min=0, max=1}),
        ParamSpec.float("temperature", -0.6, {min=-1, max=1}),
        ParamSpec.float("tint", 0.1, {min=-1, max=1}),
        ParamSpec.float("contrast", 0.4, {min=-1, max=1}),
        ParamSpec.float("saturation", -0.35, {min=-1, max=1}),
    }),
    build = function(params) return {type="PostProcessNode", params=params} end
}
