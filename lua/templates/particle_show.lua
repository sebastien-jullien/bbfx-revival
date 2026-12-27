-- Template: Particle Show
-- Description: 4 particle systems with different templates
-- BPM: 140
-- Nodes: 4x ParticleNode, CameraNode, LightNode
return {
    name = "Particle Show",
    bpm = 140,
    description = "Four particle systems: fire, sparks, snow and stars",
    setup = function()
        dbg.create_with_param("ParticleNode", "fire", "template", "BBFx/Fire")
        dbg.create_with_param("ParticleNode", "sparks", "template", "BBFx/SparkBurst")
        dbg.create_with_param("ParticleNode", "snow", "template", "BBFx/Snowfall")
        dbg.create_with_param("ParticleNode", "stars", "template", "BBFx/StarField")
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode", "light")
        dbg.set("fire", "position.x", -45); dbg.set("fire", "position.y", -30)
        dbg.set("sparks", "position.x", 45); dbg.set("sparks", "position.y", -10)
    end
}
