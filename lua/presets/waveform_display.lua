local ParamSpec = require "paramspec"
return {
    name = "waveform_display", version = 2, category = "Shader",
    description = "Glowing wave whose height follows the sound of the microphone",
    tags = {"shader", "waveform", "audio", "visualization", "gpu"},
    params = ParamSpec.declare({
        ParamSpec.shader("frag_shader", "waveform.frag"),
        ParamSpec.float("amplitude", 0.35, {min=0, max=1, label="Height at full level"}),
        ParamSpec.float("frequency", 4.0, {min=0.5, max=20, label="Frequency"}),
        ParamSpec.float("thickness", 0.02, {min=0.001, max=0.1, label="Thickness"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "fx",
            nodes = {
                {name="mesh",     type="SceneObjectNode"},
                {name="fx",       type="ShaderFxNode",      params={vert_shader="passthrough.vert", frequency=params.frequency, thickness=params.thickness}},
                {name="mic",      type="AudioCaptureNode"},
                {name="analyzer", type="AudioAnalyzerNode"},
                {name="level",    type="MapperNode",        params={in_max=0.3, out_min=0.06, out_max=params.amplitude}},
            },
            links = {
                {from="mic", fromPort="audio", to="analyzer", toPort="audio"},
                {from="analyzer", fromPort="rms", to="level", toPort="in"},
                {from="level", fromPort="out", to="fx", toPort="amplitude"},
                {from="mesh", fromPort="entity", to="fx", toPort="entity"},
            },
        }
    end
}
