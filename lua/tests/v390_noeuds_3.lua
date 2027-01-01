-- v390_noeuds_3.lua — nœuds d'avant la 3.9 : fondu entre vidéos, banque et découpeur de vidéo, suites d'images, déclencheur, texte,
-- essaim, tunnel, partage d'image (FIX-3200 à FIX-3299).

local T = require "tests.harness"

local LAVA, DANCER, CITY = "resources/pack/video/lava.ogg", "resources/pack/video/dancer.ogg", "resources/pack/video/city.ogg"

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(3)
end
local function fresh()
    dbg.replay(); dbg.new(); T.wait(5)
    dbg.hdr(true); dbg.tempo(120); dbg.timeline_paused(false); dbg.performance_mode(true); T.wait(4)
end
local function see(wait) T.ready(wait or 10); return dbg.image_stats() end
--- Écart moyen entre deux images, de 0 à 255.
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
local function fine(id, name) return T.equal(id, dbg.node_error(name) or "", "") end
--- Le nœud `name`, en plein écran.
local function screen(name, port)
    add("FullscreenOverlayNode", "ecran")
    dbg.link(name, port, "ecran", "material_source"); T.wait(4)
end
local function video(name, file)
    add("TheoraClipNode", name, { filename = file })
    T.wait_until(function() return dbg.get(name, "playing") == 1 and (dbg.get_param(name, "texture_out") or "") ~= "" end, 900)
end
--- Vrai si `port` passe à 1 dans les images qui suivent.
local function fires(name, port) return T.wait_until(function() return dbg.get(name, port) == 1 end, 10) end
local function export(name, from, to)
    local place = dbg.user_folder("exports") .. "/noeuds3_" .. os.time() .. "_" .. name
    dbg.export_part { target = place, width = 160, height = 90, fps = 30, from = from, to = to }
    T.wait_until(function() return not dbg.exporting() end, 6000)
    T.wait(3)
    local pictures = {}
    for i, n in ipairs({ 1, 20, 40 }) do
        local file = io.open(string.format("%s/frame_%06d.png", place, n), "rb")
        pictures[i] = file and file:read("a") or ""
        if file then file:close() end
    end
    return pictures
end

