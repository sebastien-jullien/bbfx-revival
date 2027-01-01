-- v360_many.lua — essaims, grains, texte, rubans et formes sculptées (OBJ-360-301 à 334).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")

local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/" .. name:gsub("[ /]", "_") .. ".png")
        T.wait(3)
    end
end

local function set(name, params, ports)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, tostring(value)) end
    for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
end

local function clean(id, name)
    local why = dbg.node_error(name)
    return T.check(id .. " sans erreur", not why or why == "", why)
end

local function add(kind, name, params, ports)
    dbg.create(kind, name)
    T.wait(3)
    set(name, params, ports)
    T.wait(2)
end

local function stage()
    dbg.new()
    T.wait(8)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.tempo(120)
    dbg.timeline_paused(false)
    add("EnvironmentNode", "autour", {}, { background = 0 })
end

local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

local function see(wait)
    T.wait(wait or 12)
    return dbg.image_stats()
end

--- Durée d'une image : le plus long du calcul et de la carte.
local function cost()
    T.wait(40)
    dbg.perf_clear()
    T.wait(150)
    local r = dbg.perf_report()
    return math.max(r.cpu.median, r.gpu.median), string.format("calcul %.2f ms, carte %.2f ms", r.cpu.median, r.gpu.median)
end

--- Chaque état doit se distinguer des autres, et de l'image vide.
local function distinct(id, states, wait, least)
    local empty
    local seen = {}
    for _, one in ipairs(states) do
        one[2]()
        local image = see(wait)
        keep(one[1])
        T.check(id .. " " .. one[1] .. " se voit", image.busy > 0.005, image.busy)
        for other, before in pairs(seen) do
            if gap(image, before) < (least or 0.3) then T.check(id .. " " .. one[1] .. " a son allure", false, "comme " .. other) end
        end
        seen[one[1]] = image
    end
    return seen
end

local SCULPTED = { "drops", "spikes", "maze", "knot", "tower", "rings", "lattice", "coral", "bulb", "sponge", "tunnel", "gem" }

