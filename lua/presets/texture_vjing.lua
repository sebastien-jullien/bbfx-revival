local ParamSpec = require "paramspec"
return {
    name = "texture_vjing", version = 2, category = "Composition",
    description = "An object changes its texture on every beat",
    tags = {"texture", "vj", "beat", "2006"},
    params = ParamSpec.declare({
        ParamSpec.float("auto_advance_bpm", 1.0, {min=0.25, max=4, label="Changes per beat"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "cycle",
            nodes = {
                {name="mesh",   type="SceneObjectNode"},
                {name="cycle",  type="TextureCycleNode",   params={textures="BumpyMetal.jpg;Water01.jpg;RustySteel.jpg;clouds.jpg;BeachStones.jpg;Chrome.jpg", mode="bpm_synced",
                    transition_time=0.1, auto_advance_bpm=params.auto_advance_bpm}},
                {name="bridge", type="MaterialBridgeNode", params={lighting_mode="lit"}},
                {name="light",  type="LightNode",          params={["position.y"]=60, ["position.z"]=120}},
            },
            links = {
                {from="cycle", fromPort="texture_ready", to="bridge", toPort="material_source"},
                {from="mesh", fromPort="entity", to="bridge", toPort="entity"},
            },
        }
    end
}
