-- Preset: video_scrub_loop
-- La vidéo va et vient toute seule ; le stick gauche (bouton A tenu) la pousse plus loin.
local ParamSpec = require "paramspec"
return {
    name = "video_scrub_loop", version = 2, category = "VJ",  -- v2 = Sprint S8 Lot AE : material flow wired
    description = "Video played back and forth; hold A and move the left stick to scrub it",
    tags = {"vj", "video", "scrub", "gamepad", "demo"},
    params = ParamSpec.declare({}),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "overlay",
            nodes = {
                {name="cam",      type="CameraNode"},
                {name="clip",     type="TheoraClipNode"},
                {name="slicer",   type="VideoSlicerNode"},
                {name="overlay",  type="FullscreenOverlayNode",
                  params={mode="screen_aligned"}},
                {name="sweep",    type="LFONode", params={frequency=0.1, amplitude=0.5, offset=0.5, waveform=1}},
                {name="position", type="MathNode"},
                {name="gamepad",  type="GamepadNode"},
                {name="router",   type="JoystickRouterNode",
                  params={button_index=0, axis_index=0, mode="hold_gate"}},
                -- v3.5.2 Sprint S8 Lot AE : MaterialBridge route slicer.material_out
                -- (i.e. le video clip materialisé scrubbed) vers le FullscreenOverlay.
                {name="bridge",   type="MaterialBridgeNode",
                  params={lighting_mode="unlit"}},
            },
            links = {
                {from="clip",    fromPort="playing",     to="slicer", toPort="clip"},
                {from="gamepad", fromPort="leftStickX",  to="router", toPort="axis"},
                {from="gamepad", fromPort="buttonA",     to="router", toPort="button"},
                {from="sweep",    fromPort="out",         to="position", toPort="a"},
                {from="router",   fromPort="gated_value", to="position", toPort="b"},
                {from="position", fromPort="out",         to="slicer",   toPort="playhead"},
                -- Material flow : slicer.material_out → bridge → overlay
                {from="slicer",  fromPort="material_ready", to="bridge",  toPort="material_source"},
                {from="overlay", fromPort="entity",         to="bridge",  toPort="entity"},
            },
            params = params,
        }
    end
}
