-- Plugin template: a shader, offered through a preset.
--
-- Change my_shader.frag, next to this file. It receives `in vec2 oUv0;` and
-- `uniform float time;`; every other `uniform float` becomes an input of the node
-- (`uniform float zoom; // def 1.0` gives it a default value).

return {
    onEnable = function(ctx)
        local frag = ctx.plugin.loadShader("my_shader.frag")
        if not frag then
            print("[my-shader] my_shader.frag is missing from the plugin folder")
            return
        end
        ctx.plugin.registerPreset("my-shader", {
            category = "Shader",
            nodes = {
                { name = "object", type = "SceneObjectNode" },
                { name = "shader", type = "ShaderFxNode", params = { vert_shader = "passthrough.vert", frag_shader = frag } },
            },
            links = {
                { from = "object", fromPort = "entity", to = "shader", toPort = "entity" },
            },
            primary = "shader",
        })
    end,
}
