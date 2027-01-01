-- v360_light.lua — lumière, matières et caméra (OBJ-360-201 à 233).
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

local function add(kind, name, params, ports)
    dbg.create(kind, name)
    T.wait(3)
    set(name, params, ports)
    T.wait(2)
    local why = dbg.node_error(name)
    if why and why ~= "" then T.check(name .. " sans erreur", false, why) end
end

--- Un décor vide en haute définition de lumière, sans rien de l'interface.
local function stage()
    dbg.new()
    T.wait(8)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.timeline_paused(false)
    T.wait(6)
end

--- Écart moyen entre deux images, de 0 à 255.
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

--- Clarté d'une case de la grille de 16 × 9, colonne et ligne à partir de 1.
local function light(image, column, row)
    local i = ((row - 1) * 16 + column - 1) * 3
    return (image.thumb[i + 1] + image.thumb[i + 2] + image.thumb[i + 3]) / 3
end

local function see(wait)
    T.wait(wait or 12)
    T.wait_until(function() return not dbg.waiting() end, 6000)     -- une ambiance se fabrique en plusieurs images
    T.wait(2)
    return dbg.image_stats()
end

return T.parts({
    { "Haute définition", function()
        stage()
        for _, key in ipairs({ "bloom", "grain", "vignette", "aberration", "occlusion" }) do dbg.look(key, 0) end
        -- Neuf cubes émissifs de plus en plus forts : aucune marche ne doit se confondre avec la suivante.
        add("EnvironmentNode", "autour", {}, { strength = 0, background = 0 })
        for i = 1, 8 do
            add("SwarmNode", "gris" .. i, { count = 1, layout = "grid", mesh = "cube_1m.mesh", material = "Matter/Neon Cyan", color = "1,1,1", second = "1,1,1" },
                { ["position.x"] = (i - 4.5) * 14, copy_size = 12, glow = 0.02 * 2 ^ i, height = 0 })
        end
        see(20)
        keep("rampe")
        local ramp, steps = dbg.image_stats(), {}
        for column = 1, 16 do
            local v = light(ramp, column, 5)
            if v > 3 and (#steps == 0 or v > steps[#steps] + 1) then steps[#steps + 1] = v end
        end
        T.check("LIG-001 une rampe garde ses paliers, sans aplat", #steps >= 5, #steps .. " paliers")
        T.check("LIG-002 et le plus fort n'est pas coupé net", steps[#steps] and steps[#steps] < 254, steps[#steps])

        stage()
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh", material = "Matter/Neon Cyan" })
        dbg.look("bloom", 0)
        local dry = see(20)
        dbg.look("bloom", 2)
        local wet = see(20)
        keep("halo")
        T.check("LIG-003 le halo déborde de l'objet qui brille", wet.mean > dry.mean * 1.1, dry.mean .. " puis " .. wet.mean)
        stage()
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh", material = "Matter/Matte Black" })
        dbg.look("bloom", 0)
        dry = see(20)
        dbg.look("bloom", 2)
        wet = see(20)
        T.check("LIG-004 et laisse une matière mate tranquille", wet.mean < dry.mean * 1.05 + 1, dry.mean .. " puis " .. wet.mean)
    end },

    { "Réglages du rendu", function()
        stage()
        add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh", material = "Matter/Gold" })
        add("EnvironmentNode", "autour", { floor = "Black Mirror" })
        local list, seen = dbg.moods(), {}
        T.check("LIG-010 douze ambiances et la neutre", #list >= 13, #list)
        for i, mood in ipairs(list) do
            dbg.mood(mood)
            local image = see(8)
            keep("ambiance_" .. mood)
            for other, before in pairs(seen) do
                if gap(image, before) < 0.4 then T.check("LIG-011 " .. mood .. " se distingue", false, "de " .. other) end
            end
            seen[mood] = image
        end
        dbg.reset_look()
        dbg.look("grain", 0)
        T.wait(4)
        -- Le graphe pousse chaque réglage : un nœud « Look ».
        add("PostProcessNode", "rendu", { compositor = "Look" })
        for key, value in pairs({ exposure = 3, saturation = -1, contrast = 1.8, vignette = 1, temperature = 1, aberration = 1 }) do
            local rest = dbg.get("rendu", key)
            T.wait(8)
            dbg.image_change()
            dbg.set("rendu", key, value)
            T.wait(8)
            local change = dbg.image_change()
            T.check("LIG-012 « " .. key .. " » se pilote par le graphe", change > 0.3, change)
            dbg.set("rendu", key, rest)
        end
        stage()
        add("EnvironmentNode", "autour", { surroundings = "photo_studio" }, { background = 1 })
        dbg.look("vignette", 0)
        local even = see(20)
        dbg.look("vignette", 1)
        local dim = see(20)
        T.check("LIG-013 les coins s'assombrissent", light(dim, 1, 1) < light(even, 1, 1) * 0.85, light(even, 1, 1) .. " puis " .. light(dim, 1, 1))
        T.check("LIG-013 et le milieu ne change pas", math.abs(light(dim, 8, 5) - light(even, 8, 5)) < 6, light(even, 8, 5) .. " puis " .. light(dim, 8, 5))
        dbg.reset_look()
    end },

    { "Projets d'avant", function()
        dbg.open_demo("demo_studio_base")
        T.wait(20)
        T.check("LIG-020 un contenu d'avant garde le rendu classique", not dbg.is_hdr())
        dbg.new()
        T.wait(8)
        T.check("LIG-021 un nouveau projet prend le rendu haute définition", dbg.is_hdr())
    end },

    { "Effets d'image", function()
        stage()
        add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh", material = "Matter/Candy Blue" })
        add("EnvironmentNode", "autour", { surroundings = "photo_studio" }, { background = 1 })
        dbg.look("grain", 0)
        dbg.timeline_paused(true)
        T.wait(20)
        local strong = {
            Look = { exposure = 4 }, ColorLUT = { temperature = 1, saturation = -1 }, MotionTrail = false, MotionTrailFB = false,
            FeedbackZoom = false, EdgeBlend = false, QuadWarp = false, GridWarp = false, DOF = false, FilmGrain = { intensity = 1 },
            Glitch = { intensity = 1 }, HeatDistort = { intensity = 0.05 },
        }
        local n = 0
        for _, effect in ipairs(dbg.effects()) do
            local bare = see(4)
            dbg.image_change()
            add("PostProcessNode", "effet", { compositor = effect })
            if type(strong[effect]) == "table" then set("effet", nil, strong[effect]) end
            local image, change = see(8), dbg.image_change()
            keep("effet_" .. effect)
            n = n + 1
            T.check("LIG-030 " .. effect .. " : une image", image.mean > 1, image.mean)
            if strong[effect] ~= false then T.check("LIG-031 " .. effect .. " se voit", change > 0.3, change) end
            dbg.delete("effet")
            T.wait(4)
            T.check("LIG-032 " .. effect .. " retiré, l'image revient", gap(bare, see(6)) < 0.5)
        end
        T.check("LIG-033 au moins 23 effets", n >= 23, n)
        T.check("LIG-034 un effet allumé par un script se voit aussi", (function()
            local bare = see(4)
            bbfx.compositor.enable("Invert")
            local on = gap(bare, see(8))
            bbfx.compositor.disable("Invert")
            return on > 10 and gap(bare, see(8)) < 0.5
        end)())
    end },

    { "Matières", function()
        stage()
        add("EnvironmentNode", "autour", { surroundings = "photo_studio" }, { background = 0 })
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh" })
        local seen, n = {}, 0
        for _, matter in ipairs({ "Gold", "Copper", "Chrome", "Brushed Steel", "Hammered Bronze", "Rusted Iron", "Armor Plates", "Clear Glass", "Ruby Glass", "Ice",
            "White Marble", "Black Marble", "Rock", "Obsidian", "Glossy Red", "Matte Black", "White Ceramic", "Carbon Fiber", "Candy Blue", "Pearl", "Soap Bubble",
            "Beetle", "Neon Cyan", "Neon Magenta", "Embers", "Circuits", "Light Bands", "City Windows", "Wet Asphalt", "Black Mirror", "Polished Concrete" }) do
            dbg.set_param("objet", "material", "Matter/" .. matter)
            local image = see(12)
            keep("matiere_" .. matter)
            local shown = dbg.object_material("objet")
            local worn = tostring(shown):find(matter, 1, true)
            if not worn then T.check("LIG-040 " .. matter .. " habille l'objet", false, shown) end
            for other, before in pairs(seen) do
                if gap(image, before) < 0.15 then T.check("LIG-041 " .. matter .. " a son allure", false, "comme " .. other) end
            end
            seen[matter] = image
            n = n + 1
        end
        T.check("LIG-042 trente matières et plus", n >= 30, n)
        -- Métal et rugosité, réglés par le graphe.
        add("MaterialNode", "matiere", { material = "Matter/Chrome" })
        dbg.link("objet", "entity", "matiere", "entity")
        T.wait(8)
        local smooth = see(8)
        dbg.set("matiere", "roughness", 0.9)
        local rough = see(8)
        keep("rugueux")
        T.check("LIG-043 la rugosité se pilote", gap(smooth, rough) > 0.4, gap(smooth, rough))
        dbg.set("matiere", "metal", 0)
        T.check("LIG-044 le métal aussi", gap(rough, see(8)) > 0.2)
        dbg.clear()
        T.wait(6)

        -- L'éditeur : une matière se crée, se règle, se voit et reste dans le projet.
        T.check("LIG-044b une matière physique se crée", dbg.material_create("Essai/Mienne", "BBFx/PlainMatter"))
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh", material = "Essai/Mienne" })
        local plain = see(12)
        for setting, value in pairs({ metal = 1, roughness = 0.12, pattern = 3 }) do T.check("LIG-044c « " .. setting .. " » se règle", dbg.material_set("Essai/Mienne", setting, value)) end
        dbg.material_edit("Essai/Mienne", "diffuse", 0.9, 0.2, 0.1)
        local mine = see(12)
        keep("matiere_creee")
        T.check("LIG-044d et l'objet le montre", gap(plain, mine) > 0.4, gap(plain, mine))
        add("SwarmNode", "essaim", { count = 9, layout = "wall", mesh = "sphere.mesh", material = "Essai/Mienne" }, { size = 150, copy_size = 12, ["position.z"] = -40 })
        local before_swarm = see(8)
        dbg.material_set("Essai/Mienne", "glow", 6)
        T.check("LIG-044e les copies d'un essaim la suivent", gap(before_swarm, see(8)) > 0.3)
        T.check("LIG-044f une copie part d'elle", dbg.material_create("Essai/Copie", "Essai/Mienne"))
        T.reopen("matieres")
        T.wait(10)
        local kept = dbg.material_get("Essai/Mienne") or {}
        T.check("LIG-044g le projet rouvert la retrouve", kept.metal == 1 and kept.pattern == 3 and math.abs((kept.roughness or 0) - 0.12) < 1e-3 and math.abs(kept.r - 0.9) < 1e-3)
        T.near("LIG-044h et sa copie", (dbg.material_get("Essai/Copie") or {}).metal or -1, 1)
        dbg.performance_mode(false)
        dbg.show_panel("Material Editor", true)
        dbg.material_open("Essai/Mienne")
        T.wait(20)
        if shots then dbg.window_shot(shots .. "/editeur_de_matieres.png") T.wait(4) end
        stage()

        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh", material = "Matter/Chrome" })
        add("EnvironmentNode", "autour", {}, { background = 0 })
        local places = {}
        for _, def in ipairs(dbg.param_defs("autour")) do
            if def.name == "surroundings" then
                for _, place in ipairs(def.choices) do
                    if place ~= "" and place ~= "none" then
                        dbg.set_param("autour", "surroundings", place)
                        places[#places + 1] = see(30)
                        keep("autour_" .. place)
                    end
                end
            end
        end
        local same = 0
        for i = 1, #places do for j = i + 1, #places do if gap(places[i], places[j]) < 0.15 then same = same + 1 end end end
        T.check("LIG-045 huit ambiances d'éclairage et plus, toutes différentes", #places >= 8 and same == 0, #places .. " ambiances, " .. same .. " semblables")
        local before = see(4)
        dbg.set("autour", "rotation", 140)
        T.check("LIG-046 l'ambiance tourne", gap(before, see(8)) > 0.2)
        dbg.set("autour", "strength", 3)
        T.check("LIG-047 et sa force se règle", see(8).mean > before.mean * 1.3)

        stage()
        add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh", material = "Matter/Gold" })
        add("EnvironmentNode", "autour", { floor = "Black Mirror" }, { floor_height = -30, background = 0 })
        local mirror = see(20)
        keep("sol_miroir")
        dbg.set("autour", "floor_mirror", 0)
        T.check("LIG-048 le sol renvoie l'objet", gap(mirror, see(10)) > 0.5)
        dbg.set("autour", "floor_mirror", 1)
        dbg.set("autour", "floor_gloss", 0.1)
        T.check("LIG-049 et sa netteté se règle", gap(mirror, see(10)) > 0.2)
    end },

    { "Lumières", timed = true, function()
        stage()
        add("EnvironmentNode", "autour", { floor = "Polished Concrete" }, { strength = 0, background = 0, floor_height = -30 })
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh", material = "Matter/White Ceramic" }, { ["scale.x"] = 25, ["scale.y"] = 25, ["scale.z"] = 25 })
        add("LightNode", "soleil", { light_type = "directional", shadow = "false" }, { ["direction.x"] = -0.6, ["direction.y"] = -1, ["direction.z"] = -0.5, power = 3 })
        local open = see(12)
        dbg.set_param("soleil", "shadow", "true")
        local shaded = see(12)
        keep("ombre_soleil")
        T.check("LIG-050 une lumière directionnelle projette une ombre", open.mean - shaded.mean > 0.3, open.mean .. " puis " .. shaded.mean)
        dbg.delete("soleil")
        for i = 1, 4 do
            add("LightNode", "projecteur" .. i, { light_type = "spot", shadow = "true" },
                { ["position.x"] = (i - 2.5) * 60, ["position.y"] = 90, ["position.z"] = 60, angle = 40, power = 4 })
            dbg.link("objet", "entity", "projecteur" .. i, "target")
        end
        T.wait(20)
        dbg.perf_clear()
        T.wait(200)
        local cost = dbg.perf_report()
        local four = see(1)
        keep("quatre_projecteurs")
        T.check("LIG-051 quatre projecteurs ombrés tiennent 60 images par seconde", math.max(cost.cpu.median, cost.gpu.median) < 16.6,
            string.format("calcul %.1f ms, carte %.1f ms", cost.cpu.median, cost.gpu.median))
        for i = 1, 4 do dbg.set_param("projecteur" .. i, "shadow", "false") end
        T.check("LIG-052 et chacun a son ombre", see(12).mean > four.mean)
        for i = 2, 4 do dbg.delete("projecteur" .. i) end
        T.wait(4)

        add("FogNode", "brume", { fog_type = "exp" }, { density = 0.002 })
        dbg.set("projecteur1", "beam", 0)
        local plain = see(12)
        dbg.set("projecteur1", "beam", 1)
        local ray = see(12)
        keep("faisceau")
        T.check("LIG-053 le faisceau se voit dans la brume", ray.mean > plain.mean + 0.3, plain.mean .. " puis " .. ray.mean)
        dbg.set_param("projecteur1", "pattern", "bars")
        T.check("LIG-054 et un motif le découpe", gap(ray, see(12)) > 0.1)
        keep("motif")
        dbg.set("projecteur1", "beam", 0)
        dbg.set("brume", "density", 0)
        local clear = see(12)
        dbg.set("brume", "density", 0.01)
        T.check("LIG-055 brouillard de distance", gap(clear, see(12)) > 0.5)
        keep("brouillard")
        dbg.set("brume", "density", 0)
        dbg.set("brume", "ground", 0.06)
        local low = see(12)
        keep("brume_au_sol")
        T.check("LIG-056 brume au sol", gap(clear, low) > 0.3)
        T.check("LIG-057 qui bouge", gap(low, see(90)) > 0.01)
        dbg.delete("brume")

        -- Un projecteur suit un objet.
        local near = {}
        for i, x in ipairs({ -40, 40 }) do
            dbg.set("objet", "position.x", x)
            local image = see(12)
            local left, right = 0, 0
            for row = 1, 9 do
                for column = 1, 8 do left = left + light(image, column, row) right = right + light(image, 17 - column, row) end
            end
            near[i] = left - right
        end
        keep("projecteur_suit")
        T.check("LIG-058 le projecteur suit l'objet", near[1] > 0 and near[2] < 0, near[1] .. " et " .. near[2])

        dbg.clear()
        T.wait(6)
        add("EnvironmentNode", "autour", { floor = "Polished Concrete" }, { strength = 0, background = 0, floor_height = -30 })
        add("FogNode", "brume", {}, { density = 0.001 })
        add("LightRigNode", "rampe", { layout = "line" }, { count = 12, ["position.y"] = 60, beam = 1.5, chase = 1, chase_width = 0.15, speed = 1 })
        set("rampe", { count = 12 })
        local moves, last = 0, see(20)
        for i = 1, 8 do
            local image = see(8)
            if gap(last, image) > 0.15 then moves = moves + 1 end
            last = image
            keep("chenillard_" .. i)
        end
        T.check("LIG-059 le chenillard court sur douze lampes", moves >= 6, moves .. " sur 8")
    end },

    { "Profondeur", function()
        stage()
        add("EnvironmentNode", "autour", { floor = "White Marble" }, { floor_height = -20, background = 1 })
        add("SceneObjectNode", "pres", { mesh_file = "cube_1m.mesh", material = "Matter/White Ceramic" }, { ["scale.x"] = 30, ["scale.y"] = 40, ["scale.z"] = 30 })
        add("SwarmNode", "loin", { count = 60, layout = "wall", mesh = "sphere.mesh", material = "Matter/Neon Magenta" }, { size = 200, ["position.z"] = -150, copy_size = 6 })
        add("ShotNode", "plan", { kind = "fixed", ease = "even" }, { radius = 110, height = 12, lens = 40, ["from.x"] = 30, ["from.y"] = 20, ["from.z"] = 105 })
        dbg.link("pres", "entity", "plan", "target")
        dbg.shot_play("plan")
        dbg.look("occlusion", 0)
        local flat = see(20)
        dbg.look("occlusion", 1)
        local deep = see(10)
        keep("occlusion")
        T.check("LIG-060 l'ombre de contact assombrit les creux", flat.mean - deep.mean > 0.02, flat.mean .. " puis " .. deep.mean)
        dbg.set("plan", "aperture", 1)
        T.check("LIG-061 la mise au point floute le fond", gap(deep, see(20)) > 0.05, "")
        keep("profondeur_de_champ")
        T.check("LIG-062 en gardant l'objet choisi net", dbg.view_now().focus > 60 and dbg.view_now().focus < 160, dbg.view_now().focus)
        dbg.set("plan", "aperture", 0)
        set("plan", { kind = "orbit" }, { shutter = 1, turn = 360 })
        dbg.shot_play("plan")
        T.wait(30)
        keep("flou_de_mouvement")
        T.check("LIG-063 le flou de mouvement suit la caméra", dbg.view_now().shutter > 0, dbg.view_now().shutter)
        -- Une coupe : chaque image montre l'ancien plan ou le nouveau, jamais un filé de l'un à l'autre.
        for i, side in ipairs({ -90, 90 }) do
            add("ShotNode", "coupe_" .. i, { kind = "fixed" }, { ["from.x"] = side, ["from.y"] = 10 * i, ["from.z"] = 90, lens = 40, shutter = 1, beats = 4 })
            dbg.link("pres", "entity", "coupe_" .. i, "target")
        end
        T.wait(3)
        dbg.shot_play("coupe_1")
        local before, pictures = see(90), {}
        dbg.shot_play("coupe_2")
        for i = 1, 6 do pictures[i] = see(1) end
        local after, worst = see(90), 0
        for _, picture in ipairs(pictures) do worst = math.max(worst, math.min(gap(before, picture), gap(after, picture))) end
        T.check("LIG-064 une coupe ne laisse aucun filé", worst < 0.1 * gap(before, after), string.format("%.3f pour %.3f d'un plan à l'autre", worst, gap(before, after)))
        dbg.delete("plan") dbg.delete("coupe_1") dbg.delete("coupe_2") dbg.delete("loin") dbg.delete("pres") dbg.delete("autour")
        T.wait(4)
        add("ShotNode", "devant", { kind = "fixed" }, { ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = 150 })
        dbg.shot_play("devant")
        local empty = see(20)
        add("GpuParticleNode", "grains", { count = 3000, birth = "sphere", look = "light" }, { ["position.z"] = 148, birth_size = 12, speed = 60, trail = 0.5, grain = 0.4, glow = 1, opacity = 1, life = 2 })
        T.wait(150)
        local most = 0
        for _ = 1, 30 do most = math.max(most, see(3).mean) end
        keep("grains_devant_la_camera")
        T.check("LIG-065 des grains qui frôlent la caméra ne barrent pas l'image", most - empty.mean < 40, string.format("%.1f puis %.1f au plus", empty.mean, most))
    end },

    { "Anciennes particules et brume", function()
        -- Faites pour une image bornée, elles s'additionnent : leur couleur doit rester, sans finir en blanc.
        dbg.new(); T.wait(6)
        dbg.preset("matrix_rain")
        local start = dbg.get("time", "total")
        T.wait_until(function() return dbg.get("time", "total") - start > 3 end, 900)
        local thumb, green, white = dbg.image_stats().thumb, 0, 0
        for i = 1, #thumb, 3 do
            if thumb[i + 1] > 150 and thumb[i] < 90 and thumb[i + 2] < 90 then green = green + 1 end
            if math.min(thumb[i], thumb[i + 1], thumb[i + 2]) > 200 then white = white + 1 end
        end
        T.check("LIG-078 une pluie verte reste verte en HDR", green > 20 and white == 0, green .. " cases vertes, " .. white .. " blanches")

        -- Une matière créée pendant que la brume et les lampes changent se dessine quand même.
        dbg.new(); T.wait(6)
        dbg.create("FogNode", "brume"); dbg.create("TextureBlendNode", "melange"); T.wait(2)
        dbg.create("LightNode", "lampe"); T.wait(2)
        dbg.create("SceneObjectNode", "objet"); T.wait(2)
        dbg.create("TextureNode", "peau"); T.wait(3)
        dbg.set_param("peau", "texture", "BeachStones.jpg"); dbg.link("objet", "entity", "peau", "entity")
        for _ = 1, 4 do
            dbg.set_param("brume", "fog_type", "linear"); T.wait(2); dbg.create("LightNode", "autre"); T.wait(2)
            dbg.set_param("brume", "fog_type", "none"); T.wait(2); dbg.delete("autre"); T.wait(2)
        end
        T.wait(10)
        T.check("LIG-079 un objet reste montré quand brume et lampes changent", dbg.object_material("objet") ~= "" and dbg.image_stats().busy > 0.05, dbg.image_stats().busy)

        -- Trois modèles de 2006 ont des normales fausses : la boule s'éclairait par en dessous.
        for _, mesh in ipairs({ "sphere.mesh", "geosphere4500.mesh" }) do
            dbg.new()
            T.wait(6)
            add("SceneObjectNode", "boule", { mesh_file = mesh, material = "Matter/Black Mirror" })
            add("EnvironmentNode", "studio", { surroundings = "studio_softbox" })
            local thumb, up, down = see(20).thumb, 0, 0
            for i = 1, #thumb do
                if i <= 4 * 48 then up = up + thumb[i] elseif i > 5 * 48 then down = down + thumb[i] end
            end
            T.check("LIG-080 " .. mesh .. " s'éclaire par le dessus, où sont les panneaux", up > down * 1.5, up .. " en haut, " .. down .. " en bas")
        end
        for _, mesh in ipairs({ "cube.mesh", "geosphere4500.mesh", "geosphere8000.mesh" }) do
            add("SceneObjectNode", "un " .. mesh, { mesh_file = mesh })
            T.wait_until(function() return dbg.mesh_normals(mesh) end, 300)
            local new = dbg.mesh_normals(mesh) or 0
            dbg.hdr(false); T.wait(3)
            local old = dbg.mesh_normals(mesh) or 0
            dbg.hdr(true); T.wait(3)
            T.check("LIG-081 " .. mesh .. " : normales justes en haute dynamique, d'origine sinon", new > 0.99 and old < 0.4 and dbg.mesh_normals(mesh) == new, new .. " puis " .. old)
        end
    end },

    { "Caméra", function()
        stage()
        dbg.tempo(120)
        add("SceneObjectNode", "sujet", { mesh_file = "ogrehead.mesh", material = "Matter/Chrome" })
        add("EnvironmentNode", "autour", { floor = "Black Mirror" }, { floor_height = -40 })
        local names, own = {}, 0
        for _, name in ipairs(dbg.material_names()) do names[name] = true if name:match("^EnvFloor_") or name:match("^RigGlow_") or name:match("Matter_%d+$") then own = own + 1 end end
        T.check("LIG-066 la liste des matières ne montre pas les copies des nœuds", names["Matter/Chrome"] and own == 0, own)
        for _, kind in ipairs({ "fixed", "orbit", "travel", "crane", "shoulder", "top", "path" }) do
            add("ShotNode", "plan_" .. kind, { kind = kind }, { beats = 4, radius = 150, turn = 90, height = 10, height_end = 60 })
            dbg.link("sujet", "entity", "plan_" .. kind, "target")
            if kind == "path" then dbg.set_param("plan_path", "points", "-100 20 120 0 60 150 100 20 120") end
            T.wait(3)
            dbg.shot_play("plan_" .. kind)
            T.wait(4)
            local a, inside = dbg.view_now(), true
            local travelled, last = 0, a
            for _ = 1, 100 do
                T.wait(1)
                local v = dbg.view_now()
                travelled = travelled + math.sqrt((v.x - last.x) ^ 2 + (v.y - last.y) ^ 2 + (v.z - last.z) ^ 2)
                last = v
                -- Angle entre l'axe de la vue et le sujet, au plus la moitié du champ.
                local d = math.sqrt(v.x ^ 2 + v.y ^ 2 + v.z ^ 2)
                local aligned = -(v.x * v.dx + v.y * v.dy + v.z * v.dz) / math.max(d, 1e-3)
                if aligned < math.cos(math.rad(v.lens / 2)) then inside = false end
            end
            keep("plan_" .. kind)
            T.equal("LIG-070 " .. kind .. " conduit la vue", dbg.view_now().shot, "plan_" .. kind)
            T.check("LIG-071 " .. kind .. " garde son sujet dans le cadre", inside)
            if kind == "fixed" then T.check("LIG-072 fixe : la caméra ne bouge pas", travelled < 0.5, travelled)
            elseif kind ~= "top" then T.check("LIG-073 " .. kind .. " : la caméra se déplace", travelled > 10, travelled) end
        end
        -- Coup de zoom et secousse : retour amorti.
        local rest = dbg.view_now().lens
        dbg.shot_play("plan_fixed")
        T.wait(6)
        rest = dbg.view_now().lens
        dbg.set("plan_fixed", "punch", 1)
        T.wait(2)
        local hit = dbg.view_now().lens
        dbg.set("plan_fixed", "punch", 0)
        T.wait(120)
        T.check("LIG-074 le coup de zoom serre, puis relâche", math.abs(hit - rest) > 0.5 and math.abs(dbg.view_now().lens - rest) < 0.1, rest .. ", " .. hit .. ", " .. dbg.view_now().lens)
        local still = dbg.view_now()
        local function off(a, b) return math.abs(a.x - b.x) + math.abs(a.y - b.y) + math.abs(a.dx - b.dx) * 100 + math.abs(a.dy - b.dy) * 100 end
        dbg.set("plan_fixed", "shake", 1)
        -- La secousse va et vient : à une image donnée, elle peut passer juste par le repos. On garde son plus grand écart.
        local shaken = 0
        for _ = 1, 20 do T.wait(1) shaken = math.max(shaken, off(still, dbg.view_now())) end
        dbg.set("plan_fixed", "shake", 0)
        T.wait(180)
        local calm = off(still, dbg.view_now())
        T.check("LIG-075 la secousse secoue, puis se calme", shaken > 0.1 and calm < 0.05, shaken .. " puis " .. calm)

        -- Coupes toutes les quatre mesures, à l'image près.
        bbfx.score.write({ { name = "Suite", bars = 12, shots = { { "plan_fixed", bar = 1 }, { "plan_orbit", bar = 5 }, { "plan_top", bar = 9 } } } })
        for i, cut in ipairs({ { 16, "plan_orbit" }, { 32, "plan_top" } }) do
            dbg.seek(cut[1] - 1)
            dbg.timeline_paused(false)
            local at, before = nil, 0
            for _ = 1, 120 do
                T.wait(1)
                local beat = dbg.show_state().beat
                if dbg.view_now().shot == cut[2] then at = beat break end
                before = beat
            end
            -- La première image qui suit la mesure, quelle que soit la durée d'une image.
            T.check("LIG-076 coupe à la mesure " .. (cut[1] / 4 + 1), at and at >= cut[1] - 0.001 and before < cut[1], before .. " puis " .. tostring(at))
        end

        -- Une caméra lancée au travers d'un objet le contourne ou s'arrête.
        add("SceneObjectNode", "mur", { mesh_file = "cube_1m.mesh", material = "Matter/Rock" }, { ["scale.x"] = 60, ["scale.y"] = 60, ["scale.z"] = 60, ["position.z"] = 120 })
        set("plan_travel", { avoid = "true" }, { ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = 260, ["to.x"] = 0, ["to.y"] = 0, ["to.z"] = 70 })
        dbg.shot_play("plan_travel")
        local entered = 0
        for _ = 1, 130 do
            T.wait(1)
            local v = dbg.view_now()
            if math.abs(v.x) < 30 and math.abs(v.y) < 30 and math.abs(v.z - 120) < 30 then entered = entered + 1 end
        end
        T.check("LIG-077 la caméra n'entre pas dans un objet", entered == 0, entered .. " images dedans")
        dbg.performance_mode(false)
        dbg.new()
        T.wait(4)
    end },
})
