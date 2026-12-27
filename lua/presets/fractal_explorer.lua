local ParamSpec = require "paramspec"
return {
    name = "fractal_explorer", version = 2, category = "Composition",
    description = "Mandelbrot fractal on a screen, zooming in and out",
    tags = {"composition", "shader", "fractal", "math"},
    params = ParamSpec.declare({
        ParamSpec.shader("frag_shader", "mandelbrot.frag"),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            nodes = {
                -- Le plan livré est couché : redressé, il fait face à la caméra.
                {name="plane", type="SceneObjectNode", params={mesh_file="bbfx_plane.mesh", ["rotation.x"]=90}},
                {name="shader", type="ShaderFxNode", params={frag_shader=params.frag_shader or "mandelbrot.frag",
                    center_x=-0.745, center_y=0.11, max_iter=120}},
                {name="zoom", type="LFONode", params={frequency=0.05, amplitude=9, offset=10, waveform=0}},
            },
            links = {
                {from="plane", fromPort="entity", to="shader", toPort="entity"},
                {from="zoom", fromPort="out", to="shader", toPort="zoom"},
            }
        }
    end
}
