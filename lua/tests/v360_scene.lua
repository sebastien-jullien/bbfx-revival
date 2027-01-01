-- v360_scene.lua — des scènes qui s'enchaînent (OBJ-360-130 à 134).

local T = require "tests.harness"

local KINDS = { "cut", "crossfade", "fade_black", "flash", "wipe", "zoom", "glitch", "mask" }

local function start()
    dbg.new()
    T.wait(4)
    dbg.tempo(120)
    dbg.timeline_paused(true)
end

--- Une scène : un mur de couleur.
local function wall(name, r, g, b)
    dbg.create("GpuParticleNode", "fond_" .. name)
    dbg.create("SceneObjectNode", "objet_" .. name)
    dbg.create("LightNode", "lampe_" .. name)
    T.wait(4)
    dbg.set("lampe_" .. name, "position.z", 200)
    dbg.set("lampe_" .. name, "diffuse.r", r)
    dbg.set("lampe_" .. name, "diffuse.g", g)
    dbg.set("lampe_" .. name, "diffuse.b", b)
    dbg.set("lampe_" .. name, "power", 6)
    for _, axis in ipairs({ "x", "y", "z" }) do dbg.set("objet_" .. name, "scale." .. axis, axis == "z" and 1 or 200) end
    dbg.set_param("objet_" .. name, "mesh_file", "cube_1m.mesh")
    dbg.set_param("fond_" .. name, "count", "1000")
    dbg.scene_make(name, { "objet_" .. name, "lampe_" .. name, "fond_" .. name })
    T.wait(6)
end

--- Quatre scènes de couleurs différentes, de Scene1 à Scene4.
local function four()
    start()
    for i, c in ipairs({ { 1, 0.1, 0.1 }, { 0.1, 1, 0.1 }, { 0.1, 0.1, 1 }, { 1, 1, 0.1 } }) do wall("Scene" .. i, table.unpack(c)) end
end

local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

