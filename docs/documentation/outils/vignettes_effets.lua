-- vignettes_effets.lua — une image par effet d'image (BBFX_DOC_KIND=effects) ou par shader de surface
-- livré (BBFX_DOC_KIND=shaders), sur le même objet. BBFX_DOC_SHOTS = dossier des images.
-- BBFX_DOC_NAMES = noms à refaire, séparés par des virgules (crossfade.frag, Bloom…) ; tous sinon.
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local dir = os.getenv("BBFX_DOC_SHOTS") or "."
local kind = os.getenv("BBFX_DOC_KIND") or "effects"
local only = os.getenv("BBFX_DOC_NAMES")

-- Les noms de la liste qui sont demandés ; `ext` est leur fin.
local function wanted(names, ext)
    if not only then return names end
    local kept = {}
    for _, name in ipairs(names) do
        if ("," .. only .. ","):find("," .. name .. (ext or "") .. ",", 1, true) then table.insert(kept, name) end
    end
    return kept
end

-- Ces effets ne montrent rien avec leurs valeurs d'office : l'image les prend réglés, et la page le dit.
local SETTINGS = { EdgeBlend = { blend_left = 0.25, blend_right = 0.25 }, QuadWarp = { tl_x = 0.2, bl_y = 0.8 },
    MotionTrail = { intensity = 0.97 } }

local function effects()
    dbg.create("SceneObjectNode", "tete") dbg.create("LightNode", "lampe") T.wait(5)
    dbg.set_param("tete", "mesh_file", "ogrehead.mesh") dbg.set_param("tete", "material", "")
    dbg.set("lampe", "position.x", 60) dbg.set("lampe", "position.y", 80) dbg.set("lampe", "position.z", 120)
    dbg.link("time", "beat", "tete", "rotation.y") T.wait(15)
    dbg.screenshot(dir .. "/_sans.png") T.wait(3)
    dbg.create("PostProcessNode", "effet") T.wait(4)
    for _, name in ipairs(wanted(dbg.effects())) do
        dbg.set_param("effet", "compositor", name) T.wait(8)
        for port, value in pairs(SETTINGS[name] or {}) do dbg.set("effet", port, value) end
        T.wait(18)
        if name == "MotionTrail" then for i = 1, 45 do dbg.set("tete", "position.x", 2 * i - 90) T.wait(1) end end      -- une traînée demande un mouvement
        dbg.screenshot(dir .. "/" .. name .. ".png") T.wait(2)
        print("VIGNETTE", name, string.format("%.1f", dbg.image_change() or 0))
    end
end

-- Un shader de forme ne montre rien, ou presque, avec ses valeurs d'office : il est posé sur une tête d'ogre
-- éclairée, avec des réglages poussés, et la page le dit. landscape.vert est écrit pour un sol.
local SHAPES = {
    ["audio_pulse.vert"] = { amount = 14, bass = 1, mid = 0.5 }, ["explode.vert"] = { intensity = 14 }, ["flatten.vert"] = { flatness = 0.65 },
    ["inflate.vert"] = { amount = 7 }, ["landscape.vert"] = { bass = 0.5, mid = 0.5, high = 0.5 }, ["passthrough.vert"] = {},
    ["perlin_deform.glsl"] = { displacement = 7, frequency = 0.08, speed = 0.5 }, ["perlin_gpu.vert"] = { displacement = 14, density = 25, speed = 1 },
    ["spiral.vert"] = { twist = 0.03 }, ["twist.vert"] = { twist_amount = 0.05 }, ["wave_gpu.vert"] = { amplitude = 5, frequency = 0.25, speed = 3 },
}

-- Vue de trois quarts, du côté éclairé par passthrough.frag : x, y, z, puis les deux angles.
local VIEW = load("return { " .. (os.getenv("BBFX_DOC_VIEW") or "55,85,115,25,-20") .. " }")()

-- Un shader de couleur (.frag) garde la forme d'office, un shader de forme (.vert, .glsl) la couleur d'office.
local function shaders()
    for _, ext in ipairs({ ".frag", ".vert", ".glsl" }) do
        for _, name in ipairs(wanted(dbg.list_files("resources/shaders", ext), ext)) do
            dbg.new() T.wait(3)
            dbg.create("SceneObjectNode", "objet") dbg.create("LightNode", "lampe") T.wait(3)
            local color, shape = ext == ".frag", SHAPES[name .. ext]
            if color then dbg.set_param("objet", "mesh_file", "geosphere4500.mesh") dbg.set_param("objet", "material", "Examples/Rockwall") T.wait(20) end   -- ceux qui abîment l'image de l'objet en demandent une
            if shape then dbg.set_param("objet", "mesh_file", name == "landscape" and "terrain_1m.mesh" or "ogrehead.mesh") end
            dbg.create_with_shader("shader", color and "passthrough.vert" or name .. ext, color and name .. ext or "passthrough.frag") T.wait(3)
            dbg.link("objet", "entity", "shader", "entity") T.wait(8)
            for port, v in pairs(shape or {}) do if dbg.has_input("shader", port) then dbg.set("shader", port, v) else print("ABSENT", name, port) end end
            if name == "spiral" or name == "twist" then dbg.link("time", "enabled", "shader", "time") end   -- le temps ferait tourner la tête
            if shape and VIEW then dbg.camera_move(VIEW[1], VIEW[2], VIEW[3]) dbg.camera_orbit(VIEW[4], VIEW[5]) VIEW = nil end   -- une fois : les angles s'ajoutent
            T.wait(14)
            dbg.screenshot(dir .. "/" .. name .. ext .. ".png") T.wait(2)
            local im = dbg.image_stats()
            print("SHADER", name .. ext, im and string.format("%.1f %.0f", im.busy * 100, im.mean) or "?", dbg.node_error("shader"))
            local list = {}
            for port, v in pairs((dbg.node_state("shader") or {}).inputs or {}) do table.insert(list, port .. "=" .. tostring(v)) end
            table.sort(list) print("ENTREES", name .. ext, table.concat(list, " "))
        end
    end
end

T.run({ { "vignettes " .. kind, function()
    dbg.window_size(900, 560) T.wait(6) dbg.performance_mode(true) T.wait(10) dbg.new() T.wait(4)
    if kind == "shaders" then shaders() else effects() end
    T.check("terminé", true)
end } })
