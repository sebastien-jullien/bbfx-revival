-- v380_volumes.lua — les supports à habiller : une image par face, une seule sur tout, le support de l'utilisateur,
-- les trois modèles de projet pour la projection
local T = require 'tests.harness'

local SUPPORTS = {
    support_cube = { "front", "right", "back", "left", "top", "bottom" },
    support_three_cubes = { "low_front", "low_right", "low_back", "low_left", "low_top", "middle_front", "middle_right", "middle_back", "middle_left", "middle_top",
        "high_front", "high_right", "high_back", "high_left", "high_top", "rest" },
    support_modern = { "tower", "block", "attic", "ground", "bays", "strips", "side", "under", "rest" },
    support_classic = { "wall", "pediment", "columns", "windows", "door", "frieze", "steps", "rest" },
    support_panels = { "panel_1", "panel_2", "panel_3", "panel_4", "panel_5", "panel_6", "panel_7", "booth", "rest" },
    support_arch = { "left_pillar", "right_pillar", "arch", "inside", "outside", "back", "rest" },
}
local ORDER = { "support_cube", "support_three_cubes", "support_modern", "support_classic", "support_panels", "support_arch" }
local COLORS = { { 230, 30, 30 }, { 30, 200, 60 }, { 40, 80, 240 }, { 240, 210, 30 }, { 220, 40, 220 }, { 30, 210, 220 }, { 250, 130, 20 }, { 240, 240, 240 } }

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
end
local function keep(name)
    local folder = os.getenv("BBFX_SHOTS")
    if folder then dbg.screenshot(folder .. "/volume_" .. name:gsub("[ :]", "_") .. ".png") T.wait(3) end
end
local function at(x, y) return dbg.pixels({ { x, y } })[1] end
local function near(c, w, off) off = off or 12 return math.abs(c[1] - w[1]) <= off and math.abs(c[2] - w[2]) <= off and math.abs(c[3] - w[3]) <= off end
local function told(c) return string.format("%d %d %d", c[1], c[2], c[3]) end
local function which(c)      -- la couleur de la liste la plus proche, 0 si aucune
    for i, w in ipairs(COLORS) do if near(c, w, 40) then return i end end
    return 0
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

