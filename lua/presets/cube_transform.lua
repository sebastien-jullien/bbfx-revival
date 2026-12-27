local ParamSpec = require "paramspec"
return {
    name = "cube_transform", version = 2, category = "Composition",
    description = "Cube that bursts on every beat, then comes back together",
    tags = {"composition", "geometry", "mesh", "beat", "explode"},
    params = ParamSpec.declare({
        ParamSpec.float("displacement", 0.6, {min=0, max=2, label="Burst"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "perlin",
            nodes = {
                {name="mesh",   type="SceneObjectNode", params={mesh_file="cube.mesh"}},
                {name="perlin", type="PerlinFxNode",    params={density=2.67}},
                {name="color",  type="ColorShiftNode",  params={hue_shift=144}},
                {name="cam",    type="CameraNode"},
                {name="light",  type="LightNode",       params={["position.y"]=60, ["position.z"]=120}},
                {name="beat",   type="BeatTriggerNode", params={attack=0.02, decay=0.35}},
                {name="level",  type="MapperNode",      params={out_max=params.displacement}},
            },
            links = {
                {from="time", fromPort="beat", to="beat", toPort="beat"},
                {from="beat", fromPort="envelope", to="level", toPort="in"},
                {from="level", fromPort="out", to="perlin", toPort="displacement"},
                {from="mesh", fromPort="entity", to="perlin", toPort="entity"},
                {from="mesh", fromPort="entity", to="color", toPort="entity"},
            },
        }
    end
}