return T.parts({
    { "Essaim", function()
        stage()
        add("SwarmNode", "essaim", { count = 2500, layout = "grid", mesh = "cube_1m.mesh", material = "Matter/Neon Cyan" }, { size = 90, copy_size = 1 })
        local states = {}
        for _, layout in ipairs({ "grid", "wall", "sphere", "helix", "tunnel", "ring", "model", "cloud" }) do
            states[#states + 1] = { "repartition_" .. layout, function()
                set("essaim", { layout = layout, surface = "marble_bust.mesh" })
            end }
        end
        distinct("MAN-001", states, 20)
        clean("MAN-002 les répartitions", "essaim")

        -- Le spectre soulève une grille de 64 × 64, colonne par colonne.
        dbg.new()
        T.wait(6)
        stage()
        add("SwarmNode", "essaim", { count = 4096, columns = 64, layout = "grid", mesh = "cube_1m.mesh", material = "Matter/Neon Cyan", order = "columns" },
            { size = 120, copy_size = 1, sound = 30 })
        local calm = see(20)
        dbg.hear(120, 0.9)
        local low = see(12)
        keep("spectre_grave")
        dbg.hear(6000, 0.9)
        local high = see(20)
        keep("spectre_aigu")
        dbg.hear(0, 0)
        T.check("MAN-003 le spectre soulève la grille", gap(calm, low) > 0.3 and gap(low, high) > 0.3, gap(calm, low) .. " et " .. gap(low, high))

        -- D'une répartition à l'autre, en quatre temps.
        set("essaim", { second_layout = "sphere" }, { sound = 0, passage = 0 })
        dbg.keyframe("essaim", "passage", 0, 0)
        dbg.keyframe("essaim", "passage", 4, 1)
        dbg.seek(0)
        dbg.timeline_paused(false)
        local steps, last = 0, see(1)
        for part = 1, 6 do
            T.wait_until(function() return dbg.show_state().beat >= part * 4 / 6 end, 600)
            local image = see(1)
            if gap(last, image) > 0.1 then steps = steps + 1 end
            last = image
        end
        T.check("MAN-004 grille vers sphère en quatre temps, sans saut", steps >= 4, steps)
        T.wait_until(function() return dbg.get("essaim", "passage") > 0.99 end, 120)
        T.near("MAN-005 le passage est fini", dbg.get("essaim", "passage"), 1, 0.06)
        keep("sphere")
        for port, value in pairs({ wave = 14, noise = 14, spin = 80, variety = 1, copy_size = 3 }) do
            local before = see(4)
            dbg.set("essaim", port, value)
            T.check("MAN-006 « " .. port .. " » change l'essaim", gap(before, see(14)) > 0.05, gap(before, dbg.image_stats()))
            dbg.set("essaim", port, port == "copy_size" and 1 or 0)
        end
        set("essaim", { gradient = "movement", color = "0,0.4,1", second = "1,0.1,0.3" }, { wave = 10 })
        T.check("MAN-007 un dégradé colore les copies", see(20).colors > 4, dbg.image_stats().colors)

        -- Éclairé, ombré, habillé de vidéo.
        stage()
        add("EnvironmentNode", "sol", { floor = "Polished Concrete" }, { strength = 0.1, background = 0, floor_height = -10 })
        add("LightNode", "soleil", { light_type = "directional", shadow = "true" }, { ["direction.x"] = -0.8, ["direction.y"] = -1, ["direction.z"] = -0.3, power = 3 })
        add("SwarmNode", "essaim", { count = 100, layout = "grid", mesh = "cube_1m.mesh", material = "Matter/White Ceramic", shadow = "true" }, { size = 90, copy_size = 5, copy_height = 3 })
        local shaded = see(20)
        keep("essaim_ombre")
        set("essaim", { shadow = "false" })
        T.check("MAN-008 les copies projettent leur ombre", see(12).mean - shaded.mean > 0.05, dbg.image_stats().mean .. " sans ombre, " .. shaded.mean .. " avec")
        add("TheoraClipNode", "video", { filename = "resources/pack/video/lava.ogg" })
        dbg.link("video", "material_ready", "essaim", "material_source")
        T.check("MAN-009 et portent une vidéo", gap(shaded, see(20)) > 0.3)
        set("essaim", { layout = "wall", picture_place = "the swarm", count = 400 }, { copy_height = 1, copy_size = 4 })
        keep("mosaique_video")
        clean("MAN-010 l'essaim", "essaim")

        -- Un modèle sans épaisseur ne se voit que de face : de dos, il ne doit pas non plus cacher ce qui est derrière.
        stage()
        add("SceneObjectNode", "fond", { mesh_file = "cube_1m.mesh", material = "Matter/Neon Cyan" }, { ["position.z"] = -60, ["scale.x"] = 60, ["scale.y"] = 60 })
        local alone = see(20)
        add("SwarmNode", "voile", { count = 400, layout = "wall", mesh = "BbfxFloor", material = "Matter/White Ceramic" }, { size = 60, copy_size = 4 })
        local least, most = 1e9, 0
        for _, turn in ipairs({ 90, -90 }) do
            local change = gap(alone, (function() dbg.set("voile", "copy_turn.x", turn) return see(12) end)())
            least, most = math.min(least, change), math.max(most, change)
        end
        T.check("MAN-011 un modèle vu de dos ne cache rien", most > 0.5 and least < 0.05, string.format("%.3f de dos, %.3f de face", least, most))
    end },

    { "Grains", function()
        stage()
        add("GpuParticleNode", "grains", { count = 100000 })
        see(90)
        keep("grains")
        -- Chaque force, à partir du même état.
        for name, ports in pairs({ tourbillon = { swirl = 60 }, bruit = { flow = 50 }, attraction = { pull = 60 }, pesanteur = { ["gravity.y"] = -60 }, souffle = { blow = 1, blow_force = 300 } }) do
            dbg.delete("grains")
            T.wait(3)
            add("GpuParticleNode", "grains", { count = 100000, birth = "sphere" }, { speed = 2, flow = 0, life = 6 })
            local quiet = see(80)
            set("grains", nil, ports)
            local moved = see(50)
            keep("force_" .. name)
            T.check("MAN-020 force : " .. name, gap(quiet, moved) > 0.15, gap(quiet, moved))
        end
        clean("MAN-021 les forces", "grains")

        -- Du buste au texte en deux mesures.
        dbg.delete("grains")
        T.wait(3)
        add("GpuParticleNode", "grains", { count = 200000, shape = "model", model = "marble_bust.mesh", second_shape = "text", words = "BBFX" }, { hold = 0.95, shape_size = 80, passage = 0, grain = 0.3, flow = 2 })
        dbg.seek(0)
        dbg.keyframe("grains", "passage", 8, 0)
        dbg.keyframe("grains", "passage", 16, 1)
        dbg.seek(0)
        dbg.timeline_paused(false)
        T.wait_until(function() return dbg.show_state().beat > 7.9 end, 900)
        local bust = see(1)
        keep("buste")
        T.wait_until(function() return dbg.show_state().beat > 12 end, 900)
        local between = see(1)
        keep("entre_buste_et_texte")
        T.wait_until(function() return dbg.show_state().beat > 18 end, 900)
        local text = see(1)
        keep("texte")
        T.check("MAN-022 buste, puis passage, puis texte", gap(bust, between) > 0.2 and gap(between, text) > 0.2 and gap(bust, text) > 0.4,
            string.format("%.2f %.2f %.2f", gap(bust, between), gap(between, text), gap(bust, text)))

        for _, by in ipairs({ "age", "speed", "shape", "chance" }) do
            set("grains", { color_by = by, color = "0,0.4,1", second = "1,0.2,0" })
            T.check("MAN-023 couleur selon « " .. by .. " »", see(30).busy > 0.01)
            keep("couleur_" .. by)
        end
        local short = see(10)
        set("grains", nil, { trail = 0.4, swirl = 60, hold = 0.2 })
        T.check("MAN-024 la traînée s'allonge", gap(short, see(60)) > 0.2)
        keep("trainee")
        clean("MAN-025 les grains", "grains")
        if os.getenv("BBFX_NO_GPU_SIM") then
            set("grains", { count = 500000 })
            T.wait(10)
            T.check("MAN-026 sans calcul graphique, un message dit le nombre retenu", dbg.toast_showing("20") or dbg.node_error("grains"):find("20", 1, true), dbg.node_error("grains"))
        end
    end },

    { "Texte", function()
        stage()
        add("TextNode", "texte", { text = "Été à Nîmes" })
        local whole = see(20)
        keep("texte_accents")
        set("texte", { text = "Ete a Nimes" })
        T.check("MAN-030 les accents se voient", gap(whole, see(12)) > 0.02, gap(whole, dbg.image_stats()))
        set("texte", { text = "Été à Nîmes" })
        distinct("MAN-031", {
            { "Anton", function() set("texte", { font = "Anton" }) end },
            { "Orbitron", function() set("texte", { font = "Orbitron" }) end },
            { "SpaceGrotesk", function() set("texte", { font = "SpaceGrotesk" }) end },
            { "Police du PC", function() set("texte", { font = T.linux and "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf" or "C:/Windows/Fonts/georgia.ttf" }) end },
        }, 12, 0.1)
        clean("MAN-032 les polices", "texte")
        set("texte", { font = "Anton" })
        whole = see(12)
        for _, entrance in ipairs({ "rise", "fall", "grow", "spin", "gather", "type" }) do
            set("texte", { entrance = entrance }, { appeared = 0.5 })
            local half = see(8)
            keep("entree_" .. entrance)
            dbg.set("texte", "appeared", 1)
            T.check("MAN-033 entrée « " .. entrance .. " »", gap(half, whole) > 0.1 and gap(whole, see(8)) < 0.1, gap(half, whole))
        end
        for port, value in pairs({ wave = 8, burst = 0.6, sway = 30 }) do
            dbg.set("texte", port, value)
            T.check("MAN-034 « " .. port .. " » anime les lettres", gap(whole, see(10)) > 0.1, gap(whole, dbg.image_stats()))
            keep("lettres_" .. port)
            dbg.set("texte", port, 0)
            T.wait(4)
        end
        set("texte", nil, { depth = 0 })
        T.check("MAN-035 à plat aussi", see(8).busy > 0.01)
        clean("MAN-036 le texte", "texte")
        set("texte", { font = "PoliceQuiNExistePas" })
        T.wait(4)
        T.check("MAN-037 une police introuvable est dite", dbg.node_error("texte") ~= "")
    end },

    { "Rubans", function()
        stage()
        add("RibbonNode", "rubans", { count = 24 })
        local states = {}
        for _, path in ipairs({ "drift", "knot", "spiral", "orbit", "wave" }) do states[#states + 1] = { "chemin_" .. path, function() set("rubans", { path = path }) end } end
        distinct("MAN-040", states, 90, 0.1)
        -- Derrière un objet : le ruban suit celui-ci.
        set("rubans", { path = "drift", count = 4 }, { size = 2, length = 3 })
        add("SceneObjectNode", "guide", { mesh_file = "sphere.mesh", material = "Matter/Matte Black" }, { ["scale.x"] = 0.02, ["scale.y"] = 0.02, ["scale.z"] = 0.02 })
        dbg.link("guide", "entity", "rubans", "follow")
        T.wait(10)
        local still = see(60)
        for i = 1, 60 do
            dbg.set("guide", "position.x", 50 * math.sin(i / 10))
            dbg.set("guide", "position.y", 30 * math.cos(i / 10))
            T.wait(1)
        end
        T.check("MAN-041 un ruban suit un objet", gap(still, see(1)) > 0.1, gap(still, dbg.image_stats()))
        keep("ruban_suit")
        clean("MAN-042 les rubans", "rubans")
    end },

    { "Coût des formes", timed = true, function()
        stage()
        add("SculptNode", "forme", { material = "Matter/Gold" })
        for _, shape in ipairs(SCULPTED) do
            set("forme", { shape = shape })
            local ms, text = cost()
            T.check("MAN-052 forme_" .. shape .. " tient 60 images par seconde", ms < 16.6, text)
        end
        dbg.performance_mode(false)
        dbg.new()
        T.wait(4)
    end },

    { "Formes sculptées", function()
        stage()
        add("SculptNode", "forme", { material = "Matter/Gold" })
        local states = {}
        for _, shape in ipairs(SCULPTED) do
            states[#states + 1] = { "forme_" .. shape, function() set("forme", { shape = shape }) end }
        end
        distinct("MAN-050", states, 25, 0.15)
        clean("MAN-051 les formes", "forme")
        -- La qualité se voit : sur une forme immobile, les rayons rasants s'arrêtent avant de toucher.
        set("forme", { shape = "tunnel" }, { speed = 0, quality = 1 })
        local fine = see(25)
        dbg.set("forme", "quality", 0.1)
        local coarse = gap(fine, see(25))
        dbg.set("forme", "quality", 1)
        local back_to = gap(fine, see(25))
        T.check("MAN-053 la qualité se règle", coarse > 0.02 and back_to < coarse / 3, string.format("%.4f, puis %.4f une fois revenue", coarse, back_to))
        dbg.set("forme", "speed", 1)
        -- Devant puis derrière un modèle.
        set("forme", { shape = "drops" }, { size = 25, quality = 0.7, ["position.z"] = 45 })
        add("SceneObjectNode", "modele", { mesh_file = "cube_1m.mesh", material = "Matter/Neon Magenta" }, { ["scale.x"] = 60, ["scale.y"] = 60, ["scale.z"] = 10 })
        local front = see(20)
        keep("forme_devant")
        dbg.set("forme", "position.z", -60)
        local back = see(20)
        keep("forme_derriere")
        dbg.set_param("forme", "shape", "drops")
        dbg.node_visible("forme")
        T.check("MAN-054 devant, puis cachée derrière le modèle", gap(front, back) > 0.5, gap(front, back))
        dbg.performance_mode(false)
        dbg.new()
        T.wait(4)
    end },
})
