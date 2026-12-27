-- Template: Audio Reactive
-- Description: Microphone input drives visuals
-- BPM: détecté dans le son
-- Nodes: AudioCaptureNode, AudioAnalyzerNode, BeatDetectorNode, MapperNode, SceneObjectNode, PerlinFxNode, ColorShiftNode, ParticleNode, CameraNode, LightNode
return {
    name = "Audio Reactive",
    description = "Microphone input drives visuals",
    setup = function()
        dbg.create("SceneObjectNode", "mesh")
        dbg.create("PerlinFxNode", "perlin")
        dbg.create("ColorShiftNode", "color")
        dbg.create("ParticleNode", "particles")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.create("AudioCaptureNode", "mic")
        dbg.create("AudioAnalyzerNode", "analyzer")
        dbg.create("BeatDetectorNode", "beat")
        dbg.create("MapperNode", "level")
        -- Le niveau du son règle la déformation, de 0.05 dans le silence à 0.6 au plus fort.
        dbg.set("level", "in_max", 0.3)
        dbg.set("level", "out_min", 0.05)
        dbg.set("level", "out_max", 0.6)
        dbg.set("perlin", "timeDensity", 0.75)
        dbg.link("mic", "audio", "analyzer", "audio")
        dbg.link("analyzer", "audio", "beat", "audio")
        dbg.link("analyzer", "rms", "level", "in")
        dbg.link("level", "out", "perlin", "displacement")
        dbg.link("mesh", "entity", "perlin", "entity")
        dbg.link("mesh", "entity", "color", "entity")
    end
}
