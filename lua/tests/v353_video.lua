-- v353_video.lua — lecteur vidéo sûr (OBJ-353-130 à 132)
local T = require 'tests.harness'

local function create(name, file)
    dbg.create_with_param("TheoraClipNode", name, "filename", file)
    T.wait(2); T.ready(1)
end

local FORWARD, REVERSE = "resources/video/bombe.ogg", "resources/video/bombe_reverse.ogg"
local shown, current = dbg.video_blitted_index, dbg.video_current_index

--- Attend que l'image demandée soit à l'écran.
local function settle(clip) T.wait_until(function() return shown(clip) == current(clip) end, 300) end

--- Joue `frames` images et rend l'avance de la vidéo, celle que donnent les durées écoulées, et
--- celle de la plus longue image : la première et la dernière peuvent être comptées ou non.
local function advance(clip, frames)
    local rate = dbg.video_total_frames(clip) / dbg.video_duration(clip)
    settle(clip)   -- sans le retard laissé par la vitesse d'avant
    local from, elapsed, longest = shown(clip), 0, 0
    for _ = 1, frames do
        T.wait(1)
        local dt = dbg.get(clip, "dt")
        elapsed, longest = elapsed + dt, math.max(longest, dt)
    end
    return shown(clip) - from, elapsed * rate, longest * rate
end

-- ── Vitesse, sens et pause (OBJ-353-542, 543) ───────────────────────────────
local function check_speeds(id, clip, set_speed, set_play, set_reverse)
    settle(clip)
    for i, speed in ipairs({ 0.5, 1, 2 }) do
        set_speed(speed); T.wait(3)
        local moved, expected, step = advance(clip, 90)
        T.near(id .. i .. " vitesse " .. speed, moved, expected * speed, 1 + step * speed)
    end
    set_play(false); T.wait(10)
    local still, decoded = shown(clip), dbg.video_decoded(clip)
    T.wait(60)
    T.equal(id .. "4 en pause, l'image ne bouge pas", shown(clip), still)
    T.equal(id .. "5 et le fil de décodage dort", dbg.video_decoded(clip), decoded)
    set_reverse(true); T.wait(30)
    T.equal(id .. "6 inverser en pause garde l'image", shown(clip), still)
    set_play(true)
    -- La première image se décode pendant que le temps avance : elle est au plus à ce que ce temps permet.
    local first, elapsed = still, 0
    T.wait_until(function()
        elapsed = elapsed + dbg.get(clip, "dt")
        first = shown(clip)
        return first ~= still
    end, 120)
    local rate = dbg.video_total_frames(clip) / dbg.video_duration(clip)
    local furthest = still - 2 - elapsed * rate * 2         -- la vitesse est restée à 2
    T.check(id .. "7 la reprise recule sans saut", first < still and first >= furthest, string.format("de %d à %d, %.1f au plus loin", still, first, furthest))
    for i, speed in ipairs({ 2, 1, 0.5 }) do
        set_speed(speed); T.wait(3)
        local moved, expected, step = advance(clip, 90)
        T.near(id .. i + 7 .. " à l'envers, vitesse " .. speed, moved, -expected * speed, 1 + step * speed)
    end
    local before = shown(clip)
    set_reverse(false)
    T.wait_until(function() first = shown(clip); return first > before end, 120)
    T.near(id .. "11 retour à l'endroit sans saut", first, before + 1, 3)
end

local function playback()
    create("clip", FORWARD)
    dbg.set_param("clip", "reverse_filename", REVERSE)
    dbg.set("clip", "time_control", 20); T.wait(5)
    check_speeds("VID-10", "clip",
        function(v) dbg.set("clip", "speed", v) end,
        function(on) dbg.set("clip", "play", on and 1 or 0) end,
        function(on) dbg.set("clip", "reverse", on and 1 or 0) end)

    -- Fin de la vidéo, avec puis sans boucle.
    dbg.set("clip", "speed", 1)
    dbg.set("clip", "time_control", dbg.video_duration("clip") - 0.3); T.wait(5); settle("clip")
    T.check("VID-121 en boucle, elle repart du début", T.wait_until(function() return shown("clip") < 100 end, 300))
    dbg.set("clip", "loop", 0)
    dbg.set("clip", "time_control", dbg.video_duration("clip") - 0.2)
    T.check("VID-122 sans boucle, elle s'arrête", T.wait_until(function() return dbg.get("clip", "playing") < 0.5 end, 300))
    T.wait(10)
    T.equal("VID-123 sur sa dernière image", shown("clip"), dbg.video_total_frames("clip") - 1)
    dbg.set("clip", "play", 0); T.wait(2); dbg.set("clip", "play", 1); T.wait(10)
    T.check("VID-124 la relancer la reprend du début", dbg.get("clip", "playing") > 0.5 and shown("clip") < 100, shown("clip"))
    T.clear()
