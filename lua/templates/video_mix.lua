-- Template: Video Mix
-- Description: 2 videos that fade into each other
-- BPM: 120
-- Nodes: 2x TheoraClipNode, VideoCrossfadeNode, FullscreenOverlayNode, LFONode
return {
    name = "Video Mix",
    bpm = 120,
    description = "2 video sources with crossfade",
    setup = function()
        dbg.create("TheoraClipNode", "source1")
        dbg.create_with_param("TheoraClipNode", "source2", "filename", "resources/video/bombe_reverse.ogg")
        dbg.create("VideoCrossfadeNode", "mix")
        dbg.create("FullscreenOverlayNode", "screen")
        dbg.create("LFONode", "fade")
        _dbg_process_pending()  -- flush creates BEFORE set/link
        -- The fade goes from one video to the other and back in 8 seconds.
        dbg.set("fade", "frequency", 0.125)
        dbg.set("fade", "amplitude", 0.5)
        dbg.set("fade", "offset", 0.5)
        dbg.link("source1", "playing", "mix", "clip_a")
        dbg.link("source2", "playing", "mix", "clip_b")
        dbg.link("fade", "out", "mix", "beta")
        dbg.link("mix", "material_ready", "screen", "material_source")
    end
}
