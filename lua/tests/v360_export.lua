-- v360_export.lua — exporter un show avec sa musique (OBJ-360-140 à 143).
-- BBFX_EXPORT_FULL : exporte aussi un show entier et mesure l'écart à la fin.

local T = require "tests.harness"

local FFMPEG = dbg.ffmpeg()
local PROBE = FFMPEG:gsub("ffmpeg(%.?%a*)$", "ffprobe%1")
local BEAT = 60 / 126

local function run(line)
    local path = T.tmp("sortie.txt")
    T.shell(line .. ' > "' .. path .. '" 2>&1')
    local file = assert(io.open(path, "r"))
    local out = file:read("a")
    file:close()
    os.remove(path)
    return out
end

local function probe(path)
    return run('"' .. PROBE .. '" -v error -show_entries stream=codec_name,width,height,avg_frame_rate,nb_frames,duration -of default=nw=1 "' .. path .. '"')
end

--- Lance un export et attend sa fin.
local function export(id, job)
    os.remove(job.target)
    if not T.check(id .. " part", dbg.export_part(job), dbg.export_error()) then return false end
    T.wait(3)
    T.wait_until(function() return not dbg.exporting() end, 60000)
    return T.check(id .. " va au bout", dbg.export_error() == "", dbg.export_error())
end

--- Le morceau « Régie », et un mur qui s'éclaire d'un coup à chaque grosse caisse, une image durant.
local function flashes()
    dbg.new()
    T.wait(8)
    dbg.music_load("resources/pack/music/regie.ogg")
    T.wait_until(function() return dbg.music_info().analyzed end, 900)
    dbg.create("MusicNode", "morceau")
    dbg.create("SceneObjectNode", "mur")
    dbg.create("MapperNode", "seuil")
    T.wait(5)
    dbg.set_param("mur", "mesh_file", "cube_1m.mesh")
    dbg.set_param("mur", "material", "Matter/Neon Cyan")
    for _, axis in ipairs({ "x", "y", "z" }) do dbg.set("mur", "scale." .. axis, 300) end
    dbg.set("mur", "position.z", -300)
    -- Sous le cadre au repos ; devant la caméra à l'image même où le coup part.
    dbg.set("seuil", "in_min", 0)
    dbg.set("seuil", "in_max", 1)
    dbg.set("seuil", "out_min", -1500)
    dbg.set("seuil", "out_max", 0)
    dbg.link("morceau", "kick", "seuil", "in")
    dbg.link("seuil", "out", "mur", "position.y")
    T.wait(5)
end

