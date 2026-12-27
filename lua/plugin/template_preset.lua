-- Plugin template: a preset, listed in the Presets panel while the plugin is enabled.

return {
    onEnable = function(ctx)
        ctx.plugin.registerPreset("my-preset", {
            category = "Geometry",
            nodes = {
                { name = "sphere", type = "SceneObjectNode", params = { mesh_file = "geosphere4500.mesh" } },
                { name = "waves",  type = "PerlinFxNode" },
            },
            links = {
                { from = "sphere", fromPort = "entity", to = "waves", toPort = "entity" },
            },
            primary = "waves",   -- the node the Studio selects
        })
    end,
}
