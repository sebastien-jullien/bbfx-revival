-- v360_loading.lua — ce qui arrive pendant un show : modèles, matières, images et ambiances se lisent
-- à côté, et ce qui était montré reste en place d'ici là (OBJ-360-421). Les durées : v360_speed.lua.

local T = require "tests.harness"

local function fresh()
    dbg.new()
    T.wait(12)
end

--- Attend la fin des lectures ; rend la plus faible et la plus forte clarté vues en chemin.
local function watch(frames)
    local low, high = math.huge, 0
    for _ = 1, frames do
        T.wait(1)
        local mean = dbg.image_stats().mean
        low, high = math.min(low, mean), math.max(high, mean)
    end
    T.wait_until(function() return dbg.loading() == 0 end, 600)
    return low, high
end

--- Une vidéo que BBFx n'a jamais ouverte : son index est à faire.
local function new_copy(name)
    local path = T.tmp("neuve_" .. name .. "_" .. os.time() .. ".ogv")
    local from, to = assert(io.open("resources/pack/video/" .. name .. ".ogg", "rb")), assert(io.open(path, "wb"))
    to:write(from:read("a"))
    from:close() to:close()
    return path
end

return T.parts({
    { "Modèle", function()
        fresh()
        dbg.create("SceneObjectNode", "objet")
        T.wait(4)
        dbg.set_param("objet", "mesh_file", "cube_1m.mesh")
        T.wait(60)
        dbg.set_param("objet", "mesh_file", "lion_head.mesh")
        T.wait(1)
        T.check("LOA-001 les images d'un modèle se lisent à côté", dbg.loading() > 0, dbg.loading())
        T.check("LOA-002 elles arrivent toutes", T.wait_until(function() return dbg.loading() == 0 end, 600))
        T.wait(10)
        T.check("LOA-003 aucune faute", dbg.node_error("objet") == "", dbg.node_error("objet"))
        dbg.set_param("objet", "mesh_file", "nulle_part.mesh")
        T.wait(6)
        T.check("LOA-004 un modèle absent est toujours signalé", dbg.node_error("objet"):find("nulle_part", 1, true) ~= nil, dbg.node_error("objet"))
    end },
    { "Ambiance", function()
        fresh()
        dbg.create("SceneObjectNode", "objet")
        dbg.create("EnvironmentNode", "decor")
        T.wait(4)
        dbg.set_param("objet", "material", "Matter/Chrome")
        dbg.set_param("decor", "surroundings", "studio_softbox")
        dbg.set("decor", "background", 1.0)
        T.wait(90)
        local before = dbg.image_stats().mean
        dbg.set_param("decor", "surroundings", "photo_studio")
        local low = watch(90)
        local after = dbg.image_stats().mean
        T.check("LOA-010 l'ambiance change", math.abs(after - before) > 0.01, string.format("%.3f puis %.3f", before, after))
        T.check("LOA-011 sans passer par le noir", low > math.min(before, after) * 0.9, string.format("%.3f, %.3f, %.3f", before, low, after))
        dbg.set_param("decor", "surroundings", "Aurora")
        dbg.set_param("decor", "surroundings", "desert_night")
        dbg.set_param("decor", "surroundings", "photo_studio")
        T.wait(60)
        T.near("LOA-012 trois choix de suite : le dernier l'emporte", dbg.image_stats().mean, after, 0.02)
    end },
    { "Images qui défilent", function()
        fresh()
        dbg.create("TextureCycleNode", "defile")
        T.wait(4)
        dbg.set_param("defile", "textures", "horse_head_diff.jpg;bull_head_arm.jpg;boombox_diff.jpg")
        T.wait(1)
        T.check("LOA-020 les images de la liste se lisent d'avance", dbg.loading() > 0, dbg.loading())
        T.check("LOA-021 elles arrivent", T.wait_until(function() return dbg.loading() == 0 end, 600))
    end },
    { "Vidéo", function()
        fresh()
        local copies = {}
        for i, name in ipairs({ "city", "lava", "ink" }) do copies[i] = new_copy(name) end
        dbg.create("TheoraClipNode", "video")
        T.wait_until(function() return dbg.get("video", "playing") == 1 end, 600)
        dbg.create("FullscreenOverlayNode", "ecran")
        T.wait(4)
        dbg.link("video", "material_ready", "ecran", "material_source")
        T.wait(20)
        dbg.set("video", "speed", 0)            -- figée : sa lumière ne change plus que si elle disparaît
        T.wait(4)
        local before = dbg.image_stats().mean
        dbg.set_param("video", "filename", copies[1])
        T.wait(1)
        T.check("LOA-040 une vidéo s'ouvre à côté", dbg.waiting() and dbg.get_param("video", "texture_out"):find("bombe", 1, true) ~= nil, dbg.get_param("video", "texture_out"))
        local low = before
        T.wait_until(function()
            if dbg.get_param("video", "texture_out"):find("neuve_city", 1, true) then return true end
            low = math.min(low, dbg.image_stats().mean)          -- la première image de la nouvelle est sombre : ne pas la compter
        end, 900)
        T.check("LOA-041 celle d'avant reste à l'image d'ici là", low > before * 0.9, string.format("%.1f puis %.1f au moins", before, low))
        dbg.set("video", "speed", 1)
        T.check("LOA-042 la nouvelle joue", T.wait_until(function() return dbg.get("video", "playing") == 1 end, 60) and dbg.node_error("video") == "", dbg.node_error("video"))
        -- Trois choix de suite : le dernier l'emporte ; revenir à la vidéo montrée ne recharge rien.
        dbg.set_param("video", "filename", copies[2]); T.wait(1)
        dbg.set_param("video", "filename", copies[3]); T.wait(1)
        dbg.set_param("video", "filename", copies[1]); T.wait(1)
        T.check("LOA-043 revenir à la vidéo montrée n'attend rien", not dbg.waiting() or T.wait_until(function() return not dbg.waiting() end, 5))
        T.wait(60)
        T.check("LOA-044 et les autres n'arrivent pas après coup", dbg.get_param("video", "texture_out"):find("neuve_city", 1, true) ~= nil, dbg.get_param("video", "texture_out"))
        dbg.set_param("video", "filename", "nulle_part.ogv")
        T.check("LOA-045 une vidéo absente est signalée", T.wait_until(function() return dbg.node_error("video") ~= "" end, 300), dbg.node_error("video"))

        -- La bibliothèque : ajouter une vidéo ne touche pas aux autres.
        dbg.create("VideoLibraryNode", "banque")
        T.wait(4)
        dbg.set_param("banque", "clips", copies[1] .. ";" .. copies[2])
        dbg.set("banque", "play", 1)
        T.check("LOA-046 la première joue dès qu'elle est là", T.wait_until(function() return dbg.get("banque", "time") > 0.2 end, 900), dbg.get("banque", "time"))
        local at = dbg.get("banque", "time")
        dbg.set_param("banque", "clips", table.concat(copies, ";"))
        T.wait(3)
        T.check("LOA-047 une troisième ne la fait pas repartir", dbg.get("banque", "time") >= at and dbg.get("banque", "is_playing") == 1, at .. " puis " .. dbg.get("banque", "time"))
        dbg.set("banque", "index", 2)
        T.check("LOA-048 la troisième joue", T.wait_until(function() return dbg.get("banque", "current_index") == 2 and dbg.get("banque", "is_playing") == 1 end, 900))
        fresh()
        for _, path in ipairs(copies) do os.remove(path) end
    end },
    { "Fermeture en pleine lecture", function()
        fresh()
        for i, mesh in ipairs({ "facade.mesh", "gothic_statue.mesh", "marble_bust.mesh" }) do
            dbg.create("SceneObjectNode", "objet" .. i)
            T.wait(1)
            dbg.set_param("objet" .. i, "mesh_file", mesh)
        end
        dbg.create("EnvironmentNode", "decor")
        T.wait(1)
        dbg.set_param("decor", "surroundings", "venice_sunset")
        T.wait(1)
        fresh()
        T.graph_is_sound("LOA-030 un nouveau projet pendant une lecture")
        T.check("LOA-031 les lectures finissent", T.wait_until(function() return dbg.loading() == 0 end, 600), dbg.loading())
    end },
})