--- Instants où le mur apparaît, d'après la vidéo écrite.
local function jumps(path)
    local out = run('"' .. FFMPEG .. '" -hide_banner -i "' .. path .. '" -vf "scale=64:36,format=gray,signalstats,metadata=print:key=lavfi.signalstats.YAVG:file=-" -an -f null -')
    local list, last, time = {}, nil, 0
    for line in out:gmatch("[^\r\n]+") do
        time = tonumber(line:match("pts_time:([%d%.]+)")) or time
        local y = tonumber(line:match("YAVG=([%d%.]+)"))
        if y then
            if last and y - last > 4 and (#list == 0 or time - list[#list] > 0.1) then list[#list + 1] = time end
            last = y
        end
    end
    return list
end

local function kicks(from, to)
    local list = {}
    for _, hit in ipairs(bbfx.music.getMap().kicks) do
        if hit[1] >= from and hit[1] < to then list[#list + 1] = hit[1] - from end
    end
    return list
end

local function worst(expected, got)
    local most, found = 0, 0
    for _, at in ipairs(expected) do
        local best = 99
        for _, seen in ipairs(got) do best = math.min(best, math.abs(seen - at)) end
        if best < 0.2 then found = found + 1 most = math.max(most, best) end
    end
    return most, found
end

return T.parts({
    { "MP4 avec le son", function()
        if FFMPEG == "" then return T.check("EXP-001 sans ffmpeg, partie passée", true) end
        flashes()
        local first = bbfx.music.getMap().first_beat_s
        local target = T.tmp("show.mp4")
        if export("EXP-001 un MP4", { target = target, width = 640, height = 360, fps = 60, from = 128, to = 160 }) then
            local info = probe(target)
            T.check("EXP-002 H.264 et AAC, que Windows sait lire", info:find("codec_name=h264", 1, true) and info:find("codec_name=aac", 1, true), info:gsub("\n", " "))
            T.check("EXP-003 à la bonne taille", info:find("width=640", 1, true) and info:find("height=360", 1, true))
            local from = first + 128 * BEAT
            local seen = jumps(target)
            local expected = kicks(from, from + 32 * BEAT)
            local late, found = worst(expected, seen)
            T.check("EXP-004 l'image tombe sur la grosse caisse à 20 ms près", found >= #expected * 0.9 and late <= 0.020, string.format("%d coups sur %d, écart %.1f ms", found, #expected, late * 1000))
            -- Le son écrit est bien celui du morceau, au même instant.
            local here, there = T.tmp("son_export.wav"), T.tmp("son_morceau.wav")
            run('"' .. FFMPEG .. '" -y -v error -i "' .. target .. '" -ac 1 -ar 8000 -c:a pcm_s16le "' .. here .. '"')
            run(string.format('"%s" -y -v error -ss %.6f -t %.6f -i resources/pack/music/regie.ogg -ac 1 -ar 8000 -c:a pcm_s16le "%s"', FFMPEG, from, 32 * BEAT, there))
            local function samples(path)
                local file = assert(io.open(path, "rb"))
                file:seek("set", 44)
                local data = file:read("a")
                file:close()
                local list = {}
                for i = 1, math.min(#data - 1, 160000), 2 do list[#list + 1] = string.unpack("<i2", data, i) end
                return list
            end
            local a, b = samples(here), samples(there)
            local best, at = -1, nil
            for shift = -400, 400, 4 do
                local sum = 0
                for i = 8001, 40000, 8 do sum = sum + (a[i + shift] or 0) * (b[i] or 0) end
                if sum > best then best, at = sum, shift end
            end
            T.check("EXP-005 et le son au même instant", at and math.abs(at) / 8000 <= 0.020, at and at / 8 .. " ms")
            os.remove(here)
            os.remove(there)
        end
        os.remove(target)
        -- Un passage aux frappes fortes : ce qui sépare le son encodé du son d'origine, que l'export en images garde à côté.
        local part = { width = 320, height = 180, fps = 25, from = 88, to = 104 }
        target = T.tmp("frappes.mp4")
        local folder = T.tmp("frappes_" .. os.time())
        T.make_folder(folder)
        if export("EXP-008 des frappes fortes en MP4", { target = target, width = part.width, height = part.height, fps = part.fps, from = part.from, to = part.to })
            and export("EXP-008 les mêmes en images", { target = folder, video = false, width = part.width, height = part.height, fps = part.fps, from = part.from, to = part.to }) then
            local apart = tonumber(run('"' .. FFMPEG .. '" -hide_banner -i "' .. folder .. '/sound.wav" -i "' .. target .. '" -filter_complex "[0:a]aformat=sample_fmts=flt[x];[1:a]aformat=sample_fmts=flt,volume=-1.0[y];[x][y]amix=inputs=2:normalize=0:duration=shortest,volumedetect" -f null -'):match("max_volume: ([%-%d%.]+) dB"))
            T.check("EXP-008 le son encodé ne claque pas sur les frappes", apart and apart < -5, string.format("écart de %s dB, moins de -5 attendu", apart))
        end
        os.remove(target)
        T.remove_folder(folder)
        if os.getenv("BBFX_EXPORT_FULL") then
            local length = math.floor((dbg.music_info().duration - first) / BEAT) - 8
            target = T.tmp("entier.mp4")
            if export("EXP-006 le morceau entier", { target = target, width = 320, height = 180, fps = 30, from = 0, to = length }) then
                local seen = jumps(target)
                local expected = kicks(first, first + length * BEAT)
                local late, found = worst(expected, seen)
                T.check("EXP-007 calé du début à la fin", found > #expected * 0.8 and late <= 0.034, string.format("%d coups sur %d, écart %.1f ms", found, #expected, late * 1000))
            end
            os.remove(target)
        end
    end },

    { "Cadences et tailles", function()
        if FFMPEG == "" then return T.check("EXP-010 sans ffmpeg, partie passée", true) end
        for _, job in ipairs({ { 25, 1280, 720 }, { 30, 1920, 1080 }, { 50, 2560, 1440 }, { 60, 3840, 2160 } }) do
            local target = T.tmp("cadence" .. job[1] .. ".mp4")
            local id = string.format("EXP-010 %d images/s en %d × %d", job[1], job[2], job[3])
            if export(id, { target = target, fps = job[1], width = job[2], height = job[3], from = 128, to = 130 }) then
                local info = probe(target)
                local count = math.floor(2 * BEAT * job[1] + 0.5)
                T.check(id .. " : tout y est", info:find("width=" .. job[2], 1, true) and info:find("avg_frame_rate=" .. job[1] .. "/1", 1, true)
                    and math.abs((tonumber(info:match("nb_frames=(%d+)")) or 0) - count) <= 1, info:gsub("\n", " "))
            end
            os.remove(target)
        end
        -- Arrêté en route : rien ne reste, et le Studio reprend la main.
        local target = T.tmp("arrete.mp4")
        dbg.export_part { target = target, fps = 30, width = 640, height = 360, from = 0, to = 64 }
        T.wait(40)
        T.check("EXP-011 la progression avance", dbg.export_frames() > 0 and dbg.export_total() > dbg.export_frames(), dbg.export_frames() .. " sur " .. dbg.export_total())
        dbg.export_stop()
        T.wait(10)
        local left = io.open(target, "rb")
        T.check("EXP-012 un export arrêté ne laisse pas de vidéo", left == nil and not dbg.exporting())
        if left then left:close() end
    end },

    { "Boucle", function()
        if FFMPEG == "" then return T.check("EXP-020 sans ffmpeg, partie passée", true) end
        dbg.new()
        T.wait(8)
        dbg.tempo(120)
        dbg.create("TheoraClipNode", "video")
        dbg.create("SceneObjectNode", "ecran")
        T.wait(4)
        dbg.set_param("video", "filename", "resources/pack/video/city.ogg")
        dbg.set_param("ecran", "mesh_file", "cube_1m.mesh")
        for _, axis in ipairs({ "x", "y", "z" }) do dbg.set("ecran", "scale." .. axis, 70) end
        dbg.link("video", "material_ready", "ecran", "material_source")
        dbg.link("time", "total", "ecran", "rotation.y")
        T.wait(10)
        local target = T.tmp("boucle.mp4")
        if export("EXP-020 une boucle de 8 mesures", { target = target, width = 320, height = 180, fps = 30, from = 16, to = 48, loop = true }) then
            -- Écart entre deux images qui se suivent : au raccord, pas plus qu'ailleurs.
            local list = T.tmp("boucle.txt")
            local file = io.open(list, "w")
            file:write("file '" .. target .. "'\nfile '" .. target .. "'\n")
            file:close()
            local out = run('"' .. FFMPEG .. '" -hide_banner -f concat -safe 0 -i "' .. list .. '" -vf "tblend=all_mode=difference,format=gray,signalstats,metadata=print:key=lavfi.signalstats.YAVG:file=-" -an -f null -')
            local values = {}
            for y in out:gmatch("YAVG=([%d%.]+)") do values[#values + 1] = tonumber(y) end
            local half = #values // 2
            local most, seam = 0, 0
            for i = 5, half - 5 do most = math.max(most, values[i]) end
            for i = half - 1, half + 3 do seam = math.max(seam, values[i] or 0) end
            T.check("EXP-021 le raccord ne se voit pas", #values > 900 and seam <= most * 1.5 + 0.5, string.format("%.2f au raccord, %.2f au plus ailleurs", seam, most))
            os.remove(list)
        end
        os.remove(target)
    end },

    { "Images et son séparés", function()
        flashes()
        local folder = T.tmp("images_" .. os.time())          -- un dossier neuf : un export n'écrase pas l'autre
        T.make_folder(folder)
        if export("EXP-030 un dossier d'images", { target = folder, width = 320, height = 180, fps = 30, from = 0, to = 4 }) then
            local names = T.names_in(folder)
            local pictures, sound = 0, nil
            for _, name in ipairs(names) do
                if name:find("%.png$") then pictures = pictures + 1 end
                if name:find("%.wav$") then sound = name end
            end
            T.near("EXP-031 toutes les images", pictures, math.floor(4 * BEAT * 30 + 0.5), 1)
            T.check("EXP-032 et le son à côté", sound ~= nil, table.concat(names, " "):sub(1, 200))
            for _, name in ipairs(names) do os.remove(folder .. "/" .. name) end
        end
        os.remove(folder)
        dbg.new()
        T.wait(4)
    end },
})