return T.parts({
    { "Créer et garder", function()
        start()
        wall("Rouge", 1, 0.05, 0.05)
        wall("Bleu", 0.05, 0.1, 1)
        local list = dbg.scene_list()
        T.check("SCN-001 une sélection devient une scène", list.Rouge and #list.Rouge.nodes == 3)
        local empty = dbg.image_stats()
        dbg.scene_show("Rouge")
        T.wait(8)
        local red = dbg.image_stats()
        dbg.scene_show("Bleu")
        T.wait(8)
        local blue = dbg.image_stats()
        T.check("SCN-002 chacune a son image", gap(empty, red) > 5 and gap(red, blue) > 10, gap(red, blue))
        T.check("SCN-003 celle qui n'est pas à l'image dort", not dbg.scene_list().Rouge.awake and dbg.scene_list().Bleu.awake)
        local path = T.tmp("rouge.bbfx-scene")
        T.check("SCN-004 enregistrer la scène", dbg.scene_save("Rouge", path))
        dbg.new()
        T.wait(4)
        dbg.scene_add(path)
        T.wait(12)
        list = dbg.scene_list()
        T.check("SCN-005 la reprendre dans un autre projet", list.Rouge and #list.Rouge.nodes == 3)
        T.check("SCN-006 avec la même image", gap(red, dbg.image_stats()) < 2, gap(red, dbg.image_stats()))
        os.remove(path)
    end },

    { "Particules endormies", function()
        start()
        wall("Rouge", 1, 0.05, 0.05)
        dbg.create("ParticleNode", "flocons")
        T.wait(4)
        dbg.scene_make("Neige", { "flocons" })
        T.wait(4)
        dbg.scene_show("Neige")
        T.wait(20)
        dbg.scene_show("Rouge")
        T.wait(4)
        local before = dbg.scene_list().Neige
        T.wait(60)
        local after = dbg.scene_list().Neige
        T.check("SCN-021 les particules d'une scène qui dort ne bougent plus", not after.awake and before.particles > 0 and after.particles == before.particles, before.particles .. " puis " .. after.particles)
        dbg.scene_show("Neige")
        T.wait(60)
        T.check("SCN-022 et reprennent avec elle", dbg.scene_list().Neige.particles > before.particles, dbg.scene_list().Neige.particles)
    end },

    { "Transitions", function()
        start()
        wall("Rouge", 1, 0.05, 0.05)
        wall("Bleu", 0.05, 0.1, 1)
        for _, kind in ipairs(KINDS) do
            bbfx.score.write({ { name = "Un", bars = 2, scene = "Rouge" }, { name = "Deux", bars = 4, scene = "Bleu", transition = kind, beats = kind == "cut" and 0 or 4 } })
            T.wait(2)
            dbg.timeline_paused(true)
            dbg.seek(4)
            T.wait(6)
            local before = dbg.image_stats()
            dbg.seek(10)                -- à mi-parcours, exactement
            T.wait(4)
            local middle, mix = dbg.image_stats(), dbg.scene_mix()
            if os.getenv("BBFX_SHOTS") then dbg.screenshot(os.getenv("BBFX_SHOTS") .. "/passage_" .. kind .. ".png") T.wait(3) end
            dbg.seek(16)
            T.wait(6)
            local after = dbg.image_stats()
            if kind == "cut" then
                T.check("SCN-010 cut : la coupe est nette", gap(middle, after) < 2 and gap(before, middle) > 10, gap(middle, after))
            else
                T.near("SCN-011 " .. kind .. " : à mi-parcours", mix.part, 0.5, 0.02)
                T.check("SCN-012 " .. kind .. " : ni l'une ni l'autre", gap(before, middle) > 1.5 and gap(middle, after) > 1.5, string.format("%.1f et %.1f", gap(before, middle), gap(middle, after)))
            end
            T.check("SCN-013 " .. kind .. " arrive à la deuxième", dbg.scene_mix().part == 1 and gap(before, after) > 10)
        end
    end },

    { "Dormir ne coûte rien", timed = true, function()
        start()
        for i = 1, 10 do wall("Scene" .. i, i / 10, 0.3, 1 - i / 10) end
        dbg.timeline_paused(false)
        local function cost()
            T.wait(60)
            dbg.perf_clear()
            T.wait(240)
            local r = dbg.perf_report()
            return r.cpu.median, r.gpu.median
        end
        dbg.performance_mode(true)              -- sans l'éditeur, qui dessine les nœuds de toutes les scènes
        dbg.scene_show("Scene1")
        local cpu, gpu = cost()
        dbg.clear()
        T.wait(6)
        wall("Seule", 0.1, 0.3, 0.9)
        dbg.scene_show("Seule")
        local cpu1, gpu1 = cost()
        T.timed("SCN-020 dix scènes coûtent comme une seule", math.abs(cpu - cpu1) < 0.5 * T.unhurried and math.abs(gpu - gpu1) < 0.5,
            string.format("calcul %.2f contre %.2f ms, carte %.2f contre %.2f ms", cpu, cpu1, gpu, gpu1))
    end },

    { "Vingt changements", timed = true, function()
        four()
        T.wait(120)
        dbg.timeline_paused(false)
        dbg.performance_mode(true)
        T.wait(60)
        -- Un à-coup du changement lui-même revient à chaque série ; un autre programme du PC, non.
        local worst, over
        for _ = 1, 5 do
            worst, over = 0, 0
            for i = 1, 20 do
                local last = dbg.steady()
                dbg.scene_show("Scene" .. (i % 4 + 1))
                for _ = 1, 20 do
                    T.wait(1)
                    local now = dbg.steady()
                    worst = math.max(worst, now - last)
                    if now - last > 0.025 then over = over + 1 end
                    last = now
                end
            end
            if over == 0 then break end
        end
        T.timed("SCN-030 aucune image au-delà de 25 ms", over == 0, over .. " images, pire " .. string.format("%.1f ms", worst * 1000))
    end },

    { "Lancer au temps", function()
        four()
        T.wait(120)
        dbg.performance_mode(true)
        dbg.timeline_paused(false)
        dbg.tempo(120)
        local function lands(id, slot, action, grid)
            dbg.scene_grid(grid)
            dbg.trigger_set_action(0, slot, action)
            T.wait_until(function() local b = dbg.show_state().beat % 4 return b > 1.2 and b < 1.5 end, 300)
            dbg.trigger_fire(0, slot)
            local wanted, at = action:match("^scene:(.+)"), nil
            local before = dbg.show_state().beat
            local last = before + grid + 2              -- en temps musical : une image dure plus ou moins selon le PC
            while before < last do
                local s = dbg.show_state()
                if s.scene == wanted then at = s.beat break end
                before = s.beat
                T.wait(1)
            end
            -- L'image où la scène arrive contient le début du temps voulu.
            local late = at and at % grid or 99
            T.check(id, late <= (at or 0) - before + 0.02, "arrivée " .. tostring(at) .. ", image d'avant " .. before)
        end
        dbg.scene_show("Scene1", 0)
        T.wait(10)
        lands("SCN-040 un pad attend la mesure", 0, "scene:Scene2", 4)
        lands("SCN-041 ou le temps", 1, "scene:Scene3", 1)
        dbg.scene_grid(4)
        dbg.performance_mode(false)
        dbg.new()
        T.wait(4)
    end },

    { "Caméra rendue à l'éditeur", function()
        local function far() local v = dbg.view_now() return math.sqrt(v.x * v.x + v.y * v.y + v.z * v.z) end
        -- Les scènes d'un show naissent avec leurs plans, avant que l'éditeur n'y ait posé sa caméra.
        dbg.show_open("ignition", false)
        T.wait_until(function() return #T.nodes() > 10 and dbg.music_info().ready end, 3000)
        T.ready(10)
        for _, bar in ipairs { 0, 16, 48 } do
            dbg.free_camera(false)
            dbg.seek(bar * 4)
            T.ready(10)
            local shot = dbg.view_now()
            dbg.press("Home")
            T.wait(4)
            local mine = dbg.view_now()
            T.check("SCN-050 mesure " .. bar .. " : la vue se reprend pendant un show", mine.free and far() > 20 and math.abs(mine.lens - 45) < 0.01,
                string.format("%.1f %.1f %.1f, plan %s", mine.x, mine.y, mine.z, shot.shot))
            dbg.free_camera(false)
            T.wait(4)
            T.check("SCN-051 mesure " .. bar .. " : et le show la reprend", not dbg.view_now().free and math.abs(dbg.view_now().lens - shot.lens) < 5)
        end

        -- Deux nœuds caméra : chacun peut partir, dans n'importe quel ordre.
        for _, order in ipairs { { "une", "deux" }, { "deux", "une" } } do
            dbg.new()
            T.wait(4)
            dbg.editor_camera(false)
            dbg.create("CameraNode", "une")
            T.wait(4)
            dbg.create("CameraNode", "deux")
            T.wait(4)
            for _, name in ipairs(order) do
                dbg.delete(name)
                T.wait(4)
            end
            T.check("SCN-052 " .. order[1] .. " puis " .. order[2] .. " : la caméra revient à l'éditeur", far() > 20, far())
        end

        -- Un plan qui a pris la caméra à un nœud caméra, supprimé entre-temps.
        dbg.create("CameraNode", "une")
        T.wait(4)
        dbg.create("ShotNode", "plan")
        T.wait(4)
        dbg.shot_play("plan")
        T.wait(4)
        dbg.delete("une")
        T.wait(4)
        dbg.free_camera(true)
        T.wait(4)
        T.check("SCN-053 un plan rend la caméra même si le nœud qui la tenait n'est plus là", far() > 20, far())
        dbg.editor_camera(true)
        dbg.new()
        T.wait(4)
    end },
})
