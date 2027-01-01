-- v390_tools.lua — les outils de lumière que BBFx offre à un programme d'IA (LUM-700 à 799), et les trois modèles.
--
-- Chaque outil est demandé par `dbg.tool`, comme dans la suite de la 3.7. Rien ne part : aucun outil n'allume l'envoi, et
-- c'est vérifié après chaque partie.
local T = require 'tests.harness'
local light = dbg.light
-- Ce qui part ne va qu'à ce PC, sur un port à part.
dbg.dmx.reach("local")
if dbg.dmx.port() == 6454 then dbg.dmx.port(47720) end

local function has(text, part) return type(text) == "string" and text:find(part, 1, true) ~= nil end
local function ask(name, args)
    local id = dbg.tool(name, args or {})
    T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 900)
    return dbg.tool_reply(id) or { ok = false, code = "rien", text = "(sans réponse)", said = "" }
end
--- Un outil dont on attend la réussite : rend son texte, et dit pourquoi il a refusé.
local function done(id, name, args)
    local reply = ask(name, args)
    T.check(id, reply.ok and not has(reply.text, "WARNING"), reply.text:sub(1, 600))
    return reply.text, reply
end
local function refused(id, part, name, args)
    local reply = ask(name, args)
    T.check(id, reply.code == "invalid" and has(reply.text, part), reply.code .. " : " .. reply.text:sub(1, 500))
end
--- Un outil qui attend l'utilisateur : rend sa carte, et répond comme lui.
local function carded(name, args, yes)
    local id = dbg.tool(name, args)
    T.wait_until(function() return #dbg.cards() > 0 or dbg.tool_reply(id) ~= nil end, 300)
    local card = dbg.cards()[1]
    local before = { blackout = light.desk().blackout, reply = dbg.tool_reply(id) }
    if card then dbg.card_answer(card.id, yes) end
    T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 300)
    return card, dbg.tool_reply(id) or { text = "" }, before
end
--- Les lignes du PC où passe l'essai ne comptent pas : ses boîtiers changeraient les réponses des outils.
local function fresh()
    if not dbg.channel().open then dbg.assistant.settings { other_programs = true } T.wait(2) end
    light.allow(false) light.routes {}
    dbg.replay() dbg.new() T.wait(3) T.ready() T.wait(5)
    light.desk { master = 1, blackout = false, frozen = false, flash = false }
end
local function line(name) for _, one in ipairs(light.patch().lines) do if one.name == name then return one end end return {} end
local function place(name) return line(name).universe .. "." .. line(name).channel end
--- Ni accord, ni question, ni paquet depuis le dernier contrôle.
local sent
local function stays_here(id)
    local now = dbg.dmx.packets()
    T.check(id .. " rien ne part vers de vraies lampes", not light.desk().sending and not light.consent().agreed and not light.consent().asking and now == (sent or now), now - (sent or now) .. " paquets")
    sent = now
end
--- La couleur de chaque cellule d'un groupe, et ce qui a changé depuis : combien de cellules, et combien ne sont pas grises.
local function cells(name)
    local out = {}
    for i, c in ipairs(light.output(name).cells) do out[i] = { c.x, c.y, c.z } end
    return out
end
local function changed(before, now)
    local count = 0
    for i, c in ipairs(now) do local b = before[i] or { 0, 0, 0 } if math.abs(c[1] - b[1]) + math.abs(c[2] - b[2]) + math.abs(c[3] - b[3]) > 0.02 then count = count + 1 end end
    return count
end
--- Vrai quand la lumière de ce groupe n'est plus celle d'avant : une image et un film mettent du temps à venir.
local function lit_otherwise(id, name, before)
    local count = 0
    T.check(id, T.wait_until(function() count = changed(before, cells(name)) return count > 0 end, 600), count .. " cellules changées")
end
--- La somme des canaux d'un univers, tels qu'ils partiraient.
local function sum(universe)
    local total = 0
    for _, v in ipairs(light.shown(universe or 1)) do total = total + v end
    return total
end

--- La même, une fois la lumière posée : la limite d'éclats retient jusqu'à une seconde une lampe qu'on allume.
local function settled(universe) T.wait(75) return sum(universe) end

