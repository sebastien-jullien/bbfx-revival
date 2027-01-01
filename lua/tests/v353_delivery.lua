-- v353_delivery.lua — export, prises, réglages, jeton (EPIC-260 à 262)
local T = require 'tests.harness'

local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local s = f:read("a"); f:close(); return s end
local function image(folder, i) return read(string.format("%s/frame_%06d.png", folder, i)) end
local function png_size(bytes) return string.unpack(">I4I4", bytes, 17) end
local count = 0
local function folder() count = count + 1; return dbg.user_folder("exports") .. "/essai_" .. os.time() .. "_" .. count end

local function clock()
    dbg.new(); T.wait(6)
    dbg.create("LFONode", "onde"); T.wait(3)
    dbg.set("onde", "frequency", 1); dbg.set("onde", "amplitude", 1)
    local place = folder()
    local before = dbg.get("time", "total")
    T.check("DLV-001 l'export démarre", dbg.export_start(place, 160, 90, 60, 10), dbg.export_error())
    -- L'export rejoue d'abord ce qui précède, sans l'écrire ; ensuite, une image du programme = une image exportée.
    T.wait_until(function() return dbg.export_frames() > 0 or not dbg.exporting() end, 1000)
    local rises, frames, last, reached = 0, 0, dbg.get("onde", "out"), before
    while dbg.exporting() and frames < 2000 do
        T.wait(1)
        frames = frames + 1
        local value = dbg.get("onde", "out")
        if last <= 0 and value > 0 then rises = rises + 1 end
        last = value
        reached = math.max(reached, dbg.get("time", "total"))
    end
    T.equal("DLV-002 10 s à 60 images/s : 600 images", dbg.export_frames(), 600)
    T.near("DLV-003 et dix secondes de spectacle", reached - before, 10, 0.05)
    T.near("DLV-019 puis le show revient où il était", dbg.get("time", "total"), before, 0.1)
    T.near("DLV-004 dix périodes d'une onde à 1 Hz", rises, 9.5, 0.5)     -- 9 ou 10 selon le point de l'onde où commence le compte
    T.check("DLV-005 toutes les images sont écrites", image(place, 1) and image(place, 600) and not image(place, 601))
    local w, h = png_size(image(place, 600))
    T.check("DLV-006 à la taille demandée", w == 160 and h == 90, w .. "x" .. h)
    T.wait(4)
    w, h = dbg.render_size()
    T.check("DLV-007 puis la vue reprend sa taille", w > 160 and h > 90, w .. "x" .. h)
    local dt = dbg.get("time", "dt"); T.wait(1)
    T.check("DLV-008 et le temps réel revient", dbg.get("time", "dt") ~= dt or math.abs(dt - 1 / 60) > 1e-6, dt)
    T.check("DLV-009 un export n'en écrase jamais un autre", not dbg.export_start(place, 160, 90, 60, 1) and dbg.export_error() ~= "")
end

local function films()
    dbg.new(); T.wait(6)
    dbg.create_with_param("TheoraClipNode", "film", "filename", "resources/video/bombe.ogg"); T.wait(1); T.ready(9)
    dbg.create("FullscreenOverlayNode", "ecran"); T.wait(3)
    dbg.link("film", "material_ready", "ecran", "material_source"); T.wait(6)
    local length, total = dbg.video_duration("film"), dbg.video_total_frames("film")
    local place, start = folder(), dbg.get("time", "total")
    dbg.export_start(place, 160, 90, 25, 3)
    T.wait_until(function() return not dbg.exporting() end, 6000)
    T.equal("DLV-020 trois secondes à 25 images/s", dbg.export_frames(), 75)
    local expected = (start + 3) % length       -- à l'export, une vidéo suit le temps du show : deux exports sont identiques
    local gap = math.abs(dbg.video_time("film") - expected); gap = math.min(gap, length - gap)
    T.check("DLV-021 la vidéo est au temps du show", gap < 0.09, gap)
    local wanted = math.floor(expected / length * total)
    local shown = dbg.video_blitted_index("film")
    local off = math.abs(shown - wanted); off = math.min(off, total - off)
    T.check("DLV-022 la dernière image vidéo est la bonne", off <= 2, shown .. " au lieu de " .. wanted)
    T.check("DLV-023 elle bouge d'une image à l'autre", image(place, 40) ~= image(place, 70))
end

local function interrupted()
    dbg.new(); T.wait(6)
    local place = folder()
    dbg.export_start(place, 160, 90, 60, 10)
    T.wait_until(function() return dbg.export_frames() >= 10 end, 1000)
    dbg.export_stop(); T.wait(2)
    T.check("DLV-040 arrêté en route", not dbg.exporting() and dbg.export_frames() > 0 and dbg.export_frames() < 600, dbg.export_frames())
    T.check("DLV-041 ce qui est fait est gardé", image(place, dbg.export_frames()) ~= nil)
    -- Un fichier porte déjà ce nom : le dossier ne peut pas être créé.
    local refused = dbg.export_start(place .. "/frame_000001.png", 160, 90, 60, 1)
    T.check("DLV-042 dossier impossible : refusé et annoncé", not refused and dbg.export_error() ~= "")
