-- v390_noeuds_2_b.lua — défauts d'avant la 3.9 corrigés dans les nœuds : MIDI et OSC envoyés, objets portés, particules, bancs de
-- textures, effets d'image, ciels, plans de caméra, ponts de matière, modèles importés (FIX-3150 à FIX-3199).

local T = require "tests.harness"

local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); T.wait(2) end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, tostring(value)) end
    T.wait(2)
end
local function put(name, values) for port, value in pairs(values) do dbg.set(name, port, value) end end
local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
--- Écart moyen entre deux images, de 0 à 255.
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

-- ── Sortie MIDI ───────────────────────────────────────────────────────────

local function midi()
    reset()
    dbg.midi_ports({}, { "Synthé" })
    add("MidiOutputNode", "sortie")
    -- L'appareil est là quand une note en part.
    T.wait_until(function()
        dbg.set("sortie", "send_note", 1); T.wait(2); dbg.set("sortie", "send_note", 0); T.wait(2)
        return #dbg.midi_sent() > 0
    end, 200)
    local function sent(values)
        dbg.midi_sent(); put("sortie", values); T.wait(3)
        return table.concat(dbg.midi_sent(), "|")
    end
    T.equal("FIX-3150 une force de 200 reste à 127", sent { velocity = 200, send_note = 1 }, "Synthé: 90 3C 7F")
    sent { send_note = 0 }
    T.equal("FIX-3151 un contrôleur à 1,2 aussi", sent { cc_value = 1.2, send_cc = 1 }, "Synthé: B0 00 7F")
    T.equal("FIX-3152 une force de 100 part comme avant", sent { velocity = 100, send_note = 1 }, "Synthé: 90 3C 64")
    sent { send_note = 0, send_cc = 0 }

    dbg.set("sortie", "led_velocity", 127); T.wait(2)
    local first = sent { led_note = 5 }
    local second = sent { led_note = 6 }
    T.equal("FIX-3153 un voyant s'éteint avant le suivant", first .. "|" .. second, "Synthé: 90 05 7F|Synthé: 90 05 00|Synthé: 90 06 7F")
    T.equal("FIX-3154 à -1, il s'éteint", sent { led_note = -1 }, "Synthé: 90 06 00")
    sent { led_note = 7 }
    dbg.set_enabled("sortie", false); T.wait(3)
    T.equal("FIX-3155 nœud éteint, le voyant aussi", table.concat(dbg.midi_sent(), "|"), "Synthé: 90 07 00")
    dbg.midi_ports({}, {}); T.wait(40)
end

-- ── OSC envoyé ────────────────────────────────────────────────────────────

local function osc()
    reset()
    add("OscOutputNode", "envoi", { target_ip = "regie.local", target_port = 9133 })
    dbg.set("envoi", "value1", 0.5)
    T.check("FIX-3176 une adresse illisible est dite", T.wait_until(function() return dbg.node_error("envoi"):find("regie.local", 1, true) end, 120), dbg.node_error("envoi"))
    dbg.set_param("envoi", "target_ip", "127.0.0.1")
    T.check("FIX-3177 une vraie adresse efface la marque", T.wait_until(function() return dbg.node_error("envoi") == "" end, 120), dbg.node_error("envoi"))
end

-- ── Objets ────────────────────────────────────────────────────────────────

local function objects()
    reset()
    add("SceneObjectNode", "socle", { mesh_file = "cube.mesh" }); add("SceneObjectNode", "bras", { mesh_file = "cube.mesh" })
    put("socle", { ["scale.x"] = 1333, ["scale.y"] = 1333, ["scale.z"] = 1333 })
    put("bras", { ["scale.x"] = 0.2, ["scale.y"] = 0.2, ["scale.z"] = 0.2 }); T.wait(4)
    local free = dbg.shown_place("bras").size
    dbg.reparent("bras", "socle"); T.wait(4)
    T.near("FIX-3156 porté par un objet très grossi, il garde sa taille", dbg.shown_place("bras").size, free, free * 0.01)
    T.reopen("noeuds_2_b_porte")
    T.check("FIX-3157 et dans le projet rouvert", T.wait_until(function()
        local place = dbg.shown_place("bras"); return place and math.abs(place.size - free) < free * 0.01
    end, 200), dbg.shown_place("bras") and dbg.shown_place("bras").size)

    reset()
    add("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" }); add("MathNode", "place")
    dbg.select("bloc"); T.wait(3)
    dbg.handle_drag("translate", 0, 80, 0); T.wait(35)
    local moved = dbg.shown_place("bloc").x
    dbg.link("place", "out", "bloc", "position.x"); T.frames(3)
    T.check("FIX-3158 relié, l'objet quitte aussitôt son décalage", math.abs(moved) > 1 and math.abs(dbg.shown_place("bloc").x) < 0.01,
        string.format("%.2f puis %.2f", moved, dbg.shown_place("bloc").x))
end

-- ── Particules ────────────────────────────────────────────────────────────

