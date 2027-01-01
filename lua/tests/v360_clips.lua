-- v360_video.lua — la vidéo sur les objets, calée sur la musique (OBJ-360-320 à 344).

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")
local FFMPEG = dbg.ffmpeg()
local LAVA, CITY = "resources/pack/video/lava.ogg", "resources/pack/video/city.ogg"

local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/" .. name:gsub("[ /]", "_") .. ".png")
        T.wait(3)
    end
end

local function set(name, params, ports)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, tostring(value)) end
    for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
end

local function clean(id, name)
    local why = dbg.node_error(name)
    return T.check(id .. " sans erreur", not why or why == "", why)
end

local function add(kind, name, params, ports)
    dbg.create(kind, name)
    T.wait(3)
    set(name, params, ports)
    T.wait(1); T.ready(1)
end

local function stage()
    dbg.new()
    T.wait(8)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.tempo(120)
    dbg.timeline_paused(false)
    add("EnvironmentNode", "autour", {}, { background = 0 })
end

local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

local function see(wait)
    T.wait(wait or 12)
    return dbg.image_stats()
end

--- Une petite vidéo faite sur place par ffmpeg : `what` est une source lavfi.
local function film(name, what, seconds, options)
    local path = T.tmp(name)
    os.remove(path)
    T.shell(string.format('"%s" -y -v error -f lavfi -i "%s" -t %g %s "%s"', FFMPEG, what, seconds, options or "", path))
    return path
end

--- Glisse la vidéo dans le Studio et rend le nom sous lequel elle est rangée.
local whole = true      -- faux si une vidéo inachevée s'est montrée dans la bibliothèque
local function import(path)
    local before = {}
    for _, v in ipairs(dbg.videos()) do before[v] = true end
    dbg.video_import(path)
    T.wait(5)
    T.wait_until(function()
        for _, v in ipairs(dbg.videos()) do whole = whole and not v:find(".part", 1, true) end
        return not dbg.video_busy()
    end, 60000)
    T.wait(5)
    for _, v in ipairs(dbg.videos()) do if not before[v] then return v end end
end