return T.parts({
    { "Fondu entre deux vidéos", function()
        fresh()
        video("a", LAVA); video("b", DANCER)
        add("VideoCrossfadeNode", "fondu"); screen("fondu", "material_ready")
        dbg.link("a", "material_ready", "fondu", "clip_a"); T.wait(10)
        dbg.link("b", "material_ready", "fondu", "clip_b"); T.wait(10)
        fine("FIX-3200 la seconde vidéo reliée après la première", "fondu")
        dbg.set("a", "play", 0); dbg.set("b", "play", 0)
        local function mixes(id, what)
            dbg.set("fondu", "beta", 0); local first = see()
            dbg.set("fondu", "beta", 1); local second = see()
            T.check(id .. " " .. what .. " : le mélange agit", gap(first, second) > 2, gap(first, second))
        end
        mixes("FIX-3201", "deux vidéos")
        dbg.set_param("a", "key", "color"); T.wait(6)
        dbg.set_param("a", "filename", CITY); T.wait(6)
        fine("FIX-3202 une image qui change ne casse pas le fondu", "fondu")
        mixes("FIX-3202", "après un autre fichier")
        dbg.ui_delete("a"); T.wait(4); dbg.ui_delete("b"); T.wait(10)
        T.equal("FIX-3203 sans vidéo, il n'est pas prêt", dbg.get("fondu", "material_ready"), 0)
        T.equal("FIX-3203 et ne nomme plus d'image", dbg.get_param("fondu", "texture_out"), "")
        dbg.undo(); T.wait(4); dbg.undo()
        T.check("FIX-3204 l'annulation les rend", T.wait_until(function() return dbg.get("fondu", "material_ready") == 1 end, 900))
        -- La durée de l'aller et retour change en direct sans que le mélange saute.
        dbg.replay(500); dbg.set("fondu", "auto_crossfade_bpm", 8); T.frames(6)
        local before, most = dbg.image_stats(), 0
        for i = 1, 20 do
            dbg.set("fondu", "auto_crossfade_bpm", 8 + i * 0.05); T.frames(1)
            local now = dbg.image_stats()
            most, before = math.max(most, gap(before, now)), now
        end
        dbg.set("fondu", "auto_crossfade_bpm", 0); dbg.set("fondu", "beta", 0); T.frames(4); local first = dbg.image_stats()
        dbg.set("fondu", "beta", 1); T.frames(4)
        T.check("FIX-3205 sa durée change sans saut", most < 0.35 * gap(first, dbg.image_stats()), most .. " sur " .. gap(first, dbg.image_stats()))
        dbg.replay()
    end },

    { "Calage d'une sortie sous un nœud", function()
        fresh()
        local id = dbg.output_add(640, 480); T.wait(4)
        dbg.output_warp(id, 0.05, 0.02, 0.95, 0, 0, 1, 1, 0.98); dbg.output_blend(id, 0.1, 0.2, 0, 0, 1.8); T.wait(4)
        local before = dbg.output_state(id)
        add("WarpNode", "calage", { output_id = id, tl_x = 0.3 }); add("BlendNode", "bords", { output_id = id, left = 0.4 }); T.wait(6)
        T.check("FIX-3206 les nœuds agissent", dbg.output_state(id) ~= before)
        local path = T.tmp("calage.bbfx-project")
        dbg.save(path); T.wait(4); dbg.new(); T.wait(4); dbg.load(path); T.wait(10)
        dbg.set("calage", "enabled", 0); dbg.set("bords", "enabled", 0); T.wait(6)
        T.equal("FIX-3206 enregistrés allumés, éteints ensuite : le calage fait à la main revient", dbg.output_state(id), before)
        dbg.output_remove(id); os.remove(path); T.wait(4)
    end },

    { "Banque de vidéos", function()
        fresh()
        add("VideoLibraryNode", "banque", { clips = LAVA .. "; " .. DANCER, play = 1 })
        T.check("FIX-3207 un espace après le point-virgule ne gêne pas", T.wait_until(function() return dbg.get("banque", "time") > 0.2 end, 900))
        fine("FIX-3207 sans erreur", "banque")
        dbg.set_param("banque", "clips", CITY .. ";" .. DANCER); T.wait(1)
        dbg.set_param("banque", "clips", LAVA .. ";" .. DANCER)
        T.check("FIX-3208 revenir vite à la vidéo montrée la garde", T.wait_until(function() return dbg.get("banque", "material_ready") == 1 end, 900))
        local at = dbg.get("banque", "time")
        T.check("FIX-3208 et elle avance", T.wait_until(function() return dbg.get("banque", "time") ~= at end, 200))
        dbg.set("banque", "index", 2); T.wait(4)
        dbg.set_param("banque", "clips", LAVA .. ";" .. DANCER .. ";" .. CITY)
        T.check("FIX-3209 un numéro demandé trop tôt n'est pas oublié", T.wait_until(function() return dbg.get("banque", "current_index") == 2 end, 60))
        dbg.set("banque", "goto_index", 1); T.wait(3); dbg.set("banque", "goto_index", -1); T.wait(3)
        dbg.set("banque", "next", 1); T.wait(3); dbg.set("banque", "next", 0); T.wait(3)
        dbg.set("banque", "goto_index", 1); T.wait(3)
        T.equal("FIX-3210 la même vidéo se demande deux fois", dbg.get("banque", "current_index"), 1)
        dbg.set("banque", "goto_index", -1); dbg.set("banque", "index", 0); dbg.set_param("banque", "clips", "nulle_part.ogv")
        T.check("FIX-3211 une vidéo absente est dite", T.wait_until(function() return (dbg.node_error("banque") or ""):find("nulle_part", 1, true) end, 300), dbg.node_error("banque"))
        T.equal("FIX-3211 et ne joue pas", dbg.get("banque", "is_playing"), 0)
    end },

    { "Découpeur de vidéo", function()
        fresh()
        video("clip", LAVA)
        add("VideoSlicerNode", "extrait", { in_point = 0.5, out_point = 0.75 })
        dbg.link("clip", "material_ready", "extrait", "clip"); T.wait(20)
        local total = dbg.video_total_frames("clip")
        local function inside() local at = dbg.video_blitted_index("clip") / total; return at > 0.45 and at < 0.8, at end
        dbg.set_param("extrait", "auto_play", "false"); T.wait(10)
        local held = dbg.video_blitted_index("clip"); T.wait(60)
        T.equal("FIX-3212 arrêté, l'extrait tient son image", dbg.video_blitted_index("clip"), held)
        T.check("FIX-3212 dans ses bornes", inside())
        dbg.set_param("extrait", "auto_play", "true"); dbg.set("clip", "beats", 8); T.wait(20)
        local out
        for _ = 1, 60 do T.wait(1); local ok, at = inside(); if not ok then out = at end end
        T.check("FIX-3213 une vidéo calée au tempo garde les bornes de l'extrait", not out, out)
        dbg.set("clip", "beats", 0)
        screen("extrait", "material_ready")
        local first = export("extrait1", 0, 3); T.wait(37)
        local second = export("extrait2", 0, 3)
        T.check("FIX-3214 deux exports d'un extrait : les mêmes images", #first[1] > 500 and first[1] == second[1] and first[3] == second[3])
        dbg.unlink("clip", "material_ready", "extrait", "clip"); T.wait(6)
        T.equal("FIX-3215 sans vidéo, il ne nomme plus d'image", dbg.get_param("extrait", "texture_out"), "")
    end },

    { "Suites d'images", function()
        fresh()
        add("TextureCycleNode", "images", { textures = "RustySteel.jpg; Water01.jpg;BumpyMetal.jpg", transition_time = 0 }); T.ready(6)
        fine("FIX-3216 un espace après le point-virgule ne gêne pas", "images")
        dbg.set("images", "next", 1); T.wait_until(function() return dbg.get("images", "next_index") == 1 end, 10); T.wait(1)
        T.equal("FIX-3217 un passage de 0 seconde est immédiat", dbg.get("images", "current_index"), 1)
        dbg.set("images", "next", 0); T.wait(3)
        dbg.set("images", "goto_index", 2); T.wait(3); dbg.set("images", "goto_index", -1); T.wait(3)
        dbg.set("images", "next", 1); T.wait(3); dbg.set("images", "next", 0); T.wait(3)
        dbg.set("images", "goto_index", 2); T.wait(3)
        T.equal("FIX-3218 la même image se demande deux fois", dbg.get("images", "next_index"), 2)
        dbg.set("images", "goto_index", -1); dbg.set_param("images", "textures", "absente.jpg"); T.wait(6)
        T.equal("FIX-3219 une image absente n'est pas prête", dbg.get("images", "texture_ready"), 0)
        T.check("FIX-3219 et le nœud la nomme", (dbg.node_error("images") or ""):find("absente.jpg", 1, true) ~= nil, dbg.node_error("images"))
        add("TextureSetNode", "couples", { presets = "RustySteel.jpg | Water01.jpg | -0.5;BumpyMetal.jpg|Chrome.jpg|1", transition_time = 0 }); T.ready(6)
        T.equal("FIX-3220 un couple écrit avec des espaces est prêt", dbg.get("couples", "texture_a_ready") + dbg.get("couples", "texture_b_ready"), 2)
        add("SceneObjectNode", "boule"); add("TextureNode", "peau", { texture = "absente.jpg" }); dbg.link("boule", "entity", "peau", "entity"); T.wait(6)
        T.check("FIX-3221 une texture absente est dite", (dbg.node_error("peau") or ""):find("absente.jpg", 1, true) ~= nil, dbg.node_error("peau"))
    end },

    { "Un export part de zéro, le direct retrouve son compte", function()
        fresh()
        add("TextureCycleNode", "images", { textures = "RustySteel.jpg;Water01.jpg;BumpyMetal.jpg;Chrome.jpg", mode = "random", transition_time = 0 })
        add("LFONode", "pouls", { waveform = 2, frequency = 2, beat_sync = 1 })
        dbg.link("pouls", "out", "images", "next"); screen("images", "texture_ready"); T.ready(40)
        dbg.timeline_paused(true); T.wait(4)
        local first = export("tirage1", 8, 11); T.wait(37)
        local second = export("tirage2", 8, 11)
        T.check("FIX-3222 deux exports d'une suite tirée au sort : les mêmes images", #first[1] > 500 and first[1] == second[1] and first[2] == second[2] and first[3] == second[3])
        dbg.unlink("pouls", "out", "images", "next"); dbg.set("images", "next", 0); T.wait(3)
        dbg.set("images", "goto_index", 3); T.wait(3); dbg.set("images", "goto_index", -1); T.wait(3)
        export("compte", 8, 9)
        T.equal("FIX-3223 après l'export, le direct montre encore son image", dbg.get("images", "current_index"), 3)
        dbg.timeline_paused(false)
    end },

    { "Déclencheur", function()
        fresh()
        add("TriggerNode", "coup", { hold_time = "0" })
        dbg.set("coup", "in", 1)
        T.check("FIX-3224 sans durée de maintien, une montée se voit une image", fires("coup", "trigger"))
        T.wait(3)
        T.equal("FIX-3224 et une seule", dbg.get("coup", "trigger"), 0)
        dbg.set("coup", "in", 0.5); dbg.set("coup", "threshold", 0.8); T.wait(4)
        dbg.set("coup", "threshold", 0.2)
        T.check("FIX-3225 un seuil qui passe sous la valeur déclenche", fires("coup", "trigger"))
    end },

    { "Texte", function()
        fresh()
        dbg.timeline_paused(true)
        add("TextNode", "titre", { text = "MOVE", beats = 1, come_in = 0.5, flat = "true", size = 40 })
        dbg.seek(20.1); local early = see()
        dbg.seek(20.9); local late = see()
        T.check("FIX-3226 un texte seul n'entre qu'une fois", late.mean > 1 and gap(early, late) < 0.5, gap(early, late))
        set("titre", { beats = 0 })
        dbg.seek(42); T.wait(4); dbg.seek(8); T.wait(4); dbg.seek(9)
        T.check("FIX-3227 après un retour en arrière, le mot est là", gap(late, see()) < 0.5, gap(late, dbg.image_stats()))
        -- L'image du mot suit l'espacement : à 0,6 les lettres vont toujours d'un bord à l'autre, avec du vide entre elles.
        set("titre", { shown = "nowhere", come_in = 0, text = "MMMM", spacing = 0.6 })
        screen("titre", "texture_ready")
        --- Première et dernière colonnes où passe une lettre, et la plus sombre entre elles.
        local function columns()
            local now, from, to, gap_ = see(20), 99, 0, 255
            local lit = {}
            for c = 1, 16 do lit[c] = 0 for row = 1, 9 do lit[c] = math.max(lit[c], now.thumb[((row - 1) * 16 + c - 1) * 3 + 1]) end if lit[c] > 40 then from, to = math.min(from, c), c end end
            for c = from, to do gap_ = math.min(gap_, lit[c]) end
            return from, to, gap_
        end
        local from, to, empty = columns()
        set("titre", { spacing = 0 })
        local tight_from, tight_to, tight = columns()
        T.check("FIX-3228 l'image du mot suit l'espacement des lettres", from == tight_from and to == tight_to and empty < 40 and tight > 100,
            string.format("colonnes %d à %d, vide %.0f ; serré %d à %d, %.0f", from, to, empty, tight_from, tight_to, tight))
        dbg.timeline_paused(false)
    end },

    { "Essaim", function()
        fresh()
        dbg.replay(0)
        add("SwarmNode", "essaim", { layout = "grid", count = 1024, columns = 8, length = 0, size = 60, mesh = "absent.mesh" })
        T.ready(20)
        T.check("FIX-3229 un modèle absent reste nommé une fois les copies en place", (dbg.node_error("essaim") or ""):find("absent.mesh", 1, true) ~= nil, dbg.node_error("essaim"))
        dbg.set_param("essaim", "mesh", "sphere.mesh"); T.ready(20)
        fine("FIX-3229 et le bon modèle efface l'erreur", "essaim")
        add("LightNode", "lampe", { ["position.z"] = 100 })
        -- Le bout d'une grille profonde, avancé devant la caméra : le milieu de l'essaim est loin derrière elle.
        dbg.set("essaim", "position.z", 420); dbg.set("essaim", "position.y", -20)
        T.check("FIX-3230 le bout d'une grille profonde reste à l'image", see(12).busy > 0.02, dbg.image_stats().busy)
        dbg.replay()
    end },

    { "Tunnel", function()
        fresh()
        dbg.replay(0)
        add("TunnelNode", "tube", { path = "chance", bend = 0.35, fork_every = 40, speed = 0, screen = 1 }); T.ready(20)
        --- Écart d'image pour une paroi qui ondule, à ce battement.
        local function shaken(beat)
            dbg.replay(beat); dbg.set("tube", "wave", 0); T.frames(8); local calm = dbg.image_stats()
            dbg.set("tube", "wave", 0.24); T.frames(4)
            return gap(calm, dbg.image_stats())
        end
        dbg.set("tube", "speed", 1)
        local near, far = shaken(0), shaken(1003)
        T.check("FIX-3231 une paroi qui bouge ne déplace pas le trajet, si loin qu'on soit", far < 2 * near + 1, far .. " au loin, " .. near .. " au départ")
        set("tube", { wave = 0, speed = 4, fork_every = 62 }); dbg.replay(100); T.frames(4)
        local before, most = math.abs(dbg.get("tube", "forking")), 0
        for i = 1, 200 do
            dbg.set("tube", "fork_every", 62 - i * 0.11); T.frames(1)
            local now = math.abs(dbg.get("tube", "forking"))
            if before == 0 then most = math.max(most, now) end
            before = now
        end
        T.check("FIX-3232 la distance des embranchements change sans en déplacer un sous l'œil", most < 0.3, most)
        fine("FIX-3233 sans erreur", "tube")
        dbg.replay()
    end },
    { "Fondu d'images", function()
        --- Une image unie, haut et bas de clartés différentes.
        local function sheet(name, top, bottom)
            local path, pixels = T.tmp(name .. ".bmp"), string.rep(string.char(bottom, bottom, bottom), 64 * 32) .. string.rep(string.char(top, top, top), 64 * 32)
            local f = assert(io.open(path, "wb"))
            f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, 64, 64, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
            f:close()
            return bbfx.images.load(path).getTextureName()
        end
        local dark, light = sheet("fondu_noir", 60, 0), sheet("fondu_blanc", 255, 180)
        --- Clartés au départ, au milieu d'un passage de deux secondes, puis après lui.
        local function passage(name)
            local before = see(6)
            dbg.set(name, "next", 1)
            T.wait_until(function() return dbg.get(name, "transition_progress") >= 0.45 end, 240)
            local at, middle = dbg.get(name, "transition_progress"), dbg.image_stats()
            T.wait_until(function() return dbg.get(name, "transition_progress") == 0 end, 240)
            dbg.set(name, "next", 0)
            return before, middle, see(6), at
        end
        local function melts(id, before, middle, after, at)
            local part = (middle.mean - before.mean) / math.max(after.mean - before.mean, 0.001)
            T.check(id .. " l'image est entre les deux au milieu du passage", after.mean > before.mean + 40 and part > 0.15 and part < 0.85, part .. " à " .. at)
        end
        fresh()
        add("TextureCycleNode", "suite", { textures = dark .. ";" .. light, transition_time = 2 }); screen("suite", "texture_ready")
        local before, middle, after, at = passage("suite")
        melts("FIX-3234", before, middle, after, at)
        local cells = #middle.thumb
        local up, down = 0, 0
        for i = 1, cells do if i <= cells / 2 then up = up + middle.thumb[i] else down = down + middle.thumb[i] end end
        T.check("FIX-3234 et à l'endroit", up > down * 1.1, up / cells .. " en haut, " .. down / cells .. " en bas")
        T.equal("FIX-3234 rien n'est mêlé hors du passage", dbg.get_param("suite", "texture_out") or "", "")
        dbg.set_param("suite", "transition", "cut"); T.wait(3)
        local start, still, last = passage("suite")
        T.check("FIX-3235 au choix, une coupe à la fin du passage", gap(start, still) < 1 and gap(start, last) > 40, gap(start, still) .. " puis " .. gap(start, last))
        fresh()
        add("TextureSetNode", "couples", { presets = dark .. "|" .. dark .. "|1;" .. light .. "|" .. light .. "|1", transition_time = 2 })
        add("TextureBlendNode", "blend"); dbg.link("couples", "texture_a_ready", "blend", "tex_a_source"); dbg.link("couples", "texture_b_ready", "blend", "tex_b_source")
        screen("blend", "material_ready")
        melts("FIX-3236 un jeu de couples :", passage("couples"))
        fine("FIX-3236 sans erreur", "couples")
    end },
    { "Brume", function()
        fresh()
        add("LightNode", "lampe"); add("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" })
        add("FogNode", "brume", { fog_type = "none", ["color.r"] = 1, ["color.g"] = 0, ["color.b"] = 0 })
        local clear = see(12)
        --- Ce que la brume change à l'image.
        local function veil(kind, density)      -- sur le bloc seulement : le fond, lui, est pris des deux façons
            set("brume", { fog_type = kind, density = density })
            local now, sum = see(8), 0
            for part = 1, 6 do local i = (4 * 16 + 7) * 3 + part; sum = sum + math.abs(now.thumb[i] - clear.thumb[i]) / 6 end
            return sum
        end
        local thin, thinner = veil("exp", 0.0012), veil("exp2", 0.0012)
        T.check("FIX-3237 « exp2 » reste claire de près", thinner < thin * 0.75, thinner .. " contre " .. thin)
        local path = T.tmp("brume.bbfx-project")
        dbg.save(path); dbg.json_set(path, "/version", '"3.8.0"'); dbg.load(path); T.wait(6); T.ready(6)
        T.equal("FIX-3238 un projet d'avant garde la brume qu'il montrait", dbg.get_param("brume", "fog_type"), "exp")
        add("TextureCycleNode", "suite"); dbg.save(path); dbg.json_set(path, "/version", '"3.8.0"'); dbg.load(path); T.wait(6); T.ready(6)
        T.equal("FIX-3238 et ses suites d'images coupent", dbg.get_param("suite", "transition"), "cut")
        os.remove(path)
    end },
})