local function grains()
    reset()
    dbg.editor_camera(true)
    local empty = dbg.image_stats()
    add("ParticleNode", "grains")
    local function seen() return gap(empty, dbg.image_stats()) > 0.3 end
    T.wait_until(seen, 600)
    dbg.set("grains", "particle_size", 0); T.wait(4)
    T.check("FIX-3159 une taille de 0 ne montre rien", dbg.particles("grains").count > 0 and not seen(), gap(empty, dbg.image_stats()))
    dbg.set("grains", "particle_size", -1)
    T.check("FIX-3160 à -1, la taille du modèle revient", T.wait_until(seen, 300))
    dbg.set_param("grains", "template", "Rien/Rien")
    T.check("FIX-3161 un modèle introuvable est nommé", T.wait_until(function() return dbg.node_error("grains"):find("Rien/Rien", 1, true) end, 60), dbg.node_error("grains"))
    dbg.set_param("grains", "template", "Examples/Smoke")
    T.check("FIX-3162 un vrai modèle efface la marque", T.wait_until(function() return dbg.node_error("grains") == "" end, 60), dbg.node_error("grains"))
end

-- ── Bancs de textures ─────────────────────────────────────────────────────

local function banks()
    reset()
    add("MultiTextureBankNode", "banc", { presets = "RustySteel.jpg;Water01.jpg;clouds.jpg;BumpyMetal.jpg", slot_count = 1 })
    local function at() return dbg.get("banc", "current_preset_index") end
    dbg.set("banc", "goto_index", 2); T.wait(3)
    dbg.set("banc", "goto_index", -1); T.wait(3)
    dbg.set("banc", "next_preset", 1); T.wait(3); dbg.set("banc", "next_preset", 0); T.wait(3)
    local moved = at()
    dbg.set("banc", "goto_index", 2); T.wait(3)
    T.check("FIX-3163 le même banc se redemande", moved == 3 and at() == 2, moved .. " puis " .. at())

    dbg.set_param("banc", "slot_count", "3"); dbg.set_param("banc", "presets", "RustySteel.jpg||clouds.jpg")
    T.wait_until(function() return dbg.get_param("banc", "slot_2_texture") ~= "" end, 200)
    T.equal("FIX-3164 une place vide reste vide", dbg.get_param("banc", "slot_1_texture"), "")
    T.equal("FIX-3165 la suivante ne se décale pas", dbg.get_param("banc", "slot_2_texture"), "clouds.jpg")

    reset()
    add("MultiTextureBankNode", "banc", { presets = "RustySteel.jpg;Water01.jpg;clouds.jpg;BumpyMetal.jpg", slot_count = 1, mode = "random" })
    local function played()
        local places = {}
        dbg.replay(8); T.frames(2)
        for _ = 1, 8 do
            dbg.set("banc", "next_preset", 1); T.frames(2); dbg.set("banc", "next_preset", 0); T.frames(2)
            places[#places + 1] = string.format("%.0f", at())
        end
        dbg.replay(); T.wait(3)
        return table.concat(places, " ")
    end
    local first = played()
    dbg.set("banc", "next_preset", 1); T.wait(3); dbg.set("banc", "next_preset", 0); T.wait(3)
    T.equal("FIX-3166 au hasard, la même partie donne les mêmes bancs", played(), first)
end

-- ── Effets d'image et ciels ───────────────────────────────────────────────

local function twins()
    reset()
    add("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" }); add("LightNode", "lampe")
    add("PostProcessNode", "image", { compositor = "Invert" }); T.wait(4)
    local inverted = dbg.image_stats()
    dbg.rename("image", "lueur"); T.wait(4)
    add("PostProcessNode", "image", { compositor = "Vignette" }); T.wait(4)
    dbg.set("image", "enabled", 0); T.wait(6)
    T.near("FIX-3167 éteindre l'un laisse l'autre", gap(inverted, dbg.image_stats()), 0, 1)

    reset()
    add("SkyboxNode", "caché", { sky_type = "skybox" }); add("SkyboxNode", "montré", { sky_type = "skybox" })
    dbg.set_param("montré", "sky_type", "gradient"); T.wait(3); dbg.set_param("montré", "sky_type", "skybox")
    T.wait_until(function() return not dbg.waiting() end, 300); T.wait(6)
    local still = dbg.image_stats()
    dbg.set("caché", "rotation", 90); T.wait(5)
    T.near("FIX-3168 le ciel caché ne tourne pas celui qu'on voit", gap(still, dbg.image_stats()), 0, 0.5)
    dbg.set("montré", "rotation", 90); T.wait(5)
    T.check("FIX-3169 celui qu'on voit tourne", gap(still, dbg.image_stats()) > 1, gap(still, dbg.image_stats()))
end

-- ── Plans de caméra ───────────────────────────────────────────────────────

