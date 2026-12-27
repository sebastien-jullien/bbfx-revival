-- Plugin template: a node that turns an input into an output.

return {
    onEnable = function(ctx)
        ctx.plugin.registerNodeType("my-fx", {
            category = "Fx",
            color    = { 1.0, 0.6, 0.3, 1.0 },
            inputs   = { "in", "gain" },
            outputs  = { "out" },
            params   = { gain = { default = 1.0, min = 0.0, max = 4.0 } },
            process  = function(self, ports)
                ports.out = ports["in"] * ports.gain
            end,
        })
    end,
}
