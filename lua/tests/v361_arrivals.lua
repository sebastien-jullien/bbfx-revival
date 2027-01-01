-- v361_arrivals.lua — ce qu'on ajoute pendant un show n'arrête pas l'image : grandes images remises par bandes,
-- formes calculées à côté, copies déformées qui attendent les leurs, programmes assemblés au premier démarrage.
-- À passer seule. BBFX_ARRIVALS : fichier où noter les mesures.

local T = require "tests.harness"

local notes = os.getenv("BBFX_ARRIVALS") and assert(io.open(os.getenv("BBFX_ARRIVALS"), "w"))
local release = not dbg.debug_build

local function fresh()
    dbg.new()
    T.wait(12)
end

--- Rien n'est envoyé à la carte pendant ces secondes : le pilote rend alors sa zone d'envoi, et c'est le cas défavorable.
local function silence(seconds)
    local from = dbg.steady()
    while dbg.steady() - from < seconds do T.wait(1) end
end

--- La plus longue image pendant l'arrivée, à l'écran et en calcul.
local function arrival(start, set)
    dbg.perf_clear()
    local worst, last = 0, dbg.steady()
    start()
    for i = 1, 90 do
        T.wait(1)
        if i == 2 and set then set() end
        local now = dbg.steady()
        worst, last = math.max(worst, now - last), now
    end
    return worst * 1000, dbg.perf_report().cpu.top
end

local function node(kind, params)
    return function() dbg.create(kind, "arrive") end, function()
        for key, value in pairs(params) do dbg.set_param("arrive", key, tostring(value)) end
    end
end

local function effect(name) return function() dbg.gallery_add("effect", name) end end

--- Dernière ligne d'un fichier du dossier de réglages.
local function last_line(file)
    local f = io.open(os.getenv("BBFX_USER_DIR") .. "/settings/" .. file, "rb")
    if not f then return nil end
    local text = f:read("a")
    f:close()
    return text:gsub("[\r\n]+$", ""):match("[^\n]*$")
end

