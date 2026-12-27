-- v353_contents.lua — matrice des modèles de projet et des démos (EPIC-242)
--
-- Le contenu est ouvert par le chemin du Studio pendant que ses demandes sont notées :
-- créations, réglages, valeurs, liens. La scène obtenue doit les contenir toutes. La liste
-- attendue vient donc du contenu lui-même, jamais d'un inventaire recopié à la main.

local T = require "tests.harness"

--- Note les demandes faites à `dbg` pendant `action`, sans rien changer à leur effet.
local function recorded(action)
    local asked = { nodes = {}, values = {}, params = {}, links = {}, refused = {} }
    local real = {}
    local function wrap(name, note)
        real[name] = rawget(dbg, name)
        if not real[name] then return end
        dbg[name] = function(...)
            note(...)
            return real[name](...)
        end
    end
    wrap("create", function(t, n) asked.nodes[n] = t end)
    wrap("create_with_param", function(t, n, p, v)
        asked.nodes[n] = t
        asked.params[n .. "|" .. p] = tostring(v)
    end)
    wrap("create_with_shader", function(n, vert, frag)
        asked.nodes[n] = "ShaderFxNode"
        asked.params[n .. "|vert_shader"], asked.params[n .. "|frag_shader"] = vert, frag
    end)
    wrap("material_bridge", function(n) asked.nodes[n] = "MaterialBridgeNode" end)
    wrap("set", function(n, p, v)
        asked.values[n .. "|" .. p] = v
        asked.params[n .. "|" .. p] = nil   -- une entrée réglée ensuite l'emporte
    end)
    wrap("set_param", function(n, p, v) asked.params[n .. "|" .. p] = tostring(v) end)
    wrap("link", function(a, out, b, input) asked.links[a .. "." .. out .. " -> " .. b .. "." .. input] = true end)
    action()
    for name, f in pairs(real) do dbg[name] = f end
    return asked
end

local function unquote(json)
    local s = tostring(json):match('^"(.*)"$')
    return s and s:gsub('\\"', '"'):gsub("\\\\", "\\") or tostring(json)
end

