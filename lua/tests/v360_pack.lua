-- v360_pack.lua — le contenu livré : licences, poids, aperçus, modèles, ambiances, boucles, morceaux
-- (OBJ-360-501, 504, 510 à 514, 532, 542).

local T = require "tests.harness"

--- Les fichiers livrés, avec leur chemin depuis le dossier du programme.
local function shipped_files()
    local files, list = {}, io.open(".bbfx-manifest", "r")
    if not list then return files end
    for line in list:lines() do
        local path = line:gsub("\r$", ""):match("^%x+ (.+)$")
        if path and not path:match("^resources/video/.*%.dll$") then table.insert(files, path) end
    end
    list:close()
    return files
end

local function size_of(path)
    local file = io.open(path, "rb")
    if not file then return 0 end
    local size = file:seek("end")
    file:close()
    return size
end

--- Les motifs de `LICENSES.md` : ce qui est entre accents graves dans la première colonne d'un tableau.
local function licensed()
    local patterns = {}
    for line in io.lines("resources/LICENSES.md") do
        local first = line:match("^| (`[^|]*) |")
        for name in (first or ""):gmatch("`([^`]+)`") do
            local pattern = name:gsub("[%-%.%+%[%]%(%)%$%^%%%?]", "%%%0"):gsub("%*", ".*")
            table.insert(patterns, { name = name, pattern = "^" .. pattern .. "$", used = false })
        end
    end
    return patterns
end

return function()
    local files = shipped_files()
    T.check("PCK-001 la liste des fichiers livrés est là", #files > 500, #files)

    -- ── Licences ──
    local patterns, orphans = licensed(), {}
    for _, path in ipairs(files) do
        local name = path:match("^resources/(.+)$")
        if name then
            local found = false
            for _, p in ipairs(patterns) do
                if name:match(p.pattern) then
                    p.used, found = true, true
                    break
                end
            end
            if not found then table.insert(orphans, name) end
        end
    end
    T.equal("PCK-010 aucun fichier sans licence", table.concat(orphans, ", "), "")
    for _, font in ipairs { "Anton", "Orbitron", "SpaceGrotesk" } do
        T.check("PCK-011 la licence de " .. font .. " est à côté d'elle", (function()
            for _, path in ipairs(files) do if path:match("pack/fonts/" .. font .. ".*OFL") or path:match("pack/fonts/" .. font .. ".*%.txt") then return true end end
            return false
        end)())
    end

    -- ── Poids ──
    local total = 0
    for _, path in ipairs(files) do if path:match("^resources/pack/") then total = total + size_of(path) end end
    T.check("PCK-020 le pack tient dans 250 Mo", total > 0 and total <= 250 * 1024 * 1024, string.format("%.0f Mo", total / 1048576))
    for _, path in ipairs { "bombe.ogg", "bombe_reverse.ogg" } do T.check("PCK-021 le film d'archives, à l'endroit et à l'envers : " .. path, size_of("resources/video/" .. path) > 0) end

    -- ── Contenu ──
    local count = { models = 0, environments = 0, video = 0, music = 0, fonts = 0 }
    local names = {}
    for _, path in ipairs(files) do
        local kind, name, ext = path:match("^resources/pack/(%w+)/([^/]+)%.(%w+)$")
        if kind and count[kind] and (ext == "mesh" or ext == "hdr" or ext == "ogg" or ext == "ttf") then
            count[kind] = count[kind] + 1
            names[kind .. "/" .. name] = path
        end
    end
    T.check("PCK-030 vingt-quatre modèles au moins", count.models >= 24, count.models)
    T.equal("PCK-031 huit ambiances photographiées", count.environments, 8)
    T.equal("PCK-032 quatorze boucles vidéo", count.video, 14)
    T.equal("PCK-033 onze morceaux", count.music, 11)

    -- ── Aperçus ── Une planche de vingt-cinq images par show, scène, effet et modèle qui a ses consignes.
    dbg.gallery_open(true)
    T.wait_until(function() return dbg.gallery_state().read end, 600)
    local s = dbg.gallery_state()
    dbg.gallery_open(false)
    local missing = {}
    for _, kind in ipairs { "shows", "scenes", "effects" } do
        for _, key in ipairs(s[kind]) do
            if not T.shipped("resources/pack/thumbs/" .. key .. ".jpg") then table.insert(missing, key) end
        end
    end
    for _, key in ipairs(s.templates) do
        if dofile("lua/templates/" .. key .. ".lua").guide and not T.shipped("resources/pack/thumbs/" .. key .. ".jpg") then table.insert(missing, key) end
    end
    T.equal("PCK-040 un aperçu animé par contenu", table.concat(missing, ", "), "")

    T.equal("PCK-041 chaque matière demandée par un modèle existe", table.concat(dbg.meshes_missing(), ", "), "")

    -- ── Chaque modèle s'affiche ──
    dbg.new()
    T.wait(3)
    for key, path in pairs(names) do
        if key:match("^models/") then
            local file = path:match("([^/]+)$")
            local id = "model_" .. file:gsub("%W", "_")
            dbg.create_with_param("SceneObjectNode", id, "mesh_file", file)
            T.wait(3)
            T.equal("PCK-050 " .. file, dbg.node_error(id), "")
            dbg.delete(id)
            T.wait(1)
        end
    end

    -- ── Les morceaux annoncent leur vraie structure ──
    for key, path in pairs(names) do
        if key:match("^music/") then
            local map = io.open(path:gsub("%.ogg$", ".map.json"), "r")
            local text = map and map:read("a") or ""
            if map then map:close() end
            T.check("PCK-060 " .. key .. " a sa carte", text:find('"sections"') ~= nil and text:find('"bpm"') ~= nil)
        end
    end
end