end

-- ── Deux cents sauts et inversions (OBJ-353-541) ────────────────────────────
local function accurate_jumps()
    create("clip", FORWARD)
    dbg.set_param("clip", "reverse_filename", REVERSE); T.wait(3)
    local total, length, wrong = dbg.video_total_frames("clip"), dbg.video_duration("clip"), 0
    for i = 1, 200 do
        dbg.set("clip", "time_control", ((i * 7919) % 1000 + 1) / 1002 * length)
        if i % 3 == 0 then dbg.set("clip", "reverse", i % 2) end
        T.wait(1 + i % 3)
        if i % 10 == 0 then
            settle("clip")
            if math.abs(shown("clip") - dbg.video_time("clip") / length * total) > 3 then wrong = wrong + 1 end
        end
    end
    T.equal("VID-130 après chaque saut, la bonne image", wrong, 0)
    T.clear()
    -- L'image atteinte par un saut est exactement celle d'une lecture suivie.
    for _, file in ipairs({ FORWARD, REVERSE }) do
        local different = {}
        for _, frame in ipairs({ 0, 1, 11, 12, 63, 64, 65, 200, 511 }) do
            local r = dbg.video_verify_seek(file, frame)
            if not r.identical then table.insert(different, frame .. " " .. tostring(r.error or r.mean_diff)) end
        end
        T.equal("VID-131 saut exact dans " .. file, table.concat(different, ", "), "")
    end
end

-- ── La démo du mur vidéo (OBJ-353-542) ──────────────────────────────────────
local function video_wall()
    dbg.open_demo("demo_video_wall"); T.wait(10)
    dbg.unlink("rt_rev", "toggled", "clip", "reverse"); T.wait(2)
    dbg.live_set("clip", "time_control", 30); T.wait(5)
    check_speeds("VID-14", "clip",
        function(v) dbg.live_set("ff_speed", "a", v) end,
        function(on) dbg.live_set("inv_play", "a", on and 1 or 0) end,
        function(on) dbg.live_set("clip", "reverse", on and 1 or 0) end)
    dbg.new(); T.wait(4)
end

-- ── Découpeur : lecture d'un extrait et balayage ────────────────────────────
local function slices()
    create("clip", FORWARD)
    dbg.create("VideoSlicerNode", "extrait"); T.wait(3)
    dbg.link("clip", "playing", "extrait", "clip")
    dbg.set_param("extrait", "in_point", "0.25"); dbg.set_param("extrait", "out_point", "0.75"); T.wait(20)
    local moved, expected, step = advance("clip", 60)
    T.near("VID-150 l'extrait passe à vitesse normale", moved, expected, 1 + step)
    dbg.create("MathNode", "tete"); T.wait(3)
    dbg.link("tete", "out", "extrait", "playhead"); T.wait(10)
    local decoded = dbg.video_decoded("clip"); T.wait(40)
    T.equal("VID-151 tête immobile : rien à décoder", dbg.video_decoded("clip"), decoded)
    local seen, last = 0, shown("clip")
    for i = 1, 60 do
        dbg.set("tete", "a", i / 60); T.wait(1)
        if shown("clip") ~= last then seen, last = seen + 1, shown("clip") end
    end
    T.check("VID-152 balayer la vidéo montre des images en chemin", seen >= 10, seen)
    settle("clip")
    T.near("VID-153 et s'arrête sur la bonne", shown("clip"), 0.75 * dbg.video_total_frames("clip"), 2)
    T.clear()
end

-- ── Textures peintes : seulement si un réglage change (OBJ-353-544) ─────────
local function still_textures()
    dbg.create("TextureBlitterNode", "peinture"); T.wait(10)
    T.equal("VID-160 une texture inchangée n'est pas repeinte", dbg.get("peinture", "texture_dirty"), 0)
    dbg.set("peinture", "r", 0.25)
    T.check("VID-161 un réglage la repeint", T.wait_until(function() return dbg.get("peinture", "texture_dirty") == 1 end, 10))
    T.wait(2)
    local still = dbg.update_cost("peinture", 25)
    T.check("VID-162 vingt-cinq textures immobiles ne coûtent rien", still < 1, still)
    for pattern = 0, 5 do
        dbg.set("peinture", "pattern", pattern); T.wait(2)
        -- Ce que coûte le calcul lui-même : on recommence, quelques secondes au plus, si un autre programme du PC l'a interrompu.
        local moving = math.huge
        for _ = 1, 60 do
            moving = math.min(moving, dbg.update_cost("peinture", 25, "g"))
            if moving < 25 then break end
            T.wait(4)
        end
        print(("[video] 25 textures repeintes, motif %d : %.1f ms"):format(pattern, moving))
        T.check("VID-163 vingt-cinq textures repeintes, motif " .. pattern .. " : moins de 25 ms", moving < 25, moving)
    end
    T.clear()
