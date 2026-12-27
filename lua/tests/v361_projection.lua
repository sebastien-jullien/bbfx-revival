-- v361_projection.lua — ce qu'un projecteur montre : l'image sans déformation, et la bonne partie pour une zone
--
-- L'image est un dégradé : le rouge monte de gauche à droite, le vert de haut en bas. Une sortie qui a la
-- forme de l'image sert de référence ; les autres se comparent à elle, quels que soient les effets de couleur.
local T = require 'tests.harness'

local function read(path) local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return text end

local SIDE = 256
local function gradient(path)
    local rows = {}
    for y = SIDE - 1, 0, -1 do   -- un BMP commence par le bas
        local row = {}
        for x = 0, SIDE - 1 do row[#row + 1] = string.char(40, y, x) end
        rows[#rows + 1] = table.concat(row)
    end
    local pixels = table.concat(rows)
    local f = assert(io.open(path, "wb"))
    f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, SIDE, SIDE, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    f:close()
end

return function()
    dbg.new(); T.wait(6)
    local picture = T.tmp("degrade.bmp")
    gradient(picture)
    local material = bbfx.texturedMaterial(bbfx.images.load(picture).getTextureName())
    dbg.create("FullscreenOverlayNode", "fond"); T.wait(4)
    dbg.set_param("fond", "material", material); T.wait(10)
    local image = dbg.image_stats()
    local shape = image.width / image.height

    local whole = dbg.output_add(math.floor(240 * shape + 0.5), 240)
    local square = dbg.output_add(300, 300)
    local wide = dbg.output_add(800, 200); T.wait(8)
    local function color(id, x, y) local r, g = dbg.output_color(id, x, y); return { r, g } end
    local function same(id, a, b)
        local d = math.max(math.abs(a[1] - b[1]), math.abs(a[2] - b[2]))
        return T.check(id, a[1] >= 0 and d <= 6, string.format("%d,%d au lieu de %d,%d", a[1], a[2], b[1], b[2]))
    end

    local left, right, top, bottom = color(whole, 0, 0.5), color(whole, 1, 0.5), color(whole, 0.5, 0), color(whole, 0.5, 1)
    T.check("PRJ-001 la référence montre l'image entière, à l'endroit", right[1] - left[1] > 150 and bottom[2] - top[2] > 150,
        string.format("rouge %d à %d, vert %d à %d", left[1], right[1], top[2], bottom[2]))

    -- Un carré garde toute la hauteur et coupe les côtés.
    local cut = (1 - 1 / shape) / 2
    for i, x in ipairs({ 0.02, 0.5, 0.98 }) do
        same("PRJ-01" .. i .. " sortie carrée, à " .. x * 100 .. " % de la largeur", color(square, x, 0.5), color(whole, cut + x * (1 - 2 * cut), 0.5))
    end
    same("PRJ-014 sortie carrée, tout en haut", color(square, 0.5, 0.02), color(whole, 0.5, 0.02))
    -- Une bande large garde toute la largeur et coupe le haut et le bas.
    local kept = shape / 4
    for i, y in ipairs({ 0.02, 0.5, 0.98 }) do
        same("PRJ-02" .. i .. " bande large, à " .. y * 100 .. " % de la hauteur", color(wide, 0.5, y), color(whole, 0.5, (1 - kept) / 2 + y * kept))
    end
    same("PRJ-024 bande large, tout à gauche", color(wide, 0.01, 0.5), color(whole, 0.01, 0.5))

    -- La zone posée en haut à gauche du plan projette le haut à gauche de l'image, et elle remplit la sortie.
    local zone = dbg.zone_add("haut", 0, 0, 0.5, 0.25)
    dbg.zone_assign(zone, square); T.wait(6)
    same("PRJ-030 zone : son coin du haut", color(square, 0.02, 0.02), color(whole, 0.01, 0.005))
    same("PRJ-031 zone : son coin du bas", color(square, 0.98, 0.98), color(whole, 0.49, 0.245))

    -- Un projet d'avant la 3.6.1 comptait depuis le bas : il garde l'image qu'il projetait.
    local file = T.tmp("zones.bbfx-project")
    dbg.save(file)
    local text = read(file)
    local fresh = bbfx.json.decode(text).extra.surfaceMap
    T.check("PRJ-040 le fichier dit d'où il compte", fresh.origin == "top" and fresh.zones[1].y == 0, fresh.origin)
    local old, count = text:gsub('%s*"origin"%s*:%s*"top"%s*,', "", 1)
    local f = assert(io.open(file, "wb")); f:write(old); f:close()
    dbg.new(); T.wait(6)
    dbg.load(file); T.wait(12); dbg.save(file)
    local moved = bbfx.json.decode(read(file)).extra.surfaceMap.zones[1]
    T.check("PRJ-041 ancien projet : la même image, à sa vraie place sur le plan", count == 1 and math.abs(moved.y - 0.75) < 1e-4, moved.y)
    dbg.new(); T.wait(6)
end
