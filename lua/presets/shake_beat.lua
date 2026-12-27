local ParamSpec = require "paramspec"
return {
    name = "shake_beat", version = 2, category = "Camera",
    description = "Orbit camera shaken by every beat",
    tags = {"camera", "shake", "beat"},
    params = ParamSpec.declare({
        ParamSpec.float("shake_intensity", 2.2, {min=0, max=6, label="Shake"}),
        ParamSpec.float("orbit_radius", 220, {min=5, max=500, label="Radius"}),
        ParamSpec.float("orbit_speed", 0.3, {min=0, max=4, label="Speed"}),
    }),
    build = function(params)
        return {
            type = "CompositionNode",
            primary = "cam",
            nodes = {
                {name="cam",   type="CameraNode",      params={mode="shake", orbit_radius=params.orbit_radius, orbit_speed=params.orbit_speed, orbit_height=40}},
                {name="beat",  type="BeatTriggerNode", params={attack=0.005, decay=0.3}},
                {name="level", type="MapperNode",      params={out_max=params.shake_intensity}},
            },
            links = {
                {from="time", fromPort="beat", to="beat", toPort="beat"},
                {from="beat", fromPort="envelope", to="level", toPort="in"},
                {from="level", fromPort="out", to="cam", toPort="shake_intensity"},
            },
        }
    end
}
