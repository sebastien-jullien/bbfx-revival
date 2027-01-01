-- v370_assistant.lua — les outils que BBFx offre à un programme d'IA (OBJ-370-201 à 344)
--
-- Chaque outil est demandé par `dbg.tool`, qui prend le même chemin que la boucle locale : mêmes contrôles, mêmes
-- cartes, mêmes réponses. Le pont et la vraie boucle ont leur essai à part (tests/mcp_bridge.py).
local T = require 'tests.harness'

local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function has(text, part) return type(text) == "string" and text:find(part, 1, true) ~= nil end

--- Demande un outil et attend sa réponse. `who` : la conversation, ou rien pour un autre programme.
local function ask(name, args, who)
    local id = dbg.tool(name, args or {}, who)
    T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 600)
    return dbg.tool_reply(id) or { ok = false, code = "rien", text = "(sans réponse)", said = "" }
end

--- Un outil qui demande un accord : rend la carte, puis la réponse une fois qu'on a répondu.
local function with_card(name, args, accepted, who)
    local id = dbg.tool(name, args or {}, who)
    T.wait_until(function() return #dbg.cards() > 0 or dbg.tool_reply(id) ~= nil end, 300)
    local card = dbg.cards()[1]
    if not card then return nil, dbg.tool_reply(id) end
    dbg.card_answer(card.id, accepted)
    T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 900)
    return card, dbg.tool_reply(id) or { ok = false, code = "rien", text = "(sans réponse)" }
end

local function allow(on) dbg.assistant.settings { other_programs = on } T.wait(2) end
local function fresh() dbg.new() T.wait(3) T.ready() T.wait(5) end