--- Une image de `side` points : `color(x, y)` rend trois nombres, x et y de 0 à 1 depuis le haut à gauche.
local function picture(name, side, color)
    local path, rows = T.tmp(name .. ".bmp"), {}
    for y = side - 1, 0, -1 do
        local row = {}
        for x = 0, side - 1 do local c = color((x + 0.5) / side, (y + 0.5) / side) row[#row + 1] = string.char(c[3], c[2], c[1]) end
        rows[#rows + 1] = table.concat(row)
    end
    local pixels = table.concat(rows)
    local f = assert(io.open(path, "wb"))
    f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, side, side, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    f:close()
    return bbfx.images.load(path).getTextureName()
end
local plain = {}
local function plains() for i, c in ipairs(COLORS) do plain[i] = plain[i] or picture("uni_" .. i, 8, function() return c end) end end

--- Met ces images dans une banque.
local function put(bank, ...)
    set("bank" .. bank, { slot_count = select("#", ...) })
    dbg.set_param("bank" .. bank, "presets", table.concat({ ... }, "|"))
end
--- Un support vu par une caméra fixe, avec `pictures` sur ses faces, en couleurs exactes.
local function stage(mesh, pictures, values)
    dbg.replay()
    dbg.new()
    T.wait(8)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.reset_look()
    for _, name in ipairs { "exact" } do dbg.look(name, 1) end
    add("SceneObjectNode", "support", { mesh_file = mesh })
    add("FacesNode", "faces", values)
    for bank = 1, (#pictures + 3) // 4 do      -- quatre images par banque
        local first = bank * 4 - 3
        add("MultiTextureBankNode", "bank" .. bank)
        put(bank, table.unpack(pictures, first, math.min(first + 3, #pictures)))
        for i = first, math.min(first + 3, #pictures) do dbg.link("bank" .. bank, "slot_" .. i - first, "faces", "face_" .. i) end
    end
    dbg.link("support", "entity", "faces", "entity")
    set("faces", { screen = values and values.screen or 1 })
    add("ShotNode", "eye", { kind = "fixed", ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = 200, ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0, lens = 40, wobble = 0 })
    dbg.editor_camera(false)
    T.wait(4)
    dbg.shot_play("eye")
    T.ready(12)
end
local function why() return dbg.node_error("faces") or "" end
local function clean(id) T.check(id .. " sans erreur", why() == "" and #dbg.frame_errors() == 0, why()) end

return T.parts {
    { "Supports", function()
        plains()
        for i, name in ipairs(ORDER) do
            stage(name .. ".mesh", plain)
            local shown, points = dbg.mesh_shown("support")
            T.check("VOL-00" .. i .. " " .. name .. " s'ouvre", shown == name .. ".mesh" and points > 0, tostring(shown))
            local parts = dbg.mesh_parts("support")
            T.equal("VOL-01" .. i .. " ses faces, dans l'ordre", table.concat(parts, " "), table.concat(SUPPORTS[name], " "))
            T.equal("VOL-02" .. i .. " à l'endroit", dbg.mesh_inside_out("support"), 0)
            dbg.set("eye", "from.x", 110) dbg.set("eye", "from.y", 60) dbg.set("eye", "from.z", 170)
            T.wait(8)
            local seen, colors = {}, 0
            local places = {}
            for y = 1, 60 do for x = 1, 100 do places[#places + 1] = { (x - 0.5) / 100, (y - 0.5) / 60 } end end
            for _, c in ipairs((dbg.pixels(places))) do local w = which(c) if w > 0 and not seen[w] then seen[w] = true colors = colors + 1 end end
            T.check("VOL-03" .. i .. " plusieurs faces, chacune la sienne", colors >= (i == 1 and 2 or 3), colors)
            keep(name .. " faces")
            clean("VOL-04" .. i)
        end
    end },

    { "Une image par face", function()
        plains()
        stage("support_cube.mesh", plain, { fit = "stretch" })
        -- Le cube tourne : devant, à droite, derrière, à gauche ; puis le dessus et le dessous.
        for i, turn in ipairs { { 0, 0, 1 }, { 0, -90, 2 }, { 0, 180, 3 }, { 0, 90, 4 }, { 90, 0, 5 }, { -90, 0, 6 } } do
            dbg.set("support", "rotation.x", turn[1]) dbg.set("support", "rotation.y", turn[2])
            T.wait(4)
            T.check("VOL-05" .. i .. " la face " .. i .. " porte l'image " .. turn[3], which(at(0.5, 0.5)) == turn[3], told(at(0.5, 0.5)))
        end
        dbg.set("support", "rotation.x", 0) dbg.set("support", "rotation.y", 0)
        -- Le décalage et l'avance en musique.
        dbg.set("faces", "shift", 1) T.wait(4)
        T.equal("VOL-060 un pas de décalage", which(at(0.5, 0.5)), 2)
        dbg.set("faces", "shift", 0) dbg.set("faces", "beats", 2) T.wait(2)
        local heard = {}
        for step = 0, 3 do dbg.replay(step * 2 + 0.5) T.wait(1) heard[#heard + 1] = which(at(0.5, 0.5)) end
        dbg.replay()
        T.equal("VOL-061 les images avancent d'une face tous les deux battements", table.concat(heard, " "), "1 2 3 4")
        dbg.set("faces", "beats", 0)
        -- Seulement les premières faces.
        dbg.set("support", "rotation.y", 90) set("faces", { faces = 2 }) T.wait(4)
        T.equal("VOL-062 au-delà du nombre demandé, la face garde sa matière", which(at(0.5, 0.5)) == 4, false)
        set("faces", { faces = 0 }) T.wait(4)
        T.equal("VOL-063 0 : toutes", which(at(0.5, 0.5)), 4)
        dbg.set("faces", "enabled", 0) T.wait(4)
        T.equal("VOL-064 éteint, l'objet reprend sa matière", which(at(0.5, 0.5)) == 4, false)
        dbg.set("faces", "enabled", 1) T.wait(4)
        T.equal("VOL-065 rallumé", which(at(0.5, 0.5)), 4)
        clean("VOL-066")
    end },

    { "À l'endroit et en entier", function()
        -- Quatre quartiers : rouge en haut à gauche, vert en haut à droite, bleu en bas à gauche, jaune en bas à droite.
        local quarters = picture("quartiers", 64, function(x, y) return COLORS[(y < 0.5 and 0 or 2) + (x < 0.5 and 1 or 2)] end)
        stage("support_cube.mesh", { quarters })
        local function read(id, half_x, half_y)
            local list = dbg.pixels { { 0.5 - half_x, 0.5 - half_y }, { 0.5 + half_x, 0.5 - half_y }, { 0.5 - half_x, 0.5 + half_y }, { 0.5 + half_x, 0.5 + half_y } }
            local got = {}
            for i, c in ipairs(list) do got[i] = which(c) end
            T.equal(id, table.concat(got, " "), "1 2 3 4")
        end
        for i, turn in ipairs { 0, -90, 180, 90 } do
            dbg.set("support", "rotation.y", turn) T.wait(4)
            read("VOL-07" .. i .. " l'image de la face " .. i .. " est à l'endroit", 0.05, 0.09)
        end
        dbg.set("support", "rotation.y", 0) dbg.set("support", "rotation.x", 90) T.wait(4)
        read("VOL-075 celle du dessus aussi", 0.05, 0.09)
        dbg.set("support", "rotation.x", 0)
        -- Sur une face étirée, l'image garde ses proportions ou s'étire.
        dbg.set("support", "scale.x", (dbg.get("support", "scale.x") or 1) * 2) T.wait(6)
        keep("remplir")
        local wide = picture("bords", 64, function(x, y) return (y < 0.2 or y > 0.8) and COLORS[1] or COLORS[3] end)
        put(1, wide) T.ready(8)
        local cut = which(at(0.5, 0.5 - 0.24))
        set("faces", { fit = "stretch" }) T.wait(6)
        local whole = which(at(0.5, 0.5 - 0.24))
        T.check("VOL-076 remplir coupe le haut et le bas, étirer montre tout", cut == 3 and whole == 1, cut .. " puis " .. whole)
        keep("étirer")
        clean("VOL-077")
    end },

    { "Une seule image", function()
        -- Un dégradé de gauche à droite : il passe d'une face à l'autre sans reprendre du début.
        local slope = picture("degrade_volume", 128, function(x) return { math.floor(20 + 220 * x), 40, 40 } end)
        stage("support_cube.mesh", { slope }, { spread = "whole object" })
        dbg.set("support", "rotation.y", 45) T.wait(6)
        keep("une seule image")
        local places = {}
        for i = 0, 20 do places[#places + 1] = { 0.32 + 0.36 * i / 20, 0.5 } end
        local row, falls = dbg.pixels(places), 0
        for i = 2, #row do if row[i][1] < row[i - 1][1] - 3 then falls = falls + 1 end end
        T.check("VOL-080 l'image continue d'une face à l'autre", falls == 0 and row[#row][1] - row[1][1] > 90, falls .. " reprises, de " .. row[1][1] .. " à " .. row[#row][1])
        set("faces", { spread = "one per face" }) T.wait(6)
        row, falls = dbg.pixels(places), 0
        for i = 2, #row do if row[i][1] < row[i - 1][1] - 3 then falls = falls + 1 end end
        T.check("VOL-081 une par face, elle reprend sur l'arête", falls >= 1, falls)
        -- Lancée d'un projecteur : ce qu'il ne voit pas de face s'étire, et le déplacer change l'image.
        set("faces", { spread = "whole object", picture_size = 160 })
        add("SceneObjectNode", "lens", { mesh_file = "cube.mesh", visible = "false" })
        set("lens", { ["position.x"] = -150, ["position.y"] = 0, ["position.z"] = 150 })
        dbg.link("lens", "entity", "faces", "projector")
        T.ready(10)
        local from_left = dbg.image_stats()
        set("lens", { ["position.x"] = 150 }) T.wait(8)
        T.check("VOL-082 l'image part du projecteur relié", gap(from_left, dbg.image_stats()) > 0.5, gap(from_left, dbg.image_stats()))
        clean("VOL-083")
        for i, name in ipairs(ORDER) do
            stage(name .. ".mesh", { "rockwall.tga" }, { spread = "whole object" })
            dbg.set("eye", "from.x", 60) dbg.set("eye", "from.y", 30) T.wait(8)
            keep(name .. " entier")
            clean("VOL-09" .. i)
        end
    end },

    { "Pièces", function()
        -- La première face du cube, de face : une pièce s'ouvre derrière elle, l'image est au fond.
        local quarters = picture("quartiers", 64, function(x, y) return COLORS[(y < 0.5 and 0 or 2) + (x < 0.5 and 1 or 2)] end)
        stage("support_cube.mesh", { quarters }, { depth = 0 })
        local places = {}
        for i = 0, 399 do places[#places + 1] = { i / 400, 0.4 } end
        --- Largeur de l'image du fond, en parts de l'écran : là où ses couleurs sont entières.
        local function far() local n = 0 for _, c in ipairs((dbg.pixels(places))) do if c[1] > 215 and c[2] < 80 or c[2] > 190 and c[1] < 80 then n = n + 1 end end return n / 400 end
        local flat = far()
        keep("sans pièce")
        dbg.set("faces", "depth", 1) T.wait(6)
        local deep = far()
        keep("pièce")
        -- Le cube a 80 de côté, sa face est à 160 de l'œil, le fond à 240 : l'image s'y voit aux deux tiers.
        T.near("VOL-200 le mur du fond est plus loin d'une hauteur de face", deep / flat, 160 / 240, 0.02)
        local side = at(0.5 - deep / 2 - 0.012, 0.4)
        T.check("VOL-201 les murs prolongent l'image, plus sombres", side[1] > 60 and side[1] < 225 and side[2] < 60, told(side))
        dbg.set("eye", "from.x", 80) T.wait(8)
        keep("pièce de côté")
        dbg.set("eye", "from.x", 0)
        set("faces", { edges = 1, ["edge.r"] = 1, ["edge.g"] = 1, ["edge.b"] = 1 }) T.wait(8)
        keep("pièce aux arêtes")
        local bright = 0
        for _, c in ipairs((dbg.pixels(places))) do if c[1] > 235 and c[2] > 235 and c[3] > 200 then bright = bright + 1 end end
        T.check("VOL-202 quatre arêtes de lumière : le tour de la face et le fond", bright >= 4 and bright <= 24, bright)
        dbg.set("support", "rotation.y", 30) dbg.set("support", "rotation.x", 20) T.wait(8)
        keep("pièces du cube")
        clean("VOL-203")
        plains()
        stage("support_modern.mesh", plain, { depth = 0.4, edges = 1.5 })
        dbg.set("eye", "from.x", 60) dbg.set("eye", "from.y", 20) T.wait(8)
        keep("pièces de la façade")
        clean("VOL-204")
    end },

    { "Son", function()
        plains()
        stage("support_panels.mesh", { plain[8] }, { sound = 1 })
        dbg.set("eye", "from.z", 160)
        dbg.music_load("resources/pack/music/ignition.ogg")
        T.wait(2) dbg.music_wait()
        dbg.replay(96) T.frames(4)
        local quiet, loud = 1e9, 0
        for _ = 1, 60 do T.frames(2) local m = dbg.image_stats().mean quiet, loud = math.min(quiet, m), math.max(loud, m) end
        dbg.replay()
        T.check("VOL-100 les faces s'éclairent avec la musique", loud - quiet > 4, string.format("%.1f à %.1f", quiet, loud))
        clean("VOL-101")
    end },

    { "Mon support", function()
        plains()
        stage("support_cube.mesh", plain, { fit = "stretch" })
        -- Un décor de deux panneaux, en mètres, avec ses propres noms, écrit par un autre logiciel.
        local file = T.tmp("mon décor.obj")
        local f = assert(io.open(file, "w"))
        f:write([[
v -3 0 0
v -0.1 0 0
v -0.1 2 0
v -3 2 0
v 0.1 0 0
v 3 0 0
v 3 2 0
v 0.1 2 0
vt 0 0
vt 1 0
vt 1 1
vt 0 1
usemtl gauche
f 1/1 2/2 3/3 4/4
usemtl droite
f 5/1 6/2 7/3 8/4
]])
        f:close()
        local links = #dbg.links()
        dbg.set_param("support", "mesh_file", file)
        T.check("VOL-110 son fichier prend la place du support", T.wait_until(function() return (dbg.mesh_shown("support")):find("imported", 1, true) ~= nil end, 600), (dbg.mesh_shown("support")))
        T.ready(10)
        T.equal("VOL-111 les liens restent", #dbg.links(), links)
        T.equal("VOL-112 ses parties sont les faces", table.concat(dbg.mesh_parts("support"), " "), "gauche droite")
        keep("mon support")
        T.equal("VOL-113 une image sur chacune", which(at(0.4, 0.3)) .. " " .. which(at(0.6, 0.3)), "1 2")
        T.check("VOL-114 sans message", dbg.frame_errors()[1] == nil and why() == "", why())
        -- Un modèle sans coordonnées d'image : chacune se pose à plat, à l'endroit.
        local quarters = picture("quartiers", 64, function(x, y) return COLORS[(y < 0.5 and 0 or 2) + (x < 0.5 and 1 or 2)] end)
        local plain_file = T.tmp("sans coordonnées.obj")
        f = assert(io.open(plain_file, "w"))
        f:write("v -1 0 0.5\nv 1 0 0.5\nv 1 2 0.5\nv -1 2 0.5\nv 1 0 -0.5\nv 1 2 -0.5\nusemtl devant\nf 1 2 3 4\nusemtl cote\nf 2 5 6 3\n")
        f:close()
        put(1, quarters, plain[2], plain[3], plain[4])
        dbg.set_param("support", "mesh_file", plain_file)
        T.wait_until(function() return table.concat(dbg.mesh_parts("support"), " ") == "devant cote" end, 600)
        T.ready(10)
        local got = {}
        for i, c in ipairs((dbg.pixels { { 0.46, 0.07 }, { 0.54, 0.07 }, { 0.46, 0.3 }, { 0.54, 0.3 } })) do got[i] = which(c) end
        T.equal("VOL-118 sans coordonnées d'image, elle se pose à plat et à l'endroit", table.concat(got, " "), "1 2 3 4")
        keep("sans coordonnées")
        put(1, table.unpack(plain, 1, 4))
        dbg.set_param("support", "mesh_file", file) T.ready(20)
        os.remove(plain_file)
        -- Gardé dans le projet, par son chemin.
        T.reopen("mon_support") T.ready(20)
        dbg.shot_play("eye") T.wait(8)
        T.equal("VOL-115 le projet rouvert le retrouve", which(at(0.4, 0.3)) .. " " .. which(at(0.6, 0.3)), "1 2")
        -- Un fichier illisible : dit, et rien ne s'arrête.
        local broken = T.tmp("abîmé.obj")
        f = assert(io.open(broken, "w")) f:write("ceci n'est pas un modèle\n") f:close()
        dbg.set_param("support", "mesh_file", broken) T.wait(60)
        T.check("VOL-116 un fichier illisible est signalé", (dbg.node_error("support") or ""):find("abîmé.obj", 1, true) ~= nil, dbg.node_error("support"))
        dbg.forget_errors("bbfx_test_abîmé")
        dbg.set_param("support", "mesh_file", "support_cube.mesh") T.ready(20)
        T.equal("VOL-117 le support livré revient", (dbg.mesh_shown("support")), "support_cube.mesh")
        os.remove(broken) os.remove(file)
    end },

    { "Modèles de projet", function()
        for i, name in ipairs { "mapping_cube", "mapping_facade", "mapping_stage" } do
            dbg.new() T.wait(6)
            dbg.open_template(name)
            T.wait_until(function() return T.exists("faces") end, 300)
            T.ready(40)
            local outputs = dbg.outputs()
            T.equal("VOL-12" .. i .. " " .. name .. " : deux sorties", #outputs, 2)
            local lit, zones = {}, {}
            for k, one in ipairs(outputs) do
                local id, most = one.id, 0
                for y = 0, 4 do for x = 0, 6 do local r, g, b = dbg.output_color(id, 0.05 + 0.15 * x, 0.1 + 0.2 * y) most = math.max(most, r + g + b) end end
                lit[k] = most
                zones[k] = one.zoneId
            end
            T.check("VOL-13" .. i .. " chacune projette sa part du support", (lit[1] or 0) > 60 and (lit[2] or 0) > 60, table.concat(lit, " et "))
            T.check("VOL-14" .. i .. " chacune a sa zone", zones[1] ~= nil and zones[2] ~= nil and zones[1] ~= zones[2] and zones[1] >= 0, tostring(zones[1]) .. " " .. tostring(zones[2]))
            -- Autour du support, rien : un projecteur éclairerait le mur derrière.
            local around = 0
            for _, one in ipairs(outputs) do for _, x in ipairs { 0.01, 0.99 } do for _, y in ipairs { 0.01, 0.99 } do
                local r, g, b = dbg.output_color(one.id, x, y) around = math.max(around, r + g + b)
            end end end
            T.check("VOL-19" .. i .. " noir autour du support", around <= 3, around)
            local before = dbg.image_stats()
            T.check("VOL-15" .. i .. " l'image vit", T.wait_until(function() return gap(before, dbg.image_stats()) > 0.5 end, 600))
            keep(name)
            local folder = os.getenv("BBFX_SHOTS")
            if folder then for k, one in ipairs(outputs) do dbg.output_shot(one.id, folder .. "/volume_" .. name .. "_sortie_" .. k .. ".png") end end
            T.check("VOL-16" .. i .. " sans erreur", #dbg.frame_errors() == 0, dbg.frame_errors()[1])
            -- Le support change d'un seul réglage : liens, zones et sorties restent.
            local links = #dbg.links()
            dbg.set_param("support", "mesh_file", "support_arch.mesh") T.ready(20)
            T.check("VOL-17" .. i .. " un autre support : liens et sorties restent", #dbg.links() == links and #dbg.outputs() == 2 and (dbg.mesh_shown("support")) == "support_arch.mesh", #dbg.links() .. " liens")
        end
        dbg.new() T.wait(6)
        T.equal("VOL-180 les trois modèles se sont servis des deux mêmes sorties", #dbg.outputs(), 2)
    end },
}
