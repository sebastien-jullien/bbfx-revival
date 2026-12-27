-- Plasma Wave: a wave to link to anything, and the plasma shader that goes with it.
--
-- `PlasmaWave` gives a value and a colour that follow the tempo, pushed by whatever is linked
-- to `audio`: a band of a BandSplitNode, the RMS of an AudioAnalyzerNode, a fader...

local TAU = 2 * math.pi

local function process(self, ports, state)
    -- The phase adds up, so that changing the speed never makes the wave jump.
    local now = bbfx.tempo.getBeat()
    local step = math.max(0, now - (state.beat or now))
    state.beat = now
    state.phase = (state.phase or 0) + step * ports.speed

    local phase = state.phase + ports.audio * ports.audioGain
    ports.value = math.sin(phase * ports.scale * TAU)
    ports.r = 0.5 + 0.5 * math.sin(phase)
    ports.g = 0.5 + 0.5 * math.sin(phase + TAU / 3)
    ports.b = 0.5 + 0.5 * math.sin(phase + 2 * TAU / 3)
end

return {
    onEnable = function(ctx)
        ctx.plugin.registerNodeType("PlasmaWave", {
            category = "Source",
            color    = { 0.5, 0.9, 1.0, 1.0 },
            inputs   = { "speed", "scale", "audio", "audioGain" },
            outputs  = { "value", "r", "g", "b" },
            params   = {
                speed     = { default = 1.0,  min = 0.0,  max = 10 },
                scale     = { default = 0.25, min = 0.01, max = 1  },
                audio     = { default = 0.0,  min = 0.0,  max = 1  },
                audioGain = { default = 1.0,  min = 0.0,  max = 4  },
            },
            process = process,
        })
        ctx.plugin.registerPreset("plasma_wave", {
            category = "Shader",
            nodes = {
                { name = "wave",   type = "example.plasma-wave.PlasmaWave" },
                { name = "screen", type = "SceneObjectNode", params = { mesh_file = "geosphere4500.mesh" } },
                { name = "shader", type = "ShaderFxNode", params = {
                    vert_shader = "passthrough.vert",
                    frag_shader = ctx.plugin.loadShader("shaders/plasma_wave.frag"),
                } },
            },
            links = {
                { from = "screen", fromPort = "entity", to = "shader", toPort = "entity" },
                { from = "wave",   fromPort = "value",  to = "shader", toPort = "push" },
            },
            primary = "shader",
        })
    end,
}