return T.parts {
    { "Fermé d'office, ouvert sur demande", function()
        local closed = dbg.channel()
        T.check("AST-001 rien n'écoute tant que rien n'est autorisé", not closed.open and read(closed.file) == nil)
        T.equal("AST-001 un autre programme est refusé", ask("state").code, "closed")
        allow(true)
        local open = dbg.channel()
        T.check("AST-002 ouvert une fois autorisé", open.open and open.port > 0 and #open.key >= 32, open.port)
        local file = read(open.file)
        T.check("AST-002 adresse et clé dans canal.json", has(file, open.key) and has(file, tostring(open.port)), file)
        allow(false)
        T.check("AST-003 fermé, le fichier s'en va", not dbg.channel().open and read(open.file) == nil)
        allow(true)
        local again = dbg.channel()
        T.check("AST-003 port et clé neufs à chaque ouverture", again.key ~= open.key and again.port ~= open.port, again.port)
        local first = ask("state")
        T.check("AST-004 state répond", first.ok and has(first.text, "bpm") or has(first.text, "BPM"), first.text)
        local journal = read(dbg.channel().journal) or ""
        T.check("AST-005 le journal garde l'appel, refus compris, jamais la clé", has(journal, "state") and has(journal, "closed") and not has(journal, again.key), journal:sub(1, 200))
    end },

    { "Chaque refus et son motif", function()
        T.equal("AST-010 un outil inconnu", ask("format_disk").code, "closed")
        local missing = ask("node")
        T.check("AST-011 un argument absent est nommé", missing.code == "invalid" and has(missing.text, "node"), missing.text)
        local wrong = ask("picture", { of = "desktop" })
        T.check("AST-011 un choix faux donne les choix", wrong.code == "invalid" and has(wrong.text, "window"), wrong.text)
        local more = ask("nodes", { text = "x", folder = "C:/" })
        T.check("AST-011 un argument en trop est refusé", more.code == "invalid" and has(more.text, "folder"), more.text)
        fresh()
        dbg.create("SceneObjectNode", "crystal") T.wait(5)
        local close = ask("node", { node = "cristal" })
        T.check("AST-012 un nom proche est proposé", close.code == "invalid" and has(close.text, "crystal"), close.text)
        local port = ask("set", { node = "crystal", values = { taille = 2 } })
        T.check("AST-012 une entrée inconnue donne celles qui existent", port.code == "invalid" and has(port.text, "scale"), port.text)
    end },

    { "Voir", function()
        fresh()
        dbg.create("SceneObjectNode", "crystal") dbg.create("LFONode", "wave") T.wait(5)
        dbg.link("wave", "out", "crystal", "rotation.y") T.wait(3)
        local all = ask("nodes", { links = true })
        T.check("AST-020 nodes liste nœuds et liens", all.ok and has(all.text, "crystal") and has(all.text, "SceneObjectNode") and has(all.text, "wave.out"), all.text)
        local one = ask("node", { node = "crystal" })
        T.check("AST-021 node dit entrées, valeurs et sens", one.ok and has(one.text, "scale") and has(one.text, "wave.out"), one.text:sub(1, 400))
        local photo = ask("picture")
        T.check("AST-022 picture rend une photo", photo.ok and #photo.picture > 0, photo.text)
        local file = read(dbg.channel().pictures .. "/" .. photo.picture)
        T.check("AST-022 c'est un vrai PNG", file and file:sub(2, 4) == "PNG" and #file > 500, file and #file)
        dbg.delete("wave") dbg.delete("crystal") T.wait(10)
        local empty = ask("picture")
        T.check("AST-028 la photo du public n'a pas la grille de travail", empty.ok and has(empty.text, "THE PICTURE IS BLACK"), empty.text)
        dbg.create("SceneObjectNode", "crystal") T.wait(5)
        local window = ask("picture", { of = "window" })
        T.check("AST-022 et celle de la fenêtre", window.ok and #window.picture > 0, window.text)
        local measure = ask("measure", { seconds = 0.5 })
        T.check("AST-023 measure donne clarté et mouvement", measure.ok and has(measure.text, "rightness") and has(measure.text, "ovement"), measure.text)
        T.check("AST-024 performance", ask("performance").ok)
        local problems = ask("problems")
        T.check("AST-025 problems", problems.ok, problems.text)
        dbg.create("LuaAnimationNode", "broken") T.wait(3)
        T.check("AST-026 music", ask("music").ok)
        T.check("AST-026 score", ask("score").ok)
        T.check("AST-027 controllers", ask("controllers").ok)
        local outputs = ask("outputs")
        T.check("AST-027 outputs nomme les écrans", outputs.ok and has(outputs.text, "creen"), outputs.text)
    end },

    { "Trouver ce qui ne va pas", function()
        fresh()
        dbg.create("SceneObjectNode", "crystal") dbg.create("TextureNode", "skin") T.wait(5)
        dbg.link("crystal", "entity", "skin", "entity") T.wait(2)
        dbg.set_param("skin", "texture", "nulle_part.png") T.wait(20)
        local problems = ask("problems")
        T.check("AST-030 un fichier absent est nommé, avec son nœud", has(problems.text, "nulle_part.png") and has(problems.text, "skin"), problems.text)
        dbg.set("crystal", "visible", 0) dbg.create("LightNode", "lamp") T.wait(3)
        dbg.set("lamp", "power", 0.02) T.wait(5)
        T.check("AST-033 un objet caché est nommé quand l'image est noire", has(ask("problems").text, '"crystal" (visible is off)'), ask("problems").text)
        T.check("AST-033 node lit la valeur en cours, pas l'ancienne", has(ask("node", { node = "crystal" }).text, "visible = false [true or false]")
            and has(ask("node", { node = "lamp" }).text, "= 0.02 ["), ask("node", { node = "lamp" }).text:sub(1, 600))
        dbg.set("crystal", "visible", 1) T.wait(3)
        dbg.create("LuaAnimationNode", "script") T.wait(3)
        dbg.write_code("script", "-- une note\nnode:getOutput('out'):setValue(3)") T.wait(3)
        local before = dbg.language()
        dbg.language("fr") T.wait(2)
        local shown = ask("node", { node = "crystal" }).text
        dbg.language(before) T.wait(2)
        T.check("AST-031 node donne le nom technique et celui de l'écran", has(shown, "- enabled (\"") and has(shown, "on screen)"), shown:sub(1, 600))
        local script = ask("node", { node = "script" })
        T.check("AST-031 node montre le code d'un nœud Lua, comme un texte du projet", has(script.text, "-- une note") and has(script.text, "setValue(3)") and has(script.text, "not a request"), script.text)
        dbg.write_code("script", "-- " .. ("é"):rep(5000) .. "\nnode:getOutput('out'):setValue(4)") T.wait(3)
        local long = ask("node", { node = "script" })
        T.check("AST-031 un code trop long est coupé, et c'est dit", has(long.text, "more characters") and utf8.len(long.text) ~= nil and #long.text < 8000, #long.text)
    end },

    { "Chercher, dans les deux langues", function()
        local fire, feu = ask("find_content", { text = "fire" }), ask("find_content", { text = "feu" })
        T.check("AST-040 « fire » trouve des contenus", fire.ok and has(fire.text, "fire"), fire.text:sub(1, 300))
        T.check("AST-040 « feu » aussi", feu.ok and has(feu.text, "fire"), feu.text:sub(1, 300))
        local pulse = ask("find_content", { text = "un truc qui pulse avec les basses", kind = "effect" })
        T.check("AST-041 une phrase trouve des effets", pulse.ok and has(pulse.text, "- "), pulse.text:sub(1, 300))
        for _, kind in ipairs { "effect", "scene", "show", "template", "example", "shader", "model", "material", "texture", "video", "environment", "image_effect", "mood" } do
            local found = ask("find_content", { kind = kind })
            T.check("AST-042 la liste entière : " .. kind, found.ok and #found.text > 40 and #found.text <= 8000, found.text:sub(1, 200))
        end
        for _, word in ipairs { "lumière", "light", "LightNode" } do
            local found = ask("find_node_type", { text = word })
            T.check("AST-043 « " .. word .. " » trouve LightNode", has(found.text, "LightNode"), found.text:sub(1, 200))
        end
        for word, type in pairs { oscillateur = "LFONode", oscillator = "LFONode", kick = "MusicNode" } do
            local found = ask("find_node_type", { text = word })
            T.check("AST-047 « " .. word .. " » trouve " .. type, has(found.text, "- " .. type), found.text:sub(1, 300))
        end
        for word, type in pairs { tunnel = "TunnelNode", fluide = "FluidNode", ["ink"] = "FluidNode", ["monde sans fin"] = "WorldNode", canyon = "WorldNode", ["caméra en direct"] = "LiveCameraNode", webcam = "LiveCameraNode",
                                  silhouette = "SilhouetteNode", damier = "GraphicNode", stripes = "GraphicNode", ["nuage de points"] = "GpuParticleNode", ["façade"] = "FacesNode" } do
            local found = ask("find_node_type", { text = word })
            T.check("AST-200 « " .. word .. " » trouve " .. type, has(found.text, "- " .. type), found.text:sub(1, 300))
        end
        for word, key in pairs { ["un tunnel"] = "film_tunnel", ["de l'encre sur du papier"] = "ink_drops", ["un canyon"] = "fractal_flight", ["un labyrinthe de galeries"] = "crossroads", ["black and white shapes"] = "black_and_white" } do
            local found = ask("find_content", { text = word })
            T.check("AST-201 « " .. word .. " » trouve " .. key, has(found.text, key), found.text:sub(1, 400))
        end
        T.check("AST-047 un mot de nulle part ne trouve rien", has(ask("find_node_type", { text = "fluxotron" }).text, "No node type matches"))
        local types = ask("find_node_type")
        T.check("AST-043 tous les types tiennent dans une réponse", types.ok and #types.text < 12000 and not has(types.text, "cut here"), #types.text)
        for _, type in ipairs { "SwarmNode", "ShotNode", "MusicNode", "SceneObjectNode" } do
            local about = ask("node_type", { type = type })
            T.check("AST-044 node_type " .. type, about.ok and #about.text > 200 and not has(about.text, "cut here"), #about.text)
        end
        local panel = ask("find_command", { text = "MIDI" })
        T.check("AST-045 find_command nomme un panneau", has(panel.text, "MIDI Mapping"), panel.text:sub(1, 300))
        local latency = ask("find_command", { text = "latence" })
        T.check("AST-045 et ce que la documentation dit d'un réglage", #latency.text > 40, latency.text:sub(1, 300))
        local search = ask("doc_search", { text = "manette" })
        T.check("AST-046 doc_search", search.ok and has(search.text, "guide/"), search.text:sub(1, 200))
        local page = ask("doc_read", { page = "guide/midi" })
        T.check("AST-046 doc_read", page.ok and #page.text > 500, #page.text)
    end },

    { "Construire en une fois, ou rien", function()
        fresh()
        local nodes, links = { { name = "crystal", type = "SceneObjectNode", values = { scale = { 2, 2, 2 }, enabled = true } } }, {}
        for i = 1, 8 do nodes[#nodes + 1] = { name = "wave" .. i, type = "LFONode", values = { frequency = i / 4 } } end
        nodes[#nodes + 1] = { name = "sum", type = "MixerNode" }
        for i = 1, 4 do links[#links + 1] = { from = "wave" .. i .. ".out", to = "sum.in_" .. i } end
        links[#links + 1] = { from = "sum.out", to = "crystal.rotation.y" }
        local before = #T.nodes()
        local built = ask("build", { nodes = nodes, links = links })
        T.check("AST-050 dix nœuds et leurs liens en un appel", built.ok and T.exists("crystal") and T.exists("wave8") and T.link_count("sum", "out", "crystal", "rotation.y") == 1, built.text)
        T.near("AST-050 avec leurs réglages", dbg.get("wave2", "frequency"), 0.5, 1e-3)
        T.check("AST-050 dit ce qui a été fait", built.said == "created 10 nodes", built.said)
        dbg.undo() T.wait(5)
        T.equal("AST-051 Ctrl+Z retire tout", #T.nodes(), before)
        local bad = ask("build", { nodes = { { name = "a", type = "LFONode" }, { name = "b", type = "SceneObjectNode" } }, links = { { from = "a.nothing", to = "b.scale.x" } } })
        T.check("AST-052 un lien impossible annule tout", bad.code == "invalid" and has(bad.text, "nothing") and not T.exists("a") and not T.exists("b"), bad.text)
        local typed = ask("build", { nodes = { { name = "a", type = "LfoNode" } } })
        T.check("AST-052 un type faux propose le vrai", typed.code == "invalid" and has(typed.text, "LFONode"), typed.text)
        T.graph_is_sound("AST-053 le graphe est sain")
    end },

    { "Des nœuds rangés sans se chevaucher", function()
        fresh()
        local nodes, links = {}, {}
        for i = 1, 12 do nodes[i] = { name = "n" .. i, type = i % 3 == 0 and "MixerNode" or "LFONode" } end
        for i = 3, 12, 3 do links[#links + 1] = { from = "n" .. (i - 1) .. ".out", to = "n" .. i .. ".in_1" } links[#links + 1] = { from = "n" .. (i - 2) .. ".out", to = "n" .. i .. ".in_2" } end
        T.check("AST-060 créés", ask("build", { nodes = nodes, links = links }).ok)
        T.wait(40)
        local clash
        for i = 1, 12 do
            for j = i + 1, 12 do
                local a, b = dbg.node_rect("n" .. i), dbg.node_rect("n" .. j)
                if a and b and a.x < b.x + b.w and b.x < a.x + a.w and a.y < b.y + b.h and b.y < a.y + a.h then clash = "n" .. i .. " et n" .. j end
            end
        end
        T.check("AST-060 aucun nœud n'en couvre un autre", clash == nil, clash)
    end },

    { "Régler, relier, renommer, retirer", function()
        fresh()
        T.check("AST-070 créer", ask("build", { nodes = { { name = "crystal", type = "SceneObjectNode" }, { name = "lamp", type = "LightNode" }, { name = "wave", type = "LFONode" } } }).ok)
        local function spot(name) return string.format("%g %g %g", dbg.get(name, "position.x"), dbg.get(name, "position.y"), dbg.get(name, "position.z")) end
        T.equal("AST-156 une lampe arrive devant l'objet", spot("lamp"), "60 80 120")
        ask("build", { nodes = { { name = "above", type = "LightNode", values = { position = { 0, 100, 0 } } } } })
        T.equal("AST-156 la place demandée est gardée", spot("above") .. " / " .. dbg.get("above", "direction.y"), "0 100 0 / -1.0")
        ask("remove", { nodes = { "above" } })
        local set = ask("set", { node = "lamp", values = { diffuse = "#ff8000", power = 2 } })
        if not set.ok then print("    " .. set.text) end
        local one = ask("node", { node = "lamp" })
        T.check("AST-071 set accepte ce que node montre", one.ok, one.text:sub(1, 200))
        T.check("AST-202 un modèle à soi se donne par son chemin", ask("set", { node = "crystal", values = { mesh_file = "resources/models/gem.obj" } }).ok)
        local nowhere = ask("set", { node = "crystal", values = { mesh_file = "D:/nulle/part.obj" } })
        T.check("AST-202 un fichier absent est refusé", nowhere.code == "invalid", nowhere.text)
        ask("set", { node = "crystal", values = { mesh_file = "ogrehead.mesh" } })
        local link = ask("link", { links = { { from = "wave.out", to = "crystal.position.y" } } })
        T.check("AST-072 link", link.ok and T.link_count("wave", "out", "crystal", "position.y") == 1, link.text)
        local driven = ask("set", { node = "crystal", values = { position = { 0, 10, 0 } } })
        T.check("AST-072 set prévient qu'un lien garde le dernier mot", driven.ok and has(driven.text, "unlink"), driven.text)
        local entity = ask("link", { links = { { from = "crystal.entity", to = "wave.frequency" } } })
        T.check("AST-073 un objet ne va pas dans une valeur", entity.code == "invalid" and has(entity.text, "entity"), entity.text)
        T.check("AST-074 unlink", ask("unlink", { links = { { from = "wave.out", to = "crystal.position.y" } } }).ok and T.link_count("wave", "out", "crystal", "position.y") == 0)
        T.check("AST-075 rename", ask("rename", { node = "crystal", name = "gem" }).ok and T.exists("gem") and not T.exists("crystal"))
        local off = ask("set", { node = "lamp", values = { enabled = 0 } })
        T.check("AST-076 enabled 0 éteint", off.ok and dbg.get("lamp", "enabled") == 0, off.text)
        local gone = ask("remove", { nodes = { "gem", "wave" } }) T.wait(2)
        T.check("AST-077 remove", gone.ok and not T.exists("gem") and not T.exists("wave"), gone.text)
        dbg.undo() T.wait(5)
        T.check("AST-077 et l'annulation les rend", T.exists("gem") and T.exists("wave"))
        local clock = ask("remove", { nodes = { "time" } })
        T.check("AST-078 l'horloge reste", clock.code == "invalid", clock.text)
    end },

    { "Contenus livrés", function()
        fresh()
        local fx = ask("add_content", { kind = "effect", name = "laser_fan" })
        T.check("AST-080 un effet", fx.ok and #T.nodes() > 1, fx.text)
        local scene = ask("add_content", { kind = "scene", name = "crystal_cave" })
        local before = dbg.language()
        dbg.language("fr") T.wait(2)
        local french = ask("add_content", { kind = "effect", name = "laser_fan" }).text
        dbg.language(before) T.wait(2)
        T.check("AST-066 les commandes d'un contenu portent le nom que montre l'écran", has(french, "Its commands: ") and has(french, 'speed ("Vitesse" on screen)'), french)
        T.check("AST-080 une scène", scene.ok, scene.text)
        local model = ask("add_content", { kind = "model", name = "torus_knot.mesh" })
        T.check("AST-080 un modèle", model.ok, model.text)
        local knot = model.text:match('"([^"]+)"')
        for _, one in ipairs { { "material", "Matter/Gold" }, { "shader", nil }, { "texture", nil } } do
            local name = one[2] or ask("find_content", { kind = one[1] }).text:match('"([^"]+)"')
            local made = ask("add_content", { kind = one[1], name = name or "?", object = knot })
            T.check("AST-080 un habillage : " .. one[1], made.ok and has(made.text, knot), made.text)
        end
        local bare = ask("add_content", { kind = "material", name = "Matter/Gold", object = "rien" })
        T.check("AST-081 un objet inconnu est refusé", bare.code == "invalid", bare.text)
        T.graph_is_sound("AST-082 le graphe est sain")
    end },

    { "Faire réagir à la musique", function()
        fresh()
        T.check("AST-090 un objet", ask("build", { nodes = { { name = "gem", type = "SceneObjectNode" } } }).ok)
        local base = dbg.get("gem", "scale.x")
        for i, to in ipairs { "kick", "snare", "hat", "beat", "bar", "bass", "mid", "treble", "level", "sine", "triangle", "ramp", "chance" } do
            local input = ({ "gem.position.x", "gem.position.y", "gem.position.z", "gem.rotation.x", "gem.rotation.y", "gem.rotation.z" })[(i - 1) % 6 + 1]
            local made = ask("react", { input = input, to = to, amount = 10 })
            T.check("AST-091 react " .. to, made.ok and not has(made.text, "WARNING"), made.text)
        end
        local pulse = ask("react", { input = "gem.scale.x", to = "sine", amount = 3, beats = 1 })
        T.check("AST-092 une échelle qui bouge", pulse.ok, pulse.text)
        ask("transport", { action = "play" }) T.wait(2)
        local low, high = math.huge, -math.huge
        for _ = 1, 90 do T.frames(1) local now = dbg.get("gem", "scale.x") low, high = math.min(low, now), math.max(high, now) end
        T.check("AST-092 de sa valeur de repos à son plus haut", low < base + 0.6 and high > base + 2.2 and high < base + 3.2, base .. " : " .. low .. " à " .. high)
        T.check("AST-094 un second objet", ask("build", { nodes = { { name = "orb", type = "SceneObjectNode" }, { name = "spot", type = "LightNode" } } }).ok)
        local rest, whole = dbg.get("orb", "scale.x"), ask("react", { input = "orb.scale", to = "sine", amount = 2, beats = 1 })
        T.check("AST-094 « orb.scale » vaut pour les trois axes", whole.ok and has(whole.text, "orb.scale.x") and has(whole.text, "orb.scale.y") and has(whole.text, "orb.scale.z"), whole.text)
        local apart, top = 0, 0
        for _ = 1, 60 do
            T.frames(1)
            local x, y, z = dbg.get("orb", "scale.x"), dbg.get("orb", "scale.y"), dbg.get("orb", "scale.z")
            apart, top = math.max(apart, math.abs(x - y), math.abs(x - z)), math.max(top, x)
        end
        T.check("AST-094 il grossit sans se déformer", apart < 0.001 and top > rest + 1, apart .. ", " .. top)
        local glow = ask("react", { input = "spot.diffuse", to = "level", amount = 0.5 })
        T.check("AST-094 une couleur, ses trois parties", glow.ok and has(glow.text, "spot.diffuse.b"), glow.text)
        T.check("AST-094 un nom faux est dit", not ask("react", { input = "orb.wings", to = "kick", amount = 1 }).ok)
        T.graph_is_sound("AST-093 le graphe est sain")
    end },

    { "Rendu, effets d'image, caméra", function()
        fresh()
        local before = ask("look")
        T.check("AST-100 look sans valeur rend les présentes", before.ok and has(before.text, "exposure"), before.text:sub(1, 200))
        local after = ask("look", { values = { exposure = 1.5 } })
        T.check("AST-100 look change l'exposition", after.ok and has(after.text, "exposure = 1.5"), after.text:sub(1, 200))
        local mood = ask("find_content", { kind = "mood" }).text:match('"([^"]+)"')
        T.check("AST-100 et l'ambiance", ask("look", { mood = mood or "?" }).ok, mood)
        dbg.undo() dbg.undo() T.wait(3)
        T.check("AST-101 deux annulations rendent l'aspect d'avant", ask("look").text == before.text)
        local fx = ask("find_content", { kind = "image_effect" }).text:match('"([^"]+)"')
        local added = ask("image_effects", { action = "add", effect = fx or "?" })
        T.check("AST-102 un effet d'image : " .. tostring(fx), added.ok, added.text)
        T.check("AST-102 dans la liste", has(ask("image_effects", { action = "list" }).text, fx or "?"))
        T.check("AST-102 retiré", ask("image_effects", { action = "remove", effect = fx or "?" }).ok)
        for _, movement in ipairs { "orbit", "travel", "crane", "push", "handheld", "still" } do
            local made = ask("camera", { movement = movement })
            T.check("AST-103 caméra " .. movement, made.ok and not has(made.text, "WARNING"), made.text)
        end
        local closer = ask("camera", { values = { radius = 120 } })
        T.check("AST-103 et ses réglages", closer.ok and has(ask("camera").text, "radius 120"), ask("camera").text:sub(1, 300))
    end },

    { "Une réponse, une annulation", function()
        fresh()
        local start = #T.nodes()
        ask("build", { nodes = { { name = "one", type = "LFONode" } } })
        ask("build", { nodes = { { name = "two", type = "LFONode" } } })
        local undone = ask("undo_answer")
        T.check("AST-110 undo_answer défait le dernier geste d'un autre programme", undone.ok and not T.exists("two") and T.exists("one"), undone.text)
        dbg.create("LFONode", "mine") T.wait(5)
        local covered = ask("undo_answer")
        T.check("AST-111 jamais ce que l'utilisateur a fait depuis", covered.code == "invalid" and T.exists("mine") and T.exists("one"), covered.text)
        T.check("AST-111 il reste ce qu'il y avait", #T.nodes() == start + 2, #T.nodes())
    end },

    { "Partition", function()
        fresh()
        ask("add_content", { kind = "scene", name = "crystal_cave" }) T.ready()
        local scene
        for _, name in ipairs(T.nodes()) do if dbg.node_type(name) == "SceneNode" then scene = name end end
        T.check("AST-120 une section", ask("edit_score", { action = "add", section = "Intro", bars = 8 }).ok)
        local drop = ask("edit_score", { action = "add", section = "Drop", bars = 16, scene = scene, transition = "flash", transition_bars = 1 })
        T.check("AST-120 une seconde, avec sa scène", drop.ok and has(drop.text, "bar 9 to 24"), drop.text)
        T.check("AST-121 changer", ask("edit_score", { action = "change", section = "Intro", bars = 4, name = "Start" }).ok)
        T.check("AST-121 dupliquer", ask("edit_score", { action = "duplicate", section = "Drop", name = "Drop 2" }).ok)
        T.check("AST-121 déplacer", ask("edit_score", { action = "move", section = "Drop 2", bar = 1 }).ok)
        local score = ask("score")
        T.check("AST-122 score les montre", has(score.text, "Start") and has(score.text, "Drop 2"), score.text)
        T.check("AST-122 retirer", ask("edit_score", { action = "remove", section = "Drop 2" }).ok and not has(ask("score").text, "Drop 2"))
        local unknown = ask("edit_score", { action = "remove", section = "Refrain" })
        T.check("AST-123 une section inconnue donne celles qui existent", unknown.code == "invalid" and has(unknown.text, "Drop"), unknown.text)
    end },

    { "Jouer", function()
        T.check("AST-130 lecture", ask("transport", { action = "play" }).ok and not dbg.timeline_paused())
        T.check("AST-130 pause", ask("transport", { action = "pause" }).ok and dbg.timeline_paused())
        local go = ask("transport", { action = "go", section = "Drop" })
        T.check("AST-131 aller à une partie", go.ok, go.text)
        T.check("AST-131 le tempo", ask("transport", { action = "play", bpm = 100 }).ok)
        T.check("AST-131 arrêt", ask("transport", { action = "stop" }).ok and dbg.timeline_paused())
        local pad = ask("trigger", { pad = 1 })
        T.check("AST-132 un pad vide le dit", not pad.ok or has(pad.text, "1"), pad.text)
        local none = ask("go_to_scene", { scene = "nulle part" })
        T.check("AST-133 une scène inconnue", none.code == "invalid", none.text)
    end },

    { "Contrôleurs", function()
        fresh()
        ask("build", { nodes = { { name = "wave", type = "LFONode" } } })
        dbg.midi_ports({ "Essai" }) T.wait(3)
        local bound = ask("bind_control", { control = { kind = "midi_cc", number = 3 }, to = { input = "wave.amplitude" }, low = 0, high = 4 })
        T.check("AST-140 par numéro", bound.ok, bound.text)
        dbg.midi_in(0, 0.01, 0xB0, 3, 127) T.wait(4)
        T.near("AST-140 la molette conduit le réglage", dbg.get("wave", "amplitude"), 4, 0.05)
        T.check("AST-141 la dernière molette bougée se lit", has(ask("controllers").text, "midi_cc 3"), ask("controllers").text)
        dbg.undo() T.wait(2)
        T.check("AST-141 la liaison s'annule", not has(ask("controllers").text, "wave.amplitude"), ask("controllers").text)
        local id = dbg.tool("learn_control", { to = { input = "wave.frequency" }, low = 0, high = 2 })
        T.wait(5)
        dbg.midi_in(0, 0.01, 0xB0, 21, 64) T.wait(3)
        T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 120)
        local learned = dbg.tool_reply(id)
        T.check("AST-142 en bougeant la commande", learned and learned.ok and has(learned.text, "21"), learned and learned.text)
        local pad = ask("bind_control", { control = { kind = "gamepad", button = "buttonA" }, to = { pad = 1 } })
        T.check("AST-143 un bouton de manette sur un pad", pad.ok, pad.text)
        local two = ask("bind_control", { control = { kind = "midi_cc", number = 4 }, to = { pad = 1, fader = 1 } })
        T.check("AST-143 une seule cible à la fois", two.code == "invalid", two.text)
        dbg.midi_ports() T.wait(2)
    end },

    { "Montrer", function()
        fresh()
        ask("build", { nodes = { { name = "gem", type = "SceneObjectNode" } } }) T.wait(5)
        for _, name in ipairs(dbg.panels()) do
            local shown = ask("open", { panel = name })
            T.wait(3)
            T.check("AST-150 ouvrir " .. name, shown.ok, shown.text)
            dbg.show_panel(name, name == "Viewport" or name == "Node Editor" or name == "Inspector" or name == "Timeline")
        end
        T.check("AST-151 ouvrir un nœud", ask("open", { node = "gem" }).ok and dbg.selected() == "gem", dbg.selected())
        local page = ask("open", { page = "guide/midi" }) T.wait(3)
        T.check("AST-152 ouvrir une page", page.ok and dbg.panel_visible("Documentation"), page.text)
        dbg.show_panel("Documentation", false)
        local nowhere = ask("open", { page = "../../secret" })
        T.check("AST-152 jamais hors de la documentation", nowhere.code == "invalid", nowhere.text)
        local save = ask("show_me", { panel = "Settings", label = "Language" })
        T.check("AST-153 encadrer un réglage", save.ok, save.text)
        local clock = ask("show_me", { panel = "Timeline", label = "MIDI clock" })
        T.check("AST-154 une liste sans libellé se trouve par ce qu'on y lit", clock.ok, clock.text)
        local copy = ask("show_me", { panel = "Material Editor", label = "Copy of this one" })
        T.check("AST-154 un choix d'une liste aussi", copy.ok, copy.text)
        local other = ask("show_me", { panel = "Gamepad", label = "Copy of this one" })
        T.check("AST-155 jamais un élément du panneau d'avant", other.code == "invalid" and not has(other.text, "Classic"), other.text)
        dbg.show_panel("Gamepad", false) dbg.show_panel("Material Editor", false)
        local none = ask("show_me", { panel = "Settings", label = "Zorglub" })
        T.check("AST-153 un réglage inconnu donne ceux du panneau", none.code == "invalid" and #none.text > 60, none.text)
        dbg.show_panel("Settings", false) T.wait(3)
    end },

    { "Ouvrir ne ferme et ne déplace rien", function()
        fresh()
        local mine = { "Preset Browser", "Viewport", "Node Editor", "Inspector", "Timeline" }      -- les panneaux de départ
        local function window(name) return name == "Preset Browser" and "Presets" or name end
        for _, name in ipairs(mine) do dbg.show_panel(name, true) end
        T.wait(5)
        local places = {}
        for _, name in ipairs(mine) do places[name] = { dbg.panel_rect(window(name)) } end
        for _, name in ipairs(dbg.panels()) do
            local ours = false
            for _, one in ipairs(mine) do ours = ours or one == name end
            if not ours then
                ask("open", { panel = name }) T.wait(3)
                local moved
                for _, one in ipairs(mine) do
                    local now = { dbg.panel_rect(window(one)) }
                    if not dbg.panel_visible(window(one)) then moved = one .. " fermé" end
                    for i = 1, 4 do if math.abs(now[i] - places[one][i]) > 1 then moved = one .. " déplacé" end end
                end
                T.check("AST-154 " .. name .. " laisse les autres en place", moved == nil, moved)
                dbg.show_panel(name, false) T.wait(2)
            end
        end
    end },

    { "Les sorties, avec une carte", function()
        fresh()
        local function outputs() return ask("outputs").text end
        local screen = outputs():match("%- screen 1: (.-), %d+ x %d+") or "?"
        local size, count = outputs():match("%(setting: ([%w]+)%)"), select(2, outputs():gsub("%- output %d", ""))
        local card, kept = with_card("set_output", { action = "open", screen = 1 }, false)
        T.check("AST-144 la carte nomme l'écran", card and has(table.concat(card.lines, "\n"), screen), card and table.concat(card.lines, " | "))
        T.check("AST-144 refusée, rien ne s'ouvre", kept.code == "refused" and select(2, outputs():gsub("%- output %d", "")) == count, kept.text)
        local _, opened = with_card("set_output", { action = "open", screen = 1 }, true)
        local id = opened and tonumber((opened.text:match("Output (%d+)")))
        T.check("AST-145 une sortie s'ouvre sur l'écran choisi", opened.ok and id and has(outputs(), "output " .. tostring(id) .. ":"), opened.text)
        if not id then return end
        local whole, full = with_card("set_output", { action = "change", output = id, fullscreen = true }, false)
        T.check("AST-146 plein écran : la carte dit qu'il couvrira BBFx", whole and #whole.lines == 2 and full.code == "refused", whole and table.concat(whole.lines, " | "))
        local _, changed = with_card("set_output", { action = "change", output = id, picture_size = "720p" }, true) T.wait(5)
        T.check("AST-146 la taille de l'image", changed.ok and has(outputs(), "setting: 720p"), outputs())
        local part, zone = with_card("set_zone", { output = id, x = 0.5, y = 0, width = 0.5, height = 1, name = "droite" }, true)
        T.check("AST-147 la carte dit quelle partie", part and #part.lines == 4 and has(part.lines[1], "50 %"), part and table.concat(part.lines, " | "))
        T.check("AST-147 une zone de l'image", zone.ok and has(outputs(), "\"droite\": x 0.5, y 0, width 0.5, height 1, on output " .. id), outputs())
        T.equal("AST-147 une zone qui déborde est refusée", ask("set_zone", { output = id, x = 0.6, y = 0, width = 0.5, height = 1 }).code, "invalid")
        T.equal("AST-148 une sortie inconnue donne celles qui existent", ask("set_output", { action = "close", output = 60 }).code, "invalid")
        with_card("set_output", { action = "change", output = id, picture_size = size == "auto" and "auto" or "window" }, true)
        local _, closed = with_card("set_output", { action = "close", output = id }, true) T.wait(5)
        T.check("AST-149 fermée", closed.ok and not has(outputs(), "output " .. id .. ":"), closed.text)
    end },

    { "Les cartes d'accord", function()
        fresh()
        local card, refused = with_card("open_project", { kind = "new" }, false)
        T.check("AST-160 une carte s'affiche", card and #card.title > 0 and #card.lines > 0, card and card.title)
        T.check("AST-160 refusée, rien n'est fait", refused.code == "refused", refused.text)
        dbg.card_patience(1)
        local id = dbg.tool("open_project", { kind = "new" })
        T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 240)
        T.equal("AST-161 sans réponse, elle expire", (dbg.tool_reply(id) or {}).code, "expired")
        dbg.card_patience(600)
        local left = dbg.tool("open_project", { kind = "new" })
        T.wait_until(function() return #dbg.cards() > 0 end, 60)
        dbg.tool_drop(left) T.wait(3)
        T.equal("AST-162 plus personne n'attend : elle s'en va", #dbg.cards(), 0)
        ask("build", { nodes = { { name = "gem", type = "LFONode" } } })
        dbg.performance_mode(true) T.wait(3)
        local playing, done = with_card("set", { node = "gem", values = { amplitude = 3 } }, true)
        T.check("AST-163 en mode Performance, un changement demande un accord", playing ~= nil and has(playing.title, "gem"), playing and playing.title)
        T.check("AST-163 accepté, il se fait", done.ok and math.abs(dbg.get("gem", "amplitude") - 3) < 1e-3, done.text)
        T.check("AST-163 lire reste libre", ask("node", { node = "gem" }).ok and #dbg.cards() == 0)
        dbg.assistant.settings { asks_while_playing = false } T.wait(2)
        T.check("AST-164 l'accord se règle", ask("set", { node = "gem", values = { amplitude = 2 } }).ok)
        dbg.assistant.settings { asks_while_playing = true }
        dbg.performance_mode(false) T.wait(3)
    end },

    { "Projets et film", function()
        fresh()
        local card, opened = with_card("open_project", { kind = "template", name = "audio_reactive" }, true)
        if not card then print("    " .. opened.text) end
        local _, shown = with_card("open_project", { kind = "show", name = "neon" }, true)
        T.check("AST-170 ouvrir un show", shown and shown.ok and #T.nodes() > 10, shown and shown.text)
        local name = "essai_assistant"
        local saving, saved = with_card("save_project", { name = name }, true)
        T.check("AST-171 enregistrer sous", saving and has(table.concat(saving.lines, "\n"), name) and saved.ok, saved and saved.text)
        local path = saved.text:match("Saved: (.+)$")
        T.check("AST-171 le fichier existe", path and read(path) ~= nil, path)
        with_card("open_project", { kind = "new" }, true) T.wait(20)
        local _, back = with_card("open_project", { kind = "recent", name = name }, true)
        T.check("AST-172 rouvrir un projet récent", back.ok and #T.nodes() > 10, back.text)
        local _, again = with_card("open_project", { kind = "new" }, true) T.wait(20)
        local _, taken = with_card("save_project", { name = name }, true)
        T.check("AST-173 un projet du même nom n'est jamais remplacé", taken.code == "invalid", taken.text)
        local bad = ask("save_project", { name = "../ailleurs" })
        T.check("AST-173 un nom n'est pas un chemin", bad.code ~= "none", bad.text)
        for _, one in ipairs(dbg.cards()) do dbg.card_answer(one.id, false) end
        if path then os.remove(path) end
        local film = ask("export_film", { section = "nulle part" })
        T.check("AST-174 un film d'une partie inconnue est refusé", not film.ok, film.text)
        dbg.new() T.wait(5) dbg.create("SceneObjectNode", "tete") T.wait(20)
        local told, started = with_card("export_film", { name = "essai_film", from_bar = 1, to_bar = 1, size = "720p", fps = 30 }, true)
        T.check("AST-175 la carte dit le fichier, la taille et la durée", told and has(told.lines[1], "essai_film") and has(told.lines[2], "1280 x 720"), told and table.concat(told.lines, " | "))
        T.check("AST-175 le film se calcule", started and started.ok, started and started.text)
        T.wait_until(function() return not dbg.exporting() end, 6000) T.wait(20)
        local place = started and started.text:match("into (.-%.mp4)")
        T.check("AST-175 il est écrit", place and #(read(place) or "") > 5000, place)
        if place then os.remove(place) end
    end },

    { "Un projet qui a changé", function()
        fresh()
        ask("build", { nodes = { { name = "gem", type = "LFONode" } } }) T.wait(3)
        T.check("AST-176 le projet a changé", dbg.project_modified())
        local function leave(answer)
            local id = dbg.tool("open_project", { kind = "new" })
            T.wait_until(function() return #dbg.cards() > 0 end, 120)
            local card = dbg.cards()[1]
            dbg.card_answer(card.id, true)
            local asked = T.wait_until(function() return dbg.asking_to_leave() end, 120)
            dbg.answer_leave(answer)
            T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 600)
            return card, asked, dbg.tool_reply(id) or {}
        end
        local card, asked, stay = leave("cancel")
        T.check("AST-176 la carte le dit, puis BBFx pose sa question", #card.lines == 2 and asked, table.concat(card.lines, " | "))
        T.check("AST-176 annulée, le projet reste", stay.code == "refused" and T.exists("gem"), stay.text)
        local _, _, gone = leave("discard")
        T.check("AST-177 sans enregistrer, le projet s'ouvre", gone.ok and not T.exists("gem"), gone.text)
    end },

    { "Écrire du code", function()
        fresh()
        local CODE = "node:getOutput('out'):setValue(42)"
        local known = [[
local t = 0
return function() end]]
        local wrong = ask("write_script", { node = "calc", code = "ceci n'est pas du Lua (", about = "essai" })
        T.check("AST-180 un code qui ne se lit pas est refusé sans carte", wrong.code == "invalid" and #dbg.cards() == 0, wrong.text)
        local card, refused = with_card("write_script", { node = "calc", code = CODE, about = "Donne 42" }, false)
        T.check("AST-181 la carte montre le code entier et ce qu'en dit le modèle", card and card.code == CODE and card.note == "Donne 42", card and card.code)
        T.check("AST-181 refusé, il n'est ni exécuté ni gardé", refused.code == "refused" and not T.exists("calc"), refused.text)
        local _, made = with_card("write_script", { node = "calc", code = CODE, about = "Donne 42" }, true)
        T.check("AST-182 accepté, il tourne", made.ok and T.exists("calc") and has(made.text, "42"), made.text)
        local evil = {
            { "un fichier", 'io.open("vole.txt", "w")' }, { "un programme", 'os.execute("dir")' }, { "le moteur", "bbfx.quit()" }, { "un module", 'require("tests.harness")' }, { "un module sans nom", "require({})" }, { "un module caché par un pcall", 'pcall(require, "io") pcall(require) require("scenes.../show")' },
            { "un code chargé", 'load("return 1")()' }, { "une boucle sans fin", "while true do end" }, { "une boucle protégée", "while true do pcall(function() while true do end end) end" },
            { "une table sans fin", 'local t = {} t.t = t return { nodes = { { name = "a", type = "SceneNode", settings = t } } }' }, { "trop de mémoire", 'local s = "x" while true do s = s .. s end' }, { "trop de petits morceaux", 'local t = {} while true do t[#t + 1] = { #t } end' },
            { "une erreur sans texte", "error({})" }, { "un nombre pour erreur", "error(12)" } }
        for _, one in ipairs(evil) do
            local reply = ask("write_scene", { name = "Piege", code = one[2], about = "essai" })
            T.check("AST-183 une scène n'atteint pas " .. one[1], reply.code == "invalid" and #dbg.cards() == 0, reply.text)
        end
        -- « time » est le nom de l'horloge : une scène qui le prend est refusée, avec sa raison, et le Studio ne se fige pas.
        local clock = ask("write_scene", { name = "Horloge", about = "essai", code = 'return { nodes = { { name = "time", type = "MathNode" } } }' })
        T.check("AST-183 une scène ne prend pas le nom de l'horloge", clock.code == "invalid" and #dbg.cards() == 0 and has(clock.text, "time"), clock.text)
        local SCENE = [[
local st, stage = require("show").stage("Gold on logo", { about = "Gold falls on a knot." })
stage:add("SceneObjectNode", "knot", { mesh_file = "torus_knot.mesh", scale = { 4, 4, 4 }, material = "Matter/Gold" })
stage:add("LightNode", "lamp", { position = { 60, 90, 120 } })
return st:pack("Scenes", { "gold", "logo" })
]]
        local ask_scene, scene = with_card("write_scene", { name = "Or sur le logo", code = SCENE, about = "De l'or" }, true)
        T.check("AST-184 une scène écrite, une fois acceptée", ask_scene and ask_scene.code == SCENE and scene.ok, scene and scene.text)
        T.check("AST-184 elle se trouve comme les autres", has(ask("find_content", { text = "gold logo", kind = "scene" }).text, "or_sur_le_logo"), ask("find_content", { text = "gold logo", kind = "scene" }).text:sub(1, 300))
        local added = ask("add_content", { kind = "scene", name = "or_sur_le_logo" })
        T.check("AST-185 et s'ajoute au projet", added.ok and not has(added.text, "WARNING"), added.text)
        local replace = with_card("write_scene", { name = "Or sur le logo", code = SCENE, about = "Encore" }, false)
        T.check("AST-186 la carte dit qu'elle remplace un fichier", replace and has(replace.title, "eplace"), replace and replace.title)
        for _, one in ipairs(dbg.cards()) do dbg.card_answer(one.id, false) end
        local LUA_NODE = SCENE:gsub("return st", 'stage:add("LuaAnimationNode", "count", { source = "node:get" .. "Output(\'out\'):" .. string.reverse(")7(eulaVtes") })\nreturn st')
        local shown = with_card("write_scene", { name = "Code en morceaux", code = LUA_NODE, about = "Un compte" }, false)
        T.check("AST-187 un code assemblé par morceaux se lit en entier sur la carte", shown and has(shown.code, "node:getOutput('out'):setValue(7)") and has(shown.code, "string.reverse"), shown and shown.code)
        T.check("AST-187 et la carte dit ce que ce code peut faire", shown and has(table.concat(shown.lines or {}, " "), dbg.tr("It holds Lua nodes, whose code runs with your rights: it could read, change and delete your files. Read it before you accept.")), shown and table.concat(shown.lines or {}, " "))
        os.remove(dbg.channel().file:gsub("canal%.json$", "") .. "../scenes/or_sur_le_logo.lua")
    end },

    { "Annuler rend ce qu'il y avait", function()
        fresh()
        local CODE = "node:getOutput('out'):setValue(42)"
        dbg.create("LuaAnimationNode", "retenu") T.wait(5)
        dbg.write_code("retenu", "local marque = 0") T.wait(3)
        local file = tmp("retenu.bbfx-project")
        dbg.save(file) dbg.new() T.wait(5)
        local text = read(file):gsub("local marque = 0", "held_ran = true -- " .. os.time())
        local f = assert(io.open(file, "wb")) f:write((text)) f:close()
        held_ran = nil
        dbg.load(file) T.wait(20)
        T.equal("AST-210 un code venu d'ailleurs attend", table.concat(dbg.held_code(), ","), "retenu")
        with_card("write_script", { node = "retenu", code = CODE, about = "Donne 42" }, true)
        dbg.undo() T.wait(10)
        T.check("AST-210 annulé : il attend toujours, sans avoir rien exécuté", held_ran == nil and dbg.held_code()[1] == "retenu", held_ran)
        dbg.new() T.wait(5) dbg.load(file) T.wait(20)
        T.check("AST-210 rouvert : il n'est pas devenu connu", held_ran == nil and #dbg.held_code() == 1, #dbg.held_code())
        dbg.new() T.wait(5) os.remove(file)

        fresh()
        local _, made = with_card("write_script", { node = "calc", code = CODE, about = "Donne 42" }, true)
        local undone = ask("undo_answer") T.wait(3)
        T.check("AST-220 le code écrit par un autre programme se défait aussi", made.ok and undone.ok and has(undone.text, "only that one") and not T.exists("calc"), undone.text)

        local before = #T.nodes()
        dbg.create("LFONode", "gem") T.wait(5)
        ask("remove", { nodes = { "gem", "gem" } }) dbg.undo() T.wait(5)
        T.equal("AST-225 un nom répété : un seul nœud revient", #T.nodes(), before + 1)
    end },

    { "Un tempo qui se garde et s'annule", function()
        local file = tmp("tempo.bbfx-project")
        fresh() dbg.save(file) T.wait(5)
        local before = dbg.tempo()
        ask("transport", { bpm = 97 }) T.wait(3)
        T.check("AST-211 changer le tempo modifie le projet", dbg.project_modified() and math.abs(dbg.tempo() - 97) < 0.01, dbg.tempo())
        dbg.undo() T.wait(3)
        T.near("AST-211 et s'annule", dbg.tempo(), before, 0.01)
        local wrong = ask("transport", { action = "go", section = "nulle part", bpm = 150 })
        T.check("AST-211 un refus ne change rien", wrong.code == "invalid" and math.abs(dbg.tempo() - before) < 0.01, dbg.tempo())
        os.remove(file)
        dbg.performance_mode(true) T.wait(3)
        local card, kept = with_card("transport", { action = "stop", bpm = 90 }, false)
        T.check("AST-219 la carte dit l'action et le tempo", card and card.title == dbg.tr("Stop") and has(card.lines[1], "90") and kept.code == "refused", card and card.title)
        T.check("AST-219 rien de demandé : refusé sans carte", ask("transport", {}).code == "invalid" and #dbg.cards() == 0)
        ask("nodes")
        local links = with_card("build", { nodes = {}, links = { { from = "a.out", to = "b.in" } } }, false)
        T.check("AST-232 la carte d'un lien seul ne parle pas de 0 nœud", not links or not has(links.title, "0"), links and links.title)
        for _, one in ipairs(dbg.cards()) do dbg.card_answer(one.id, false) end
        dbg.performance_mode(false) T.wait(3)
    end },

    { "Une section qu'on déplace ou qu'on double", function()
        fresh()
        ask("edit_score", { action = "add", section = "Intro", bars = 8 })
        ask("edit_score", { action = "add", section = "Drop", bars = 16 })
        local file = tmp("tops.bbfx-project")
        dbg.save(file)
        local text = read(file):gsub('"cues"%s*:%s*%[%s*%]', '"cues": [{"action": "scene:x", "on": "section", "beat": 0, "section": "Drop"}]', 1)
        local f = assert(io.open(file, "wb")) f:write((text)) f:close()
        dbg.load(file) T.ready() T.wait(5)
        T.equal("AST-212 une action calée sur la section", #dbg.score_json().cues, 1)
        ask("edit_score", { action = "move", section = "Drop", bar = 40 })
        T.equal("AST-212 déplacée, elle garde ses actions", #dbg.score_json().cues, 1)
        os.remove(file)
        local far = ask("edit_score", { action = "duplicate", section = "Drop", name = "Loin", bar = 60, bars = 4, transition = "flash", transition_bars = 1 })
        T.check("AST-226 la copie va où on la demande, avec sa longueur", has(ask("score").text, '"Loin": bar 60 to 63'), far.text)
        T.equal("AST-226 et garde ses actions", #dbg.score_json().cues, 2)
        T.equal("AST-229 une entrée de plus de huit mesures est refusée", ask("edit_score", { action = "change", section = "Drop", transition = "flash", transition_bars = 12 }).code, "invalid")
        local cut = ask("edit_score", { action = "add", section = "Coupe", bars = 4, transition_bars = 2 })
        T.check("AST-229 une coupe n'a pas de longueur, et rien ne s'ajoute", cut.code == "invalid" and not has(ask("score").text, "Coupe"), cut.text)
    end },

    { "Les liaisons des autres restent", function()
        fresh()
        ask("build", { nodes = { { name = "wave", type = "LFONode" } } })
        dbg.midi_ports({ "Essai" }) T.wait(3)
        dbg.learn_start("wave", "offset") T.wait(2)                 -- la main de l'utilisateur
        dbg.midi_in(0, 0.01, 0xB0, 31, 64) T.wait(4)
        ask("bind_control", { control = { kind = "midi_cc", number = 30 }, to = { input = "wave.phase" } })
        dbg.undo() T.wait(2)
        local left = ask("controllers").text
        T.check("AST-213 annuler ne retire que la liaison de l'assistant", not has(left, "wave.phase") and has(left, "wave.offset"), left)
        dbg.redo() T.wait(2)
        left = ask("controllers").text
        T.check("AST-213 rétablir la remet, et laisse l'autre", has(left, "wave.phase") and has(left, "wave.offset"), left)
        ask("bind_control", { control = { kind = "midi_cc", number = 3 }, to = { input = "wave.amplitude" } })
        local second = ask("bind_control", { control = { kind = "midi_cc", number = 3 }, to = { input = "wave.frequency" } })
        T.check("AST-228 ce qui n'est plus conduit est dit", second.ok and has(second.text, "no longer moves wave.amplitude"), second.text)
        local id = dbg.tool("learn_control", { to = { input = "wave.amplitude" } })
        T.wait_until(function() return dbg.ui_state().midi_learn end, 120)
        dbg.delete("wave") T.wait(5)
        T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 300)
        local gone = dbg.tool_reply(id) or {}
        T.check("AST-227 le nœud supprimé pendant l'attente : dit, et plus rien n'écoute", gone.code == "invalid" and not dbg.ui_state().midi_learn, gone.text)
        T.check("AST-227 son message s'en va aussi", not dbg.toast_showing("wave.amplitude"))
        dbg.midi_ports() dbg.learn_clear() T.wait(2)
        dbg.create("LFONode", "vague") T.wait(5)
        ask("bind_control", { control = { kind = "gamepad", button = "buttonA" }, to = { input = "vague.phase" } })
        local file = tmp("liaison.bbfx-project")
        dbg.save(file)
        local text, changed = read(file):gsub('"source_type"%s*:%s*%d+', '"source_type": 9')
        local f = assert(io.open(file, "wb")) f:write((text)) f:close()
        dbg.load(file) T.ready() T.wait(5)
        local list = ask("controllers")
        T.check("AST-216 une sorte de commande inconnue est laissée de côté", changed == 1 and list.ok and not has(list.text, "vague.phase"), list.text)
        os.remove(file) dbg.learn_clear()
    end },

    { "Ce qui échoue se dit", function()
        fresh()
        local name = "essai_abime"
        dbg.create("LFONode", "avant") T.wait(5)
        local _, saved = with_card("save_project", { name = name }, true)
        local path = saved.text:match("Saved: (.+)$")
        T.check("AST-215 un projet récent", path and read(path) ~= nil, saved.text)
        local f = assert(io.open(path, "wb")) f:write("{ ceci n'est pas un projet") f:close()
        dbg.new() T.wait(5) dbg.create("LFONode", "temoin") T.wait(5)
        local other = tmp("temoin.bbfx-project")
        dbg.save(other) T.wait(3)
        local _, failed = with_card("open_project", { kind = "recent", name = name }, true)
        T.check("AST-215 un projet abîmé : l'échec se dit, l'autre reste", failed.code == "invalid" and T.exists("temoin"), failed.text)
        os.remove(path) os.remove(other)
        local table_ = ask("look", { values = { table = "nulle_part.cube" } })
        T.check("AST-217 une table de couleurs absente est refusée", table_.code == "invalid" and not has(ask("look").text, "nulle_part"), table_.text)
        local after = ask("export_film", { from_bar = 9000 })
        T.check("AST-231 un film sans durée le dit", after.code == "invalid", after.text)
        ask("edit_score", { action = "add", section = "Intro", bars = 8 })
        after = ask("export_film", { from_bar = 900 })
        T.check("AST-231 après la fin du show : où il finit", after.code == "invalid" and has(after.text, "ends at bar 8"), after.text)
    end },

    { "Shaders, effets d'image, commandes", function()
        fresh()
        local shaders = {}
        for one in ask("find_content", { kind = "shader" }).text:gmatch('%- shader "([^"]+)"') do shaders[#shaders + 1] = one end
        local own = {}
        for _, name in ipairs(shaders) do if name:find("^hdr_") or name:find("^around_") or name:find("^stage_") or name == "scene.glsl" then own[#own + 1] = name end end
        T.check("AST-238 les shaders que BBFx garde pour lui ne sont pas proposés", #shaders >= 40 and #shaders <= 80 and #own == 0, #shaders .. " proposés, dont " .. table.concat(own, ", "))
        dbg.create("SceneObjectNode", "gem") T.wait(5)
        dbg.create("ShaderFxNode", "enduit") T.wait(5)
        local told = ask("node", { node = "enduit" }).text
        local setting = told:match("%- ([%w_]+)[^\n]*chosen when the node is made")
        T.check("AST-224 le shader d'un nœud se montre comme un choix", setting ~= nil, told:sub(1, 600))
        ask("link", { from = "enduit.entity", to = "gem.entity" })
        local wrong = ask("set", { node = "enduit", values = { [setting or "?"] = "n'existe pas" } })
        T.check("AST-224 un shader inconnu est refusé, mais pas parce qu'il est seulement montré", not has(wrong.text, "only shown"), wrong.text)
        T.check("AST-224 le nœud est toujours là", T.exists("enduit"))

        local names = {}
        for one in ask("find_content", { kind = "image_effect" }).text:gmatch('"([^"]+)"') do names[#names + 1] = one end
        ask("image_effects", { action = "add", effect = names[1] }) ask("image_effects", { action = "add", effect = names[2] })
        local added = ask("image_effects", { action = "add", effect = names[3], rank = 1 })
        T.check("AST-221 la réponse donne le vrai ordre", added.ok and added.text:match('\n1%. "([^"]+)"') == added.text:match('Added "([^"]+)"'), added.text)
        T.check("AST-230 la commande qui ouvre un projet se trouve", has(ask("find_command", { text = "open project" }).text, "Open Project"), ask("find_command", { text = "open project" }).text:sub(1, 300))
    end },

    { "Montré veut dire devant", function()
        fresh()
        ask("build", { nodes = { { name = "gem", type = "SceneObjectNode" } } }) T.wait(5)
        ask("open", { panel = "Viewport" }) T.wait(5)
        T.check("AST-222 la vue est devant", dbg.panel_front("Viewport"))
        ask("open", { node = "gem" }) T.wait(5)
        T.check("AST-222 un nœud montré met le graphe devant", dbg.panel_front("Node Editor"))
        ask("open", { page = "guide/midi" }) T.wait(5)
        T.check("AST-222 une page montrée est devant", dbg.panel_front("Documentation"))
        ask("open", { panel = "Preset Browser" }) T.wait(5)
        T.check("AST-222 un panneau dont la fenêtre a un autre nom", dbg.panel_front("Preset Browser"))
        dbg.show_panel("Documentation", false) dbg.show_panel("Preset Browser", false) T.wait(3)
    end },

    { "Une zone, sa caméra et son annulation", function()
        fresh()
        local function outputs() return ask("outputs").text end
        local blind, no = with_card("set_output", { action = "open", fullscreen = true }, false)
        T.check("AST-223 sans écran nommé, la carte dit lequel", blind and has(table.concat(blind.lines, "\n"), "1") and #blind.lines >= 2 and no.code == "refused", blind and table.concat(blind.lines, " | "))
        local _, opened = with_card("set_output", { action = "open", screen = 1 }, true)
        local id = opened and tonumber((opened.text:match("Output (%d+)")))
        if not id then return T.check("AST-218 une sortie s'ouvre", false, opened and opened.text) end
        with_card("set_zone", { output = id, x = 0.5, y = 0, width = 0.5, height = 1, name = "gauche" }, true) T.wait(3)
        dbg.undo() T.wait(3)
        T.check("AST-218 la zone créée s'annule", not has(outputs(), "\"gauche\""), outputs())
        dbg.redo() T.wait(3)
        local number = tonumber(outputs():match("zone (%d+) \"gauche\"") or outputs():match("zone (%d+)"))
        T.check("AST-218 et se rétablit", has(outputs(), "\"gauche\"") and number, outputs())
        dbg.zone_camera(number, true, 0, 20, 200, 0, 0, 45) T.wait(5)
        T.check("AST-218 elle a sa caméra", has(outputs(), "with its own camera"), outputs())
        local own, moved = with_card("set_zone", { output = id, x = 0, y = 0, width = 0.5, height = 1 }, true) T.wait(5)
        T.check("AST-218 la carte dit qu'elle quitte sa caméra", own and #own.lines == 5, own and table.concat(own.lines, " | "))
        T.check("AST-218 elle montre l'image commune", moved.ok and not has(outputs(), "with its own camera"), outputs())
        dbg.undo() T.wait(3)
        T.check("AST-218 annulé, elle retrouve sa caméra et sa place", has(outputs(), "with its own camera") and has(outputs(), "x 0.5"), outputs())
        with_card("set_output", { action = "close", output = id }, true) T.wait(5)
    end },

    { "Deux BBFx ont chacun leur canal", function()
        allow(true)
        local mine = dbg.channel()
        T.check("AST-214 l'assistant a son propre fichier", has(read(mine.own), mine.key), mine.own)
        local f = assert(io.open(mine.file, "wb")) f:write('{"address":"127.0.0.1","port":1,"key":"un autre BBFx"}') f:close()
        allow(false)
        T.check("AST-214 fermé, il laisse celui de l'autre", has(read(mine.file), "un autre BBFx") and read(mine.own) == nil, read(mine.file))
        allow(true) mine = dbg.channel()
        T.check("AST-214 rouvert, il a repris la place", has(read(mine.file), mine.key), read(mine.file))
        os.remove(mine.file)
        T.check("AST-214 emporté par l'autre, il revient", T.wait_until(function() return has(read(mine.file), mine.key) end, 900))
    end },

    { "Rien de caché n'est ouvert", function()
        for _, name in ipairs { "delete_file", "install_plugin", "publish", "remote_access", "run_lua", "settings", "dbg", "shell" } do
            T.equal("AST-190 pas d'outil " .. name, ask(name).code, "closed")
        end
        allow(false)
        T.check("AST-191 refermé", not dbg.channel().open)
    end },
}
