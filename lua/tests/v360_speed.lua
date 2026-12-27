-- v360_speed.lua — banc de performance : des scènes lourdes, leurs seuils, et deux passages qui
-- doivent dire la même chose (OBJ-360-402). BBFX_SPEED : fichier où noter les mesures.

local T = require "tests.harness"

local notes = os.getenv("BBFX_SPEED") and assert(io.open(os.getenv("BBFX_SPEED"), "w"))

local function create(kind, name, params)
    dbg.create(kind, name)
    T.wait(2)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, tostring(value)) end
end

local function fresh()
    dbg.new()
    T.wait(8)
end

--- Milieu des durées sur 240 images : calcul du programme, carte graphique, d'une image à l'autre.
local function measure()
    dbg.perf_clear()
    T.wait(240)
    return dbg.perf_report()
end

--- Mesure deux fois la scène en place. `most` : millisecondes admises, pour le calcul et pour la carte.
local function judge(id, title, most)
    T.wait(90)
    local a, b = measure(), measure()
    local cost, drift, allowed
    -- Sous une demi-milliseconde, l'écart est celui de l'horloge, pas de la scène. Un autre programme peut gêner un
    -- passage : jusqu'à trois de plus, le temps que deux de suite concordent.
    for more = 3, 0, -1 do
        cost = math.max(b.cpu.median, b.gpu.median)
        drift = math.max(math.abs(a.cpu.median - b.cpu.median), math.abs(a.gpu.median - b.gpu.median))
        allowed = math.max(0.5, cost * 0.05)
        if drift <= allowed or more == 0 then break end
        a, b = b, measure()
    end
    local text = string.format("calcul %.2f ms, carte %.2f ms, 99 %% des images en %.1f ms", b.cpu.median, b.gpu.median, b.interval.p99)
    print("  MESURE " .. title .. " : " .. text)
    if notes then notes:write(string.format("%s;%.2f;%.2f;%.2f\n", title, b.cpu.median, b.gpu.median, b.interval.p99)) notes:flush() end
    T.timed(id .. " " .. title .. " tient en " .. most .. " ms", cost <= most, text)
    T.timed(id .. "b deux passages d'accord", drift <= allowed, string.format("%.2f ms d'écart sur %.2f", drift, cost))
    return b
end

