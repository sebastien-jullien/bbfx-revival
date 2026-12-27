-- L-System Tree: a branching tree computed from an L-system.
--
-- The node publishes the name of its mesh in the text output `meshName`. Link that output to
-- the `mesh_source` input of a SceneObjectNode to see the tree; the "tree" preset does it.

local function clamp(value, low, high)
    return math.max(low, math.min(high, value))
end

local function process(self, ports, state)
    local iterations = math.floor(clamp(ports.iterations, 1, 5))
    local angle = clamp(ports.angle, 5, 90)
    local length = clamp(ports.length, 0.1, 5)
    -- Computing the tree is only worth it when a setting changes what we see.
    local key = string.format("%d:%.1f:%.2f", iterations, angle, length)
    if key ~= state.key then
        state.key = key
        state.mesh = bbfx.lsystem.create({
            axiom = "F",
            rules = { F = "F[+F]F[-F]F" },
            iterations = iterations,
            angle = angle,
            step = length,
        }).generateMesh(self:getName() .. "_tree")
    end
    ports.meshName = state.mesh
end

return {
    onEnable = function(ctx)
        ctx.plugin.registerNodeType("LSystemTree", {
            category = "Scene",
            color    = { 0.3, 0.8, 0.4, 1.0 },
            inputs   = { "iterations", "angle", "length" },
            outputs  = { "meshName" },
            params   = {
                iterations = { default = 3,    min = 1,   max = 5  },
                angle      = { default = 25.7, min = 5.0, max = 90 },
                length     = { default = 1.0,  min = 0.1, max = 5  },
            },
            process = process,
        })
        ctx.plugin.registerPreset("tree", {
            category = "Geometry",
            nodes = {
                { name = "tree",   type = "example.lsystem-tree.LSystemTree", params = { iterations = 4 } },
                { name = "object", type = "SceneObjectNode", params = { ["rotation.z"] = 90, ["position.y"] = -10,
                    ["scale.x"] = 0.7, ["scale.y"] = 0.7, ["scale.z"] = 0.7 } },
            },
            links = {
                { from = "tree", fromPort = "meshName", to = "object", toPort = "mesh_source" },
            },
            primary = "tree",
        })
    end,
}
