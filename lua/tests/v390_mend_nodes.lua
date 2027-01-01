-- v390_mend_nodes.lua — ce qui n'allait pas dans les nœuds d'avant la 3.9 : caméra, plein écran et panneau, commandes, rejeu,
-- sorties, décor, lampes, tables de valeurs (FIX-1200 à FIX-1449).

local T = require "tests.harness"

local view = dbg.view_now

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(3)
end
local function drop(...)
    for _, name in ipairs({ ... }) do dbg.delete(name) end
    T.wait(4)
end
--- Un projet neuf, l'image seule.
local function fresh(classic)
    dbg.replay()
    dbg.editor_camera(true)
    dbg.new()
    T.wait(5)
    dbg.hdr(not classic)
    dbg.performance_mode(true)
    T.wait(4)
end
local function see(wait)
    T.ready(wait or 10)
    return dbg.image_stats()
end
--- Écart moyen entre deux images, puis le plus grand, de 0 à 255.
local function gap(a, b)
    local sum, most = 0, 0
    for i = 1, #a.thumb do
        local d = math.abs(a.thumb[i] - b.thumb[i])
        sum, most = sum + d, math.max(most, d)
    end
    return sum / #a.thumb, most
end
--- Une couleur (1 à 3) d'une case, ou sa clarté ; colonnes 1 à 16, lignes 1 à 9.
local function cell(image, column, row, part)
    local i = ((row - 1) * 16 + column - 1) * 3
    if part then return image.thumb[i + part] end
    return (image.thumb[i + 1] + image.thumb[i + 2] + image.thumb[i + 3]) / 3
end
local function no_error(id, name) return T.equal(id, dbg.node_error(name) or "", "") end
local function says(id, name, part)
    local why = dbg.node_error(name) or ""
    return T.check(id, why:find(part, 1, true) ~= nil, why)
end
local function place(v) return string.format("%.1f %.1f %.1f", v.x, v.y, v.z) end
local function apart(a, b) return math.abs(a.x - b.x) + math.abs(a.y - b.y) + math.abs(a.z - b.z) end
--- La caméra, une fois arrêtée : elle glisse deux secondes vers ce qu'elle vise.
local function settled()
    T.frames(10)
    local last = view()
    T.wait_until(function()
        T.frames(5)
        local now = view()
        local still = apart(last, now) < 0.01
        last = now
        return still
    end, 150)
    return last
end
--- L'image `frames` images après le départ d'une relecture ; `values` donne ce qu'elle doit rendre d'autre.
local function replayed(beat, frames, look, rate)
    dbg.replay(beat, rate)
    T.frames(frames)
    local found = (look or dbg.image_stats)()
    dbg.replay()
    return found
end

