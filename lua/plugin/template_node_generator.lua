-- Plugin template: a node that produces a value over time.
--
-- process(self, ports, state) runs once per frame for every node of this type:
--   ports  the inputs, read by name; write an output to set it (a number, or a text)
--   state  a table of this node's own, kept from one frame to the next

return {
    onEnable = function(ctx)
        ctx.plugin.registerNodeType("my-generator", {
            category = "Source",
            color    = { 0.4, 0.8, 1.0, 1.0 },
            inputs   = { "speed" },
            outputs  = { "value" },
            params   = { speed = { default = 1.0, min = 0.0, max = 8.0 } },
            process  = function(self, ports, state)
                local now = bbfx.tempo.getBeat()
                state.phase = (state.phase or 0) + (now - (state.beat or now)) * ports.speed
                state.beat = now
                ports.value = math.sin(state.phase * 2.0 * math.pi)
            end,
        })
    end,
}
