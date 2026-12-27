local ParamSpec = require "paramspec"
return {
    name = "spectrogram_displacement", version = 2, category = "VJ",
    description = "The spectrum of the microphone paints a sphere that swells with the sound",
    tags = {"vj", "audio", "spectrogram", "displacement", "killer", "demo"},
    params = ParamSpec.declare({
        ParamSpec.float("displacement", 0.5, {min=0, max=2, label="Swelling at full level"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "mesh",
            nodes = {
                {name="cam",      type="CameraNode"},
                {name="light",    type="LightNode"},
                {name="mesh",     type="SceneObjectNode"},
                {name="audio",    type="AudioCaptureNode"},
                {name="analyzer", type="AudioAnalyzerNode"},
                {name="spectro",  type="SpectrogramTextureNode", params={colormap="viridis", frequency_scale="log"}},
                {name="level",    type="MapperNode",             params={in_max=0.3, out_min=0.03, out_max=params.displacement}},
                {name="perlin",   type="PerlinFxNode"},
                {name="bridge",   type="MaterialBridgeNode",     params={lighting_mode="lit"}},
            },
            links = {
                {from="audio", fromPort="audio", to="spectro", toPort="audio"},
                {from="audio", fromPort="audio", to="analyzer", toPort="audio"},
                {from="analyzer", fromPort="rms", to="level", toPort="in"},
                {from="level", fromPort="out", to="perlin", toPort="displacement"},
                {from="mesh", fromPort="entity", to="perlin", toPort="entity"},
                {from="spectro", fromPort="texture_ready", to="bridge", toPort="material_source"},
                {from="mesh", fromPort="entity", to="bridge", toPort="entity"},
            },
        }
    end
}
