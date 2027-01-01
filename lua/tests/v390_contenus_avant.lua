-- v390_contenus_avant.lua — effets, scènes, shows et modèles d'avant la 3.9 corrigés : ce que leurs commandes et la musique
-- conduisent, la nuée dont la vitesse change, la vidéo qui saute pendant qu'elle se répète (FIX-3700 à FIX-3799).

local T = require "tests.harness"

local LIQUID = "resources/pack/video/liquid.ogg"

local function reset() dbg.new(); T.wait(6); dbg.set("time", "bpm", 120) end
local function add(kind, name, settings, inputs)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(settings or {}) do dbg.set_param(name, key, value) end
    for key, value in pairs(inputs or {}) do dbg.set(name, key, value) end
    T.wait(2)
end
local function far(a, b)
    local most = 0
    for i = 1, #a do most = math.max(most, math.abs(a[i] - b[i])) end
    return most
end
local function ending(word)
    for _, name in ipairs((T.nodes())) do if name:sub(-#word) == word then return name end end
    return word
end

-- ── Lu dans les fichiers ──────────────────────────────────────────────────

--- Un contenu écrit avec `show.lua`, sous une seule forme : ses nœuds par nom, ses liens et ses courbes.
local function read(folder, name)
    local made = dofile("lua/" .. folder .. "/" .. name .. ".lua")
    local all = { nodes = {}, links = {}, lanes = made.automation and made.automation.lanes or {}, order = {} }
    for _, n in ipairs(made.graph and made.graph.nodes or made.nodes or {}) do
        local id = n.id or n.name
        all.nodes[id] = { type = n.type, settings = n.settings or {} }
        table.insert(all.order, id)
    end
    for _, l in ipairs(made.graph and made.graph.links or made.links or {}) do
        table.insert(all.links, { from = l.from_node or l.from, out = l.from_port or l.fromPort, to = l.to_node or l.to, input = l.to_port or l.toPort })
    end
    return all
end
local function linked(all, node, input)
    for _, l in ipairs(all.links) do if l.to == node and l.input == input then return l end end
end
local function lane(all, node, port)
    for _, l in ipairs(all.lanes) do if l.nodeName == node and l.portName == port then return l end end
end
--- Ce que rend l'échelle qui conduit cette entrée, de 0 à 1 de sa commande.
local function driven(all, node, input)
    local link = linked(all, node, input)
    local from = link and all.nodes[link.from]
    return from and from.settings.out_min or -1, from and from.settings.out_max or -1
end

--- Tous les effets, scènes et shows écrits avec `show.lua`.
local function each(act)
    for _, folder in ipairs { "presets", "scenes", "shows" } do
        for _, name in ipairs(dbg.list_files("lua/" .. folder, ".lua")) do
            local file = assert(io.open("lua/" .. folder .. "/" .. name .. ".lua", "rb"))
            local text = file:read("a"); file:close()
            if text:find('require("show")', 1, true) then act(folder .. "/" .. name, read(folder, name)) end
        end
    end
end

local function written()
    local spins, jumps, commands, drawings = {}, {}, {}, {}
    each(function(name, all)
        for _, l in ipairs(all.lanes) do
            local node = all.nodes[l.nodeName]
            if node and node.type == "SwarmNode" and l.portName == "spin" and l.keyframes[#l.keyframes].value ~= 0 then table.insert(spins, name .. " " .. l.nodeName) end
        end
        for id, node in pairs(all.nodes) do
            if node.type == "TheoraClipNode" and linked(all, id, "jump") and not (linked(all, id, "jump_to") or lane(all, id, "jump_to") or node.settings.jump_to) then
                table.insert(jumps, name .. " " .. id)
            elseif node.type == "GraphicNode" and (node.settings.renew or 0) > 0 and (node.settings.shape or node.settings.second_shape or node.settings["repeat"]) then
                table.insert(drawings, name .. " " .. id)
            elseif node.type == "ControlsNode" and not id:find("/", 1, true) then
                for knob in node.settings.knobs:gmatch("([^=;]+)=") do
                    local port, used = knob:gsub("^%s+", ""):lower():gsub(" ", "_"), false
                    for _, l in ipairs(all.links) do used = used or (l.from == id and l.out == port) end
                    if not used then table.insert(commands, name .. " " .. port) end
                end
            end
        end
    end)
    T.equal("FIX-3700 aucune courbe ne laisse une nuée tourner sans fin", table.concat(spins, ", "), "")
    T.equal("FIX-3701 un saut relié sait où aller", table.concat(jumps, ", "), "")
    T.equal("FIX-3702 chaque commande conduit quelque chose", table.concat(commands, ", "), "")
    T.equal("FIX-3703 un dessin tiré au sort n'écrit aucune forme", table.concat(drawings, ", "), "")
end

local function named()
    local scratch = read("presets", "beat_scratch")
    local hat = false
    for _, l in ipairs(scratch.links) do hat = hat or (l.from == "music" and l.out == "hat") end
    T.check("FIX-3704 Beat Scratch : le charleston hache la vidéo", hat)
    for i, one in ipairs {
        { "presets", "film_in_relief", "dots", "hold" }, { "scenes", "smoke_dancer", "air", "alpha" }, { "scenes", "galaxy_moon", "stars", "opacity" },
        { "scenes", "ghost_street", "street", "opacity" },
    } do
        local low, high = driven(read(one[1], one[2]), one[3], one[4])
        T.check("FIX-370" .. 4 + i .. " " .. one[2] .. " : toute la course de la commande agit sur « " .. one[4] .. " »",
            math.min(low, high) >= 0 and math.max(low, high) <= 1.0001, low .. " à " .. high)
    end
    local low, high = driven(read("scenes", "black_and_white"), "skin", "repeat")
    T.check("FIX-3709 Black and White : les rayures du nœud suivent « Density » dès le départ", low >= 1 and high > low, low .. " à " .. high)
    for _, show in ipairs { "cathedrale", "regie" } do
        T.check("FIX-3710 " .. show .. " : aucun nœud « music » à part", not read("shows", show).nodes.music)
    end
    local crowd, order = read("scenes", "crowd_in_dots"), {}
    for _, id in ipairs(crowd.order) do if crowd.nodes[id].type == "GpuParticleNode" then table.insert(order, id) end end
    T.equal("FIX-3711 Crowd in Dots : ses nœuds viennent toujours dans le même ordre", table.concat(order, " "), "crowd left right far_left far_right")

    local Gallery = require "gallery"
    local sections = {}
    for i, kind in ipairs { "intro", "build", "drop", "break", "drop", "outro" } do sections[i] = { bar = (i - 1) * 8, bars = 8, kind = kind, energy = i % 2 == 0 and 0.5 or 0.9 } end
    local made = Gallery.compose({ path = "resources/pack/music/neon.ogg", title = "Ordre", bpm = 120, sections = sections })
    local shown, seen, groups = {}, {}, {}
    for _, n in ipairs(made.graph.nodes) do if n.type == "SceneNode" and not seen[n.id] then seen[n.id] = true; table.insert(shown, n.id) end end
    for _, group in ipairs(made.extra.nodeEditor.groups) do table.insert(groups, group.nodes[1]) end
    T.equal("FIX-3712 un spectacle écrit pour un morceau : ses cadres suivent l'ordre de ses scènes", table.concat(groups, " "), table.concat(shown, " "))
end

-- ── La nuée ───────────────────────────────────────────────────────────────

local function swarm()
    reset(); dbg.hdr(true); dbg.performance_mode(true)
    add("SwarmNode", "nuee", { layout = "grid", copy_size = "4", count = "400" })
    --- L'image `frames` images après le battement 1000 ; `speed` d'abord, puis 0 au bout de sept images.
    local function picture(speed, frames, angle)
        dbg.set("nuee", "angle", angle or 0); dbg.set("nuee", "spin", speed); T.wait(2)
        dbg.replay(1000); T.frames(7)
        if frames > 7 then dbg.set("nuee", "spin", 0); T.frames(frames - 7) end
        local thumb = dbg.image_stats().thumb
        dbg.replay()
        return thumb
    end
    -- Un cube se ressemble tous les quarts de tour : ces deux angles en sont les plus éloignés.
    local straight, spun = picture(0, 7), picture(1.6, 7)
    T.check("FIX-3720 une vitesse fait tourner les copies", far(straight, spun) >= 5, far(straight, spun))
    local rest, after = picture(0, 97), picture(1.6, 97)
    T.check("FIX-3721 ramenée à 0, chaque copie finit son tour et se pose droite", far(rest, after) <= 2, far(rest, after))
    local eighth, whole = picture(0, 7, 0.125), picture(0, 7, 3)
    T.check("FIX-3722 « angle » tourne les copies", far(straight, eighth) >= 5, far(straight, eighth))
    T.check("FIX-3723 un nombre entier les laisse droites", far(straight, whole) <= 1, far(straight, whole))
end

-- ── La vidéo ──────────────────────────────────────────────────────────────

local function clip()
    reset()
    add("TheoraClipNode", "video", { filename = LIQUID, quantize = "none" }, { jump_to = 0.5, repeat_beats = 0.5 })
    T.wait_until(function() return not dbg.waiting() and dbg.video_duration("video") > 0 end)
    local half = dbg.video_duration("video") / 2
    dbg.set("video", "repeat", 1); T.wait(20)
    dbg.set("video", "jump", 1); T.wait(3); dbg.set("video", "jump", 0)
    local low, high = math.huge, -math.huge
    for _ = 1, 60 do
        T.wait(1)
        local at = dbg.video_time("video")
        low, high = math.min(low, at), math.max(high, at)
    end
    -- Un demi-temps à 120 : un quart de seconde, plus une image de film.
    T.check("FIX-3730 « Répéter » tenu, un saut : c'est la nouvelle place qui se répète", low >= half - 0.1 and high <= half + 0.4,
        string.format("%.2f à %.2f, saut à %.2f", low, high, half))
    dbg.set("video", "repeat", 0); T.wait(60)
    T.check("FIX-3731 relâché, la vidéo reprend", dbg.video_time("video") > half + 0.4 or dbg.video_time("video") < half - 0.1, dbg.video_time("video"))
end

-- ── À la manette ──────────────────────────────────────────────────────────

--- L'image change après l'appui sur ce bouton, puis `stick` tenu avec B la fait défiler sans qu'elle revienne.
local function played(first, title)
    local function thumb() return dbg.image_stats().thumb end
    T.wait_until(function() return not dbg.waiting() end); T.wait(30)
    local before = thumb()
    dbg.gamepad_move("buttonA", 1); T.wait(4); dbg.gamepad_move("buttonA", 0)
    T.check("FIX-" .. first .. " " .. title .. " : le bouton A passe à la paire suivante",
        T.wait_until(function() return far(before, thumb()) >= 12 end, 300), far(before, thumb()))
    T.wait_until(function() return not dbg.waiting() end); T.wait(60)
    local still = thumb()
    dbg.gamepad_move("buttonB", 1); dbg.gamepad_move("leftStickX", 0.8); T.wait(50)
    dbg.gamepad_move("leftStickX", 0); dbg.gamepad_move("buttonB", 0); T.wait(20)
    T.check("FIX-" .. first + 1 .. " " .. title .. " : B tenu, le stick fait défiler, et l'image ne revient pas", far(still, thumb()) >= 6, far(still, thumb()))
end

local function pads()
    if not T.check("FIX-3740 une manette d'essai se branche", dbg.gamepad_plug(true)) then return end
    T.wait(6)
    reset()
    local id = dbg.load_preset("fanions_dans_la_plaine")
    T.wait_until(function() local info = dbg.preset_info(id); return info and info.state ~= "pending" end)
    played(3741, "Fanions dans la plaine")
    dbg.open_template("vj_texture_set_classic")
    T.wait_until(function() return T.exists("router_scroll_v") end, 300)
    played(3743, "VJ Texture Set Classic")

    dbg.open_template("vj_dual_video_crossfade")
    T.wait_until(function() return T.exists("clip_b") and not dbg.waiting() end, 600); T.wait(30)
    T.check("FIX-3745 Dual Video Crossfade : deux vidéos différentes", dbg.get_param("clip_a", "filename") ~= dbg.get_param("clip_b", "filename"))
    T.check("FIX-3746 aucun bouton ne reste sans effet", not T.exists("router_next_a") and not T.exists("router_next_b"))
    T.wait_until(function() return dbg.video_time("clip_a") > 3 end, 900)
    dbg.gamepad_move("buttonX", 1)
    T.check("FIX-3747 X ramène la vidéo A à son début", T.wait_until(function() return dbg.video_time("clip_a") < 1.5 end, 200), dbg.video_time("clip_a"))
    dbg.gamepad_move("buttonX", 0); T.wait(4)
    dbg.gamepad_plug(false)
end

-- ── Les scènes jouées ─────────────────────────────────────────────────────

--- Ouvre un morceau et pose cette scène ; rend le nom de ses commandes.
local function staged(name)
    reset(); dbg.hdr(true); dbg.performance_mode(true)
    dbg.music_load("resources/pack/music/ignition.ogg"); T.wait(2); dbg.music_wait(); T.wait(2)
    local id = dbg.load_preset(name)
    T.wait_until(function() local info = dbg.preset_info(id); return info and info.state ~= "pending" end)
    T.wait_until(function() return not dbg.waiting() end); T.wait(20)
    return ending("controls")
end

local function scenes()
    local controls = staged("video_temple")
    dbg.set(controls, "surprise", 1); T.wait(2)
    dbg.replay(68)      -- les caisses claires du premier « drop »
    local video, places, count = ending("video"), {}, 0
    for _ = 1, 240 do
        T.frames(2)     -- seize temps à 120
        local at = math.floor(dbg.get(ending("place"), "out") * 13)
        if dbg.get(video, "jump") >= 0.5 and not places[at] then places[at] = true; count = count + 1 end
    end
    dbg.replay()
    T.check("FIX-3750 Video Temple : « Surprise » mène le film à plus de cinq endroits", count > 5, count)

    controls = staged("clockwork")
    dbg.set(controls, "energy", 0)
    local function turned(speed)
        dbg.set(controls, "speed", speed); T.wait(2)
        dbg.replay(68); T.frames(5)
        local from = dbg.get(ending("wheels"), "angle"); T.frames(30)
        local gone = (dbg.get(ending("wheels"), "angle") - from) % 1
        dbg.replay()
        return gone
    end
    local slow, quick = turned(0.1), turned(1)
    T.check("FIX-3751 Clockwork : « Speed » règle la vitesse des roues, sans la musique", slow > 0 and quick > slow * 3, slow .. " puis " .. quick)

    controls = staged("windy_flags")
    dbg.set(controls, "surprise", 1); T.wait(2)
    dbg.replay(68)
    local most = 0
    for _ = 1, 120 do T.frames(2); most = math.max(most, math.abs(dbg.get(ending("front"), "angle"))) end
    dbg.replay()
    T.check("FIX-3752 Windy Flags : un coup vaut un demi-tour au plus", most > 0.05 and most <= 0.5001, most)
end

return T.parts({
    { "Écrit dans les contenus", written },
    { "Contenus un par un", named },
    { "Nuée", swarm },
    { "Vidéo répétée", clip },
    { "À la manette", pads },
    { "Scènes jouées", scenes },
})