end

-- Scène vide : tout ce qui dépasse du fond est un repère de l'éditeur.
local function editor_aids()
    dbg.new(); T.wait(6)
    T.check("DLV-045 la grille se voit en travaillant", dbg.image_stats().busy > 0.005, dbg.image_stats().busy)
    dbg.performance_mode(true); T.wait(4)
    T.equal("DLV-046 mais pas en spectacle", dbg.image_stats().busy, 0)
    dbg.performance_mode(false); T.wait(4)
    dbg.hdr(false); T.wait(4)      -- sans le grain fin du rendu HDR, une image vide est un aplat
    local place = folder()
    dbg.export_start(place, 320, 180, 25, 1)
    while dbg.exporting() do T.wait(1) end
    T.wait(4)
    local bytes = image(place, 3)
    T.check("DLV-047 ni dans un export", bytes and #bytes < 1500, bytes and #bytes)
    dbg.hdr(true); T.wait(4)
    local id = dbg.output_add(320, 180); T.wait(8)
    T.check("DLV-048 la vue de travail garde la grille quand une sortie est ouverte", dbg.image_stats().busy > 0.005)
    dbg.output_remove(id); T.wait(4)
    T.check("DLV-049 et après sa fermeture", dbg.image_stats().busy > 0.005)
end

-- Un effet d'image se voit dans les images exportées.
local function image_effect()
    dbg.new(); T.wait(6)
    dbg.create("SceneObjectNode", "objet"); T.wait(3); dbg.set_param("objet", "mesh_file", "cube.mesh"); T.wait(6)
    local function third()
        local place = folder()
        dbg.seek(0)                                    -- le grain fin de l'image suit le temps du show
        dbg.export_start(place, 320, 180, 25, 1)
        while dbg.exporting() do T.wait(1) end
        T.wait(4)
        return image(place, 3)
    end
    local plain = third()
    T.check("DLV-055 le même export donne la même image", plain ~= nil and plain == third())
    dbg.create("PostProcessNode", "effet"); T.wait(3); dbg.set_param("effet", "compositor", "Pixelate"); T.wait(6)
    local seen = third()
    T.check("DLV-056 avec un effet, l'image exportée change", seen and seen ~= plain)
    dbg.ui_enable("effet", false); T.wait(4)
    T.check("DLV-057 effet éteint, elle redevient la même", third() == plain)
end

local function takes()
    local where, before = dbg.user_folder("recordings"), nil
    local function list() local s = {}; for _, f in ipairs(dbg.list_files(where, ".bbfx-session")) do s[f] = true end; return s end
    local function size(t) local n = 0; for _ in pairs(t) do n = n + 1 end; return n end
    before = size(list())
    local beside = read("session.bbfx-session")   -- une ancienne prise peut être restée là
    for _ = 1, 2 do dbg.record_start(); T.wait(4); dbg.press("K"); T.wait(4); dbg.record_stop(); T.wait(2) end
    T.equal("DLV-050 deux prises, deux fichiers", size(list()) - before, 2)
    T.check("DLV-051 rien à côté du programme", read("session.bbfx-session") == beside)
end

local function settings()
    dbg.new(); T.wait(6)
    local w, h = dbg.render_size()
    dbg.setting("viewportScale", 0.5); T.wait(4)
    local w2, h2 = dbg.render_size()
    T.check("DLV-060 échelle du rendu", math.abs(w2 * 2 - w) <= 2 and math.abs(h2 * 2 - h) <= 2, w2 .. "x" .. h2 .. " pour " .. w .. "x" .. h)
    dbg.setting("viewportScale", 1)
    dbg.setting("defaultBPM", 97); dbg.new(); T.wait(4)
    T.near("DLV-061 tempo d'un nouveau projet", dbg.get("time", "bpm"), 97, 0.01)
    dbg.setting("defaultBPM", 120)
    -- Jeton : illisible dans le fichier, relu par ce compte, ancienne écriture comprise.
    local token = "gho_essai_0123456789"
    local stored = bbfx.github.encodeToken(token)
    if T.linux and stored == "" then
        T.check("DLV-070 sans trousseau, le jeton n'est pas gardé", true)
    else
        T.check("DLV-070 le jeton est chiffré par le système", stored:sub(1, 6) == T.vault and not stored:find("essai", 1, true))
        T.equal("DLV-071 et relu tel quel", bbfx.github.decodeToken(stored), token)
        T.check("DLV-072 deux chiffrements ne se ressemblent pas", bbfx.github.encodeToken(token) ~= stored)
    end
    T.equal("DLV-073 l'ancienne écriture est encore comprise", bbfx.github.decodeToken("JSopJ0g/HBU/fiMsJRFIIg=="), "gho_essai_ancien")
    T.equal("DLV-074 un jeton abîmé ne donne rien", bbfx.github.decodeToken(T.vault .. "AAAA"), "")
end

return function()
    clock(); films(); interrupted(); editor_aids(); image_effect(); takes(); settings()
    T.equal("DLV-099 aucune erreur pendant ce temps", #dbg.frame_errors(), 0)
end