end

return function()
    T.clear()

    -- ── Une vidéo lisible ────────────────────────────────────────────────
    create("clip", "resources/video/bombe.ogg")
    T.equal("VID-001 vidéo lisible : aucune erreur", dbg.node_error("clip"), "")
    T.check("VID-002 matériau disponible", (dbg.get_param("clip", "material_out") or "") ~= "")
    T.check("VID-003 la lecture démarre", T.wait_until(function() return dbg.get("clip", "playing") > 0.5 end))
    T.clear()

    -- ── Trois fichiers défectueux (OBJ-353-132) ──────────────────────────
    local tmp = (os.getenv("TEMP") or os.getenv("TMP") or os.getenv("TMPDIR") or "."):gsub("[/\\]+$", "")
    local source = assert(io.open("resources/video/bombe.ogg", "rb"))
    local good = source:read("a")
    source:close()
    local files = {
        absent  = tmp .. "/bbfx_test_absente.ogg",
        vide    = tmp .. "/bbfx_test_vide.ogg",
        abimee  = tmp .. "/bbfx_test_abimee.ogg",
        entete  = tmp .. "/bbfx_test_entete.ogg",
        coupee  = tmp .. "/bbfx_test_coupee.ogg",
    }
    local function write(path, data) local f = assert(io.open(path, "wb")); f:write(data); f:close() end
    os.remove(files.absent)
    write(files.vide, "")
    write(files.abimee, ("Ceci n'est pas une vidéo.\n"):rep(4000))
    write(files.entete, good:sub(1, 5000))
    -- Vraie vidéo dont le milieu est remplacé par du bruit puis coupée.
    local noise = {}
    for i = 1, 20000 do noise[i] = string.char((i * 7919 + i // 13) % 256) end
    write(files.coupee, good:sub(1, #good // 3) .. table.concat(noise) .. good:sub(#good // 3 + 20000, #good // 2))

    for _, kind in ipairs({ "absent", "vide", "abimee", "entete" }) do
        create("v_" .. kind, files[kind])
        T.check("VID-010 vidéo " .. kind .. " : le nœud existe", T.exists("v_" .. kind))
        T.check("VID-011 vidéo " .. kind .. " : erreur annoncée", dbg.node_error("v_" .. kind) ~= "")
        T.equal("VID-012 vidéo " .. kind .. " : aucun matériau", dbg.get_param("v_" .. kind, "material_out"), "")
        T.wait(20)
        T.equal("VID-013 vidéo " .. kind .. " : ne joue pas", dbg.get("v_" .. kind, "playing"), 0)
    end
    create("v_coupee", files.coupee)
    T.wait(120)
    T.check("VID-014 vidéo abîmée au milieu : le Studio tient", T.exists("v_coupee"))
    T.clear()
    for _, path in pairs(files) do os.remove(path) end

    -- ── Cinquante créations et suppressions (OBJ-353-131) ────────────────
    for _ = 1, 50 do
        dbg.create("TheoraClipNode", "clip"); T.wait(2)
        dbg.clear(); T.wait(2)
    end
    T.equal("VID-020 cinquante lecteurs créés puis retirés", #T.nodes(), 0)
    T.graph_is_sound("VID-021 graphe cohérent")

    -- ── Autre fichier dans le même nœud ──────────────────────────────────
    create("clip", FORWARD); T.wait(10)
    local material = dbg.get_param("clip", "material_out")
    dbg.set_param("clip", "filename", REVERSE); T.wait(1); T.ready(19)
    T.check("VID-030 un nœud change de vidéo", dbg.get("clip", "playing") == 1 and dbg.get_param("clip", "material_out") ~= material
        and shown("clip") > 0, dbg.get_param("clip", "material_out"))
    dbg.set_param("clip", "filename", "absente.ogv"); T.wait(1); T.ready(3)
    T.check("VID-031 un fichier absent est signalé, sorties à zéro", dbg.node_error("clip") ~= "" and dbg.get("clip", "playing") == 0)
    dbg.forget_errors("absente")
    dbg.set_param("clip", "filename", FORWARD); T.wait(1); T.ready(19)
    T.check("VID-032 un bon fichier remet le nœud en marche", dbg.node_error("clip") == "" and dbg.get("clip", "playing") == 1)
    T.clear()

    -- Sa jumelle inversée arrive avant que la première image soit décodée.
    local still = 0
    for _ = 1, 5 do
        dbg.open_demo("demo_video_wall"); T.wait(3)
        if not T.wait_until(function() return shown("clip") > 0 end, 90) then still = still + 1 end
        dbg.new(); T.wait(3)
    end
    T.equal("VID-033 une vidéo inversée donnée aussitôt ne fige pas la lecture", still, 0)

    playback()
    accurate_jumps()
    video_wall()
    slices()
    still_textures()
end
