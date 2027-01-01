-- v390_bodies.lua — corps des appareils, accessoires de scène, personnages et structures : fichiers livrés, taille, sens des
-- faces, articulation comparée pièce à pièce, ombres, les deux rendus, et coût (LUM-101 à 160).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.

local T = require "tests.harness"

local METRE, PACK = 20, "resources/pack/stage/"
local USER = ((os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/"))
local light

-- Ce qu'atteint chaque accessoire depuis son origine, en mètres : ce qu'un œil habitué attend.
local ACCESSORIES = {
    clamp = 0.08, cable = 1.0, cable_drop = 3.13, stand = 3.19, floor = 5.0, riser = 1.0, monitor = 0.35, amp = 0.57, drums = 1.36, microphone = 1.55, stool = 0.70, guitar = 1.09,
    keyboard = 1.0, dj = 1.31, fogger = 0.28,
}
local PEOPLE = { "guitarist", "seated_guitarist", "singer", "drummer", "dancer", "walker_1", "walker_2", "walker_3", "spectator_1", "spectator_2", "spectator_3", "spectator_4" }
-- La plus grande cote d'une tête, en mètres : la demi-largeur du vrai appareil.
local HEADS = { ["ereimul/elidy-s"] = 0.156, ["ereimul/elidy-big"] = 0.49, ["ereimul/elidy-wall"] = 0.49, ["ereimul/elidy-strip-5"] = 0.15, ["ereimul/elidy-strip-15"] = 0.45, ["bbfx/tube-1m"] = 0.51, ["bbfx/tube-2m"] = 1.02 }
-- Largeur, hauteur et profondeur publiées par le fabricant, en millimètres : hors tout de face, les Strip pendues vers le bas.
local PUBLISHED = {
    ["ereimul/elidy-s"] = { 351, 330, 86 }, ["ereimul/elidy-big"] = { 900, 950.5, 148 }, ["ereimul/elidy-wall"] = { 900, 950.5, 58.5 },
    ["ereimul/elidy-strip-5"] = { 300, 75, 33.75 }, ["ereimul/elidy-strip-15"] = { 900, 75, 33.75 }, ["ereimul/pixelidy-s"] = { 58.2, 50.75, 31.3 },
}

local function keep(name)
    local shots = os.getenv("BBFX_SHOTS")
    if not shots then return end
    dbg.screenshot(shots .. "/corps_" .. name:gsub("[ /:]", "_") .. ".png")
    T.wait(3)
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
end
--- Un maillage de scène à cette place, à sa taille.
local function thing(name, mesh, place, turn)
    place, turn = place or { x = 0, y = 0, z = 0 }, turn or {}
    add("SceneObjectNode", name, { mesh_file = mesh, ["position.x"] = place.x, ["position.y"] = place.y, ["position.z"] = place.z, ["rotation.x"] = turn[1] or 0, ["rotation.y"] = turn[2] or 0,
                                   ["scale.x"] = METRE, ["scale.y"] = METRE, ["scale.z"] = METRE })
end
--- Un œil immobile, en mètres : d'où il regarde, vers quoi, et son ouverture.
local function eye(from, to, lens)
    set("eye", { kind = "fixed", ["from.x"] = from[1] * METRE, ["from.y"] = from[2] * METRE, ["from.z"] = from[3] * METRE, ["look.x"] = to[1] * METRE, ["look.y"] = to[2] * METRE, ["look.z"] = to[3] * METRE,
                 lens = lens or 40, wobble = 0 })
end
local function gap(a, b)
    local sum, most = 0, 0
    for i = 1, #a.thumb do
        local d = math.abs(a.thumb[i] - b.thumb[i])
        sum, most = sum + d, math.max(most, d)
    end
    return sum / #a.thumb, most
end
--- Attend que l'image ne bouge plus : l'éclairage d'un lieu arrive d'un autre fil, quand il veut.
local function still()
    local before, quiet = dbg.image_stats(), 0
    return T.wait_until(function()
        T.wait(4)
        local now = dbg.image_stats()
        quiet = gap(before, now) < 0.02 and quiet + 1 or 0
        before = now
        return quiet >= 4
    end, 900)
end
--- Un studio photo clair, ou rien d'autre qu'une lampe dans le noir.
local function studio(hdr, dark)
    dbg.replay()
    dbg.new()
    T.wait(8)
    dbg.hdr(hdr ~= false)
    dbg.performance_mode(true)
    dbg.reset_look()
    if hdr ~= false and not dark then add("EnvironmentNode", "around", { surroundings = "photo_studio", strength = 1, background = 0.8, background_blur = 1, floor = "none" }) end
    add("LightNode", "lampe", { ["position.x"] = 90, ["position.y"] = 160, ["position.z"] = 200 })
    add("ShotNode", "eye", { kind = "fixed" })
    dbg.editor_camera(false)
    T.wait(3)
    dbg.shot_play("eye")
    if hdr ~= false and not dark then
        T.check("LUM-109 le studio photo est là", T.wait_until(function() return dbg.image_stats().mean > 40 end, 1200) and still(), dbg.image_stats().mean)
    end
end
local function settle(frames)
    T.ready(6)
    T.wait_until(function() return not dbg.waiting() end, 900)
    T.wait(frames or 12)
end
--- Ce que recouvre un nœud : l'image avec et sans lui, sur une grille de points. Rend ses bords (0 à 1) et la part couverte.
local function covered(name, columns, rows)
    columns, rows = columns or 96, rows or 54
    local places = {}
    for y = 1, rows do for x = 1, columns do places[#places + 1] = { (x - 0.5) / columns, (y - 0.5) / rows } end end
    local with = dbg.pixels(places)
    dbg.ui_enable(name, false)
    T.wait(4)
    local without = dbg.pixels(places)
    dbg.ui_enable(name, true)
    T.wait(4)
    local box, count, sum = { 1, 1, 0, 0 }, 0, 0
    for i, at in ipairs(places) do
        local a, b = with[i], without[i]
        if math.abs(a[1] - b[1]) + math.abs(a[2] - b[2]) + math.abs(a[3] - b[3]) > 24 then
            box = { math.min(box[1], at[1]), math.min(box[2], at[2]), math.max(box[3], at[1]), math.max(box[4], at[2]) }
            count, sum = count + 1, sum + (a[1] + a[2] + a[3]) / 3
        end
    end
    return { left = box[1], top = box[2], right = box[3], bottom = box[4], wide = math.max(box[3] - box[1], 0), high = math.max(box[4] - box[2], 0), part = count / #places, clear = count > 0 and sum / count or 0 }
end

-- ── Fichiers ────────────────────────────────────────────────────────────────

--- Agrandit `box` aux sommets de ces triangles. Les derniers, plats, ne servent qu'à élargir la boîte d'OGRE : ils ne comptent pas.
local function widen(box, data, at)
    local _, count, long = string.unpack("<I1I4I1", data, at)
    local list, size = at + 6, long ~= 0 and 4 or 2
    local vertices = list + count * size + 10                       -- le bloc des sommets et leur nombre
    vertices = vertices + string.unpack("<I4", data, vertices + 2)  -- leur description
    local each = string.unpack("<I2", data, vertices + 8)
    vertices = vertices + 16
    local seen = {}
    for i = 0, count - 1, 3 do
        local three = { string.unpack(long ~= 0 and "<I4I4I4" or "<I2I2I2", data, list + i * size) }
        for k = 1, three[1] ~= three[2] and 3 or 0 do
            if not seen[three[k]] then
                seen[three[k]] = true
                local place = { string.unpack("<fff", data, vertices + three[k] * each) }
                for axis = 1, 3 do box.low[axis], box.high[axis] = math.min(box.low[axis], place[axis]), math.max(box.high[axis], place[axis]) end
            end
        end
    end
end
--- Ce que dit un .mesh sans l'ouvrir dans la scène : triangles, matières, portée et boîte du corps, sans vis ni lentilles.
--- Nul s'il est absent ou abîmé.
local function read(name)
    local file = io.open(PACK .. name, "rb")
    if not file then return nil end
    local data = file:read("a")
    file:close()
    local at = (data:find("\n", 1, true) or 0) + 1
    if string.unpack("<I2", data, at) ~= 0x3000 then return nil end
    local out = { triangles = 0, matters = {}, reach = 0, low = { 9, 9, 9 }, high = { -9, -9, -9 } }
    at = at + 7
    while at < #data - 5 do
        local kind, size = string.unpack("<I2I4", data, at)
        if size < 6 then return nil end
        if kind == 0x4000 then
            local stop = data:find("\n", at + 6, true)
            out.matters[#out.matters + 1] = data:sub(at + 6, stop - 1)
            out.triangles = out.triangles + string.unpack("<I4", data, stop + 2) // 3
            local matter = out.matters[#out.matters]
            if matter ~= "Stage/Steel" and matter ~= "Stage/Lens" then widen(out, data, stop + 1) end
        elseif kind == 0x9000 then
            local x, y, z, a, b, c = string.unpack("<ffffff", data, at + 6)
            out.reach = math.max(-x, -y, -z, a, b, c)
        end
        at = at + size
    end
    return out
end
local function known_matters()
    local file = assert(io.open("resources/materials/scripts/bbfx_stage.material", "r"))
    local known = {}
    for name in file:read("a"):gmatch('material "(Stage/%w+)"') do known[name] = true end
    file:close()
    return known
end
--- Les fiches de la maison : celles qui portent leurs propres corps.
local function profiles()
    local out = {}
    for _, one in ipairs(light.library()) do if one.id:match("^bbfx/") or one.id:match("^ereimul/") then out[#out + 1] = one.id end end
    table.sort(out)
    return out
end
--- Le corps d'une fiche, ses cotes en mètres.
local function body(id)
    local b = light.profile(id).body
    return { base = b.base or "", yoke = b.yoke or "", head = b.head or "", yokeDrop = b.yoke_drop or 0, headDrop = b.head_drop or 0, lensDrop = b.lens_drop or 0 }
end
local function stem(id) return "stage_" .. id:match("/(.+)$"):gsub("-", "_") end

local function files()
    local known, wrong, heavy, worst = known_matters(), {}, {}, 0
    T.equal("LUM-100 seize fiches de la maison", #profiles(), 16)
    local function look(name, most)
        local it = read(name)
        if not it then wrong[#wrong + 1] = name .. " absent" return { triangles = 0, reach = 0 } end
        for _, matter in ipairs(it.matters) do if not known[matter] then wrong[#wrong + 1] = name .. " : matière « " .. matter .. " »" end end
        if it.triangles > most or it.triangles < 200 then heavy[#heavy + 1] = name .. " : " .. it.triangles end
        worst = math.max(worst, it.triangles)
        return it
    end
    local far = {}
    for _, id in ipairs(profiles()) do
        local head = look(stem(id) .. "_head.mesh", id == "ereimul/elidy-big" and 4500 or 3500)
        if HEADS[id] and math.abs(head.reach - HEADS[id]) > HEADS[id] * 0.02 then far[#far + 1] = id .. " : " .. head.reach end
        if id ~= "ereimul/pixelidy-s" then look(stem(id) .. "_base.mesh", 3000) end
    end
    T.check("LUM-101 les seize appareils ont leurs maillages et leurs matières", #wrong == 0, wrong[1])
    T.check("LUM-102 leur poids : de 200 à 3 500 triangles, 4 500 pour neuf dalles", #heavy == 0, heavy[1])
    T.check("LUM-103 leur taille est celle des vrais", #far == 0, far[1])
    wrong, heavy, far = {}, {}, {}
    for name, reach in pairs(ACCESSORIES) do
        local it = look("stage_" .. name .. ".mesh", 11000)
        if math.abs(it.reach - reach) > 0.02 + reach * 0.02 then far[#far + 1] = name .. " : " .. it.reach end
    end
    for _, name in ipairs(PEOPLE) do
        local it = look("stage_" .. name .. ".mesh", 11000)
        if it.reach < 1.5 or it.reach > 2.2 then far[#far + 1] = name .. " : " .. it.reach end
    end
    T.check("LUM-104 accessoires et personnages : présents, avec leurs matières", #wrong == 0, wrong[1])
    T.check("LUM-105 leur poids : 11 000 triangles au plus", #heavy == 0, heavy[1])
    T.check("LUM-106 leur taille, en mètres", #far == 0, far[1])
end

--- Les panneaux du fabricant, largeur, hauteur et profondeur : 2 % au plus d'écart avec ce qu'il publie.
local function published()
    for id, want in pairs(PUBLISHED) do
        local b, off = body(id), {}
        local head, yoke = read(b.head), b.yoke ~= "" and read(b.yoke) or nil
        local function span(axis) return head.high[axis] - head.low[axis] end
        local got
        if id:find("strip", 1, true) then got = { span(1), math.max(yoke.high[2], head.high[2] - b.headDrop) - math.min(yoke.low[2], head.low[2] - b.headDrop), span(3) }
        elseif id:find("big", 1, true) or id:find("wall", 1, true) then got = { span(1), span(3), span(2) }
        else got = { math.max(span(1), yoke.high[1] - yoke.low[1]), b.headDrop + head.high[3], span(2) } end
        for axis = 1, 3 do if math.abs(got[axis] * 1000 - want[axis]) > want[axis] * 0.02 then off[#off + 1] = string.format("%.1f pour %g", got[axis] * 1000, want[axis]) end end
        T.check("LUM-107 " .. id .. " : largeur, hauteur et profondeur du fabricant, à 2 %", #off == 0, table.concat(off, ", "))
    end
end

--- Chaque maillage, chargé comme un objet : faces à l'endroit, normales justes, aucune image absente.
local function shapes()
    studio()
    local list, turned, normals, broken = {}, {}, {}, {}
    for _, id in ipairs(profiles()) do for _, piece in ipairs { "_base", "_yoke", "_head" } do if read(stem(id) .. piece .. ".mesh") then list[#list + 1] = stem(id) .. piece end end end
    for name in pairs(ACCESSORIES) do list[#list + 1] = "stage_" .. name end
    for _, name in ipairs(PEOPLE) do list[#list + 1] = "stage_" .. name end
    table.sort(list)
    add("SceneObjectNode", "objet", { ["scale.x"] = METRE, ["scale.y"] = METRE, ["scale.z"] = METRE })
    for _, name in ipairs(list) do
        dbg.set_param("objet", "mesh_file", name .. ".mesh")
        local shown = T.wait_until(function() return dbg.mesh_shown("objet") == name .. ".mesh" end, 600)
        T.ready(2)
        local out, way = dbg.mesh_inside_out("objet"), dbg.mesh_normals(name .. ".mesh")
        if not shown or (dbg.node_error("objet") or "") ~= "" then broken[#broken + 1] = name .. " " .. (dbg.node_error("objet") or "") end
        if out < 0 or out > 0.002 then turned[#turned + 1] = ("%s : %.3f"):format(name, out) end
        if (way or 0) < 0.85 then normals[#normals + 1] = ("%s : %.2f"):format(name, way or -1) end
    end
    T.equal("LUM-110 soixante et onze maillages", #list, 71)
    T.check("LUM-110 tous s'ouvrent comme objets 3D", #broken == 0, broken[1])
    T.check("LUM-111 toutes les faces à l'endroit", #turned == 0, turned[1])
    T.check("LUM-112 les normales suivent la surface", #normals == 0, table.concat(normals, ", "))
    T.check("LUM-113 aucune image absente", #dbg.blank_pictures() == 0, dbg.blank_pictures()[1])
end

-- ── Corps d'un nœud d'appareils ─────────────────────────────────────────────

--- L'appareil dessiné par le nœud, puis le même monté pièce par pièce avec des objets 3D : la même image, à la même place.
local function assembled()
    local tried = { { "bbfx/beam-head", 35, 50 }, { "bbfx/wash-head", -60, 80 }, { "ereimul/elidy-s", 160, -75 }, { "bbfx/par-led", 0, 40 }, { "ereimul/pixelidy-s", 25, 60 }, { "bbfx/bar-18", 0, 55 } }
    for _, hdr in ipairs { true, false } do
        for i, one in ipairs(tried) do
            local id, pan, tilt = one[1], one[2], one[3]
            if hdr or i % 3 == 0 then
                studio(hdr)
                add("FixtureNode", "parc", { profile = id, count = 1, dimmer = 0, pan = pan, tilt = tilt, ["position.x"] = 0, ["position.y"] = 60, ["position.z"] = 0 })
                settle()
                local lamp, body = nil, body(id)
                local near = math.max((body.yokeDrop + body.headDrop + body.lensDrop) * 3, 0.16)
                eye({ near * 0.4, 3 - near * 0.1, near }, { 0, 3 - (body.yokeDrop + body.headDrop) * 0.8, 0 }, 45)
                T.wait_until(function() local l = light.lamps("parc")[1] return math.abs(l.motor_tilt - l.tilt) < 0.01 and math.abs(l.motor_pan - l.pan) < 0.01 end, 400)
                settle(20)
                lamp = light.lamps("parc")[1]
                local one_draw = dbg.image_stats()
                local label = id .. (hdr and "" or ", rendu classique")
                keep(label .. " groupé")
                dbg.ui_enable("parc", false)
                T.wait(6)
                local empty = dbg.image_stats()
                T.check("LUM-120 " .. label .. " se voit", gap(one_draw, empty) > 1, gap(one_draw, empty))
                local place = lamp.place
                local function under(drop) return { x = place.x, y = place.y - drop * METRE, z = place.z } end
                if body.base ~= "" then thing("embase", body.base, under(0)) end
                if body.yoke ~= "" then thing("lyre", body.yoke, under(body.yokeDrop), { 0, lamp.motor_pan }) end
                thing("tete", body.head, under(body.yokeDrop + body.headDrop), { -lamp.motor_tilt, lamp.motor_pan })
                settle(20)
                local pieces = dbg.image_stats()
                keep(label .. " monté")
                local mean, most = gap(one_draw, pieces)
                T.check("LUM-121 " .. label .. " : la même image que ses pièces montées une à une", mean < 0.6 and most < 9, ("%.2f en moyenne, %.1f au pire"):format(mean, most))
                T.check("LUM-122 " .. label .. " sans erreur", #dbg.frame_errors() == 0 and (dbg.node_error("parc") or "") == "", dbg.frame_errors()[1] or dbg.node_error("parc"))
            end
        end
    end
end

--- Ce qui ne se montre que dans certaines poses : le collier d'un appareil posé au sol, le bas de l'étrier d'une dalle à plat.
local function poses()
    studio()
    add("FixtureNode", "parc", { profile = "ereimul/elidy-s", count = 1, dimmer = 0, ["position.x"] = 0, ["position.y"] = 40, ["position.z"] = 0 })
    settle()
    eye({ 0, 1.8, 1.6 }, { 0, 1.8, 0 }, 45)
    settle(20)
    local hung = covered("parc")
    keep("dalle vers le bas")
    set("parc", { facing = "front" })
    settle(20)
    local front = covered("parc")
    keep("dalle de face")
    T.check("LUM-125 la dalle de face laisse voir au travers", front.part > 0.015 and front.part < front.wide * front.high * 0.75, ("%.3f de %.3f"):format(front.part, front.wide * front.high))
    T.check("LUM-125 bien plus haute de face qu'à plat", front.high > hung.high * 1.2, front.high .. " / " .. hung.high)
    set("parc", { facing = "up", ["position.y"] = 30 })
    settle(20)
    local ground = covered("parc")
    keep("dalle au sol")
    -- Couché comme sous son pont : seul le collier fait la différence de hauteur.
    T.check("LUM-126 posé au sol : plus de collier", ground.high < hung.high * 0.95, ground.high .. " / " .. hung.high)
    set("parc", { profile = "bbfx/beam-head", facing = "down", ["position.y"] = 50 })
    settle(20)
    T.check("LUM-127 un autre modèle prend sa place", covered("parc").part > 0.01)
    dbg.ui_enable("parc", false)
    T.wait(4)
    local none = dbg.image_stats()
    dbg.ui_enable("parc", true)
    T.wait(6)
    T.check("LUM-128 un nœud éteint ne montre rien, rallumé il revient", gap(none, dbg.image_stats()) > 0.5)
end

--- L'ombre du parc au sol, sous une lampe de scène.
local function shadows()
    studio(true, true)
    set("lampe", { light_type = "spot", ["position.x"] = 0, ["position.y"] = 200, ["position.z"] = 10, angle = 70, shadow = "true", power = 3 })
    thing("sol", "stage_floor.mesh")
    add("FixtureNode", "parc", { profile = "ereimul/elidy-big", count = 3, dimmer = 0, spacing = 1.4, ["position.y"] = 60 })
    settle()
    eye({ 0, 1.6, 5.5 }, { 0, 0.4, 0 }, 50)
    settle(30)
    local places = {}
    for y = 1, 12 do for x = 1, 40 do places[#places + 1] = { 0.2 + 0.6 * x / 41, 0.55 + 0.4 * y / 13 } end end
    local with = dbg.pixels(places)
    keep("ombres")
    dbg.ui_enable("parc", false)
    T.wait(8)
    local without = dbg.pixels(places)
    local darker = 0
    for i = 1, #places do if with[i][1] < without[i][1] - 12 then darker = darker + 1 end end
    T.check("LUM-129 les corps font de l'ombre", darker > 5, darker .. " points sur " .. #places)
end

-- ── Structure ───────────────────────────────────────────────────────────────

local SHAPES = { "bridge", "arch", "circle", "mast", "grid", "frame" }

local function structure()
    for _, hdr in ipairs { true, false } do
        studio(hdr)
        add("TrussNode", "pont", { ["position.y"] = 60, length = 6, height = 3, depth = 4 })
        eye({ 0, 4, 11 }, { 0, 3.3, 0 }, 50)
        settle(20)
        for _, shape in ipairs(SHAPES) do
            for _, section in ipairs(hdr and { "square", "triangle", "ladder" } or { "square" }) do
                set("pont", { shape = shape, section = section })
                T.wait(hdr and section == "square" and 14 or 6)
                local it = covered("pont", 640, 180)         -- un point de mesure par largeur de tube, au moins
                if section == "square" or section == "triangle" and shape == "bridge" then keep("structure " .. shape .. " " .. section .. (hdr and "" or " classique")) end
                T.check("LUM-130 " .. shape .. ", " .. section .. (hdr and "" or ", rendu classique") .. " se voit, éclairée", it.part > 0.0015 and it.clear > 25 and (dbg.node_error("pont") or "") == "",
                    ("%.4f, clarté %.0f %s"):format(it.part, it.clear, dbg.node_error("pont") or ""))
            end
        end
    end
    T.check("LUM-131 aucune erreur d'image", #dbg.frame_errors() == 0, dbg.frame_errors()[1])
end

local function sizes()
    studio()
    add("TrussNode", "pont", { ["position.y"] = 0, length = 4 })
    eye({ 0, 0, 12 }, { 0, 0, 0 }, 50)
    settle(20)
    local four = covered("pont", 320, 40)
    set("pont", { length = 8 }) T.wait(6)
    local eight = covered("pont", 320, 40)
    T.near("LUM-132 huit mètres : deux fois quatre", eight.wide / four.wide, 2, 0.03)
    set("pont", { shape = "frame", length = 6, height = 3 }) T.wait(6)
    -- Au pixel près dans chaque sens : un tube n'a que quelques pixels de large.
    local across, down = dbg.render_size()
    across, down = math.floor(across), math.floor(down)
    local frame = covered("pont", 48, down)
    frame.wide = covered("pont", across, 36).wide
    T.near("LUM-133 un cadre de 6 m sur 3", frame.wide * across / (frame.high * down), 2, 0.03)
    T.near("LUM-133 autour de son milieu", (frame.top + frame.bottom) / 2, 0.5, 0.01)
    set("pont", { shape = "mast", height = 3 }) T.wait(6)
    local mast = covered("pont", 320, 180)
    T.check("LUM-134 un mât est posé au sol", math.abs(mast.bottom - 0.5) < 0.02 and mast.top < 0.3, mast.top .. " à " .. mast.bottom)
    set("pont", { shape = "arch", length = 6, height = 3 }) T.wait(6)
    local arch = covered("pont", 320, 180)
    T.check("LUM-134 une arche aussi", math.abs(arch.bottom - 0.5) < 0.02 and math.abs(arch.wide - frame.wide) < 0.03, arch.bottom .. " " .. arch.wide)
    set("pont", { shape = "bridge", length = 8, bend = 1 }) T.wait(6)
    local bent = covered("pont", 320, 180)
    T.check("LUM-135 un pont cintré monte en son milieu", bent.top < eight.top - 0.05 and bent.high > 0.1, bent.top .. " au lieu de " .. eight.top)
    set("pont", { bend = 0, ["rotation.z"] = 90 }) T.wait(6)
    local stood = covered("pont", 320, 180)
    T.check("LUM-136 la rotation tourne tout", stood.high > stood.wide * 3, stood.wide .. " × " .. stood.high)
    set("pont", { ["rotation.z"] = 0, finish = "black" }) T.wait(8)
    local black = covered("pont", 320, 40)
    T.check("LUM-137 noire, elle est plus sombre", black.clear < eight.clear * 0.6, black.clear .. " au lieu de " .. eight.clear)
end

--- De loin, les tubes d'un treillis sont plus fins qu'un point : ils restent des traits réguliers, sans pointillés qui
--- fourmillent. La caméra glisse de moins d'un point d'image : la clarté de chaque travée ne doit pas sauter.
local function distant()
    studio()
    dbg.picture_size("720p")
    add("TrussNode", "pont", { ["position.y"] = 60, length = 10 })
    dbg.set("around", "background", 0)
    settle(20)
    local rows, columns, bays, away = 14, 280, 14, 50
    local places = {}
    for y = 1, rows do for x = 1, columns do places[#places + 1] = { 0.5 + (x - columns / 2 - 0.5) / 1280, 0.5 + (y - rows / 2 - 0.5) / 720 } end end
    local point = 2 * away * math.tan(math.rad(12.5)) / 720               -- la largeur d'un point, en mètres
    local seen = {}
    for step = 0, 9 do
        eye({ step * 0.1 * point, 3, away }, { step * 0.1 * point, 3, 0 }, 25)
        T.wait(4)
        if step == 0 then T.wait(10) keep("structure de loin") end
        local sums = {}
        for i, c in ipairs((dbg.pixels(places))) do
            local bay = ((i - 1) % columns) * bays // columns + 1
            for part = 1, 3 do sums[bay] = (sums[bay] or 0) + (c[part] / 255) ^ 2.2 end
        end
        seen[step + 1] = sums
    end
    local jump = 0
    for step = 2, #seen do for bay = 1, bays do jump = jump + math.abs(seen[step][bay] / seen[step - 1][bay] - 1) / bays / (#seen - 1) end end
    T.check("LUM-138 vu de loin, un pont ne fourmille pas quand la caméra glisse", seen[1][1] > 0 and jump < 0.018, ("%.2f %% de clarté par dixième de point"):format(jump * 100))
end

--- Une cote qui ne sert pas à la forme choisie ne change rien, et la place du nœud guide ce qui s'y relie.
local function guides()
    studio()
    add("TrussNode", "pont", { ["position.x"] = 60, ["position.y"] = 80, ["position.z"] = -40, length = 5 })
    eye({ 3, 4, 6 }, { 3, 4, -2 }, 60)
    settle(20)
    local function changed(values, back)
        local before = dbg.image_stats()
        set("pont", values) T.wait(6)
        local mean = gap(before, dbg.image_stats())
        set("pont", back) T.wait(6)
        return mean
    end
    local idle = changed({ height = 2, depth = 2, arc = 90 }, { height = 5, depth = 6, arc = 360 })
    T.check("LUM-140 un pont ignore hauteur, profondeur et part de cercle", idle < 0.02, idle)
    local used = changed({ length = 3 }, { length = 5 })
    T.check("LUM-140 sa longueur le change", used > 0.05, used)
    set("pont", { shape = "bridge" })
    add("FixtureNode", "parc", { profile = "bbfx/beam-head", count = 1, ["position.x"] = 0, ["position.y"] = 120, ["position.z"] = 0 })
    dbg.link("pont", "entity", "parc", "target")
    T.wait(120)
    local beam = light.output("parc").beams[1]
    local x, y, z = 60 - beam.place.x, 80 - beam.place.y, -40 - beam.place.z
    local length = math.sqrt(x * x + y * y + z * z)
    T.check("LUM-141 un appareil relié vise la structure", (x * beam.way.x + y * beam.way.y + z * beam.way.z) / length > 0.999, ("%.4f"):format((x * beam.way.x + y * beam.way.y + z * beam.way.z) / length))
    T.graph_is_sound("LUM-142 le graphe est sain")
    dbg.delete("pont")
    T.wait(6)
    T.check("LUM-143 supprimée, elle ne laisse ni erreur ni image", not T.exists("pont") and #dbg.frame_errors() == 0, dbg.frame_errors()[1])
end

-- ── Coût ────────────────────────────────────────────────────────────────────

--- La même fiche sans ses maillages : ce que coûte le nœud quand il n'a pas de corps à placer.
local function naked(id)
    local folder, name = USER .. "/documents/fixtures/essai", id:match("/(.+)$")
    T.make_folder(folder)
    local file = assert(io.open("resources/fixtures/" .. id .. ".json", "rb"))
    local text = file:read("a"):gsub('"base"%s*:%s*"[^"]*",%s*', ""):gsub('"yoke"%s*:%s*"[^"]*",%s*', ""):gsub('"head"%s*:%s*"[^"]*",%s*', ""):gsub('"id"%s*:%s*"[^"]*"', '"id": "essai/nu-' .. name .. '"', 1)
    file:close()
    file = assert(io.open(folder .. "/nu-" .. name .. ".json", "wb"))
    file:write(text)
    file:close()
    return "essai/nu-" .. name
end

local function cost()
    local models, bare = { "bbfx/beam-head", "ereimul/elidy-s", "bbfx/spot-head", "bbfx/wash-head" }, {}
    for i, id in ipairs(models) do bare[i] = naked(id) end
    studio()
    for i, id in ipairs(models) do
        add("FixtureNode", "p" .. i, { profile = id, count = 125, layout = "grid", spacing = 1, dimmer = 0, ["position.y"] = 160, ["position.z"] = -100 * i, figure = "circle" })
    end
    eye({ 0, 3, 14 }, { 0, 6, -12 }, 60)
    settle(60)
    keep("500 corps")
    local all = 0
    for i = 1, 4 do all = all + #light.lamps("p" .. i) end
    T.equal("LUM-150 cinq cents appareils qui bougent", all, 500)
    --- Les quatre nœuds entiers : trois mesures, la meilleure.
    local function measured()
        dbg.perf_detail(true)
        local best, gpu, lines = 1e9, 1e9, 0
        for _ = 1, 3 do
            dbg.perf_clear()
            T.wait(90)
            local sum, card = 0, 0
            lines = 0
            for _, line in ipairs(dbg.perf_report().lines) do if line.kind == "node" and line.name:match("^p%d$") then sum, card, lines = sum + line.cpu, card + line.gpu, lines + 1 end end
            best, gpu = math.min(best, sum), math.min(gpu, card)
        end
        dbg.perf_detail(false)
        return best, gpu, lines
    end
    local whole, card, lines = measured()
    T.check("LUM-151 les quatre nœuds sont mesurés", lines == 4 and whole > 0, lines .. " lignes, " .. whole .. " ms")
    local problem = ""
    for i, id in ipairs(bare) do set("p" .. i, { profile = id }) T.wait(4) problem = problem .. (dbg.node_error("p" .. i) or "") end
    settle(40)
    keep("500 sans corps")
    T.check("LUM-151 les mêmes, sans corps", problem == "", problem)
    local alone = measured()
    print(("MESURE: 500 appareils qui bougent, %.3f ms de calcul par image dont %.3f pour les corps, %.3f ms de carte"):format(whole, whole - alone, card))
    T.timed("LUM-152 placer 500 corps : moins de 1 ms de calcul", whole - alone < 1, (whole - alone) .. " ms")
end

return function()
    light = dbg.light
    T.parts({
        { "files", files }, { "published", published }, { "shapes", shapes }, { "assembled", assembled }, { "poses", poses }, { "shadows", shadows }, { "structure", structure }, { "sizes", sizes }, { "distant", distant }, { "guides", guides },
        { "cost", cost, timed = true },
    })()
    dbg.hdr(true)
    dbg.performance_mode(false)
    dbg.editor_camera(true)
end
