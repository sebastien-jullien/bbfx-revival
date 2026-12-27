-- Plugin template: a set of outputs (projectors, screens).
--
-- File > Export Plugin > Output Template Plugin writes one from the current outputs.
-- Requires the `scene` permission.

local outputs = {
    { id = 0, width = 1920, height = 1080, monitorIndex = 1, fullscreen = true },
    { id = 1, width = 1920, height = 1080, monitorIndex = 2, fullscreen = true },
}

return {
    onEnable = function(ctx)
        -- Brought back at launch, on reload or by an undo: the open project stays as it is.
        if ctx.restored then return end
        bbfx.output.applyTemplate(outputs)
    end,
}