return T.parts({
    { "Sur un objet", function()
        stage()
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }, { ["scale.x"] = 60, ["scale.y"] = 60, ["scale.z"] = 60, ["rotation.y"] = 30 })
        local bare = see(10)
        dbg.create("TheoraClipNode", "video")
        T.wait(2)
        dbg.set_param("video", "filename", LAVA)
        dbg.link("video", "material_ready", "objet", "material_source")
        T.wait(1); T.ready(2)
        T.check("CLP-001 un seul lien habille l'objet", gap(bare, dbg.image_stats()) > 0.5, gap(bare, dbg.image_stats()))
        clean("CLP-002 l'objet habillé", "objet")
        local a = see(1)
        T.check("CLP-003 et l'image avance", gap(a, see(40)) > 0.1)
        keep("video_depliee")
        local seen = { depliee = see(1) }
        dbg.set("video", "speed", 0)
        for _, place in ipairs({ "model", "projected", "wrapped" }) do
            set("objet", { picture_place = place })
            local image = see(8)
            keep("video_" .. place)
            for other, before in pairs(seen) do
                if other ~= "depliee" and gap(image, before) < 0.2 then T.check("CLP-004 placement « " .. place .. " »", false, "comme " .. other) end
            end
            seen[place] = image
        end
        set("objet", { picture_place = "model" })
        dbg.set("objet", "picture_repeat", 3)
        T.check("CLP-005 l'image se répète", gap(seen.model, see(8)) > 0.2)
        dbg.set("objet", "picture_repeat", 1)
        dbg.delete("objet")
        add("SwarmNode", "essaim", { count = 144, layout = "wall", mesh = "cube_1m.mesh", picture_place = "the swarm" }, { size = 90, copy_size = 8 })
        dbg.link("video", "material_ready", "essaim", "material_source")
        T.check("CLP-006 mosaïque : un morceau par copie", see(20).colors > 5, dbg.image_stats().colors)
        keep("video_mosaique")
        clean("CLP-007 la mosaïque", "essaim")
    end },

    { "Première image", function()
        -- Projet enregistré puis rouvert : l'image est juste dès qu'elle apparaît.
        dbg.new()
        T.wait(8)
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }, { ["scale.x"] = 60, ["scale.y"] = 60, ["scale.z"] = 60 })
        add("TheoraClipNode", "video", { filename = CITY })
        dbg.link("video", "material_ready", "objet", "material_source")
        dbg.set("video", "speed", 0)
        T.wait(20)
        local wanted, path = dbg.image_stats(), T.tmp("premiere.bbfx-project")
        dbg.save(path)
        dbg.new()
        T.wait(6)
        dbg.load(path)
        local first
        for _ = 1, 60 do
            T.wait(1)
            if T.exists("objet") and dbg.object_material("objet") ~= "" then first = dbg.image_stats() break end
        end
        T.wait(1)
        T.check("CLP-010 aucune matière de remplacement à l'ouverture", first and gap(wanted, dbg.image_stats()) < 3, first and gap(wanted, dbg.image_stats()))
        os.remove(path)
    end },

    { "Lumière", function()
        if FFMPEG == "" then return T.check("CLP-020 sans ffmpeg, partie passée", true) end
        stage()
        local film1 = film("couleurs.mp4", "color=c=red:s=320x180:r=30:d=2[a];color=c=blue:s=320x180:r=30:d=2[b];[a][b]concat=n=2", 4, "-pix_fmt yuv420p")
        local video = import(film1)
        T.check("CLP-020 le film de deux couleurs est converti", video ~= nil, video)
        if not video then return end
        add("SceneObjectNode", "objet", { mesh_file = "sphere.mesh", material = "Matter/White Ceramic" })
        dbg.set("autour", "strength", 0)
        add("TheoraClipNode", "video", { filename = video })
        add("LightNode", "lampe", {}, { ["position.z"] = 120, power = 3 })
        for _, c in ipairs({ "r", "g", "b" }) do dbg.link("video", "color." .. c, "lampe", "diffuse." .. c) end
        dbg.set("video", "time_control", 0.8)
        T.wait(12)
        local r1, b1 = dbg.get("video", "color.r"), dbg.get("video", "color.b")
        dbg.set("video", "time_control", 3)
        T.wait(12)
        local r2, b2 = dbg.get("video", "color.r"), dbg.get("video", "color.b")
        T.check("CLP-021 la couleur moyenne passe du rouge au bleu", r1 > b1 * 2 and b2 > r2 * 2, string.format("%.2f %.2f puis %.2f %.2f", r1, b1, r2, b2))
        T.equal("CLP-022 la lampe la suit", dbg.get("lampe", "diffuse.b"), b2)
        os.remove(film1)
        os.remove(video)
    end },

    { "Calée sur les temps", function()
        stage()
        add("TheoraClipNode", "video", { filename = LAVA, beats = 8 })
        dbg.set("video", "beats", 8)
        for _, bpm in ipairs({ 90, 128, 174 }) do
            dbg.tempo(bpm)
            dbg.seek(0)
            dbg.timeline_paused(false)
            T.wait_until(function() return dbg.show_state().beat > 2 end, 400)
            local a, beat = see(0), dbg.show_state().beat
            T.wait_until(function() return dbg.show_state().beat >= beat + 8 end, 900)
            local b = see(0)
            T.wait_until(function() return dbg.show_state().beat >= beat + 12 end, 600)
            local c = see(0)
            T.check("CLP-030 à " .. bpm .. " BPM, la boucle dure 8 temps", gap(a, b) <= gap(a, c) + 0.05, gap(a, b) .. " après 8 temps, " .. gap(a, c) .. " après 12")
        end
        add("SceneObjectNode", "ecran", { mesh_file = "bbfx_plane.mesh" }, { ["rotation.x"] = 90, ["scale.x"] = 112, ["scale.z"] = 63 })
        dbg.link("video", "material_ready", "ecran", "material_source")
        T.wait(10)
        dbg.set("video", "jump_to", 0.5)
        local before = see(1)
        dbg.set("video", "jump", 1)
        T.check("CLP-031 le saut change l'image", T.wait_until(function() return gap(before, dbg.image_stats()) > 0.2 end, 30), gap(before, dbg.image_stats()))
        dbg.set("video", "jump", 0)
        dbg.set("video", "reverse", 1)
        T.check("CLP-032 la marche arrière avance encore", gap(see(1), see(30)) > 0.05)
        clean("CLP-033 la vidéo", "video")
        dbg.set("video", "reverse", 0)
        dbg.set("video", "repeat_beats", 0.5)
        dbg.set("video", "repeat", 1)
        T.wait(40)
        clean("CLP-034 la répétition", "video")
        dbg.set("video", "repeat", 0)
    end },

    { "Incrustation et écrans", function()
        stage()
        dbg.set("autour", "background", 1)
        add("SceneObjectNode", "ecran", { mesh_file = "bbfx_plane.mesh" }, { ["rotation.x"] = 90, ["scale.x"] = 112, ["scale.z"] = 63 })
        add("TheoraClipNode", "video", { filename = LAVA })
        dbg.link("video", "material_ready", "ecran", "material_source")
        dbg.set("video", "speed", 0)
        local plain = see(12)
        keep("video_pleine")
        for _, screen in ipairs({ "tube", "diodes" }) do
            set("video", { screen = screen })
            T.check("CLP-040 écran « " .. screen .. " »", gap(plain, see(8)) > 0.2, gap(plain, dbg.image_stats()))
            keep("ecran_" .. screen)
        end
        set("video", { screen = "none" })
        for _, def in ipairs(dbg.param_defs("video")) do
            if def.name == "key" then
                for _, key in ipairs(def.choices) do
                    if key ~= "none" then
                        set("video", { key = key, key_color = "0.9,0.3,0.05" }, { key_reach = 0.5 })
                        T.check("CLP-041 incrustation « " .. key .. " »", gap(plain, see(8)) > 0.2, gap(plain, dbg.image_stats()))
                        keep("incruste_" .. key)
                    end
                end
            end
        end
        clean("CLP-042 l'incrustation", "video")
    end },

    { "Quatre vidéos", timed = true, function()
        if FFMPEG == "" then return T.check("CLP-050 sans ffmpeg, partie passée", true) end
        stage()
        local made = {}
        for i, what in ipairs({ "testsrc2", "mandelbrot", "smptehdbars", "life=mold=10:life_color=#C83232:death_color=#101028:ratio=0.2" }) do
            local source = film("large" .. i .. ".mp4", what .. (what:find("=", 1, true) and ":" or "=") .. "s=1920x1080:r=30", dbg.debug_build and 1 or 3, "-pix_fmt yuv420p")   -- encoder en Debug est très long
            made[i] = import(source)
            os.remove(source)
        end
        T.equal("CLP-050 quatre MP4 de 1080p convertis", #made, 4)
        T.check("CLP-052 une vidéo en cours de conversion n'est pas encore dans la bibliothèque", whole)
        for i, video in ipairs(made) do
            add("TheoraClipNode", "video" .. i, { filename = video })
            add("SceneObjectNode", "ecran" .. i, { mesh_file = "bbfx_plane.mesh" },
                { ["rotation.x"] = 90, ["scale.x"] = 56, ["scale.z"] = 31, ["position.x"] = i % 2 == 1 and -30 or 30, ["position.y"] = i > 2 and -17 or 17 })
            dbg.link("video" .. i, "material_ready", "ecran" .. i, "material_source")
        end
        T.wait(90)
        keep("quatre_videos")
        dbg.perf_clear()
        T.wait(230)
        local r = dbg.perf_report()
        T.timed("CLP-051 quatre vidéos 1080p à 60 images par seconde", math.max(r.cpu.median, r.gpu.median) < 16.6 and r.interval.p99 < (dbg.debug_build and 40 or 20),
            string.format("calcul %.1f ms, carte %.1f ms, 99 %% des images en %.1f ms", r.cpu.median, r.gpu.median, r.interval.p99))
        dbg.clear()
        T.wait(6)
        for _, video in ipairs(made) do os.remove(video) end
    end },

    { "Import", timed = true, function()
        if FFMPEG == "" then
            T.check("CLP-060 sans ffmpeg, le message le dit", not pcall(dbg.video_import, "a.mp4") or dbg.toast_showing("ffmpeg"))
            return
        end
        dbg.new()
        T.wait(6)
        for _, kind in ipairs({ { "mp4", "-pix_fmt yuv420p" }, { "mov", "-pix_fmt yuv420p" }, { "webm", "-c:v libvpx -b:v 1M -c:a libvorbis" } }) do
            local path = T.tmp("depose." .. kind[1])
            os.remove(path)
            T.shell(string.format('"%s" -y -v error -f lavfi -i "testsrc2=s=640x360:r=25" -f lavfi -i "sine=f=440" -t 2 %s "%s"', FFMPEG, kind[2], path))
            local source = io.open(path, "rb")
            T.check("CLP-067 la vidéo d'essai " .. kind[1]:upper() .. " est faite", source and source:seek("end") > 1000)
            if source then source:close() end
            local seen = {}
            for _, v in ipairs(dbg.videos()) do seen[v] = true end
            dbg.drop_file(path)
            T.wait(10)
            local slow, last = 0, dbg.steady()
            T.wait_until(function()
                local now = dbg.steady()
                slow = math.max(slow, now - last)
                last = now
                return not dbg.video_busy()
            end, 60000)
            T.wait(5)
            local video
            for _, v in ipairs(dbg.videos()) do if not seen[v] then video = v end end
            T.check("CLP-061 un " .. kind[1]:upper() .. " déposé devient une vidéo de BBFx", video ~= nil)
            if video then
                local sound = io.open((video:gsub("%.ogv$", ".ogg")), "rb")
                T.check("CLP-062 " .. kind[1]:upper() .. " : son compris", sound ~= nil)
                if sound then sound:close() os.remove((video:gsub("%.ogv$", ".ogg"))) end
                add("TheoraClipNode", "video", { filename = video })
                T.wait(10)
                clean("CLP-063 " .. kind[1]:upper() .. " se lit", "video")
                T.timed("CLP-064 " .. kind[1]:upper() .. " n'a pas bloqué l'image", slow < (dbg.debug_build and 0.2 or 0.1), slow)
                dbg.clear()
                T.wait(6)
                os.remove(video)
            end
            os.remove(path)
        end
        local broken = T.tmp("abime.mp4")
        local file = io.open(broken, "wb")
        file:write("rien")
        file:close()
        dbg.toast_clear()
        dbg.video_import(broken)
        T.wait_until(function() return not dbg.video_busy() end, 60000)
        T.wait(5)
        T.check("CLP-065 un fichier abîmé est dit, avec la raison", dbg.toast_showing("cannot be converted") and not dbg.toast_showing("did not start"))
        os.remove(broken)
    end },

    { "Rendus soldés", function()
        stage()
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh", material = "Matter/Gold" }, { ["scale.x"] = 40, ["scale.y"] = 40, ["scale.z"] = 40 })
        add("TheoraClipNode", "video", { filename = LAVA })
        dbg.set("video", "speed", 0)
        add("FullscreenOverlayNode", "image", { mode = "camera_locked" }, { distance = 400, size = 1, alpha = 1 })
        dbg.link("video", "material_ready", "image", "material_source")
        local behind = see(12)
        keep("image_derriere")
        dbg.set("image", "distance", 30)
        local ahead = see(8)
        keep("image_devant")
        T.check("CLP-070 l'image attachée passe derrière puis devant l'objet", gap(behind, ahead) > 1, gap(behind, ahead))
        add("ShotNode", "plan", { kind = "orbit", ease = "even" }, { turn = 180, beats = 4 })
        dbg.shot_play("plan")
        T.wait(20)
        T.check("CLP-071 et suit la caméra", gap(ahead, see(20)) < 0.5, gap(ahead, dbg.image_stats()))
        set("image", { mode = "screen_aligned" })
        T.check("CLP-072 une vidéo s'affiche en plein écran", see(8).busy > 0.2, dbg.image_stats().busy)
        keep("plein_ecran")
        clean("CLP-073 l'image", "image")

        dbg.new()
        T.wait(8)
        add("GrayscaleNode", "gris", { source_texture = "Chrome.jpg" })
        add("NoiseTextureNode", "bruit")
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh" }, { ["scale.x"] = 40, ["scale.y"] = 40, ["scale.z"] = 40 })
        dbg.link("gris", "texture_ready", "objet", "material_source")
        T.reopen("gris")
        T.wait(20)
        clean("CLP-074 GrayscaleNode rouvert", "gris")
        clean("CLP-075 NoiseTextureNode rouvert", "bruit")

        stage()
        add("TheoraClipNode", "video", { filename = LAVA })
        add("TextureFeedbackNode", "echo", {}, { zoom = 1.02, decay = 0.95 })
        add("SceneObjectNode", "ecran", { mesh_file = "bbfx_plane.mesh" }, { ["rotation.x"] = 90, ["scale.x"] = 112, ["scale.z"] = 63 })
        dbg.link("video", "material_ready", "echo", "source")
        dbg.link("echo", "material_ready", "ecran", "material_source")
        T.wait(120)
        local function count(names) local n = 0 for _ in pairs(names) do n = n + 1 end return n end
        local started, memory = dbg.image_stats(), dbg.resources()
        keep("tunnel_infini")
        local hold = tonumber(os.getenv("BBFX_LONG") or "20")
        local from, low, high = dbg.steady(), 255, 0
        while dbg.steady() - from < hold do
            T.wait(60)
            local mean = dbg.image_stats().mean
            low, high = math.min(low, mean), math.max(high, mean)
        end
        T.check("CLP-076 le tunnel infini reste stable " .. hold .. " s", low > 1 and high < 250 and high - low < math.max(12, started.mean), low .. " à " .. high)
        T.check("CLP-077 sans rien accumuler", count(dbg.resources().textures) <= count(memory.textures) + 2 and dbg.resources().private_mb < memory.private_mb + 40,
            memory.private_mb .. " puis " .. dbg.resources().private_mb .. " Mo")
        clean("CLP-078 l'écho", "echo")

        -- Une partie rejouée attend l'image qui lui revient, aussi longtemps qu'elle met à venir.
        stage()
        add("TheoraClipNode", "video", { filename = "resources/pack/video/glitch.ogg" })
        add("SceneObjectNode", "ecran", { mesh_file = "bbfx_plane.mesh" }, { ["rotation.x"] = 90, ["scale.x"] = 112, ["scale.z"] = 63 })
        dbg.link("video", "material_ready", "ecran", "material_source")
        T.wait(20)
        dbg.replay()
        local function part(slow)
            if slow then dbg.video_slow(slow) end
            dbg.replay(8)
            local frames, shots = {}, {}
            for i = 1, 3 do T.wait(5) frames[i] = dbg.video_blitted_index("video") shots[i] = dbg.image_stats() end
            dbg.replay()
            return table.concat(frames, " "), shots
        end
        local frames, quick = part()
        local late, slow = part(6)
        T.equal("CLP-079 une image lente à venir n'est pas sautée", late, frames)
        T.check("CLP-079 la partie rejouée est la même", math.max(gap(quick[1], slow[1]), gap(quick[2], slow[2]), gap(quick[3], slow[3])) < 0.5, gap(quick[3], slow[3]))
        clean("CLP-079 la vidéo", "video")
        dbg.performance_mode(false)
        dbg.new()
        T.wait(4)
    end },
})