--- Demandes du contenu absentes de la scène.
local function missing(asked)
    local out, links = {}, {}
    for _, l in ipairs(dbg.graph_links()) do links[l] = true end
    for n, t in pairs(asked.nodes) do
        local got = dbg.node_type(n)
        if got ~= t then table.insert(out, "nœud " .. n .. " (" .. t .. ") : " .. (got == "" and "absent" or got)) end
        if dbg.node_error(n) ~= "" and got ~= "" then table.insert(out, n .. " : " .. dbg.node_error(n)) end
    end
    for l in pairs(asked.links) do if not links[l] then table.insert(out, "lien " .. l) end end
    for key, v in pairs(asked.params) do
        local n, p = key:match("^(.-)|(.+)$")
        local state = dbg.node_state(n)
        local got = state and state.params[p] and unquote(state.params[p])
        local same = got == v or (tonumber(got) and tonumber(v) and math.abs(tonumber(got) - tonumber(v)) < 1e-3)
        if state and got == nil and state.inputs[p] then
            same = math.abs(state.inputs[p] - (tonumber(v) or 0)) < 1e-3   -- réglage porté par une entrée
        end
        if not same then table.insert(out, "réglage " .. n .. "." .. p .. " : " .. tostring(got) .. " au lieu de " .. v) end
    end
    for key, v in pairs(asked.values) do
        local n, p = key:match("^(.-)|(.+)$")
        local state, driven = dbg.node_state(n), false
        for l in pairs(links) do if l:sub(-(#n + #p + 4)) == "-> " .. n .. "." .. p then driven = true end end
        local got = state and state.inputs[p]
        if not driven and not (got and math.abs(got - v) < 1e-3 * math.max(1, math.abs(v))) then
            table.insert(out, "valeur " .. n .. "." .. p .. " : " .. tostring(got) .. " au lieu de " .. v)
        end
    end
    table.sort(out)
    return out
end

local function some(list)
    if #list <= 4 then return table.concat(list, " ; ") end
    return table.concat({ list[1], list[2], list[3] }, " ; ") .. " … (" .. #list .. ")"
end

--- Ouvre deux fois un contenu et contrôle la scène obtenue.
local function check_content(kind, name, open, declared)
    local id = kind .. " " .. name
    local count
    for pass = 1, 2 do
        local asked = recorded(function()
            open(name)
            T.wait(4)
        end)
        local gaps = missing(asked)
        T.check("CNT-010 " .. id .. " complet, ouverture " .. pass, #gaps == 0, some(gaps))
        local n = #T.nodes()
        if pass == 1 then count = n else T.equal("CNT-011 " .. id .. " rouvert sans doublon", n, count) end
    end
    T.near("CNT-012 " .. id .. " : tempo", bbfx.RootTimeNode.instance():getBPM(), declared.bpm or 120, 0.01)
    T.graph_is_sound("CNT-013 " .. id .. " : graphe cohérent")
    if #T.nodes() > 0 then
        T.ready(30)         -- une vidéo s'ouvre dans un autre fil
        local image = dbg.image_stats()
        T.check("CNT-014 " .. id .. " : image non vide", image and image.busy > 0.005,
            image and string.format("%.2f %% de l'image se détache du fond", image.busy * 100) or "pas d'image")
    end
end

--- L'opacité d'une incrustation laisse voir la scène derrière elle.
local function overlay_opacity()
    dbg.new(); T.wait(4)
    dbg.create("FullscreenOverlayNode", "voile")
    dbg.set_param("voile", "material", "BaseWhiteNoLighting")
    local mean = {}
    for _, alpha in ipairs({ 1.0, 0.5, 0.0, 1.0 }) do
        dbg.set("voile", "alpha", alpha)
        T.wait(4)
        local image = dbg.image_stats()
        table.insert(mean, image and image.mean or -1)
    end
    T.check("CNT-020 l'opacité d'une incrustation agit", mean[1] > 225 and mean[2] < 190 and mean[2] > 90 and mean[3] < 60
        and math.abs(mean[4] - mean[1]) < 2, table.concat(mean, " ; "))
end

--- Un objet 3D ajouté par le menu se voit, et suit un changement de maillage.
local function default_object()
    dbg.new(); T.wait(4)
    local empty = dbg.image_stats().busy
    dbg.create("SceneObjectNode", "objet")
    T.wait(6)
    T.check("CNT-021 un objet 3D créé par défaut est visible", dbg.image_stats().busy > empty + 0.1, dbg.image_stats().busy)
    local scale = dbg.get("objet", "scale.x")
    T.check("CNT-022 sa taille est portée par ses entrées", scale ~= 1, scale)
    dbg.set_param("objet", "mesh_file", "ogrehead.mesh"); T.wait(4)
    T.equal("CNT-023 un autre maillage reprend sa propre taille", dbg.get("objet", "scale.x"), 1.0)
    dbg.set("objet", "scale.x", 3)
    dbg.set_param("objet", "mesh_file", "geosphere4500.mesh"); T.wait(4)
    T.equal("CNT-024 une taille réglée à la main est gardée", dbg.get("objet", "scale.x"), 3)
end

--- Un maillage sans coordonnées de texture en reçoit : un shader y dessine un motif, pas un aplat.
local function sphere_pattern()
    dbg.new(); T.wait(4)
    dbg.create("SceneObjectNode", "boule")
    T.wait(8)
    local bare = dbg.image_stats()
    dbg.shader_apply("hexagonal.frag", "boule")
    T.wait(20)
    local image = dbg.image_stats()
    -- Trois couleurs franches sur fond noir : un aplat en laisserait une seule.
    T.check("CNT-025 un shader dessine un motif sur la sphère", image.colors >= bare.colors + 2, bare.colors .. " puis " .. image.colors)
end

--- Le projet livré d'une démo donne la même scène que « File → Open Demo ».
local function check_baked(name)
    dbg.new(); T.wait(4)
    dbg.open_demo(name); T.wait(6)
    local names = T.nodes()
    local menu, bpm = T.snapshot(names), bbfx.RootTimeNode.instance():getBPM()
    dbg.load("lua/demos/projects/" .. name .. ".bbfx-project"); T.wait(6)
    local gaps = {}
    if table.concat(T.nodes(), ",") ~= table.concat(names, ",") then table.insert(gaps, "nœuds différents : " .. table.concat(T.nodes(), ",")) end
    local file = T.snapshot(names)
    for _, n in ipairs(names) do
        for _, d in ipairs(T.differences(menu, file, n)) do table.insert(gaps, n .. " " .. d) end
    end
    if bbfx.RootTimeNode.instance():getBPM() ~= bpm then table.insert(gaps, "tempo") end
    T.check("CNT-030 démo " .. name .. " identique par le menu et par son projet", #gaps == 0, some(gaps))
end

--- Maillages fabriqués par le programme : affichés, et vus de l'extérieur.
local function meshes()
    T.clear()
    dbg.create("SceneObjectNode", "objet"); T.wait(4)
    local g = bbfx.geometry
    local names = { "torus.mesh", "cylinder.mesh", "cone.mesh", "plane_1m.mesh", "torusknot.mesh", "cube_1m.mesh", "bbfx_plane.mesh",
                    "mobius.mesh", "lissajous.mesh", "helix.mesh", "diamond.mesh", "star3d.mesh",
                    g.createSphere("essai_sphere", 2, 16, 16), g.createPlane("essai_plan", 1, 1, 4, 4),
                    g.createCylinder("essai_cylindre", 1, 2, 16), g.createTorus("essai_tore", 1, 0.3, 16, 12) }
    for _, name in ipairs(names) do
        dbg.set_param("objet", "mesh_file", name); T.wait(3)
        T.check("CNT-040 " .. name .. " à l'endroit", (dbg.mesh_shown("objet")) == name and dbg.mesh_inside_out("objet") == 0,
            (dbg.mesh_shown("objet")) .. " : " .. dbg.mesh_inside_out("objet"))
    end
    T.equal("CNT-041 republier un maillage sous le même nom", g.createSphere("essai_sphere", 1, 24, 24), "essai_sphere")
    dbg.set_param("objet", "mesh_file", "essai_sphere"); T.wait(3)
    local _, count = dbg.mesh_shown("objet")
    T.equal("CNT-042 donne le nouveau", count, 25 * 25)
    T.clear()
end

return function()
    meshes()
    sphere_pattern()
    overlay_opacity()
    default_object()
    local templates, demos = dbg.list_files("lua/templates", ".lua"), dbg.list_files("lua/demos/projects", "_builder.lua")
    T.check("CNT-001 modèles présents", #templates >= 17, #templates)
    for _, name in ipairs(templates) do
        check_content("modèle", name, dbg.open_template, dofile("lua/templates/" .. name .. ".lua"))
    end
    local shown = 0
    for _, name in ipairs(demos) do
        if name:match("^demo_") then
            shown = shown + 1
            check_content("démo", name, dbg.open_demo, dofile("lua/demos/projects/" .. name .. "_builder.lua"))
            check_baked(name)
        end
    end
    T.check("CNT-002 démos présentes", shown >= 10, shown)
    T.clear()
end
