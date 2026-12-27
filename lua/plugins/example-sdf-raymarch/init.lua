-- SDF Raymarch: three signed distance fields, as a mesh or as a shader.
--
-- `SDFRaymarch` turns the field into a mesh; link its text output `meshName` to the
-- `mesh_source` input of a SceneObjectNode. The "raymarch" preset draws the same shapes with
-- the plugin's shader instead, without any mesh.

local sdf = bbfx.sdf

local fields = {
    [0] = function(softness)
        return function(x, y, z)
            return sdf.opSmoothUnion(sdf.sphere(x, y, z, -0.4, 0, 0, 0.5), sdf.sphere(x, y, z, 0.4, 0, 0, 0.5), softness)
        end
    end,
    [1] = function()
        return function(x, y, z) return sdf.box(x, y, z, 0, 0, 0, 0.5, 0.5, 0.5) end
    end,
    [2] = function()
        return function(x, y, z) return sdf.torus(x, y, z, 0, 0, 0, 0.7, 0.2) end
    end,
}

local function process(self, ports, state)
    local shape = math.floor(math.max(0, math.min(2, ports.shape)))
    local softness = math.max(0.01, math.min(1, ports.softness))
    -- Only the two spheres are blended: `softness` changes nothing for the others.
    local key = shape == 0 and string.format("0:%.2f", softness) or tostring(shape)
    if key ~= state.key then
        state.key = key
        state.mesh = sdf.toMesh(self:getName() .. "_sdf", fields[shape](softness),
            -1.2, -1.2, -1.2, 1.2, 1.2, 1.2, 24)
    end
    ports.meshName = state.mesh
end

return {
    onEnable = function(ctx)
        ctx.plugin.registerNodeType("SDFRaymarch", {
            category = "Geometry",
            color    = { 0.7, 0.5, 1.0, 1.0 },
            inputs   = { "shape", "softness" },
            outputs  = { "meshName" },
            params   = {
                shape    = { default = 0,   min = 0,    max = 2 },
                softness = { default = 0.3, min = 0.01, max = 1 },
            },
            process = process,
        })
        ctx.plugin.registerPreset("sdf_mesh", {
            category = "Geometry",
            nodes = {
                { name = "field",  type = "example.sdf-raymarch.SDFRaymarch" },
                { name = "object", type = "SceneObjectNode" },
                { name = "light",  type = "LightNode", params = { ["position.x"] = 20, ["position.y"] = 40, ["position.z"] = 40 } },
            },
            links = {
                { from = "field", fromPort = "meshName", to = "object", toPort = "mesh_source" },
            },
            primary = "field",
        })
        ctx.plugin.registerPreset("raymarch", {
            category = "Shader",
            nodes = {
                { name = "screen", type = "SceneObjectNode", params = { mesh_file = "bbfx_plane.mesh", ["rotation.x"] = 90 } },
                { name = "shader", type = "ShaderFxNode", params = {
                    vert_shader = "passthrough.vert",
                    frag_shader = ctx.plugin.loadShader("shaders/sdf_raymarch.frag"),
                } },
            },
            links = {
                { from = "screen", fromPort = "entity", to = "shader", toPort = "entity" },
            },
            primary = "shader",
        })
    end,
}