return T.parts({
    { "Rien n'arrête l'image", function()
        T.wait_until(function() return (pcall(dbg.gallery_describe, "effect", "breathing_lion")) end, 1200)
        for i, case in ipairs({
            { "un modèle et ses matières", node("SceneObjectNode", { mesh_file = "marble_bust.mesh" }) },
            { "une ambiance", node("EnvironmentNode", { surroundings = "gothic_church" }) },
            { "un demi-million de grains sur un modèle", node("GpuParticleNode", { count = 500000, shape = "model", model = "horse_head.mesh" }) },
            { "un essaim sur un modèle", node("SwarmNode", { count = 5000, mesh = "crystal.mesh", layout = "model", surface = "gothic_statue.mesh" }) },
            { "un modèle déformé", effect("breathing_lion") },
            { "un buste de poussière", effect("two_faces") },
        }) do
            fresh()
            silence(6)
            local wall, cpu = arrival(case[2], case[3])
            local text = string.format("%.0f ms à l'écran, %.0f de calcul", wall, cpu)
            print("  MESURE " .. case[1] .. " : " .. text)
            if notes then notes:write(string.format("%s;%.1f;%.1f\n", case[1], wall, cpu)) notes:flush() end
            local id = "ARR-00" .. i .. " " .. case[1] .. " n'arrête pas l'image"
            if release then T.timed(id, wall < 50, text)
            else
                table.insert(T.unjudged, id .. " — programme sans optimisation : " .. text)
                print("  NON JUGÉ: " .. id .. " — programme sans optimisation : " .. text)
            end
        end
        fresh()
    end },
    { "Une copie déformée attend ses images", function()
        fresh()
        dbg.create("SceneObjectNode", "objet") T.wait(3)
        dbg.set_param("objet", "mesh_file", "bull_head.mesh")
        dbg.create("DeformNode", "pli") T.wait(2)
        dbg.link("objet", "entity", "pli", "entity")
        dbg.set("pli", "amount", 0.6)
        local waited = false
        for _ = 1, 20 do
            T.wait(1)
            waited = waited or dbg.loading() > 0
        end
        T.check("ARR-010 les images du modèle se lisent à côté", waited)
        T.check("ARR-011 elles arrivent toutes", T.wait_until(function() return dbg.loading() == 0 end, 900))
        T.wait(20)
        T.check("ARR-012 aucune faute", dbg.node_error("pli") == "", dbg.node_error("pli"))
        T.check("ARR-013 l'objet se voit", dbg.image_stats().mean > 1, dbg.image_stats().mean)
    end },
    { "Une forme en remplace une autre sans trou", function()
        fresh()
        dbg.create("GpuParticleNode", "grains") T.wait(3)
        for key, value in pairs({ count = 200000, shape = "model", model = "marble_bust.mesh" }) do dbg.set_param("grains", key, tostring(value)) end
        dbg.set("grains", "hold", 1.0)
        T.check("ARR-020 les grains arrivent", T.wait_until(function() return tonumber(dbg.get_param("grains", "drawn")) == 200000 end, 900), dbg.get_param("grains", "drawn"))
        T.wait(150)
        local full = dbg.image_stats().mean
        dbg.set_param("grains", "words", "BBFX")
        dbg.set_param("grains", "shape", "text")
        local low = math.huge
        for _ = 1, 40 do
            T.wait(1)
            low = math.min(low, dbg.image_stats().mean)
        end
        T.check("ARR-021 l'ancienne forme reste jusqu'à la nouvelle", full > 0 and low > full * 0.3, string.format("%.2f puis %.2f au plus bas", full, low))
        -- Plusieurs demandes de suite : la dernière gagne, et l'erreur d'une forme absente s'efface avec elle.
        dbg.set_param("grains", "model", "nulle_part.mesh")
        dbg.set_param("grains", "shape", "model")
        T.check("ARR-022 un modèle absent est signalé", T.wait_until(function() return dbg.node_error("grains"):find("nulle_part", 1, true) ~= nil end, 300), dbg.node_error("grains"))
        dbg.set_param("grains", "model", "lion_head.mesh") T.wait(1)
        dbg.set_param("grains", "count", "50000") T.wait(1)
        dbg.set_param("grains", "model", "horse_head.mesh")
        T.check("ARR-023 la dernière demande gagne",
            T.wait_until(function() return tonumber(dbg.get_param("grains", "drawn")) == 50000 and dbg.node_error("grains") == "" end, 900),
            dbg.get_param("grains", "drawn") .. " " .. dbg.node_error("grains"))
        dbg.create("SwarmNode", "essaim") T.wait(3)
        dbg.set_param("essaim", "count", "3000")
        dbg.set_param("essaim", "layout", "picture")
        dbg.set_param("essaim", "shape_picture", "nulle_part.png")
        T.check("ARR-024 une image absente est signalée", T.wait_until(function() return dbg.node_error("essaim"):find("nulle_part", 1, true) ~= nil end, 300), dbg.node_error("essaim"))
        dbg.set_param("essaim", "layout", "text")
        dbg.set_param("essaim", "words", "SHOW")
        T.check("ARR-025 l'essaim se range en texte", T.wait_until(function() return dbg.node_error("essaim") == "" and dbg.loading() == 0 end, 600), dbg.node_error("essaim"))
        -- Le nœud part pendant que sa forme se calcule.
        dbg.set_param("grains", "count", "400000") T.wait(1)
        dbg.delete("grains") dbg.delete("essaim")
        T.wait(8)
        T.check("ARR-026 un nœud supprimé en plein calcul", #T.nodes() == 0, #T.nodes())
    end },
    { "Premier démarrage", function()
        fresh()
        local scenes = #dbg.scene_list()
        dbg.first_start = nil
        dbg.prepare_graphics()
        T.check("ARR-030 la préparation va au bout", T.wait_until(function() return dbg.first_start ~= nil end, 3600))
        local told = dbg.first_start or {}
        T.check("ARR-031 toutes les sortes de contenu y passent", (told.steps or 0) >= 40 and told.failed == 0, string.format("%s étapes, %s en échec", told.steps, told.failed))
        T.wait(8)
        T.check("ARR-032 elle ne laisse aucun nœud", #T.nodes() == 0, table.concat(T.nodes(), " "))
        T.check("ARR-033 ni aucune scène", #dbg.scene_list() == scenes, #dbg.scene_list())
        dbg.create("TextNode", "mot")
        T.wait(20)
        T.check("ARR-034 un texte se montre ensuite", dbg.image_stats().mean > 0.2, dbg.image_stats().mean)
        fresh()
    end },
    { "On n'éclaire que ce qui se voit", function()
        local function stage()
            fresh()
            dbg.hdr(true) dbg.performance_mode(true) dbg.setting("adaptiveScale", 0)
            dbg.create("EnvironmentNode", "autour") T.wait(3)
            dbg.set("autour", "background", 0)
        end
        local function set(name, params, ports)
            for key, value in pairs(params or {}) do dbg.set_param(name, key, tostring(value)) end
            for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
        end
        local function gap(a, b)
            local sum = 0
            for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
            return sum / #a.thumb
        end
        local function card()
            T.wait(30) dbg.perf_clear() T.wait(90)
            return dbg.perf_report().gpu.median
        end
        -- Dix mille colonnes se cachent les unes les autres : qu'on les dessine de la plus proche à la plus lointaine
        -- ou l'inverse, seules celles qu'on voit valent d'être éclairées, et l'image coûte la même chose.
        stage()
        dbg.create("SwarmNode", "champ") T.wait(3)
        set("champ", { layout = "grid", columns = 100, count = 10000, mesh = "cube_1m.mesh", material = "Matter/Brushed Steel", shadow = "false" },
            { size = 200, copy_size = 1.5, copy_height = 40, ["position.z"] = 60 })
        local costs, least, most = {}, 1e9, 0
        for i, turn in ipairs({ 0, 90, 180, 270 }) do
            dbg.set("champ", "rotation.y", turn)
            costs[i] = card()
            least, most = math.min(least, costs[i]), math.max(most, costs[i])
        end
        T.timed("ARR-040 des copies cachées ne coûtent presque rien", most < math.max(least, 0.5) * 1.8,
            string.format("%.2f, %.2f, %.2f et %.2f ms selon le côté", table.unpack(costs)))
        -- Une vidéo détourée laisse voir ce qui est derrière l'essaim.
        stage()
        dbg.create("SceneObjectNode", "fond") dbg.create("TheoraClipNode", "video") dbg.create("SwarmNode", "essaim") T.wait(3)
        set("fond", { mesh_file = "cube_1m.mesh", material = "Matter/Neon Magenta" }, { ["position.z"] = -60, ["scale.x"] = 120, ["scale.y"] = 120 })
        set("video", { filename = "resources/pack/video/lava.ogg" })
        set("essaim", { count = 100, layout = "wall", mesh = "cube_1m.mesh", shadow = "false" }, { size = 90, copy_size = 9 })
        dbg.link("video", "material_ready", "essaim", "material_source")
        T.wait_until(function() return not dbg.waiting() end, 6000) T.wait(30)
        local full = dbg.image_stats()
        set("video", { key = "dark" }, { key_reach = 0.6 }) T.wait(20)
        local holes = dbg.image_stats()
        dbg.set_param("fond", "material", "Matter/Neon Cyan") T.wait(20)
        T.check("ARR-041 un essaim troué laisse voir ce qui est derrière", gap(full, holes) > 0.3 and gap(holes, dbg.image_stats()) > 0.3,
            string.format("%.2f en trouant, %.2f en changeant le fond", gap(full, holes), gap(holes, dbg.image_stats())))
        T.check("ARR-042 sans erreur", dbg.node_error("essaim") == "", dbg.node_error("essaim"))
        -- Les gouttes sont placées par le nœud : leur nombre, leur place et le son se voient encore.
        stage()
        dbg.create("SculptNode", "gouttes") T.wait(3)
        set("gouttes", { shape = "drops", material = "Matter/White Ceramic" }, { size = 120, speed = 0, detail = 0, melting = 0, form = 0 })
        T.wait(20)
        local before = dbg.image_stats()
        for _, change in ipairs({ { "le détail en ajoute", "detail", 1 }, { "la forme les rapproche", "form", 1 }, { "la fonte les réunit", "melting", 1 } }) do
            dbg.set("gouttes", change[2], change[3]) T.wait(15)
            local after = dbg.image_stats()
            T.check("ARR-043 gouttes : " .. change[1], gap(before, after) > 0.1, gap(before, after))
            before = after
        end
        dbg.set("gouttes", "sound", 3) dbg.hear(120, 0.9) T.wait(12)
        T.check("ARR-044 gouttes : le son les gonfle", gap(before, dbg.image_stats()) > 0.05, gap(before, dbg.image_stats()))
        dbg.hear(0, 0)
        dbg.performance_mode(false)
        fresh()
    end },
})
