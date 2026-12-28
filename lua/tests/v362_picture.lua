-- v362_picture.lua — l'image calculée a sa propre taille (OBJ-362-101 à 104)
local T = require 'tests.harness'

local function size() local w, h = dbg.render_size(); return ("%dx%d"):format(w, h) end
local function shown(want) return function() return size() == want end end
local function becomes(name, want) T.wait_until(shown(want), 120); T.equal(name, size(), want) end

local function sizes()
    dbg.new(); T.wait(6)
    dbg.window_size(1000, 700); T.wait(6)
    T.equal("SIZ-001 automatique d'office", dbg.picture_size(), "auto")
    becomes("SIZ-002 sans sortie, l'image suit la fenêtre", "1000x700")

    local id = dbg.output_add(1920, 1080); T.wait(8)
    becomes("SIZ-003 une sortie 1080p donne une image 1080p, fenêtre petite", "1920x1080")
    T.equal("SIZ-004 cette sortie montre alors l'image point pour point", #dbg.soft_outputs(), 0)
    dbg.window_size(1100, 640); T.wait(6)
    becomes("SIZ-005 changer la fenêtre n'y change rien", "1920x1080")
    dbg.window_size(1000, 700); T.wait(6)

    dbg.picture_size("window")
    becomes("SIZ-006 comme la fenêtre, sortie ouverte ou non", "1000x700")
    local soft = dbg.soft_outputs()
    T.check("SIZ-007 la sortie plus fine que l'image est nommée, avec les deux tailles",
        #soft == 1 and soft[1].id == id and soft[1].output[1] == 1920 and soft[1].output[2] == 1080 and soft[1].picture[1] == 1000 and soft[1].picture[2] < 700,
        soft[1] and ("%d : %dx%d pour %dx%d"):format(soft[1].id, soft[1].picture[1], soft[1].picture[2], soft[1].output[1], soft[1].output[2]))
    dbg.picture_size("auto")

    for _, one in ipairs({
        { "SIZ-008 une sortie 4K garde une image 1080p", 3840, 2160, "1920x1080", 1 },
        { "SIZ-009 une sortie debout garde sa forme", 1080, 1920, "1080x1920", 0 },
        { "SIZ-010 une sortie 16:10 passe sous 1080 lignes", 1920, 1200, "1728x1080", 1 },
        { "SIZ-011 une petite sortie ne rend pas la vue plus floue", 320, 180, "1000x700", 0 },
    }) do
        dbg.output_size(id, one[2], one[3]); T.wait(4)
        becomes(one[1], one[4])
        T.equal(one[1] .. ", et dit ce qu'il faut", #dbg.soft_outputs(), one[5])
    end

    dbg.output_size(id, 3840, 2160); T.wait(4)
    for _, one in ipairs({ { "720p", "1280x720" }, { "1080p", "1920x1080" }, { "1440p", "2560x1440" }, { "4K", "3840x2160" } }) do
        dbg.picture_size(one[1])
        becomes("SIZ-012 " .. one[1] .. " donne cette taille exacte", one[2])
    end
    T.equal("SIZ-013 une image 4K suffit à une sortie 4K", #dbg.soft_outputs(), 0)
    local kept = dbg.image_stats()
    T.check("SIZ-014 l'image 4K se dessine", kept ~= nil)

    dbg.setting("viewportScale", 0.5)
    dbg.picture_size("720p")
    becomes("SIZ-015 Render scale ne change pas une taille choisie", "1280x720")
    dbg.picture_size("auto")
    becomes("SIZ-016 mais divise la taille automatique", "960x540")
    dbg.setting("viewportScale", 1)

    dbg.output_remove(id); T.wait(6)
    becomes("SIZ-017 la sortie fermée, l'image reprend la taille de la fenêtre", "1000x700")
    T.check("SIZ-018 un nom inconnu est refusé", not pcall(dbg.picture_size, "8K") and dbg.picture_size() == "auto")
end

-- Un clic, un dépôt et une poignée tombent juste quand l'image n'a pas la forme de la fenêtre.
local function mouse()
    dbg.new(); T.wait(6)
    dbg.editor_camera(true)
    for _, name in ipairs({ "gauche", "droite", "bloc" }) do dbg.create("SceneObjectNode", name, { mesh_file = "cube.mesh" }) end
    dbg.create("LightNode", "lampe"); T.wait(6)
    for _, form in ipairs({ { 900, 900, "4K" }, { 1500, 700, "720p" } }) do
        local label = (" (fenêtre %d x %d, image %s)"):format(form[1], form[2], form[3])
        dbg.window_size(form[1], form[2]); dbg.picture_size(form[3]); T.wait(12)
        local x0, y0, x1, y1 = dbg.view_rect()
        local across = dbg.on_view(1, 0, 0) - dbg.on_view(-1, 0, 0)
        local reach = 0.32 * (x1 - x0) / (across / 2)
        for _, one in ipairs({ { "gauche", -reach }, { "droite", reach }, { "bloc", 0 } }) do
            dbg.set(one[1], "position.x", one[2])
            for _, axis in ipairs({ "x", "y", "z" }) do dbg.set(one[1], "scale." .. axis, reach / 600) end
        end
        T.wait(4)
        for _, name in ipairs({ "gauche", "droite" }) do
            dbg.select(""); T.wait(2)
            local x, y = dbg.on_view(dbg.get(name, "position.x"), 0, 0)
            dbg.mouse(x, y, false); T.wait(3); dbg.mouse(x, y, true); T.wait(1); dbg.mouse(x, y, false); T.wait(3)
            T.equal("SIZ-020 un clic choisit l'objet " .. name .. label, dbg.selected(), name)
        end
        for _, part in ipairs({ { 0.2, 0.85 }, { 0.8, 0.1 }, { 0.5, 0.5 } }) do
            local x, y = x0 + part[1] * (x1 - x0), y0 + part[2] * (y1 - y0)
            local sx, sy = dbg.on_view(dbg.drop_place(x, y))
            T.check("SIZ-021 un dépôt arrive sous la souris" .. label, math.abs(sx - x) < 2 and math.abs(sy - y) < 2, ("%.2f %.2f"):format(sx - x, sy - y))
        end
        -- La flèche rouge se saisit là où on la voit, et l'objet va du côté de la souris, sur son axe seulement.
        dbg.select("bloc"); T.wait(3)
        local eye = dbg.ui_state()
        local radius = 0.1 * math.sqrt(eye.eye_x ^ 2 + eye.eye_y ^ 2 + eye.eye_z ^ 2)
        local x, y = dbg.on_view(radius * 0.7, 0, 0)
        dbg.mouse(x, y, false); T.wait(3); dbg.mouse(x, y, true); T.wait(2)
        for i = 1, 10 do dbg.mouse(x + 4 * i, y, true); T.wait(1) end
        dbg.mouse(x + 40, y, false); T.wait(3)
        local moved = dbg.handle_offset("bloc")
        local went = dbg.on_view(moved.x, 0, 0) - dbg.on_view(0, 0, 0)
        T.check("SIZ-022 une poignée se saisit sous la souris" .. label, went > 20 and went < 60 and math.abs(moved.y) + math.abs(moved.z) < 1e-3, went)
        dbg.undo(); T.wait(3)
    end
    dbg.picture_size("auto")
    dbg.window_size(1400, 900); T.wait(6)
    dbg.new(); T.wait(4)
end

-- Une image GIF de deux vues d'un point, un dixième de seconde chacune.
local function animated()
    local view = "\x21\xF9\x04\x00\x0A\x00\x00\x00\x2C\x00\x00\x00\x00\x01\x00\x01\x00\x00\x02\x02%s\x01\x00"
    local whole = "GIF89a\x01\x00\x01\x00\x80\x00\x00\xFF\xFF\xFF\x00\x00\x00" .. view:format("\x44") .. view:format("\x4C") .. "\x3B"
    for _, one in ipairs({ { "GIF-001 les deux vues sont lues", "deux_vues.gif", whole, 2 }, { "GIF-002 un fichier vide est refusé, sans arrêt", "vide.gif", "", 0 },
                           { "GIF-003 un fichier qui n'est pas une image aussi", "faux.gif", "du texte", 0 } }) do
        local file = assert(io.open(T.tmp(one[2]), "wb")); file:write(one[3]); file:close()
        local got = bbfx.sequences.loadGif(T.tmp(one[2]))
        T.equal(one[1], got.frameCount(), one[4])
        got.release()
    end
    T.equal("GIF-004 un dossier n'est pas lu comme une image", bbfx.sequences.loadGif("lua").frameCount(), 0)
end

return function() sizes(); mouse(); animated() end
