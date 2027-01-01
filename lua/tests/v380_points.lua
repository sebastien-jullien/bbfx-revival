-- v380_points.lua — images vivantes et relevés 3D en grains (OBJ-380-401 à 406).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")
local CLOUDS = "resources/pack/clouds/"

local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/points_" .. name:gsub("[ /:,']", "_") .. ".png")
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
local function why() return dbg.node_error("grains") or "" end
local function clean(id) return T.check(id .. " sans erreur", why() == "", why()) end

--- Une image dessinée case par case : `at(x, y)` rend { rouge, vert, bleu }, la première ligne en haut.
local made = {}
local function picture(name, wide, high, at)
    if made[name] then return made[name] end
    local rows = {}
    for y = high - 1, 0, -1 do
        local row = {}
        for x = 0, wide - 1 do local c = at(x, y) row[#row + 1] = string.char(c[3], c[2], c[1]) end
        rows[#rows + 1] = table.concat(row) .. ("\0"):rep(-wide * 3 % 4)
    end
    local pixels = table.concat(rows)
    local path = T.tmp("points_" .. name .. ".bmp")
    local f = assert(io.open(path, "wb"))
    f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, wide, high, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    f:close()
    made[name] = bbfx.images.load(path).getTextureName()
    return made[name]
end
local function lay(name)
    if not T.exists("bank") then add("MultiTextureBankNode", "bank", { slot_count = 1 }) end
    dbg.set_param("bank", "presets", name)
    dbg.link("bank", "slot_0", "grains", "material_source")
    T.wait(4)
    T.ready(60)
end

--- Des grains au repos, chacun à sa place, vus de face.
local function stage(values, view)
    dbg.replay()
    dbg.new()
    T.wait(8)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.tempo(120)
    add("GpuParticleNode", "grains", { birth = "shape", shape = "linked picture", look = "points", opacity = 1, color_by = "shape", count = 60000, life = 0, speed = 0, hold = 10, shape_size = 120, sound = 0 })
    set("grains", values)
    add("ShotNode", "view", { kind = "fixed", ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = 200, ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0, lens = 50, wobble = 0 })
    set("view", view)
    dbg.free_camera(false)
    dbg.shot_play("view")
    T.ready(200)
    T.wait(30)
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
--- Clarté d'une partie de l'image réduite : colonnes de 0 à 15, lignes de 0 à 8.
local function tone(s, c0, c1, r0, r1)
    local sum, n = { 0, 0, 0 }, 0
    for row = r0, r1 do for column = c0, c1 do
        for i = 1, 3 do sum[i] = sum[i] + s.thumb[(row * 16 + column) * 3 + i] end
        n = n + 1
    end end
    return sum[1] / n, sum[2] / n, sum[3] / n
end
--- Colonne moyenne de ce qui est clair, de 0 à 15.
local function middle(s, channel)
    local sum, at = 0, 0
    for i = 0, 143 do local v = math.max(s.thumb[i * 3 + channel] - 3, 0) sum, at = sum + v, at + v * (i % 16) end
    return sum > 0 and at / sum or -1
end

--- Colonnes de l'image où des grains se voient.
local function spread(s)
    local n = 0
    for x = 0, 15 do
        local sum = 0
        for y = 0, 8 do for c = 1, 3 do sum = sum + s.thumb[(y * 16 + x) * 3 + c] end end
        if sum > 12 then n = n + 1 end
    end
    return n
end

--- Un fichier PLY : `at(i)` rend x, y, z, rouge, vert, bleu.
local function ply(name, form, count, at, more)
    more = more or {}
    local path = T.tmp("points_" .. name .. ".ply")
    local f = assert(io.open(path, "wb"))
    local kind = more.double and "double" or "float"
    f:write("ply\nformat " .. form .. " 1.0\ncomment BBFx\nelement vertex " .. (more.said or count) .. "\nproperty " .. kind .. " x\nproperty " .. kind .. " y\nproperty " .. kind .. " z\n")
    if more.normal then f:write("property float nx\nproperty float ny\nproperty float nz\n") end
    if not more.bare then f:write("property uchar red\nproperty uchar green\nproperty uchar blue\n") end
    f:write("end_header\n")
    local order = form == "binary_big_endian" and ">" or "<"
    local layout = order .. (more.double and "ddd" or "fff") .. (more.normal and "fff" or "") .. (more.bare and "" or "BBB")
    local rows = {}
    for i = 1, count do
        local x, y, z, r, g, b = at(i)
        local values = { x, y, z }
        if more.normal then for _ = 1, 3 do values[#values + 1] = 0.5 end end
        if not more.bare then values[#values + 1], values[#values + 2], values[#values + 3] = r, g, b end
        rows[#rows + 1] = form == "ascii" and table.concat(values, " ") .. "\n" or string.pack(layout, table.unpack(values))
        if #rows == 4096 then f:write(table.concat(rows)) rows = {} end
    end
    f:write(table.concat(rows))
    f:close()
    return path
end
--- Deux carrés : le rouge à gauche, le vert à droite.
local function two(i)
    local left = i % 2 == 0
    local u, v = (i * 0.61803398875) % 1, (i * 0.75487766625) % 1
    return (left and -1 or 0.1) + u * 0.9, v - 0.5, 0, left and 255 or 0, left and 0 or 255, 0
end

return T.parts {
    { "Image reliée", function()
        stage()
        lay(picture("quatre", 64, 36, function(x, y)
            if x < 32 then return y < 18 and { 255, 0, 0 } or { 0, 255, 0 } end
            return y < 18 and { 0, 0, 255 } or { 0, 0, 0 }
        end))
        local s = see(90)
        keep("image reliée")
        local r1, g1, b1 = tone(s, 5, 6, 2, 3)
        local r2, g2, b2 = tone(s, 5, 6, 5, 6)
        local r3, g3, b3 = tone(s, 9, 10, 2, 3)
        T.check("PTS-001 chaque grain à sa place, avec sa couleur : rouge en haut à gauche", r1 > 60 and r1 > 3 * g1 and r1 > 3 * b1, string.format("%.0f %.0f %.0f", r1, g1, b1))
        T.check("PTS-001 vert en bas à gauche", g2 > 60 and g2 > 3 * r2 and g2 > 3 * b2, string.format("%.0f %.0f %.0f", r2, g2, b2))
        T.check("PTS-001 bleu en haut à droite", b3 > 40 and b3 > 3 * r3 and b3 > 2 * g3, string.format("%.0f %.0f %.0f", r3, g3, b3))
        T.check("PTS-002 la partie noire ne montre aucun grain", select(1, tone(s, 9, 10, 5, 6)) < 3, select(1, tone(s, 9, 10, 5, 6)))
        -- Ce qu'on laisse de côté : tout ce qui est plus sombre que le niveau.
        lay(picture("gris", 64, 36, function(x) return x < 32 and { 60, 60, 60 } or { 230, 230, 230 } end))
        set("grains", { leave_out = 0 })
        local all = see(90)
        set("grains", { leave_out = 0.5 })
        local some = see(20)
        T.check("PTS-003 sans les parties sombres", select(1, tone(all, 5, 6, 3, 5)) > 8 and select(1, tone(some, 5, 6, 3, 5)) < 2 and select(1, tone(some, 9, 10, 3, 5)) > 60,
            select(1, tone(all, 5, 6, 3, 5)) .. ", " .. select(1, tone(some, 5, 6, 3, 5)) .. ", " .. select(1, tone(some, 9, 10, 3, 5)))
        dbg.unlink("bank", "slot_0", "grains", "material_source")
        T.wait(10)
        clean("PTS-004")

        -- L'image bouge, les grains la suivent : un film, la caméra d'essai, un fluide.
        set("grains", { leave_out = 0.05, shape_size = 220, count = "150000", point_size = 3 })
        local function moving(name)
            T.wait(60)
            local before, most = dbg.image_stats(), 0
            for _ = 1, 20 do local now = see(6) most = math.max(most, gap(now, before)) before = now end
            keep("vivant " .. name)
            return most, before.mean
        end
        add("TheoraClipNode", "film", { filename = "resources/pack/video/dancer.ogg" })
        dbg.link("film", "playing", "grains", "material_source")
        T.ready(200)
        local change, light = moving("film")
        T.check("PTS-005 les grains suivent un film", change > 0.3 and light > 1.5, change .. ", clarté " .. light)
        dbg.unlink("film", "playing", "grains", "material_source")
        add("LiveCameraNode", "camera")
        dbg.link("camera", "playing", "grains", "material_source")
        T.wait_until(function() return dbg.get_param("camera", "texture_out") ~= "" end, 400)
        change, light = moving("caméra")
        T.check("PTS-005 les grains suivent la caméra, ou son film de remplacement", change > 0.2 and light > 0.5, change .. ", clarté " .. light)
        dbg.unlink("camera", "playing", "grains", "material_source")
        add("FluidNode", "fluid", { look = "smoke", stir = 1 })
        add("LFONode", "wave", { frequency = 1 })
        dbg.link("wave", "out", "fluid", "jet_1")
        dbg.link("fluid", "texture_ready", "grains", "material_source")
        change, light = moving("fluide")
        T.check("PTS-005 les grains suivent un fluide", change > 0.2 and light > 0.8, change .. ", clarté " .. light)
        clean("PTS-006")
        -- Sans image, rien ne se montre, et rien ne se plaint.
        dbg.unlink("fluid", "texture_ready", "grains", "material_source")
        T.check("PTS-007 sans image reliée, le nœud reste sain", see(20) and why() == "", why())
    end },

    { "Relief", function()
        -- Une bande claire au milieu d'une image grise : vue de côté, elle avance.
        stage({ relief = 0 }, { ["from.x"] = 200, ["from.z"] = 0 })
        lay(picture("bande", 64, 36, function(x) return x > 24 and x < 40 and { 255, 255, 0 } or { 0, 0, 160 } end))
        see(90)                                                     -- de profil, une image sans relief n'est qu'un trait, au milieu
        set("grains", { relief = 0.5 })
        local deep = see(40)
        keep("relief de côté")
        set("grains", { relief = -0.5 })
        local hollow = see(40)
        keep("creux de côté")
        -- Vue depuis la droite, l'avant de la scène (+Z) est à gauche de l'image.
        local a, b, c, back = 7.5, middle(deep, 1), middle(hollow, 1), middle(deep, 3)
        T.check("PTS-010 les parties claires avancent", b < a - 0.8, string.format("%.1f au lieu de %.1f", b, a))
        T.check("PTS-010 et les sombres reculent", back > b + 1.5, string.format("%.1f derrière %.1f", back, b))
        T.check("PTS-011 en dessous de 0, elles reculent", c > a + 0.8, string.format("%.1f au lieu de %.1f", c, a))
        set("view", { ["from.x"] = 0, ["from.z"] = 200 })
        set("grains", { relief = 0.5 })
        T.wait(20) keep("relief de face")
        -- Une image du disque aussi.
        set("grains", { shape = "picture", shape_picture = "flare.png" })
        set("view", { ["from.x"] = 200, ["from.z"] = 0 })
        T.ready(200)
        local thick = spread(see(90))
        keep("image fixe de côté")
        set("grains", { relief = 0 })
        local thin = spread(see(60))
        T.check("PTS-012 une image fixe prend du relief elle aussi", thick >= thin + 2, thick .. " colonnes, " .. thin .. " sans relief")
        clean("PTS-013")
    end },

    { "Relevés", function()
        stage { shape = "cloud", shape_size = 160 }
        for _, name in ipairs { "nave", "street" } do
            set("grains", { cloud = CLOUDS .. name .. ".ply", count = 260000 })
            T.ready(400)
            local s = see(90)
            keep("relevé " .. name)
            local most = 0
            for i = 1, #s.thumb, 3 do most = math.max(most, math.max(s.thumb[i], s.thumb[i + 1], s.thumb[i + 2]) - math.min(s.thumb[i], s.thumb[i + 1], s.thumb[i + 2])) end
            T.check("PTS-020 le relevé « " .. name .. " » se montre, en couleurs", s.mean > 4 and most > 8, string.format("clarté %.0f, écart de couleur %.0f", s.mean, most))
            T.check("PTS-021 il est livré avec le programme", T.shipped(CLOUDS .. name .. ".ply"))
            clean("PTS-022 " .. name)
        end
        set("grains", { count = 40000 })
        for _, one in ipairs { { "texte", "ascii" }, { "petit boutiste", "binary_little_endian" }, { "gros boutiste", "binary_big_endian" }, { "doubles et normales", "binary_little_endian", { double = true, normal = true } } } do
            set("grains", { cloud = ply(one[1], one[2], 6000, two, one[3]) })
            T.ready(400)
            local s = see(90)
            local r1, g1 = tone(s, 4, 6, 4, 4)
            local r2, g2 = tone(s, 9, 11, 4, 4)
            T.check("PTS-023 PLY " .. one[1] .. " : rouge à gauche, vert à droite", why() == "" and r1 > 30 and r1 > 4 * g1 and g2 > 30 and g2 > 4 * r2, string.format("%.0f %.0f, %.0f %.0f %s", r1, g1, r2, g2, why()))
        end
        set("grains", { cloud = ply("sans couleur", "binary_little_endian", 6000, two, { bare = true }) })
        T.ready(400)
        T.check("PTS-024 un relevé sans couleurs se montre aussi", see(90).mean > 4 and why() == "", see(1).mean .. " " .. why())

        local function refuses(id, file, english)
            local before = see(4)
            set("grains", { cloud = file })
            local said = (dbg.tr(english):gsub("{}", (file:match("[^/\\]+$"):gsub("%%", "%%%%"))))
            T.check(id, T.wait_until(function() return why():find(said, 1, true) ~= nil end, 200), why())
            return before
        end
        local function file(name, text)
            local path = T.tmp("points_" .. name)
            local f = assert(io.open(path, "wb")) f:write(text) f:close()
            return path
        end
        refuses("PTS-025 un fichier absent est dit", "nulle/part.ply", "the point cloud \"{}\" is not there")
        refuses("PTS-026 un fichier qui n'est pas un relevé est refusé", file("faux.ply", "bonjour, ceci n'est pas un relevé"), "\"{}\" is not a point cloud BBFx can read: only PLY files")
        refuses("PTS-026 un en-tête sans fin aussi", file("sans_fin.ply", "ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\n"), "\"{}\" is not a point cloud BBFx can read: only PLY files")
        refuses("PTS-027 un relevé coupé est dit", ply("coupé", "binary_little_endian", 100, two, { said = 6000 }), "the point cloud \"{}\" is cut short")
        refuses("PTS-027 un compte absurde ne prend pas la mémoire", ply("absurde", "binary_little_endian", 100, two, { said = 4000000000 }), "\"{}\" is not a point cloud BBFx can read: only PLY files")
        refuses("PTS-028 un relevé vide est dit", ply("vide", "ascii", 0, two), "the point cloud \"{}\" is empty")
        set("grains", { cloud = CLOUDS .. "nave.ply" })
        T.ready(400)
        T.check("PTS-029 un bon fichier efface le message", T.wait_until(function() return why() == "" end, 200), why())
    end },

    { "Deux millions", timed = true, function()
        stage { shape = "cloud", shape_size = 160, count = 500000 }
        T.ready(400)
        local path = ply("deux_millions", "binary_little_endian", 2000000, function(i)
            local x, y, z, r, g, b = two(i)
            return x, y, i % 7 * 0.1, r, g, b
        end)
        dbg.timeline_paused(false)
        T.wait(360)                                                 -- six secondes de repos avant de juger
        set("grains", { cloud = path })
        local worst, last = 0, dbg.steady()
        T.wait(2)
        local done = T.wait_until(function()
            local now = dbg.steady()
            worst, last = math.max(worst, now - last), now
            return not dbg.waiting()
        end, 3000)
        for _ = 1, 60 do T.wait(1) local now = dbg.steady() worst, last = math.max(worst, now - last), now end
        dbg.timeline_paused(true)
        local s = see(60)
        keep("deux millions")
        local r1, g1 = tone(s, 5, 6, 4, 4)
        local r2, g2 = tone(s, 9, 10, 4, 4)
        T.check("PTS-030 deux millions de points se lisent", done and why() == "" and r1 > 30 and r1 > 4 * g1 and g2 > 30 and g2 > 4 * r2, string.format("%.0f %.0f, %.0f %.0f %s", r1, g1, r2, g2, why()))
        T.timed("PTS-031 sans arrêter l'image", worst < 0.05, string.format("%.0f ms au plus", worst * 1000))
        os.remove(path)
    end },

    { "Défaire", function()
        stage { shape = "cloud", shape_size = 200, count = 120000 }
        T.ready(400)
        local whole = see(120)
        keep("entier")
        for _, way in ipairs { "wind", "burst", "fall" } do
            set("grains", { undo_as = way })
            T.check("PTS-040 " .. way .. " : à 0, la forme ne bouge pas", gap(see(20), whole) < 0.5, gap(see(1), whole))
            local last = 0
            for _, part in ipairs { 0.25, 0.6, 1 } do
                dbg.set("grains", "undo", part)
                local now = gap(see(90), whole)
                keep(way .. " " .. part)
                T.check(string.format("PTS-041 %s : à %.2f, elle est plus défaite", way, part), now > last + 0.15, now .. " après " .. last)
                last = now
            end
            dbg.set("grains", "undo", 0)
            T.check("PTS-042 " .. way .. " : elle se refait", T.wait_until(function() return gap(dbg.image_stats(), whole) < 0.5 end, 400), gap(dbg.image_stats(), whole))
        end
        -- Chaque façon a son mouvement : le vent emporte un bord d'abord, la chute descend.
        set("grains", { undo_as = "wind" }) dbg.set("grains", "undo", 0.5)
        local wind = see(120)
        T.check("PTS-043 le vent emporte un bord avant l'autre", math.abs(middle(wind, 1) - middle(whole, 1)) > 0.8, middle(wind, 1) .. " au lieu de " .. middle(whole, 1))
        set("grains", { undo_as = "fall" }) dbg.set("grains", "undo", 1)
        local fall = see(150)
        local function high(s) local sum, at = 0, 0 for i = 0, 143 do local v = s.thumb[i * 3 + 1] sum, at = sum + v, at + v * (i // 16) end return at / sum end
        T.check("PTS-043 la chute descend", high(fall) > high(whole) + 0.8, high(fall) .. " au lieu de " .. high(whole))
        -- En musique : un coup la défait, elle se refait avant le suivant.
        set("grains", { undo_as = "burst" }) dbg.set("grains", "undo", 0)
        dbg.music_load("resources/pack/music/ignition.ogg")
        T.wait(2) dbg.music_wait()
        add("MusicNode", "music") T.wait(4)
        dbg.link("music", "kick", "grains", "undo")
        dbg.replay(96)
        local most, least = 0, 1e9
        for _ = 1, 60 do T.frames(3) local g = gap(dbg.image_stats(), whole) most, least = math.max(most, g), math.min(least, g) end
        dbg.replay()
        T.check("PTS-044 la grosse caisse la défait et la refait", most > 2 * least and most > 0.4, most .. " au plus, " .. least .. " au moins")
        clean("PTS-045")
        -- Le passage d'un relevé à l'autre.
        dbg.unlink("music", "kick", "grains", "undo")
        set("grains", { second_shape = "cloud", undo = 0, passage = 1 })
        T.ready(400)
        local other = see(150)
        keep("second relevé")
        T.check("PTS-046 la nef devient la rue", gap(other, whole) > 1, gap(other, whole))
    end },

    { "Points nets", function()
        -- Peu de grains, qui ne se touchent pas : la clarté compte leur surface à l'écran.
        stage { shape = "cloud", shape_size = 60, count = 200, point_size = 8, cloud = ply("carré", "binary_little_endian", 200, function(i)
            return (i * 0.61803398875) % 1, (i * 0.75487766625) % 1, 0, 255, 255, 255
        end) }
        for _, key in ipairs { "bloom", "vignette", "antialias" } do dbg.look(key, 0) end      -- un halo grandirait aussi
        T.ready(400)
        local far = see(120)
        keep("points de loin")
        dbg.set("view", "from.z", 90)
        local near = see(10)
        keep("points de près")
        T.check("PTS-050 un point garde sa taille de près et de loin", math.abs(near.mean / far.mean - 1) < 0.12, far.mean .. " de loin, " .. near.mean .. " de près")
        dbg.set("grains", "point_size", 16)
        local big = see(10)
        T.check("PTS-051 deux fois plus large, quatre fois plus de surface", big.mean / near.mean > 2.8 and big.mean / near.mean < 4.6, big.mean / near.mean)
        -- L'opacité d'un point net : la part des points qui se montrent.
        dbg.set("grains", "opacity", 0.5)
        local half = see(10)
        T.check("PTS-057 opacité à la moitié : la moitié des points", half.mean / big.mean > 0.35 and half.mean / big.mean < 0.65, half.mean / big.mean)
        dbg.set("grains", "opacity", 0)
        T.check("PTS-058 à 0, plus aucun", see(10).mean < 0.3, dbg.image_stats().mean)
        dbg.set("grains", "opacity", 1)
        set("grains", { look = "dust" })
        local dust = see(10)
        T.check("PTS-052 l'aspect poussière, lui, grandit de près", gap(dust, big) > 0.5, gap(dust, big))
        clean("PTS-053")
    end },

    { "Ombre des grains", function()
        -- Un sol vu de près ; les grains flottent au-dessus, hors de l'image : on ne voit d'eux que leur ombre.
        stage({ shape = "cloud", shape_size = 90, count = 600, point_size = 8, grain = 2.4, ["position.y"] = 80, ["rotation.x"] = 90, cloud = ply("nappe", "binary_little_endian", 600, function(i)
            return (i * 0.61803398875) % 1, (i * 0.75487766625) % 1, 0, 255, 255, 255
        end) }, { ["from.y"] = 40, ["from.z"] = 40 })
        add("SceneObjectNode", "floor", { mesh_file = "support_cube.mesh", material = "BBFx/PlainMatter", ["scale.x"] = 4, ["scale.y"] = 0.05, ["scale.z"] = 4 })
        add("LightNode", "sun", { light_type = "directional", ["direction.x"] = 0.02, ["direction.y"] = -1, ["direction.z"] = 0.03, power = 1.5, reach = 300 })
        T.ready(200)
        local function under(look, kind)
            set("grains", { look = look }) set("sun", { light_type = kind, ["position.y"] = 200, shadow = 0 })
            local bare = see(30).mean
            set("sun", { shadow = 1 })
            local shaded = see(30).mean
            keep("ombre " .. look .. " " .. kind)
            return bare, shaded, string.format("clarté %.1f sans ombre, %.1f avec", bare, shaded)
        end
        for _, kind in ipairs { "directional", "spot" } do
            local bare, shaded, said = under("points", kind)
            T.check("PTS-054 un point net ne projette pas d'ombre (" .. kind .. ")", bare > 20 and math.abs(bare - shaded) < 1.5, said)
            bare, shaded, said = under("beads", kind)
            T.check("PTS-055 une perle, si, à sa taille (" .. kind .. ")", shaded < bare - 2 and shaded > bare * 0.4, said)
        end
        clean("PTS-056")
    end },

    { "Coût", timed = true, function()
        stage { count = 200000, relief = 0.3 }
        add("TheoraClipNode", "film", { filename = "resources/pack/video/lava.ogg" })
        dbg.link("film", "playing", "grains", "material_source")
        T.ready(200)
        dbg.timeline_paused(false)
        local function card()
            T.wait(60)
            dbg.perf_clear()
            T.wait(240)
            local r = dbg.perf_report()
            return r.gpu.median, r.cpu.median, r.interval and r.interval.median or 0
        end
        local with, calc, every = card()
        T.timed("PTS-060 200 000 grains sur un film : 60 images par seconde", every < 17.5 and with < 16.6, string.format("une image toutes les %.1f ms, carte %.2f ms, calcul %.2f ms", every, with, calc))
        dbg.timeline_paused(true)
    end },
}
