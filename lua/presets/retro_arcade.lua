local ParamSpec = require "paramspec"
return {
    name = "retro_arcade", version = 2, category = "Composition",
    description = "The picture of an old terminal: a few colors, written with characters",
    tags = {"composition", "retro", "postprocess", "pixel"},
    params = ParamSpec.declare({}),
    build = function(params)
        return {
            type = "CompositionNode",
            nodes = {
                {name="mesh", type="SceneObjectNode"},
                {name="color", type="ColorShiftNode", params={saturation=0.8}},
                {name="pp_colors", type="PostProcessNode", params={compositor="Posterize"}},
                {name="pp_ascii", type="PostProcessNode", params={compositor="ASCII"}},
                {name="cam", type="CameraNode"},
                {name="light", type="LightNode"},
            },
            links = {
                {from="mesh", fromPort="entity", to="color", toPort="entity"},
            }
        }
    end
}