local function search()
    fresh()
    light.library()
    T.check("LUM-700 une lampe par ses mots", has(ask("light_library", { text = "elidy wall" }).text, '"ereimul/elidy-wall"'))
    for word, id in pairs { ["lyre à faisceau"] = "bbfx/beam-head", blinder = "bbfx/blinder-2", ["un tube de lumière"] = "bbfx/tube-1m", ["panneaux elidy"] = "ereimul/elidy-big", ["moving heads bbfx"] = "bbfx/spot-head", ["découpe bbfx"] = "bbfx/profile" } do
        local found = ask("light_library", { text = word })
        T.check("LUM-701 « " .. word .. " » trouve " .. id, found.ok and has(found.text, '"' .. id .. '"'), found.text:sub(1, 300))
    end
    local tubes = ask("light_library", { kind = "tube" })
    T.check("LUM-702 tout un genre, sans un autre", tubes.ok and has(tubes.text, "bbfx/tube-2m") and not has(tubes.text, "bbfx/beam-head"), tubes.text:sub(1, 300))
    T.check("LUM-702 une longue liste le dit et tient dans la réponse", #ask("light_library", {}).text <= 8000 and has(ask("light_library", {}).text, "more: add words"))
    local sheet = done("LUM-703 une fiche en détail", "light_library", { lamp = "ereimul/elidy-wall" })
    T.check("LUM-703 cotes, mode, alimentation et couleur", has(sheet, "225 channels") and has(sheet, "2 supplies in a universe") and has(sheet, "cannot take a color") and has(sheet, "0.9 x 0.95"), sheet)
    refused("LUM-704 une fiche inconnue donne celles qui lui ressemblent", "ereimul/elidy-wall", "light_library", { lamp = "ereimul/elidy-walls" })
    T.check("LUM-705 rien : où importer un fichier", has(ask("light_library", { text = "zorglub 3000" }).text, "Import a file"))
end

local function placing()
    fresh()
    local count = #T.nodes()
    local text, reply = done("LUM-710 poser", "light_place", { name = "backs", lamp = "bbfx/beam-head", count = 6, universe = 2, channel = 11 })
    T.check("LUM-710 six lyres, à leur adresse, et c'est dit", line("backs").count == 6 and place("backs") == "2.11" and has(text, "2.11") and has(reply.said, "backs"), text .. " | " .. reply.said)
    T.check("LUM-711 elles éclairent la scène", dbg.get("backs", "level") > 0.5 and dbg.get("backs", "position.y") > 60, dbg.get("backs", "position.y"))
    dbg.undo() T.wait(4)
    T.equal("LUM-712 Ctrl+Z retire tout", #T.nodes(), count)
    for kind, id in pairs { matrix = "ereimul/elidy-wall", tube = "bbfx/tube-2m", wash = "bbfx/wash-head", blinder = "bbfx/blinder-2", par = "bbfx/par-led", bar = "bbfx/bar-18", strobe = "bbfx/strobe", profile = "bbfx/profile" } do
        done("LUM-713 " .. kind .. " sans autre précision", "light_place", { name = kind, lamp = id, count = 4 })
        local low = 1e9
        for _, cell in ipairs(light.cells(kind) or {}) do low = math.min(low, cell.y) end
        T.check("LUM-713 " .. kind .. " : au-dessus du sol", low > 0, low)
    end
    T.check("LUM-714 huit groupes, aucun au même endroit ni à la même adresse", #light.clashes() == 0 and (function()
        local seen = {}
        for _, one in ipairs(light.patch().lines) do
            local spot = string.format("%.0f %.0f %.0f", dbg.get(one.name, "position.x"), dbg.get(one.name, "position.y"), dbg.get(one.name, "position.z"))
            if seen[spot] or #one.rivals > 0 then return false end
            seen[spot] = true
        end
        return true
    end)())
    for _, layout in ipairs { "line", "circle", "grid", "arch", "column", "fan", "wall" } do
        done("LUM-715 en " .. layout, "light_place", { name = "as " .. layout, lamp = "bbfx/par-led", count = 7, layout = layout })
        local low = 1e9
        for _, cell in ipairs(light.cells("as " .. layout) or {}) do low = math.min(low, cell.y) end
        T.check("LUM-715 en " .. layout .. " : aucune sous le sol", low > 0, low)
    end
    T.graph_is_sound("LUM-716 le graphe est sain")

    fresh()
    done("LUM-717 un objet", "build", { nodes = { { name = "gem", type = "SceneObjectNode" } } })
    done("LUM-717 viser un objet", "light_place", { name = "spots", lamp = "bbfx/spot-head", count = 2, target = "gem", mode = "16 channels", values = { gobo = 2, color = "#4080ff", zoom = 0.4 } })
    T.check("LUM-717 le lien, le mode et les réglages", T.link_count("gem", "entity", "spots", "target") == 1 and dbg.get_param("spots", "mode") == "16 channels" and dbg.get("spots", "gobo") == 2)
    count = #T.nodes()
    refused("LUM-718 un nom déjà pris", "already called", "light_place", { name = "gem", lamp = "bbfx/par-led", count = 1 })
    refused("LUM-718 une fiche inconnue", "bbfx/beam-head", "light_place", { name = "x", lamp = "bbfx/beam-heads", count = 1 })
    refused("LUM-718 un mode inconnu donne les vrais", "16 channels", "light_place", { name = "x", lamp = "bbfx/spot-head", count = 1, mode = "99 channels" })
    refused("LUM-718 un réglage inconnu", "dimmer", "light_place", { name = "x", lamp = "bbfx/spot-head", count = 1, values = { brightness = 1 } })
    refused("LUM-718 un canal trop haut", "497", "light_place", { name = "x", lamp = "bbfx/spot-head", count = 1, mode = "16 channels", channel = 505 })
    refused("LUM-718 une cible qui n'est pas un objet", "3D object", "light_place", { name = "x", lamp = "bbfx/spot-head", count = 1, target = "spots" })
    refused("LUM-718 trop de lampes", "count", "light_place", { name = "x", lamp = "bbfx/spot-head", count = 400 })
    refused("LUM-718 une scène inconnue", "No scene", "light_place", { name = "x", lamp = "bbfx/spot-head", count = 1, scene = "nulle part" })
    T.equal("LUM-719 un refus ne laisse rien derrière lui", #T.nodes(), count)
    done("LUM-720 build et set connaissent les fiches", "build", { nodes = { { name = "tubes", type = "FixtureNode", values = { profile = "bbfx/tube-1m", count = 3 } } } })
    done("LUM-720 set change de modèle", "set", { node = "tubes", values = { profile = "bbfx/tube-2m", mode = "4 channels" } })
    T.check("LUM-720 c'est fait", line("tubes").footprint == 4, line("tubes").footprint)
    refused("LUM-720 set refuse une fiche inventée", "bbfx/tube", "set", { node = "tubes", values = { profile = "bbfx/tube-9m" } })
    stays_here("LUM-721")
end

local function addresses()
    fresh()
    done("LUM-730 un groupe", "light_place", { name = "left", lamp = "bbfx/par-led", count = 4, mode = "8 channels", universe = 1, channel = 1 })
    done("LUM-730 un autre", "light_place", { name = "right", lamp = "bbfx/par-led", count = 4, mode = "8 channels", universe = 1, channel = 101 })
    local over = ask("light_address", { action = "set", lamps = "right", channel = 17 })
    T.check("LUM-731 un conflit est dit aussitôt", over.ok and has(over.text, "CONFLICT") and has(over.text, '"left"'), over.text)
    T.check("LUM-731 et dans le parc", has(ask("light_rig").text, "CONFLICT"))
    T.check("LUM-731 et dans les problèmes, avec le remède", has(ask("problems").text, "same DMX channels") and has(ask("problems").text, "in_a_row"), ask("problems").text)
    local row = done("LUM-732 en file", "light_address", { action = "in_a_row", universe = 3 })
    T.check("LUM-732 plus de conflit", place("left") == "3.1" and place("right") == "3.33" and not has(row, "CONFLICT"), place("left") .. " et " .. place("right"))
    dbg.undo() T.wait(4)
    T.equal("LUM-733 annulé", place("left") .. " et " .. place("right"), "1.1 et 1.17")
    done("LUM-734 automatiques", "light_address", { action = "automatic" })
    T.check("LUM-734 à la suite", line("right").automatic and place("right") == "1.33", place("right"))
    done("LUM-735 gardées", "light_address", { action = "keep" })
    T.check("LUM-735 elles ne bougent plus", not line("right").automatic and place("right") == "1.33", place("right"))
    refused("LUM-736 un canal trop haut dit le dernier possible", "505", "light_address", { action = "set", lamps = "left", channel = 510 })
    refused("LUM-736 il manque le canal", "channel", "light_address", { action = "set", lamps = "left" })
    refused("LUM-736 un groupe inconnu", "left", "light_address", { action = "set", lamps = "lefty", channel = 1 })
    local values = done("LUM-737 un univers se lit", "light_rig", { universe = 1 })
    T.check("LUM-737 qui prend quoi, et sa valeur", has(values, "1 to 8") and has(values, '"left", lamp 1') and has(values, "255") and has(values, "64 of 512"), values:sub(1, 500))
    T.check("LUM-737 un univers vide", has(ask("light_rig", { universe = 9 }).text, "no lamp uses it"))
    stays_here("LUM-738")
end

local function layers()
    fresh()
    done("LUM-740 un mur", "light_place", { name = "wall", lamp = "ereimul/elidy-wall", count = 4 })
    done("LUM-740 des pars", "light_place", { name = "pars", lamp = "bbfx/par-led", count = 6 })
    local full, count = settled(1), #T.nodes()
    local text = done("LUM-741 un motif", "light_layer", { kind = "pattern", lamps = { "wall", "pars" }, name = "chase", pattern = "run", values = { size = 0.1, tail = 0.1, speed = 0 } })
    T.check("LUM-741 relié aux deux, et la lumière change", T.link_count("chase", "light", "wall", "light") == 1 and T.link_count("chase", "light", "pars", "light") == 1 and has(text, '"wall" is lit by "chase"') and (function() T.wait(5) return sum(1) end)() < full * 0.7, sum(1) .. " sur " .. full)
    done("LUM-742 un maître de groupe, par-dessus", "light_layer", { kind = "group", lamps = { "pars" }, name = "warm", color = { 1, 0.5, 0.1 } })
    T.check("LUM-742 l'ordre se lit dans le parc", has(ask("light_rig").text, 'lit by "chase", then "warm"'), ask("light_rig").text)
    local before = cells("wall")
    done("LUM-743 un film", "light_layer", { kind = "picture", lamps = { "wall" }, name = "film", values = { blend = "replace" }, picture = ask("find_content", { kind = "video" }).text:match('"([^"]+%.og[gv])"') or "?" })
    T.check("LUM-743 le lecteur est posé et relié", #T.nodes() == count + 4 and T.exists("film_film"), #T.nodes() - count)
    lit_otherwise("LUM-743 et le mur prend ses couleurs", "wall", before)
    done("LUM-744 une image du graphe", "build", { nodes = { { name = "ink", type = "FluidNode" } } })
    done("LUM-744 une image du graphe", "light_layer", { kind = "picture", lamps = { "wall" }, picture = "ink" })
    before = light.output("pars")
    done("LUM-744 les couleurs du spectacle", "light_layer", { kind = "picture", lamps = { "pars" }, values = { reads = "scene" } })
    local others = 0
    T.check("LUM-744 et les pars les prennent", T.wait_until(function()
        others = 0
        local now = light.output("pars").beams
        for i = 1, math.max(#now, #before.beams) do
            local a, b = before.beams[i], now[i]
            if not a or not b or math.abs(a.color.x - b.color.x) + math.abs(a.color.y - b.color.y) + math.abs(a.color.z - b.color.z) > 0.02 then others = others + 1 end
        end
        return others > 0
    end, 600), others .. " faisceaux changés")
    count = #T.nodes()
    refused("LUM-745 sans image, il dit comment en donner une", "find_content", "light_layer", { kind = "picture", lamps = { "wall" } })
    refused("LUM-745 une lampe ne donne pas d'image", "gives no picture", "light_layer", { kind = "picture", lamps = { "wall" }, picture = "pars" })
    refused("LUM-745 un film absent", "no video", "light_layer", { kind = "picture", lamps = { "wall" }, picture = "nulle_part.ogv" })
    refused("LUM-745 un groupe inconnu", "wall", "light_layer", { kind = "pattern", lamps = { "walls" }, pattern = "run" })
    refused("LUM-745 un motif inconnu", "clouds", "light_layer", { kind = "pattern", lamps = { "wall" }, pattern = "zigzag" })
    refused("LUM-745 un réglage inconnu", "tail", "light_layer", { kind = "pattern", lamps = { "wall" }, pattern = "run", values = { trail = 1 } })
    T.equal("LUM-746 un refus ne laisse rien", #T.nodes(), count)
    dbg.undo() T.wait(4)
    T.equal("LUM-746 une couche s'annule d'un geste", #T.nodes(), count - 1)
    T.graph_is_sound("LUM-747 le graphe est sain")
    stays_here("LUM-748")
end

local function looks()
    fresh()
    refused("LUM-750 rien à garder sans lampe", "no lamp", "light_look", { action = "keep", name = "Vide" })
    done("LUM-750 des lampes", "light_place", { name = "pars", lamp = "bbfx/par-led", count = 4, universe = 1, channel = 1 })
    done("LUM-751 garder", "light_look", { action = "keep", name = "Bright" })
    done("LUM-751 baisser", "set", { node = "pars", values = { dimmer = 0.2 } })
    done("LUM-751 garder encore", "light_look", { action = "keep", name = "Dim", fade_way = "right" })
    T.equal("LUM-751 deux looks", table.concat(light.looks(), ", "), "Bright, Dim")
    local text, reply = done("LUM-752 rappeler d'un coup", "light_desk", { look = "Bright", beats = 0 })
    T.wait(4)
    T.check("LUM-752 l'état revient", math.abs(dbg.get("pars", "dimmer") - 1) < 0.01 and light.look() == "Bright" and has(reply.said, "Bright"), dbg.get("pars", "dimmer"))
    T.check("LUM-752 le parc le dit", has(ask("light_rig").text, '"Bright" (the last called)') and has(ask("light_rig").text, "goes right"))
    refused("LUM-753 un look inconnu donne ceux qui existent", "Bright", "light_desk", { look = "Brigth" })
    refused("LUM-753 un nom impossible", "possible name", "light_look", { action = "keep", name = "a@b" })
    done("LUM-754 renommer", "light_look", { action = "rename", name = "Dim", new_name = "Low" })
    done("LUM-754 son fondu", "light_look", { action = "fade", name = "Low", fade_way = "center" })
    T.check("LUM-754 fait", light.look_travel("Low") == "center" and has(table.concat(light.looks(), ","), "Low"), table.concat(light.looks(), ","))
    done("LUM-755 retirer", "light_look", { action = "remove", name = "Low" })
    T.equal("LUM-755 il n'en reste qu'un", table.concat(light.looks(), ","), "Bright")
    dbg.undo() T.wait(3)
    T.equal("LUM-755 et l'annulation le rend", table.concat(light.looks(), ","), "Bright,Low")
    stays_here("LUM-756")
end

local function desk()
    fresh()
    done("LUM-760 des lampes", "light_place", { name = "pars", lamp = "bbfx/par-led", count = 4, universe = 1, channel = 1 })
    local full = settled(1)
    local text, reply = done("LUM-761 noir", "light_desk", { blackout = true })
    T.wait(4)
    T.check("LUM-761 toutes éteintes", light.desk().blackout and light.value(1, 1) == 0 and dbg.get("pars", "level") == 0 and reply.said == dbg.tr("turned the lamps off"), light.value(1, 1) .. ", " .. dbg.get("pars", "level"))
    T.check("LUM-762 state et problems le disent, avec le remède", has(ask("state").text, "BLACKOUT ON") and has(ask("problems").text, "blackout = false"), ask("state").text)
    done("LUM-763 la lumière revient", "light_desk", { blackout = false })
    done("LUM-763 à moitié", "light_desk", { master = 0.5 })
    local half = settled(1)
    T.check("LUM-763 le maître", not light.desk().blackout and light.desk().master == 0.5 and half > 0 and half < full, half .. " sur " .. full)
    done("LUM-764 figer", "light_desk", { freeze = true })
    T.check("LUM-764 figé", light.desk().frozen)
    done("LUM-764 plusieurs gestes à la fois", "light_desk", { freeze = false, master = 1, flash = 1 })
    T.check("LUM-764 faits", not light.desk().frozen and light.desk().master == 1)
    refused("LUM-765 rien à faire", "at least one", "light_desk", {})
    refused("LUM-765 une durée sans look", "beats", "light_desk", { beats = 4 })
    T.check("LUM-766 la limite d'éclats n'a pas bougé", light.desk().limit == 4, light.desk().limit)

    -- Pendant un spectacle, chaque changement passe par une carte.
    dbg.performance_mode(true) T.wait(5)
    local id = dbg.tool("light_place", { name = "late", lamp = "bbfx/beam-head", count = 2 })
    T.wait_until(function() return #dbg.cards() > 0 or dbg.tool_reply(id) ~= nil end, 300)
    local card = dbg.cards()[1]
    T.check("LUM-767 en mode Performance, une carte dit ce qui sera posé", card and has(card.title, "late") and has(table.concat(card.lines or {}, "\n"), "Beam"), card and card.title)
    if card then dbg.card_answer(card.id, false) end
    T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 300)
    T.check("LUM-767 refusée, rien n'est posé", dbg.tool_reply(id) and not dbg.tool_reply(id).ok and not T.exists("late"))
    dbg.performance_mode(false) T.wait(5)
end

local function never_for_real()
    fresh()
    done("LUM-770 des lampes", "light_place", { name = "pars", lamp = "bbfx/par-led", count = 4, universe = 1, channel = 1 })
    local rig = ask("light_rig").text
    T.check("LUM-770 le parc dit que rien ne part, et où l'accord se donne", has(rig, "nothing leaves BBFx") and has(rig, '"Send to the lamps"') and has(rig, '"Lights"') and has(rig, '"Boxes"'), rig)
    T.check("LUM-771 state le dit aussi", has(ask("state").text, "real lamps off"), ask("state").text)
    for _, one in ipairs { { "light_desk", { send = true } }, { "light_desk", { real = true } }, { "light_desk", { flash_limit = 0 } }, { "light_rig", { send = true } }, { "light_address", { action = "send" } },
                           { "light_address", { action = "set", lamps = "pars", channel = 1, address = "10.0.0.5" } }, { "light_place", { name = "x", lamp = "bbfx/par-led", count = 1, send = true } } } do
        T.check("LUM-772 " .. one[1] .. " n'a pas d'argument pour envoyer", ask(one[1], one[2]).code == "invalid")
    end
    -- Un boîtier est là, l'accord manque : tous les gestes restent dans l'image.
    light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 } }
    T.wait(3)
    done("LUM-773 le pupitre", "light_desk", { blackout = true })
    done("LUM-773 le pupitre", "light_desk", { blackout = false, flash = 1 })
    done("LUM-773 un look", "light_look", { action = "keep", name = "One" })
    done("LUM-773 et son rappel", "light_desk", { look = "One", beats = 0 })
    done("LUM-773 le panneau s'ouvre", "open", { panel = "Lights" })
    done("LUM-773 le bouton se montre, sans être pressé", "show_me", { panel = "Lights", label = "Send to the lamps" })
    stays_here("LUM-774")
    rig = ask("light_rig").text
    T.check("LUM-775 le modèle sait qu'un boîtier existe, pas son adresse", has(rig, "a box plays it, by Art-Net") and not has(rig, "127.0.0.1"), rig)
    light.allow(true) T.wait(3)
    T.check("LUM-776 l'utilisateur, lui, le peut, et les outils le disent", light.desk().sending and has(ask("light_rig").text, "Real lamps:") and has(ask("state").text, "real lamps ON"), ask("light_rig").text:sub(1, 300))

    -- De vraies lampes sont allumées : hors du mode Performance aussi, tout ce qui les change attend l'utilisateur.
    done("LUM-964 le noir, lui, va tout de suite", "light_desk", { blackout = true })
    local card, reply, before = carded("light_desk", { blackout = false }, false)
    T.check("LUM-964 rallumer attend une carte", card and before.blackout and not before.reply, card and card.title)
    T.check("LUM-964 refusée, le noir reste", not reply.ok and light.desk().blackout, reply.text)
    T.check("LUM-964 la carte dit ce qui change, et que les lampes sont vraies", card and has(table.concat(card.lines or {}, "\n"), "Blackout: no") and has(table.concat(card.lines or {}, "\n"), dbg.tr("The real lamps are on, and may change too")),
        card and table.concat(card.lines or {}, " | "))
    local other = { state = ask("state"), rig = ask("light_rig") }
    T.check("LUM-964 lire ne demande rien", other.state.ok and other.rig.ok and #dbg.cards() == 0)
    card, reply = carded("set", { node = "pars", values = { dimmer = 0.4 } }, true)
    T.check("LUM-965 un réglage de lampe aussi ; accepté, il est fait", card and reply.ok and math.abs(dbg.get("pars", "dimmer") - 0.4) < 1e-3, reply.text)
    T.check("LUM-965 et la lampe rallumée d'une carte acceptée", select(2, carded("light_desk", { blackout = false }, true)).ok and not light.desk().blackout)

    -- Un boîtier sur deux : le modèle ne dit pas que rien n'arrive.
    dbg.create("FixtureNode", "contre") T.wait(6)
    dbg.set_param("contre", "universe", "2") T.wait(6)
    light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 }, { universe = 2, protocol = "artnet", address = "127.0.0.1:0", remote = 1 } }
    T.wait_until(function() return light.consent().why ~= "" end, 200)
    rig = ask("light_rig").text
    T.check("LUM-968 une partie seulement : c'est dit ainsi", has(rig, "Real lamps: ON, but not all of them follow") and not has(rig, "nothing arrives"), rig:sub(1, 400))
    local found = ask("problems").text
    T.check("LUM-968 problems aussi", has(found, "not all of them follow") and not has(found, "nothing reaches them"), found)
    light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 } }
    dbg.set_param("contre", "universe", "5")
    T.wait_until(function() found = ask("problems").text return has(found, "universes without a box: 5;") end, 300)     -- un univers quitté compte encore trois secondes
    T.check("LUM-969 un univers sans boîtier se dit, une seule fois", has(found, "universes without a box: 5;") and not has(found, "not all of them follow"), found)
    light.allow(false) light.routes {} dbg.show_panel("Lights", false) T.wait(3)
    sent = nil                                  -- l'utilisateur avait dit oui : ces paquets-là étaient voulus
    stays_here("LUM-777")

    -- Choisir un boîtier est le geste d'une personne.
    refused("LUM-966 build ne pose pas l'adresse d'un boîtier", "only the user types the address", "build", { nodes = { { name = "console", type = "ArtnetOutputNode", values = { dest_ip = "127.0.0.9" } } } })
    T.check("LUM-966 et ne pose rien", not T.exists("console"))
    reply = ask("build", { nodes = { { name = "console", type = "ArtnetOutputNode", values = { universe = 3 } }, { name = "mur", type = "ArtnetVideoMapperNode", values = { start_universe = 1 } } } })
    T.check("LUM-966 sans adresse, les nœuds se posent", reply.ok and T.exists("console") and T.exists("mur"), reply.text)
    refused("LUM-966 set non plus", "only the user types the address", "set", { node = "console", values = { dest_ip = "127.0.0.9" } })
    refused("LUM-966 ni pour un mur de LED", "only the user types the address", "set", { node = "mur", values = { target_ip = "127.0.0.9" } })
    T.equal("LUM-966 l'adresse reste vide", dbg.get_param("console", "dest_ip") .. dbg.get_param("mur", "target_ip"), "")

    -- Cinq cents lampes par scène, décor commun compris : deux scènes de trois cents n'en font pas une de six cents.
    fresh()
    for _, scene in ipairs { "Nord", "Sud" } do
        for part = 1, 3 do
            local name = scene .. part
            dbg.create("FixtureNode", name) T.wait_until(function() return T.exists(name) end, 100)
            dbg.set_param(name, "count", "100")
        end
        T.wait(4)
        dbg.scene_make(scene, { scene .. "1", scene .. "2", scene .. "3" }) T.wait(6)
    end
    done("LUM-967 cent vingt-huit lampes de plus sur le décor commun", "light_place", { name = "salle", lamp = "bbfx/par-led", count = 128 })
    refused("LUM-967 mais pas deux fois : chaque scène en aurait plus de cinq cents", "at most", "light_place", { name = "trop", lamp = "bbfx/par-led", count = 128 })
end

--- Les trois modèles : complets, sans conflit, prêts à recevoir leur boîtier, et jamais en train d'envoyer.
local function templates()
    local wanted = {
        light_elidy_wall = { lamps = 2, universes = "1", looks = "Sun, Blinds, Embers, Full", first = { panels = "1.1" }, last = { panels = "1.450" } },
        light_small_concert = { lamps = 14, universes = "1", looks = "Verse, Chorus, Bridge", first = { beams = "1.1", washes = "1.101", blinders = "1.201" }, last = { beams = "1.96", washes = "1.164", blinders = "1.208" } },
        light_tubes = { lamps = 25, universes = "1, 2, 3, 4, 5", looks = "Tide, Wind, Rain, Full", first = { ["front arc"] = "1.1", ["back arc"] = "3.1" }, last = { ["front arc"] = "2.480", ["back arc"] = "5.480" } },
    }
    fresh()
    local found = ask("find_content", { kind = "template", text = "light" })
    T.check("LUM-780 l'assistant les trouve", has(found.text, "light_tubes"), found.text)
    for name, want in pairs(wanted) do
        dbg.new() T.wait(3)
        dbg.open_template(name) T.wait(14) T.ready(4)
        local patch, texts = light.patch(), {}
        for _, node in ipairs(T.nodes()) do local why = dbg.node_error(node) if why and why ~= "" then texts[#texts + 1] = node .. " : " .. why end end
        T.check("LUM-781 " .. name .. " : aucun nœud en erreur", #T.nodes() > 10 and #texts == 0, #T.nodes() .. " nœuds ; " .. table.concat(texts, " ; "))
        T.check("LUM-782 " .. name .. " : lampes, univers, aucun conflit", patch.lamps == want.lamps and table.concat(patch.universes, ", ") == want.universes and #light.clashes() == 0, patch.lamps .. " lampes, univers " .. table.concat(patch.universes, ", "))
        for _, one in ipairs(patch.lines) do
            T.check("LUM-783 " .. name .. ", " .. one.name .. " : ses adresses", one.known and #one.rivals == 0 and one.universe .. "." .. one.channel == want.first[one.name] and one.last_universe .. "." .. one.last_channel == want.last[one.name],
                one.universe .. "." .. one.channel .. " à " .. one.last_universe .. "." .. one.last_channel)
        end
        T.equal("LUM-784 " .. name .. " : ses looks", table.concat(light.looks(), ", "), want.looks)
        dbg.timeline_paused(false) T.wait(20)
        -- Chaque look donne au parc une autre lumière que les autres, relevée lampe par lampe.
        local lights = {}
        for look in want.looks:gmatch("%a+") do
            T.check("LUM-785 " .. name .. " : " .. look .. " se rappelle", light.play("look:" .. look .. "@0"))
            T.wait(20)
            -- Un motif respire : un instant sombre n'est pas une image noire. Jamais brûlée, elle, à aucun de ces instants.
            local lit, brightest = 0, 0
            T.wait_until(function()
                local image = dbg.image_stats()
                lit, brightest = math.max(lit, image.busy), math.max(brightest, image.mean)
                return lit > 0.03
            end, 120)
            T.check("LUM-785 " .. name .. ", " .. look .. " : l'image n'est ni noire ni brûlée", lit > 0.03 and brightest < 150, string.format("%.3f, moyenne %.1f", lit, brightest))
            -- Au même battement, à pas fixe : un motif qui avance ne fait pas passer deux looks pareils pour différents.
            dbg.replay(8) T.frames(8)
            local said = {}
            for _, one in ipairs(patch.lines) do
                for i, lamp in ipairs(light.lamps(one.name)) do said[#said + 1] = string.format("%s %d : %.2f %.2f %.2f %.2f", one.name, i, lamp.level, lamp.hue.x, lamp.hue.y, lamp.hue.z) end
                local sum, drawn = { 0, 0, 0 }, light.output(one.name)
                for _, c in ipairs(drawn.cells) do sum[1], sum[2], sum[3] = sum[1] + c.x, sum[2] + c.y, sum[3] + c.z end
                said[#said + 1] = string.format("%s : %.1f %.1f %.1f", one.name, sum[1], sum[2], sum[3])
            end
            dbg.replay() dbg.timeline_paused(false) T.wait(3)
            said = table.concat(said, " ; ")
            T.check("LUM-785 " .. name .. ", " .. look .. " : une lumière à lui", not lights[said], tostring(lights[said]) .. " a la même")
            lights[said] = look
        end
        for look in want.looks:gmatch("%a+") do
            T.equal("LUM-788 " .. name .. ", " .. look .. " : sa vignette, un point par lampe", #((light.rig().lookPictures or {})[look] or {}), want.lamps)
        end
        local names = light.rig().universes
        T.check("LUM-786 " .. name .. " : univers nommés, en Art-Net", names and #names == #patch.universes and names[1].protocol == "artnet" and names[1].name ~= "")
        T.check("LUM-787 " .. name .. " : ouvrir n'envoie rien, et personne n'a encore dit oui", not light.desk().sending and not light.consent().asking and not light.consent().agreed)
        dbg.timeline_paused(true)
        -- Un oui donné sur le modèle est pour ce projet, pas pour le suivant qu'on en fait.
        light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 } }
        light.allow(true) T.wait(2)
        sent = nil
        dbg.new() T.wait(3)
        dbg.open_template(name) T.wait(14) T.ready(4)
        T.check("LUM-787 " .. name .. " : ouvert une seconde fois, il redemande", not light.desk().sending and not light.consent().agreed)
        light.press_send() T.wait(4)
        T.check("LUM-787 " .. name .. " : le bouton pose la question", light.consent().asking and not light.desk().sending)
        dbg.press("Escape") T.wait(4)
        light.routes {}
    end
    fresh()
end

local function close() dbg.assistant.settings { other_programs = false } fresh() T.wait(2) end

return T.parts {
    { "Chercher une lampe", search }, { "Poser", placing }, { "Adresser", addresses }, { "Couches", layers }, { "Looks", looks }, { "Pupitre", desk },
    { "Jamais les vraies lampes", never_for_real }, { "Les trois modèles", templates }, { "Fin", close },
}
