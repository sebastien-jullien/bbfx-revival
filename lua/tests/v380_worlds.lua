-- v380_worlds.lua — les mondes sans fin : six décors, passage libre, mélange, réglages, coût (OBJ-380-411 à 415).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.
-- BBFX_LONG : parcourt dix minutes à l'allure d'office au lieu de la même distance à grande vitesse.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")
local WORLDS = { "arches", "stairs", "canyon", "caves", "towers", "dunes" }

local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/monde_" .. name:gsub("[ /:,']", "_") .. ".png")
        T.wait(3)
    end
end
local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(2)
end
local function clean(id)
    local why = dbg.node_error("world")
    return T.check(id .. " sans erreur", not why or why == "", why)
end
--- Un monde à l'arrêt, vu du milieu de son passage.
local function stage(values, hdr)
    dbg.replay()
    dbg.new()
    T.wait(8)
    dbg.hdr(hdr ~= false)
    dbg.performance_mode(true)
    dbg.tempo(120)
    add("WorldNode", "world", { speed = 0, sound = 0, ["position.z"] = 200 })
    set("world", values)
    add("ShotNode", "view", { kind = "fixed", ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = 200, ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0, lens = 70, wobble = 0 })
    dbg.free_camera(false)
    dbg.shot_play("view")
    T.ready(60)
    T.wait(6)
end
local function see(wait)
    T.wait(wait or 6)
    return dbg.image_stats()
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
--- Part des cases de l'image réduite où une couleur l'emporte nettement.
local function part_of(stats, wins)
    local n = 0
    for i = 1, #stats.thumb, 3 do if wins(stats.thumb[i], stats.thumb[i + 1], stats.thumb[i + 2]) then n = n + 1 end end
    return n / (#stats.thumb / 3)
end

local parts = {
    { "Planche", function()
        local seen = {}
        for _, name in ipairs(WORLDS) do
            stage({ world = name, speed = 0.5 })
            dbg.replay(33)
            T.frames(8)
            local now = dbg.image_stats()
            keep(name)
            T.check("WLD-001 " .. name .. " se dessine", now.mean > 15 and now.colors > 25, string.format("clarté %.0f, %d couleurs", now.mean, now.colors))
            T.check("WLD-002 " .. name .. " : la paroi est loin devant", dbg.get("world", "depth_ahead") > 200, dbg.get("world", "depth_ahead"))
            for other, before in pairs(seen) do
                if gap(now, before) < 12 then T.check("WLD-003 " .. name .. " ne ressemble pas à " .. other, false, gap(now, before)) end
            end
            seen[name] = now
            clean("WLD-004 " .. name)
        end
        T.check("WLD-003 six décors bien différents", true)
        -- Le même décor deux fois de suite, au même battement : la même image.
        dbg.replay(33) T.frames(8)
        T.check("WLD-005 au même battement, la même image", gap(dbg.image_stats(), seen.dunes) < 0.5, gap(dbg.image_stats(), seen.dunes))
        dbg.replay()
        -- Le rendu classique montre le même décor.
        for _, name in ipairs(WORLDS) do
            stage({ world = name }, false)
            local now = see()
            keep(name .. " classique")
            T.check("WLD-006 " .. name .. " en rendu classique", now.mean > 10 and now.colors > 15, string.format("clarté %.0f, %d couleurs", now.mean, now.colors))
        end
    end },

    { "Réglages", function()
        for _, name in ipairs(WORLDS) do
            stage({ world = name, bend = 0.4 })
            local before = see(10)
            for _, one in ipairs {
                { "form", 1, 2 }, { "detail", 0, name == "arches" and 0.15 or 0.6 }, { "seed", 7, name == "arches" and 1 or 2 }, { "bend", 1, 1 }, { "sight", 4, 0.3 },
                { "mix", 0, 0.8 }, { "shine", 6, name == "caves" and 1 or 0.5 }, { "second.r", 1, 0.8 }, { "color.b", 0.1, 2 },
            } do
                local key, value, least = one[1], one[2], one[3]
                local kept = key == "seed" and 1 or dbg.get("world", key)
                set("world", { [key] = value })
                local now = see(8)
                T.check("WLD-020 " .. name .. " : " .. key .. " change l'image", gap(now, before) > least, gap(now, before))
                set("world", { [key] = kept })
            end
            T.check("WLD-021 " .. name .. " revient comme avant", gap(see(8), before) < 0.6, gap(see(1), before))
            -- L'œil est au départ du trajet : un décor plus petit s'y voit pareil, ses parois sont plus proches.
            local far = dbg.get("world", "depth_ahead")
            set("world", { size = 60 })
            T.wait(8)
            T.near("WLD-022 " .. name .. " : taille 60, tout est à 60 pour cent de la distance", dbg.get("world", "depth_ahead") / far, 0.6, 0.03)
            set("world", { size = 100 })
        end
        -- L'image reliée couvre les parois ; elle brille quand on le demande.
        stage { world = "stairs" }
        local bare = see()
        add("TheoraClipNode", "film", { filename = "resources/pack/video/stripes.ogg" })
        dbg.link("film", "playing", "world", "material_source")
        T.ready(120)
        local dressed = see(20)
        keep("film sur les parois")
        T.check("WLD-030 un film couvre les parois", gap(dressed, bare) > 4, gap(dressed, bare))
        set("world", { screen = 3 })
        local lit = see(8)
        keep("film qui brille")
        T.check("WLD-031 il brille comme un écran", lit.mean > dressed.mean + 5, lit.mean .. " au lieu de " .. dressed.mean)
        set("world", { screen = 0 })
        dbg.unlink("film", "playing", "world", "material_source")
        set("world", { material = "Matter/Gold" })
        T.ready(120)
        local gold = see(20)
        keep("matière or")
        T.check("WLD-032 une matière physique", gap(gold, bare) > 3 and gap(gold, dressed) > 3, gap(gold, bare))
        clean("WLD-033")
    end },

    { "Musique", function()
        for _, name in ipairs(WORLDS) do
            stage { world = name }
            dbg.music_load("resources/pack/music/ignition.ogg")
            T.wait(2) dbg.music_wait()
            local function swing(values)
                set("world", { sound = 0, hits = 0, runs = 0 })
                set("world", values)
                dbg.replay(96)
                T.frames(4)
                local before, most = dbg.image_stats(), 0
                for _ = 1, 40 do
                    T.frames(3)
                    local now = dbg.image_stats()
                    most = math.max(most, gap(now, before))
                    before = now
                end
                return most
            end
            local still = swing {}
            for _, one in ipairs { { "sound", 1.5 }, { "hits", 1 }, { "runs", 6 } } do
                local moved = swing { [one[1]] = one[2] }
                T.check("WLD-040 " .. name .. " : " .. one[1] .. " suit la musique", moved > still + 0.25, moved .. " au lieu de " .. still)
            end
            dbg.replay()
            clean("WLD-041 " .. name)
        end
    end },

    { "Mélange", function()
        -- Une boule rouge, seule lumière franche du décor : devant une colonne, puis derrière.
        stage { world = "arches", bend = 0, color = "0.2,0.2,0.2", second = "0.2,0.2,0.2", shine = 0 }
        set("world", { ["color.r"] = 0.2, ["color.g"] = 0.2, ["color.b"] = 0.2, ["second.r"] = 0.2, ["second.g"] = 0.2, ["second.b"] = 0.2 })
        add("SceneObjectNode", "ball", { mesh_file = "geosphere4500.mesh" })
        add("MaterialNode", "paint", { material = "Matter/Glossy Red" })
        dbg.link("ball", "entity", "paint", "entity")
        set("ball", { ["scale.x"] = 0.09, ["scale.y"] = 0.09, ["scale.z"] = 0.09 })
        local function red()
            local s, sum = see(6), 0
            for i = 1, #s.thumb, 3 do sum = sum + math.max(s.thumb[i] - 1.3 * s.thumb[i + 1] - 1, 0) end
            return sum
        end
        local most, least, where = 0, 1e9, ""
        for x = 0, -160, -4 do
            dbg.set("ball", "position.x", x) dbg.set("ball", "position.z", 0)
            local seen = red()
            if seen > most then most = seen end
            if seen < least then least, where = seen, x end
        end
        keep("boule")
        T.check("WLD-050 un objet se voit dans le décor", most > 10, most)
        T.check("WLD-051 il passe derrière une colonne", least < most * 0.1, least .. " à " .. where .. ", " .. most .. " à découvert")
        dbg.set("ball", "position.x", 0) dbg.set("ball", "position.z", 100)
        T.check("WLD-052 au milieu du passage, rien ne le cache", red() > 10, red())
        dbg.delete("paint") dbg.delete("ball") T.wait(6)

        local dark = see()
        add("LightNode", "lamp", { light_type = "point", ["position.x"] = 0, ["position.y"] = 20, ["position.z"] = 60, ["diffuse.r"] = 0.1, ["diffuse.g"] = 1, ["diffuse.b"] = 0.2, power = 8 })
        local lit = see(10)
        keep("lampe verte")
        local more = 0
        for i = 1, 16 * 3 * 3, 3 do more = math.max(more, lit.thumb[i + 1] - dark.thumb[i + 1]) end
        T.check("WLD-053 une lampe éclaire la voûte", more > 25, more)

        add("GpuParticleNode", "dust", { count = "4000", birth = "box", birth_size = 260, life = 0, speed = 0, grain = 1.2, glow = 3 })
        local grains = see(40)
        keep("particules")
        T.check("WLD-054 des particules y flottent", gap(grains, lit) > 0.4, gap(grains, lit))
        clean("WLD-055")

        for _, hdr in ipairs { true, false } do
            local kind = hdr and "nouveau rendu" or "rendu classique"
            stage({ world = "arches" }, hdr)
            local clear = see()
            add("FogNode", "mist", { fog_type = "exp", density = 0.006, ["color.r"] = 1, ["color.g"] = 0, ["color.b"] = 1, enabled = 1 })
            local misty = see(10)
            keep("brume " .. kind)
            -- Au loin, au milieu de l'image, la brume l'emporte ; au premier plan, en bas, elle se voit à peine.
            local function pink(s, row, column) local at = (row * 16 + column) * 3 return s.thumb[at + 1] + s.thumb[at + 3] - 2 * s.thumb[at + 2] end
            local far, near = pink(misty, 4, 8) - pink(clear, 4, 8), pink(misty, 8, 8) - pink(clear, 8, 8)
            T.check("WLD-056 la brume voile le fond, " .. kind, far > 60 and far > 1.5 * near, far .. " au fond, " .. near .. " devant")
        end
        clean("WLD-057")
    end },

    { "Vue", function()
        -- La vue coupée en deux, une zone plus petite ou une résolution baissée : le décor reste entier.
        stage { world = "stairs" }
        local whole = see()
        dbg.setting("adaptiveScale", 1)
        dbg.set("world", "quality", 1)
        T.wait(30)
        T.check("WLD-060 avec la résolution adaptative, le même décor", gap(see(), whole) < 3, gap(see(1), whole))
        dbg.setting("adaptiveScale", 0)
        dbg.set("world", "quality", 0.1)
        local quick = see(10)
        keep("qualité basse")
        T.check("WLD-061 qualité au plus bas : le décor reste reconnaissable", gap(quick, whole) < 12, gap(quick, whole))
        dbg.set("world", "enabled", 0)
        T.check("WLD-062 éteint, il disparaît", see().mean < whole.mean * 0.5, see(1).mean)
        dbg.set("world", "enabled", 1)
        dbg.set("world", "quality", 0.6)
        T.check("WLD-063 rallumé, il revient", gap(see(10), whole) < 1, gap(see(1), whole))
        clean("WLD-064")
    end },
    { "Coût", timed = true, function()
        for _, name in ipairs(WORLDS) do
            stage({ world = name, speed = 0.5, sound = 0.5 })
            dbg.timeline_paused(false)
            local function card()
                T.wait(40)
                dbg.perf_clear()
                T.wait(150)
                local r = dbg.perf_report()
                return r.gpu.median, r.cpu.median
            end
            local with, calc = card()
            dbg.set("world", "enabled", 0)
            local without, idle = card()
            local wide, high = dbg.render_size()
            T.timed("WLD-070 " .. name .. " coûte 8 ms au plus à la carte", with - without <= 8.0, string.format("%.2f ms, calcul %.2f ms, image de %d x %d", with - without, calc - idle, wide, high))
            dbg.timeline_paused(true)
        end
    end },
}
-- Dix minutes d'office font 600 cellules, parcourues avec la forme au plus fort ; un quart avec celle d'office. Huit relevés par cellule.
for _, name in ipairs(WORLDS) do
    table.insert(parts, { "Passage " .. name, function()
        local long = os.getenv("BBFX_LONG") ~= nil
        dbg.setting("viewportScale", tonumber(os.getenv("BBFX_SCALE")) or 0.25)         -- on lit la place libre, calculée à part : l'image n'y compte pas
        for _, form in ipairs(long and { 0.3 } or { 0.3, 1 }) do
            stage { world = name, speed = long and 0.5 or 4, form = form, detail = 1, bend = 1, sound = 1, hits = 1, bend_length = 6 }
            dbg.music_load("resources/pack/music/ignition.ogg")
            T.wait(2) dbg.music_wait()
            dbg.replay(16)
            T.frames(4)
            local least, ahead, count = 1e9, 1e9, long and 36000 or form == 1 and 4500 or 1125
            for _ = 1, count do
                T.frames(1)
                least = math.min(least, dbg.get("world", "room"))
                ahead = math.min(ahead, dbg.get("world", "depth_ahead"))
            end
            T.check(string.format("WLD-010 %s, forme %.1f : %d cellules sans toucher une paroi", name, form, long and 600 or count // 7.5), least > 0, string.format("au plus près %.1f, devant %.1f, largeur 100", least, ahead))
            dbg.replay()
            clean("WLD-011 " .. name)
        end
        dbg.setting("viewportScale", 1)
    end })
end
return T.parts(parts)