return T.parts({
    { "Image vide", function()
        fresh()
        dbg.performance_mode(true)
        T.wait(20)
        local w, h = dbg.render_size()
        print("  Image de " .. w .. " x " .. h)
        judge("SPD-001", "scène vide", 8)
    end },
    { "Beaucoup d'objets", function()
        fresh()
        create("SwarmNode", "essaim", { count = 20000, layout = "grid", columns = 200, mesh = "cube_1m.mesh" })
        judge("SPD-010", "20 000 copies", 17)
        fresh()
        create("GpuParticleNode", "grains", { count = 500000 })
        judge("SPD-011", "500 000 grains", 17)
    end },
    { "Textures", function()
        fresh()
        for i = 1, 25 do create("TextureBlitterNode", "peint" .. i) end
        judge("SPD-020", "25 textures peintes", 18)
        fresh()
        create("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" })
        for i = 1, 25 do create("ColorShiftNode", "teinte" .. i) end
        dbg.link("objet", "entity", "teinte1", "entity")
        judge("SPD-021", "25 teintes", 18)
    end },
    { "Graphe", function()
        fresh()
        for i = 1, 500 do
            dbg.create("MathNode", "calcul" .. i)
            if i % 50 == 0 then T.wait(1) end
        end
        T.wait(10)
        local all = judge("SPD-030", "500 nœuds figés", 9)
        T.wait(5)
        dbg.clear()
        T.wait(10)
        local none = measure()
        T.timed("SPD-031 des nœuds figés ne coûtent presque rien", all.cpu.median - none.cpu.median < 0.5, all.cpu.median - none.cpu.median)
    end },
    { "Chargements", function()
        fresh()
        -- Ce qui arrive pendant un show : aucune image ne doit se faire attendre.
        local copy = T.tmp("neuve_" .. os.time() .. ".ogv")
        local from, to = assert(io.open("resources/pack/video/city.ogg", "rb")), assert(io.open(copy, "wb"))
        to:write(from:read("a"))
        from:close() to:close()
        for i, case in ipairs({
            { "un modèle et ses matières", "SceneObjectNode", { mesh_file = "marble_bust.mesh" } },
            { "un autre modèle", "SceneObjectNode", { mesh_file = "facade.mesh" } },
            { "une grande image", "TextureNode", { texture = "city_river_night.hdr" } },
            { "une vidéo jamais ouverte", "TheoraClipNode", { filename = copy } },
            { "une matière", "MaterialNode", { material = "Matter/Rusted Iron" } },
            { "une ambiance", "EnvironmentNode", { surroundings = "gothic_church" } },
            { "un texte", "TextNode", { text = "BBFX", font = "Orbitron" } },
            { "un essaim", "SwarmNode", { count = 5000, mesh = "crystal.mesh" } },
        }) do
            local title, kind, params = table.unpack(case)
            T.wait(60)
            local worst, last = 0, dbg.steady()
            dbg.create(kind, "arrive" .. i)
            for frame = 1, 60 do
                T.wait(1)
                if frame == 2 then
                    for key, value in pairs(params) do dbg.set_param("arrive" .. i, key, tostring(value)) end
                end
                local now = dbg.steady()
                worst, last = math.max(worst, now - last), now
            end
            T.timed("SPD-05" .. i .. " " .. title .. " n'arrête pas l'image", worst < 0.050, string.format("%.0f ms", worst * 1000))
        end
        fresh()
        os.remove(copy)
    end },
    { "Mémoire graphique", function()
        local shows = { "ignition", "neon" }
        local names = {}
        for i = 1, 6 do
            dbg.show_open(shows[i % 2 + 1], false)
            T.wait(60)
        end
        local before = dbg.graphics_memory()
        for i = 1, 50 do
            dbg.show_open(shows[i % 2 + 1], false)
            T.wait(20)
        end
        T.wait(60)
        local after = dbg.graphics_memory()
        T.check("SPD-060 50 changements de show ne gardent rien", after - before < 50, string.format("%.0f puis %.0f Mo", before, after))
        fresh()
    end },
    { "Interface", function()
        dbg.performance_mode(false)
        fresh()
        for i = 1, 500 do
            dbg.create("MathNode", "calcul" .. i)
            if i % 50 == 0 then T.wait(1) end
        end
        T.wait(60)
        dbg.perf_detail(true)
        T.wait(120)
        judge("SPD-040", "500 nœuds dans l'éditeur", 16)
        for _, line in ipairs(dbg.perf_report().lines) do
            if line.kind == "step" then print(string.format("  étape %s : %.2f ms de calcul, %.2f de carte", line.name, line.cpu, line.gpu)) end
        end
        fresh()
        -- Tous les panneaux ouverts sur le contenu le plus riche.
        dbg.show_open("ignition", false)
        T.wait(90)
        dbg.performance_mode(false)
        for _, panel in ipairs({ "Viewport", "Node Editor", "Inspector", "Timeline", "Console", "Asset Browser", "Preset Browser", "Material Editor", "Undo History",
            "Scene Hierarchy", "Shader Gallery", "Set Editor", "Learn Panel", "Compositor Stack", "MIDI Activity", "MIDI Mapping", "Effect Rack", "OSC Browser",
            "Gamepad", "Output Manager", "Surface Editor", "Master View", "Music", "Look", "Performance Meter", "Network" }) do
            T.check("SPD-041 panneau " .. panel, dbg.show_panel(panel, true))
        end
        T.wait(240)
        local face
        for _, line in ipairs(dbg.perf_report().lines) do if line.name == "Interface" then face = line end end
        local panels = {}
        for _, line in ipairs(dbg.perf_report().lines) do if line.kind == "panel" then table.insert(panels, line) end end
        table.sort(panels, function(a, b) return a.cpu > b.cpu end)
        for i = 1, math.min(12, #panels) do print(string.format("  panneau %s : %.2f ms", panels[i].name, panels[i].cpu)) end
        T.timed("SPD-041 l'interface complète tient en 3 ms", face and face.cpu <= 3, face and string.format("%.2f ms de calcul, %.2f de carte", face.cpu, face.gpu))
        -- Un grand show vu en entier dans l'éditeur de nœuds.
        fresh()
        dbg.show_open("regie", false)
        T.wait(90)
        dbg.show_panel("Node Editor", true)
        T.wait(240)
        local graph
        for _, line in ipairs(dbg.perf_report().lines) do if line.kind == "panel" and line.name == "Node Editor" then graph = line end end
        T.timed("SPD-042 deux cents nœuds vus de loin", graph and graph.cpu <= 3, graph and string.format("%.2f ms", graph.cpu))
        dbg.perf_detail(false)
        fresh()
    end },
    { "Pièges", function()
        fresh()
        -- Un nœud alourdi exprès sort en tête du relevé (OBJ-360-401).
        dbg.perf_detail(true)
        create("MathNode", "leger")
        create("SculptNode", "lourd", { shape = "maze" })
        dbg.set("lourd", "quality", 1)
        T.wait(200)
        local top
        for _, line in ipairs(dbg.perf_report().lines) do
            if line.kind == "node" and (not top or line.cpu + line.gpu > top.cpu + top.gpu) then top = line end
        end
        T.check("SPD-070 le nœud lourd est désigné", top and top.name == "lourd", top and top.name)
        dbg.perf_detail(false)
        dbg.clear()
        T.wait(6)

        -- Une valeur impossible n'entre pas et n'est dite qu'une fois (OBJ-360-432).
        create("MathNode", "calcul")
        create("LFONode", "suite")
        dbg.link("calcul", "out", "suite", "amplitude")
        dbg.set("calcul", "a", 2)
        T.wait(4)
        dbg.set("calcul", "a", 0 / 0)
        T.wait(20)
        T.near("SPD-071 l'entrée garde sa dernière bonne valeur", dbg.get("calcul", "a"), 2)
        dbg.set("calcul", "a", math.huge)
        T.wait(4)
        T.near("SPD-072 l'infini non plus n'entre pas", dbg.get("calcul", "a"), 2)
        local wave = dbg.get("suite", "out")
        T.check("SPD-073 et rien ne se propage", wave == wave and math.abs(wave) < 1e6, wave)

        -- Réglages qui ne sont pas des nombres : l'entrée du même nom suit (OBJ-360-433).
        create("LightNode", "lampe")
        dbg.set_param("lampe", "diffuse", "0.2,0.4,0.6")
        T.wait(3)
        T.near("SPD-074 une couleur agit sur ses entrées", dbg.get("lampe", "diffuse.g"), 0.4, 1e-3)
        create("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh", visible = "false" })
        T.wait(3)
        T.equal("SPD-075 un booléen aussi", dbg.get("objet", "visible"), 0)

        -- Un nœud dont rien ne change se repose (OBJ-360-431).
        T.wait(20)
        local a = dbg.update_count("calcul")
        T.wait(30)
        T.check("SPD-076 un calcul figé n'est pas refait", dbg.update_count("calcul") - a <= 1, dbg.update_count("calcul") - a)
        dbg.set("calcul", "a", 5)
        T.wait(3)
        T.check("SPD-077 il repart dès qu'une entrée change", dbg.update_count("calcul") > a)
    end },
    { "Scène surchargée", function()
        -- La taille de rendu s'adapte pour tenir la cadence (OBJ-360-422).
        fresh()
        dbg.performance_mode(true)
        create("SculptNode", "lourd", { shape = "sponge" })
        dbg.set("lourd", "quality", 1)
        dbg.set("lourd", "size", 200)
        create("LightRigNode", "rampe", { count = 16, shadow = "true" })
        create("FogNode", "brume")
        dbg.set("brume", "density", 0.003)
        T.wait(120)
        local slow = measure()
        dbg.setting("adaptiveScale", 1)
        T.wait(300)
        local held = measure()
        T.timed("SPD-080 la taille adaptative tient 60 images par seconde", held.interval.median < 17.5 and held.gpu.median < 16.6,
            string.format("carte %.1f ms puis %.1f ms", slow.gpu.median, held.gpu.median))
        dbg.setting("adaptiveScale", 0)
        fresh()
    end },
})