return T.parts {
    { "Caméra", function()
        fresh()
        add("SceneObjectNode", "tete", { mesh_file = "sphere.mesh", ["position.x"] = 60 })
        add("CameraNode", "vue", { orbit_speed = 0 })
        dbg.editor_camera(false)
        local before = settled()
        add("EnvironmentNode", "autour", { floor = "Black Mirror" })
        local after = settled()
        T.check("FIX-1200 un sol n'attire pas la caméra", apart(before, after) < 2, place(before) .. " puis " .. place(after))
        add("SceneObjectNode", "voisin", { mesh_file = "sphere.mesh", ["position.x"] = -60 })
        dbg.performance_mode(false)
        dbg.select("voisin")
        after = settled()
        T.check("FIX-1201 l'objet sélectionné non plus", apart(before, after) < 2, place(before) .. " puis " .. place(after))
        dbg.select("vue")
        dbg.performance_mode(true)
        drop("voisin", "autour")

        for _, angle in ipairs({ 0, -20, 200 }) do
            dbg.set("vue", "fov", angle)
            local image = see(4)
            local lens = view().lens
            T.check("FIX-1202 un angle de vue de " .. angle .. " garde une image", lens > 0.99 and lens < 170.01 and image.mean == image.mean, lens .. " ; " .. image.mean)
        end
        dbg.set("vue", "fov", 45)

        -- Le suivi : un retard impossible, puis le même départ à chaque relecture.
        set("vue", { mode = "track", damping = -0.5 })
        T.frames(40)
        dbg.set("vue", "damping", 0)
        T.wait(5)
        local far = dbg.camera_node("vue").distance
        T.check("FIX-1203 un retard négatif ne perd pas la caméra", far == far and far < 2000, far)
        dbg.set("vue", "damping", 0.99)
        T.wait(5)
        local first = replayed(0, 3, view)
        dbg.set("vue", "damping", 0)
        dbg.set("tete", "position.x", -400)
        T.wait(5)
        dbg.set("vue", "damping", 0.99)
        dbg.set("tete", "position.x", 60)
        T.wait(2)
        local again = replayed(0, 3, view)
        T.check("FIX-1204 une relecture part de la place de l'objet, pas de celle du direct", apart(first, again) < 0.01, place(first) .. " puis " .. place(again))

        set("vue", { mode = "fly_through", fly_speed = -200 })
        T.wait(60)
        local here = view() T.wait(8)
        local there = view() T.wait(4)
        T.check("FIX-1205 un survol à l'envers ne se bloque pas au bout", apart(here, there) + apart(there, view()) > 2, place(here) .. " puis " .. place(there))

        dbg.editor_camera(true)
        T.wait(5)
        local mine = view()
        T.wait(15)
        T.check("FIX-1206 la caméra de l'éditeur rend sa vue, immobile", apart(mine, view()) < 0.01 and apart(mine, { x = 0, y = 0, z = 0 }) > 20, place(mine) .. " puis " .. place(view()))

        for _, order in ipairs({ { "une", "deux" }, { "deux", "une" } }) do
            fresh()
            dbg.editor_camera(false)
            add("CameraNode", "une", { fov = 90 })
            add("CameraNode", "deux")
            drop(order[1])
            drop(order[2])
            T.near("FIX-1207 " .. order[1] .. " puis " .. order[2] .. " retirées, l'éditeur retrouve son angle", view().lens, 45, 0.01)
        end
        dbg.editor_camera(true)
    end },

    { "Plein écran et panneau", function()
        for _, kind in ipairs({ "FullscreenOverlayNode", "BillboardLayerNode" }) do
            local what = kind == "BillboardLayerNode" and " (panneau)" or " (plein écran)"
            fresh()
            add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh" })
            add("LightNode", "lampe", { ["position.z"] = 100 })
            local scene = see(20)
            local function hidden(id) local far = gap(scene, see(5)) return T.check(id .. what, far < 0.5, far) end
            local function shown(id) local far = gap(scene, see(5)) return T.check(id .. what, far > 3, far) end
            add("TheoraClipNode", "film", { filename = "resources/video/absent.ogg" })
            add(kind, "devant")
            shown("FIX-1210 rien de relié : la matière d'office se voit")
            dbg.set("devant", "visible", 0.5)
            shown("FIX-1211 `visible` à la moitié juste montre")
            dbg.set("devant", "visible", 1)
            dbg.link("film", "material_ready", "devant", "material_source")
            hidden("FIX-1212 un film introuvable ne blanchit pas l'image")
            dbg.unlink("film", "material_ready", "devant", "material_source")
            dbg.set_param("devant", "material", "Absente")
            hidden("FIX-1213 une matière absente non plus")
            says("FIX-1214 et elle est nommée" .. what, "devant", "Absente")
            T.reopen("devant")
            see(8)
            says("FIX-1215 dans un projet rouvert aussi" .. what, "devant", "Absente")
            dbg.set_param("devant", "material", "BaseWhite")
            shown("FIX-1216 une vraie matière choisie ensuite se montre")
            no_error("FIX-1217 sans plus d'erreur" .. what, "devant")
            add("FluidNode", "encre", { stir = 1 })
            dbg.link("encre", "texture_ready", "devant", "material_source")
            shown("FIX-1218 un fluide relié se montre")
            dbg.set("encre", "enabled", 0)
            hidden("FIX-1219 éteint, il laisse voir la scène")
            drop("devant", "encre")
        end

        -- Une image tout près de la caméra ne fait pas d'ombre sur la scène.
        fresh()
        add("EnvironmentNode", "autour", { floor = "Polished Concrete", strength = 0, background = 0, floor_height = -30 })
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh", material = "Matter/White Ceramic", ["scale.x"] = 25, ["scale.y"] = 25, ["scale.z"] = 25 })
        add("LightNode", "soleil", { light_type = "directional", shadow = "false", ["direction.x"] = -0.3, ["direction.y"] = -0.3, ["direction.z"] = -1, power = 3 })
        add("FullscreenOverlayNode", "devant", { mode = "camera_locked", distance = 100, material = "Examples/Flare", alpha = 0.02 })
        local open = see(20)
        dbg.set_param("soleil", "shadow", "true")
        local shaded = see(20)
        T.near("FIX-1220 une image fixée à la caméra ne met pas la scène à l'ombre", cell(shaded, 8, 5), cell(open, 8, 5), 10)

        -- Un fondu, puis le retour : la matière reprend son mélange.
        dbg.delete("soleil")
        set("devant", { mode = "fullscreen_ortho", alpha = 0 })
        add("LightNode", "lampe", { ["position.z"] = 100, power = 2 })
        local bare = see(10)
        dbg.set("devant", "alpha", 1) local full = see(6)
        dbg.set("devant", "alpha", 0.5) local half = see(6)
        dbg.set("devant", "alpha", 1) local back = see(6)
        T.check("FIX-1221 une lueur en plein écran se voit", gap(bare, full) > 3, (gap(bare, full)))
        T.check("FIX-1222 à moitié fondue, elle n'assombrit rien", (function()
            for i = 1, #half.thumb do if half.thumb[i] < bare.thumb[i] - 3 then return false end end
            return true
        end)())
        T.check("FIX-1223 revenue, elle est comme avant le fondu", gap(full, back) < 0.3, (gap(full, back)))
    end },

    { "Panneaux", function()
        fresh()
        add("TheoraClipNode", "film", { filename = "resources/pack/video/lava.ogg" })
        add("BillboardLayerNode", "gauche", { width = 90, height = 90, ["position.x"] = -50, face_camera = "false" })
        dbg.link("film", "material_ready", "gauche", "material_source")
        T.ready(10)
        local function at4() return replayed(2, 5) end
        local alone = at4()
        T.check("FIX-1230 un film sur un panneau qui ne tourne pas", alone.mean > 2, alone.mean)
        no_error("FIX-1231 sans erreur", "gauche")
        dbg.set_param("gauche", "face_camera", "true")
        T.wait(4)
        local facing = at4()
        T.check("FIX-1232 tourné vers la caméra, il se voit toujours", facing.mean > 2 and gap(alone, facing) < 6, facing.mean .. " ; " .. (gap(alone, facing)))
        no_error("FIX-1233 sans erreur", "gauche")

        -- L'opacité d'un panneau ne touche ni le film ni son voisin.
        drop("gauche")
        add("BillboardLayerNode", "gauche", { width = 90, height = 90, ["position.x"] = -50 })
        dbg.link("film", "material_ready", "gauche", "material_source")
        T.wait(4)
        local lone = at4()
        add("BillboardLayerNode", "droite", { width = 90, height = 90, ["position.x"] = 50 })
        dbg.link("film", "material_ready", "droite", "material_source")
        T.wait(4)
        local both = at4()
        dbg.set("droite", "alpha", 0.3)
        T.wait(4)
        local faded = at4()
        T.check("FIX-1234 seul le panneau réglé s'efface", cell(lone, 5, 5) > 5 and cell(faded, 11, 5) < cell(both, 11, 5) * 0.7 and math.abs(cell(faded, 5, 5) - cell(both, 5, 5)) < 4,
            string.format("droite %.0f puis %.0f, gauche %.0f puis %.0f", cell(both, 11, 5), cell(faded, 11, 5), cell(both, 5, 5), cell(faded, 5, 5)))
        drop("droite")
        T.check("FIX-1235 et le film reste entier après lui", gap(lone, at4()) < 1, (gap(lone, at4())))
        drop("gauche", "film")

        -- Étiré, il garde sa largeur de tous les côtés ; agrandi et décalé, son bord reste à l'image.
        local nothing = see(4)
        add("BillboardLayerNode", "blanc", { width = 30, height = 30, ["scale.x"] = 3 })
        add("CameraNode", "vue", { orbit_speed = 1, orbit_height = 0 })
        dbg.editor_camera(false)
        local least, most = math.huge, 0
        dbg.replay(8)
        for _ = 1, 20 do
            T.frames(2)
            local wide = gap(nothing, dbg.image_stats())
            least, most = math.min(least, wide), math.max(most, wide)
        end
        dbg.replay()
        T.check("FIX-1236 étiré, un panneau garde sa largeur vu de tous les côtés", most > 1 and least > most * 0.85, least .. " à " .. most)
        drop("vue")
        dbg.editor_camera(true)
        set("blanc", { width = 800, ["scale.x"] = 1, ["position.x"] = 450 })
        local edge = gap(nothing, see(6))
        T.check("FIX-1237 agrandi et décalé, son bord se voit encore", edge > 1, edge)
        drop("blanc")

        -- Ce que les deux nœuds fabriquent s'en va avec eux.
        add("MultiTextureBankNode", "banque", { presets = "flare.png", slot_count = 1 })
        local known = dbg.resources().materials
        for _, kind in ipairs({ "FullscreenOverlayNode", "BillboardLayerNode" }) do
            add(kind, "emballe")
            dbg.link("banque", "slot_0", "emballe", "material_source")
            for _, name in ipairs({ "BeachStones.jpg", "flare.png", "BeachStones.jpg" }) do
                dbg.set_param("banque", "presets", name)
                T.ready(8)
                no_error("FIX-1238 une image sur " .. kind, "emballe")
            end
            drop("emballe")
        end
        T.wait(4)
        local left = {}
        for name in pairs(dbg.resources().materials) do if known[name] == nil then left[#left + 1] = name end end
        T.equal("FIX-1239 aucune matière fabriquée ne reste", table.concat(left, " | "), "")
    end },

    { "Commandes", function()
        fresh()
        add("ControlsNode", "regie", { knobs = "Energy=0.5; Speed=0.3" })
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh" })
        dbg.link("regie", "energy", "objet", "position.x")
        dbg.set("regie", "energy", 0.9)
        T.wait(3)
        dbg.set_param("regie", "knobs", "Power=0.5; Speed=0.3")
        T.wait(3)
        T.equal("FIX-1240 un bouton renommé garde le lien de l'ancien", T.link_count("regie", "energy", "objet", "position.x"), 1)
        T.reopen("regie")
        T.equal("FIX-1241 dans le projet rouvert aussi", T.link_count("regie", "energy", "objet", "position.x"), 1)
        T.near("FIX-1242 avec sa valeur", dbg.get("regie", "energy"), 0.9, 1e-4)
        dbg.set_param("regie", "knobs", "Energy=; Speed=0.5")
        T.wait(3)
        says("FIX-1243 une valeur qui n'est pas un nombre est dite", "regie", "Energy")
        dbg.set("regie", "speed", 0.8)
        T.wait(2)
        T.near("FIX-1244 et les autres boutons marchent", dbg.get("regie", "speed"), 0.8, 1e-4)
        T.reopen("faute")
        T.equal("FIX-1245 rouverte, la faute n'efface pas le nœud", dbg.node_type("regie"), "ControlsNode")
        dbg.set_param("regie", "knobs", "Écho=0.2; Àcho=0.4; Speed=0.5")
        T.wait(3)
        no_error("FIX-1246 deux noms accentués proches ne se gênent pas", "regie")
        add("ControlsNode", "autre", { knobs = "Force=0.5" })
        T.near("FIX-1247 un bouton neuf", dbg.get("autre", "force"), 0.5, 1e-4)
        dbg.set_param("autre", "knobs", "Force=0.8")
        T.wait(3)
        T.near("FIX-1248 suit son départ réécrit", dbg.get("autre", "force"), 0.8, 1e-4)
        dbg.set("autre", "force", 0.1)
        dbg.set_param("autre", "knobs", "Force=0.6")
        T.wait(3)
        T.near("FIX-1249 sauf s'il a bougé", dbg.get("autre", "force"), 0.1, 1e-4)
    end },

    { "Temps", function()
        -- Une boucle de quatre battements, tracée sur la partition : chaque tour a son premier temps.
        fresh()
        dbg.performance_mode(false)
        T.wait(4)
        dbg.set("time", "bpm", 240)
        for _, step in ipairs({ "bar", "beat" }) do
            add("BeatTriggerNode", "tic_" .. step, { subdivision = step })
            add("AccumulatorNode", "total_" .. step)
            dbg.link("time", "beat", "tic_" .. step, "beat")
            dbg.link("tic_" .. step, "trigger", "total_" .. step, "delta")
        end
        dbg.timeline_paused(true)
        T.wait(3)
        local x, y = dbg.timeline_point(0)
        local to = dbg.timeline_point(4)
        dbg.hold_shift(true)
        dbg.mouse(x, y, false) T.wait(2)
        dbg.mouse(x, y, true) T.wait(2)
        for i = 1, 6 do dbg.mouse(x + (to - x) * i / 6, y, true) T.wait(1) end
        dbg.mouse(to, y, false) T.wait(2)
        dbg.hold_shift(false)
        T.check("FIX-1260 la boucle est tracée", select(3, dbg.loop_region()) == 4, tostring(select(3, dbg.loop_region())))
        dbg.seek(1.5)
        dbg.timeline_paused(false)
        T.wait(2)
        local bars, beats, turns, last = dbg.get("total_bar", "sum"), dbg.get("total_beat", "sum"), 0, dbg.get("time", "beat")
        T.wait_until(function()
            local beat = dbg.get("time", "beat")
            if beat < last - 1 then turns = turns + 1 end
            last = beat
            return turns == 3 and beat > 0.5
        end, 900)
        T.equal("FIX-1261 trois tours, trois premiers temps", dbg.get("total_bar", "sum") - bars, 3)
        T.equal("FIX-1262 et tous les temps", dbg.get("total_beat", "sum") - beats, 2 + 4 + 4 + 1)
        dbg.timeline_paused(true)

        -- Le dessin choisi à la main reste dans une relecture, et après elle.
        fresh()
        add("GraphicNode", "affiche", { shape = "disc", size = 0.4, renew = 0 })
        for _ = 1, 2 do dbg.set("affiche", "redraw", 1) T.wait(3) dbg.set("affiche", "redraw", 0) T.wait(3) end
        local chosen = see(4)
        local taken = replayed(0, 4)
        T.check("FIX-1263 l'export garde le dessin choisi à la main", gap(chosen, taken) < 1, (gap(chosen, taken)))
        T.check("FIX-1264 et le direct le retrouve", gap(chosen, see(4)) < 0.3, (gap(chosen, see(4))))
        add("BeatTriggerNode", "tic")
        dbg.link("time", "beat", "tic", "beat")
        dbg.link("tic", "trigger", "affiche", "redraw")
        T.wait(3)
        local one = replayed(0, 80)
        T.wait(3)
        local two = replayed(0, 80)
        T.check("FIX-1265 relié à la musique, il refait la même suite", gap(one, two) < 0.3, (gap(one, two)))

        -- Un fluide agité, puis une relecture : ses sorties repartent de zéro.
        fresh()
        add("FluidNode", "encre", { jet_1 = 1, stir = 1 })
        dbg.timeline_paused(false)
        T.wait_until(function() return dbg.get("encre", "movement") > 0.1 end, 600)
        local moved = dbg.get("encre", "movement")
        local start = replayed(0, 1, function() return { dbg.get("encre", "movement"), dbg.get("encre", "ink") } end)
        T.check("FIX-1266 un export part d'une feuille au repos", moved > 0.1 and start[1] < 0.02 and start[2] < 0.02, moved .. " puis " .. start[1] .. ", " .. start[2])
    end },

    { "Particules", function()
        -- Un ruban qui suit des grains : deux relectures, les mêmes images dès la première.
        fresh()
        add("GpuParticleNode", "poussiere", { count = 4000, birth_size = 60, life = 0, speed = 0, flow = 40, hold = 0, opacity = 0 })
        add("RibbonNode", "ruban", { count = 8, width = 6, length = 2 })
        dbg.link("poussiere", "entity", "ruban", "follow")
        dbg.timeline_paused(false)
        T.wait(30)
        local function start()
            local images = {}
            dbg.replay(0)
            for i = 1, 6 do T.frames(1) images[i] = dbg.image_stats() end
            dbg.replay()
            return images
        end
        local one = start()
        dbg.timeline_paused(false)
        T.wait(40)
        local two, worst = start(), 0
        for i = 1, 6 do worst = math.max(worst, (gap(one[i], two[i]))) end
        T.check("FIX-1270 un ruban sur des grains part pareil à chaque export", worst < 0.05, worst)
        T.check("FIX-1271 et il se voit", one[6].mean > 0.5, one[6].mean)

        -- Le souffle : la même poussée quelle que soit la cadence.
        fresh()
        add("GpuParticleNode", "poussiere", { count = 6000, birth_size = 10, life = 0, speed = 0, flow = 0, blow_force = 60, drag = 0 })
        local function spread(rate)
            dbg.set("poussiere", "blow", 0)
            dbg.replay(0, rate)
            T.frames(rate // 5)
            local steps = rate // 10
            for i = 1, steps do dbg.set("poussiere", "blow", i / steps) T.frames(1) end
            T.frames(rate // 2)
            local image, near, sum = dbg.image_stats(), 0, 0
            dbg.replay()
            for row = 1, 9 do for column = 1, 16 do
                local v = cell(image, column, row)
                sum, near = sum + v, near + v * math.sqrt((column - 8.5) ^ 2 + (row - 5) ^ 2)
            end end
            return sum > 0 and near / sum or -1
        end
        local slow, fast = spread(30), spread(60)
        T.check("FIX-1272 le souffle écarte autant à 30 et à 60 images par seconde", slow > 0.5 and math.abs(slow - fast) < 0.12 * slow, slow .. " puis " .. fast)

        -- Le courant : une vitesse changée d'un rien, loin dans le morceau, ne détourne pas les grains.
        fresh()
        add("GpuParticleNode", "poussiere", { count = 100, birth_size = 40, life = 0, speed = 0, flow = 100, flow_size = 60, flow_speed = 1, hold = 0, grain = 4 })
        local function carried(speed, frames)
            dbg.set("poussiere", "flow_speed", 1)
            T.wait(2)
            dbg.replay(1000)
            T.frames(5)
            if speed then dbg.set("poussiere", "flow_speed", speed) end
            T.frames(frames)
            local image = dbg.image_stats()
            dbg.replay()
            return image
        end
        local early, held, nudged = carried(nil, 1), carried(nil, 25), carried(1.0137, 25)
        T.check("FIX-1273 le courant porte les grains", gap(early, held) > 1, (gap(early, held)))
        T.check("FIX-1274 et sa vitesse change sans les détourner", gap(held, nudged) * 4 < gap(early, held), (gap(held, nudged)) .. " / " .. (gap(early, held)))
    end },

    { "Caméra en direct", function()
        local C = dbg.camera
        fresh()
        C.pretend(true)
        C.person()
        add("LiveCameraNode", "camera")
        T.wait_until(function() return C.state().listed end, 300)
        C.answer(true)
        local function showing() local node = C.node("camera") return node and node.showing end
        T.check("FIX-1280 la caméra d'essai est là", T.wait_until(function() return showing() == "camera" end, 600), showing())
        local function grid() return dbg.texture_cells(dbg.get_param("camera", "texture_out"), 16, 9) end
        local function far(a, b) local sum = 0 for i = 1, #a do sum = sum + math.abs(a[i] - b[i]) end return sum / #a end
        T.wait(20)
        --- Une image arrêtée, quelqu'un qui bouge ensuite, un export.
        local function part()
            C.person(0.3, 0.5, 1)
            T.wait(30)
            dbg.set("camera", "freeze", 1)
            T.wait(4)
            C.person(0.7, 0.5, 1)
            local still, film = grid(), replayed(0, 12, grid)
            T.wait_until(function() return showing() == "camera" end, 600)
            T.wait(10)
            local back = grid()
            dbg.set("camera", "freeze", 0)
            T.wait(17)
            return film, still, back
        end
        local one, still, back = part()
        local two = part()
        T.check("FIX-1281 image arrêtée : deux exports, la même image", far(one, two) < 0.002, far(one, two))
        T.check("FIX-1282 et le direct retrouve la sienne", far(still, back) < 0.002, far(still, back))
        C.answer(false)
        fresh()
        C.pretend { count = 0 }
        add("LiveCameraNode", "camera", { film = "resources/video/absent.ogg" })
        T.check("FIX-1283 un film introuvable est dit", T.wait_until(function() return (dbg.node_error("camera") or "") ~= "" end, 200))
        dbg.set_param("camera", "film", "")
        T.ready(10)
        no_error("FIX-1284 retiré, plus d'erreur", "camera")
        dbg.new()
        T.wait(4)
        C.pretend(false)
    end },

    { "Sorties", function()
        fresh()
        for _, kind in ipairs({ "BlendNode", "WarpNode" }) do
            local id = dbg.output_add(640, 480)
            T.wait(4)
            dbg.output_blend(id, 0.1, 0, 0, 0, 1)
            dbg.output_warp(id, 0.05, 0, 1, 0, 0, 1, 1, 1)
            T.wait(3)
            local port, by_hand = kind == "BlendNode" and "left" or "tl_x", dbg.output_state(id)
            add(kind, "conduit", { output_id = id, [port] = 0.3 })
            local driven = dbg.output_state(id)
            T.check("FIX-1290 " .. kind .. " conduit la sortie", driven ~= by_hand, driven)
            T.reopen("sortie")
            T.wait(4)
            T.equal("FIX-1291 " .. kind .. " la conduit encore dans le projet rouvert", dbg.output_state(id), driven)
            dbg.set("conduit", "enabled", 0)
            T.wait(4)
            T.equal("FIX-1292 " .. kind .. " éteint, le réglage à la main revient", dbg.output_state(id), by_hand)
            dbg.set("conduit", "enabled", 1)
            T.wait(4)
            add(kind, "second", { output_id = id, [port] = 0.45 })
            drop("conduit")
            T.check("FIX-1293 " .. kind .. " : le second garde la main", dbg.output_state(id) ~= by_hand)
            drop("second")
            T.equal("FIX-1294 " .. kind .. " : les deux partis, le réglage à la main revient", dbg.output_state(id), by_hand)
            dbg.output_remove(id)
            T.wait(4)
        end
    end },

    { "Décor et lampes", function()
        -- L'environnement éteint rend tout ce qu'il avait pris.
        fresh()
        add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh", material = "Matter/White Ceramic" })
        add("LightNode", "lampe", { ["position.z"] = 100, power = 0.2 })
        local before = see(20)
        add("EnvironmentNode", "autour", { ambient = "1,0.2,0.2", rotation = 90 })
        T.check("FIX-1300 l'environnement change l'image", gap(before, see(20)) > 1)
        dbg.set("autour", "enabled", 0)
        local off = gap(before, see(20))
        T.check("FIX-1301 éteint, il la rend", off < 0.3, off)

        -- Un sol livré par un plugin, qui s'en va.
        fresh()
        local id, dir = "essais.sol", T.tmp("plugin_sol")
        if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
        local function install()
            T.make_folder(dir)
            for name, text in pairs({
                ["manifest.json"] = bbfx.json.encode({ id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
                    description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = {} }),
                ["init.lua"] = "return {}",
                ["essai.material"] = [[
material "Matter/Essai Sol" { technique { pass {
    vertex_program_ref BBFx/MatterVertex { }
    fragment_program_ref BBFx/MatterFragment { param_named roughness float 0.3 }
} } }
material "Matter/Essai Rate" { technique { pass { } } }
]],
            }) do
                local file = assert(io.open(dir .. "/" .. name, "wb"))
                file:write(text)
                file:close()
            end
            local result = bbfx.plugin.install(dir)
            T.remove_folder(dir)
            if result.ok then bbfx.plugin.enable(id) end
            T.wait(6)
            return result.ok, result.error
        end
        T.check("FIX-1302 le plugin s'installe", install())
        add("EnvironmentNode", "autour", { floor = "Essai Sol" })
        T.wait(6)
        no_error("FIX-1303 son sol se pose", "autour")
        bbfx.plugin.uninstall(id)
        T.wait(10)
        says("FIX-1304 le plugin parti, le Studio tourne et nomme la matière", "autour", "Essai Sol")
        install()
        no_error("FIX-1305 revenu, plus d'erreur", "autour")
        dbg.set_param("autour", "floor", "Essai Rate")
        T.wait(4)
        says("FIX-1306 une matière sans son programme est dite aussi", "autour", "Essai Rate")
        dbg.set_param("autour", "floor", "none")
        T.wait(4)
        no_error("FIX-1307 et l'erreur s'en va avec elle", "autour")
        bbfx.plugin.uninstall(id)
        T.wait(4)

        -- Une rampe d'une seule lampe a la première couleur.
        fresh()
        add("EnvironmentNode", "autour", { floor = "Polished Concrete", strength = 0, background = 0, floor_height = -30 })
        add("LightRigNode", "rampe", { count = 1, gradient = 1, color = "1,0,0", second = "0,0,1", power = 8 })
        local image, red, blue = see(20), 0, 0
        for row = 1, 9 do for column = 1, 16 do red, blue = red + cell(image, column, row, 1), blue + cell(image, column, row, 3) end end
        T.check("FIX-1310 une rampe d'une lampe a sa première couleur", red > 20 and red > blue * 3, red .. " rouge, " .. blue .. " bleu")

        -- Une puissance négative n'éclaire pas, et n'assombrit pas. Rendu classique.
        fresh(true)
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh" })
        add("LightNode", "lampe", { ["position.z"] = 100 })
        add("LightNode", "seconde", { ["position.z"] = 100, ["position.x"] = 40, power = -3 })
        local dark = see(8)
        dbg.set("seconde", "enabled", 0)
        T.check("FIX-1311 une puissance négative ne retire pas de lumière", gap(dark, see(8)) < 0.3, (gap(dark, see(4))))

        -- Une brume au sol de hauteur nulle.
        fresh()
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh" })
        add("LightNode", "lampe", { ["position.z"] = 100 })
        add("FogNode", "brume", { density = 0.01, ground = 1, ground_height = 0.5 })
        local low = see(10)
        dbg.set("brume", "ground_height", 0)
        local none = see(10)
        T.check("FIX-1312 une brume au sol de hauteur nulle garde l'image", none.mean > 1 and gap(low, none) < 2, none.mean .. " ; " .. (gap(low, none)))
    end },

    { "Valeurs et erreurs", function()
        fresh()
        add("MapperNode", "table", { clamp = "false" })
        for _, curve in ipairs({ "linear", "smooth", "exponential", "logarithmic" }) do
            dbg.set_param("table", "curve", curve)
            local last, wrong = -math.huge, nil
            for i = -10, 20 do
                dbg.set("table", "in", i / 10)
                T.frames(2)
                local out = dbg.get("table", "out")
                if not (out > last) then wrong = wrong or (i / 10 .. " donne " .. out .. " après " .. last) end
                last = out
            end
            T.check("FIX-1320 sans limite, la courbe « " .. curve .. " » monte toujours", not wrong, wrong)
        end
        add("FluidNode", "encre", { words = "MOVE", font = "absente.ttf" })
        T.ready(20)
        T.check("FIX-1321 une police introuvable est dite", (dbg.node_error("encre") or "") ~= "")
        dbg.set_param("encre", "words", "")
        T.wait(4)
        no_error("FIX-1322 plus de texte, plus d'erreur", "encre")
        dbg.set_param("encre", "words", "MOVE")
        dbg.set_param("encre", "font", "Anton-Regular.ttf")
        T.ready(20)
        no_error("FIX-1323 la police remise, plus d'erreur", "encre")
    end },

    -- Un fader ou une piste neuve prend cette plage : de 0 à 1, une place ou un angle ne bougerait pas à l'œil.
    { "Plages d'une place et d'un angle", function()
        add("LightPatternNode", "motif") add("ShotNode", "plan") add("SwarmNode", "essaim") add("LightNode", "lampe") add("TextureFeedbackNode", "retour")
        T.ready(10)
        for i, one in ipairs { { "motif", "center.x", 100 }, { "plan", "look.y", 100 }, { "essaim", "copy_turn.x", 360 }, { "lampe", "direction.y", 1 }, { "retour", "displacement.x", 0.1 } } do
            local low, high = dbg.input_range(one[1], one[2])
            T.check("FIX-441" .. i .. " " .. one[2] .. " va dans les deux sens", math.abs(low + one[3]) < 1e-4 and math.abs(high - one[3]) < 1e-4, low .. " à " .. high)
        end
    end },
}
