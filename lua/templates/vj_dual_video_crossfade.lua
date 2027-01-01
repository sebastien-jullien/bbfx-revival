-- Template: VJ Dual Video Crossfade  (v3.5.2 Sprint S8 Lot AF — CDC OBJ-352-114)
-- Description: 2 TheoraClips + VideoCrossfadeNode + FullscreenOverlay + Gamepad + JoystickRouter.
--   - X = clip A starts again
--   - B = clip B starts again
--   - A held + left stick = crossfade
-- BPM: 120
return {
    name = "VJ Dual Video Crossfade",
    bpm = 120,
    description = "Two videos crossfaded live from a gamepad: hold A and push the left stick to fade, X and B start each video again.",
    setup = function()
        -- ── Phase 1 : all creates ──
        dbg.create("CameraNode", "cam")
        dbg.create("LightNode",  "light")
        dbg.create("TheoraClipNode", "clip_a")
        dbg.create("TheoraClipNode", "clip_b")
        dbg.create("VideoCrossfadeNode", "xfade")
        dbg.create("FullscreenOverlayNode", "overlay")
        dbg.material_bridge("bridge", "", "unlit")
        dbg.create("GamepadNode", "gamepad")
        dbg.create("JoystickRouterNode", "router_beta")
        _dbg_process_pending()  -- flush creates BEFORE set_param/link

        -- ── Phase 2 : param config ──
        dbg.set_param("router_beta",   "button_index", "0")
        dbg.set_param("router_beta",   "axis_index",   "0")
        dbg.set_param("router_beta",   "mode",         "hold_gate")
        dbg.set_param("clip_a", "filename", "resources/pack/video/liquid.ogg")
        dbg.set_param("clip_b", "filename", "resources/pack/video/kaleido.ogg")

        -- ── Phase 3 : links ──
        dbg.link("clip_a",        "playing",        "xfade",         "clip_a")
        dbg.link("clip_b",        "playing",        "xfade",         "clip_b")
        dbg.link("gamepad",       "leftStickX",     "router_beta",   "axis")
        dbg.link("gamepad",       "buttonA",        "router_beta",   "button")
        dbg.link("router_beta",   "gated_value",    "xfade",         "beta")
        -- Un bouton par canal : sa vidéo repart du début, sur le temps.
        dbg.link("gamepad",       "buttonX",        "clip_a",        "jump")
        dbg.link("gamepad",       "buttonB",        "clip_b",        "jump")
        -- Material flow : xfade.material_out → bridge → overlay.material (multi-target).
        dbg.link("xfade",         "material_ready", "bridge",        "material_source")
        dbg.link("overlay",       "entity",         "bridge",        "entity")
    end
}