local function hand()
    reset()
    add("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" }); add("ShotNode", "plan", { kind = "fixed" })
    dbg.set("plan", "wobble", 1); T.wait(2)
    dbg.shot_play("plan", 600); T.wait(3)
    local last = dbg.view_now()
    local function step()
        T.frames(1)
        local now = dbg.view_now()
        local far = math.sqrt((now.x - last.x) ^ 2 + (now.y - last.y) ^ 2 + (now.z - last.z) ^ 2)
        last = now
        return far
    end
    local usual = 0
    for _ = 1, 30 do usual = math.max(usual, step()) end
    dbg.set("time", "bpm", 126)
    local jump = math.max(step(), step(), step())
    T.check("FIX-3170 changer le tempo ne fait pas sauter la main", usual > 0 and jump <= usual * 3, string.format("%.4f contre %.4f", jump, usual))
end

-- ── Ponts de matière ──────────────────────────────────────────────────────

local function lent()
    local function bridged()
        reset()
        add("FullscreenOverlayNode", "plan", { material = "Examples/Rocky" })
        add("MaterialBridgeNode", "pont", { material_in = "RustySteel.jpg" })
        dbg.link("plan", "entity", "pont", "entity")
        return T.wait_until(function() return dbg.get_param("plan", "material") ~= "Examples/Rocky" end, 300)
    end
    local function returned() return T.wait_until(function() return dbg.get_param("plan", "material") == "Examples/Rocky" end, 120) end
    local on = bridged()
    T.reopen("noeuds_2_b_pont")
    T.wait_until(function() return dbg.get_param("plan", "material") ~= "Examples/Rocky" end, 300)
    dbg.delete("pont")
    T.check("FIX-3171 rouvert, le plan retrouve sa matière sans le pont", on and returned(), dbg.get_param("plan", "material"))

    bridged()
    dbg.rename("plan", "toile"); T.wait(10); dbg.delete("pont")
    T.check("FIX-3172 renommé aussi", T.wait_until(function() return dbg.get_param("toile", "material") == "Examples/Rocky" end, 120), dbg.get_param("toile", "material"))

    bridged()
    dbg.ui_delete("plan"); T.wait(6); dbg.undo(); T.wait_until(function() return T.exists("plan") end, 100); T.wait(10)
    dbg.delete("pont")
    T.check("FIX-3173 et sa suppression annulée", returned(), dbg.get_param("plan", "material"))
end

-- ── Boucles, choix, modèles, Art-Net ──────────────────────────────────────

local function loops()
    reset()
    dbg.editor_camera(true)
    add("SculptNode", "forme"); add("LightNode", "lampe")
    local function at(beat) dbg.replay(beat); T.frames(4); return dbg.image_stats() end
    local usual, closing = gap(at(100), at(100.2)), gap(at(12566.27), at(12566.47))
    dbg.replay(); T.wait(3)
    T.check("FIX-3179 la forme ne saute pas quand sa boucle se referme", closing < usual * 3 + 0.5, string.format("%.2f contre %.2f", closing, usual))
end

local function choices()
    reset()
    add("MathNode", "calcul"); dbg.set("calcul", "operation", 2); T.wait(3)
    T.equal("FIX-3180 la liste suit l'entrée", dbg.get_param("calcul", "operation"), "multiply")

    add("AudioAnalyzerNode", "analyse"); add("ArtnetOutputNode", "dmx")
    dbg.artnet_quick_assign("dmx"); T.wait(3)
    local linked = 0
    for _, link in ipairs(dbg.graph_links()) do if link:find("analyse.band_", 1, true) and link:find("-> dmx.", 1, true) then linked = linked + 1 end end
    T.equal("FIX-3183 trois bandes du son partent vers les lampes", linked, 3)
end

local function models()
    reset()
    local path = T.tmp("noeuds_2_b_modele.obj"):gsub("\\", "/")
    write(path, "v 0 0 0\nv 40 0 0\nf 1 2")
    add("SceneObjectNode", "objet", { mesh_file = path })
    T.check("FIX-3181 un modèle coupé est dit", T.wait_until(function() return dbg.node_error("objet") ~= "" end, 300), dbg.node_error("objet"))
    write(path, "v 0 0 0\nv 40 0 0\nv 0 40 0\nv 0 0 40\nf 1 3 2\nf 1 2 4\nf 1 4 3\nf 2 3 4\n")
    T.check("FIX-3182 le fichier entier paraît sans rien toucher", T.wait_until(function() return dbg.node_error("objet") == "" end, 600), dbg.node_error("objet"))
    dbg.delete("objet"); T.wait(3); os.remove(path)
end

return T.parts({
    { "Sortie MIDI", midi },
    { "OSC envoyé", osc },
    { "Objets portés et reliés", objects },
    { "Particules", grains },
    { "Bancs de textures", banks },
    { "Effets et ciels", twins },
    { "Main de la caméra", hand },
    { "Matière prêtée", lent },
    { "Boucle des formes", loops },
    { "Choix et Art-Net", choices },
    { "Modèle corrigé", models },
})
