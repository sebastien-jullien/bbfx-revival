-- v380_camera.lua — la caméra en direct, l'accord, la silhouette et le mouvement (OBJ-380-301 à 313).
--
-- La caméra est celle des essais (`dbg.camera.pretend`) : une pièce fixe, le grain d'un capteur, quelqu'un à une place
-- connue. Celle du PC n'est jamais allumée. BBFX_SHOTS : dossier où garder une capture de chaque état.

local T = require "tests.harness"

local C = dbg.camera
local shots = os.getenv("BBFX_SHOTS")

local function has(text, part) return type(text) == "string" and text:find(part, 1, true) ~= nil end
--- Un texte de BBFx, dans la langue de l'essai ; chaque « {} » y prend une des valeurs données.
local function text_of(english, ...)
    local given, at = { ... }, 0
    return (dbg.tr(english):gsub("{}", function() at = at + 1 return tostring(given[at]) end))
end
local function said(english, ...) return dbg.toast_showing(text_of(english, ...)) end
local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/camera_" .. name:gsub("[ /:,']", "_") .. ".png")
        T.wait(3)
    end
end
local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait(3)
    set(name, values)
    T.wait(2)
end
local function clean(id, name)
    local why = dbg.node_error(name)
    return T.check(id .. " sans erreur", not why or why == "", why)
end
--- Ce que dit un nœud finit par contenir ce texte.
local function says(name, wanted, frames)
    return T.wait_until(function() return has(dbg.get_param(name, "state"), wanted) end, frames or 200), dbg.get_param(name, "state")
end
local function showing(name) local node = C.node(name or "camera") return node and node.showing end
local function shows(what, frames) return T.wait_until(function() return showing() == what end, frames or 600) end
local function output(name) return dbg.get_param(name, "texture_out") end

--- L'image d'un nœud, réduite à une grille : `value(colonne, ligne, partie)`, de 0 à 1.
local function cells(name, wide, high)
    local all = dbg.texture_cells(output(name), wide, high)
    return function(x, y, part) return all[(y * wide + x) * 4 + (part or 1)] or 0 end, all
end
--- Une montée sur une entrée.
local function pulse(name, port) dbg.set(name, port, 0) T.frames(2) dbg.set(name, port, 1) T.frames(2) dbg.set(name, port, 0) end
local function gap(a, b)
    local sum = 0
    for i = 1, #a do sum = sum + math.abs(a[i] - (b[i] or 0)) end
    return sum / #a
end
local function grid(name, wide, high) return select(2, cells(name, wide or 32, high or 18)) end
--- Où est la personne dans l'image, et combien on en voit. La chaleur de la peau et du tissu le dit : rouge plus fort que bleu.
local function where()
    local at = cells("camera", 32, 18)
    local sum, x, y = 0, 0, 0
    for row = 0, 17 do for column = 0, 31 do
        local warm = math.max(0, at(column, row, 1) - at(column, row, 3) - 0.1)
        sum, x, y = sum + warm, x + warm * (column + 0.5) / 32, y + warm * (row + 0.5) / 18
    end end
    return sum > 0 and x / sum or -1, sum > 0 and y / sum or -1, sum
end

--- Un projet neuf, la caméra d'essai et un nœud qui la veut.
local function studio(values, options)
    dbg.replay() dbg.free_camera(false) dbg.performance_mode(false)
    dbg.new()
    T.wait(5)
    dbg.toast_clear()
    C.pretend(options or true)
    C.person()
    add("LiveCameraNode", "camera", values)
end
local function filming(values, options)
    studio(values, options)
    T.wait_until(function() return C.state().listed end, 300)
    C.answer(true)
    return shows("camera")
end
local function screen(from)
    add("FullscreenOverlayNode", "screen")
    dbg.link(from or "camera", "texture_ready", "screen", "material_source")
    T.wait(6)
end

return T.parts {
    { "Accord", function()
        studio()
        screen()
        T.check("CAM-001 la question est posée", T.wait_until(function() return C.state().asking end, 300))
        T.check("CAM-001 rien ne s'allume tant qu'on n'a pas répondu", C.opened() == 0 and not C.state().on and showing() ~= "camera")
        T.check("CAM-002 un film joue en attendant", shows("film") and dbg.image_stats().mean > 1, showing())
        keep("question")
        C.answer(false) T.wait(30)
        T.check("CAM-003 non : elle reste éteinte", not C.state().on and C.opened() == 0 and showing() == "film")
        T.check("CAM-003 et la question ne revient pas", not C.state().asking)
        C.answer(true)
        T.check("CAM-004 oui : elle filme", shows("camera") and C.state().on and C.state().names_on == "Trial Camera", C.state().names_on)
        T.check("CAM-004 le nœud dit ce qu'elle donne", says("camera", "Trial Camera, 1280 x 720, 30"))
        keep("allumee")
        C.answer(false)
        T.check("CAM-005 coupée d'un geste, tout de suite", T.wait_until(function() return not C.state().on and showing() == "film" end, 90), showing())

        -- L'accord vaut pour ce projet, sur ce PC.
        C.answer(true) T.wait(5)
        local path = T.tmp("camera_projet.bbfx-project")
        dbg.save(path) T.wait(3)
        dbg.new() T.wait(6)
        T.check("CAM-006 un autre projet n'a pas cet accord", not C.state().allowed and not C.state().on)
        dbg.load(path) T.wait(8)
        T.check("CAM-006 rouvert, il l'a encore, sans question", C.state().allowed and not C.state().asking and shows("camera"))
        local file = assert(io.open(path, "rb")) local text = file:read("a") file:close()
        local other = T.tmp("camera_recu.bbfx-project")
        file = assert(io.open(other, "wb")) file:write((text:gsub("}%s*$", ",\"note\":\"venu d'ailleurs\"}"))) file:close()
        local opened = C.opened()
        dbg.load(other) T.wait(8)
        T.check("CAM-007 un projet venu d'ailleurs demande d'abord", T.wait_until(function() return C.state().asking end, 300) and not C.state().allowed and C.opened() == opened)
        T.wait(30)
        T.check("CAM-007 sans réponse, elle reste éteinte", C.opened() == opened and showing() == "film")
        C.answer(false)

        -- En spectacle, un message au lieu d'une fenêtre.
        studio(nil) dbg.delete("camera") T.wait(4)
        C.answer(false)
        dbg.new() T.wait(5) dbg.performance_mode(true)
        add("LiveCameraNode", "camera") T.wait(20)
        T.check("CAM-008 en spectacle : pas de fenêtre, un message", not C.state().asking and said("This project wants to use a camera: it stays off. Click \"Camera off\" to turn it on"))
        T.check("CAM-008 et la caméra éteinte", not C.state().on and showing() == "film")
        keep("spectacle")
        C.answer(true) shows("camera") T.wait(6)
        keep("spectacle_allumee")
        dbg.performance_mode(false)
        clean("CAM-009", "camera")
    end },

    { "Choisir", function()
        T.check("CAM-010 la caméra filme", filming())
        local function choices(name) local out = {} for _, one in ipairs(dbg.param_defs("camera")) do if one.name == name then for _, choice in ipairs(one.choices) do out[choice] = true end end end return out end
        local names, sizes = choices("camera"), choices("size")
        T.check("CAM-011 les caméras du PC", names["any"] and names["Trial Camera"] and names["Second Camera"])
        T.check("CAM-011 les tailles qu'elle offre", sizes["automatic"] and sizes["1920 x 1080"] and sizes["640 x 480"] and sizes["320 x 240"] and not sizes["800 x 600"])
        local function gives(size, rate, name) return says("camera", text_of("{}, {} x {}, {} pictures per second", name or "Trial Camera", size:match("%d+"), size:match("%d+$"), rate), 400) end
        for _, one in ipairs { { "1920 x 1080", "30" }, { "640 x 480", "30" }, { "320 x 240", "15" } } do
            set("camera", { size = one[1] })
            T.check("CAM-012 " .. one[1], gives(one[1], one[2]))
        end
        set("camera", { size = "1280 x 720", rate = "60" })
        T.check("CAM-012 la cadence", gives("1280 x 720", "60"))
        T.check("CAM-013 les cadences de cette taille", choices("rate")["60"] and choices("rate")["30"] and not choices("rate")["15"])
        set("camera", { size = "800 x 600", rate = "automatic" })
        T.check("CAM-014 une taille absente : la plus proche, et il le dit", says("camera", text_of("{}: the nearest to what is asked", ""), 400))
        T.check("CAM-014 sans arrêter l'image", showing() == "camera")
        set("camera", { camera = "Second Camera", size = "automatic" })
        T.check("CAM-015 une autre caméra", gives("640 x 480", "30", "Second Camera"))
        T.check("CAM-015 la première s'est éteinte", T.wait_until(function() return C.state().names_on == "Second Camera" end, 200))
        set("camera", { camera = "Ghost" })
        T.check("CAM-016 une caméra d'un autre PC : un film, et il le dit", shows("film", 400) and says("camera", text_of("{} is not plugged in: a film plays in its place", "Ghost")))
        T.check("CAM-016 son nom reste choisi", dbg.get_param("camera", "camera") == "Ghost" and choices("camera")["Ghost"])
        T.wait_until(function() return not C.state().on end, 300)      -- « any » garderait celle qui filme encore
        C.refuse("device busy")
        set("camera", { camera = "any" })
        T.check("CAM-017 une caméra prise ailleurs : un film, et la cause", says("camera", text_of("{} does not open: {}", "Trial Camera", "device busy"), 400) and showing() == "film", dbg.get_param("camera", "state"))
        C.refuse()
        T.check("CAM-017 libérée, elle filme sans qu'on touche à rien", shows("camera", 900))
        -- Deux nœuds pour une caméra : ouverte une fois.
        local opened = C.opened()
        add("LiveCameraNode", "twin") T.wait_until(function() return showing("twin") == "camera" end, 300)
        T.check("CAM-018 deux nœuds, une seule ouverture", showing("twin") == "camera" and C.opened() == opened, C.opened() - opened)
        clean("CAM-019", "camera")
    end },

    { "Partout", function()
        -- Reliée à tout ce qui accepte une vidéo : l'objet change quand la pièce s'éclaire.
        T.check("CAM-020 la caméra filme", filming())
        dbg.free_camera(true)
        local function thumb() return dbg.image_stats().thumb end
        local function shown(id, make, name)
            make() T.wait(8) T.ready(60) T.wait(8)
            C.room { light = 1.6 } C.person(0.5, 0.5, 1.6) T.wait(25)
            local bright = thumb()
            keep("sur " .. id)
            C.room { light = 0.15 } C.person() T.wait(25)
            local dark = thumb()
            T.check("CAM-021 visible sur : " .. id, gap(bright, dark) > 1, gap(bright, dark))
            clean("CAM-021 " .. id, name)
            for _, one in ipairs(T.nodes()) do if one ~= "camera" then dbg.delete(one) end end
            T.wait(6)
        end
        local function linked(kind, name, values, port) add(kind, name, values) dbg.link("camera", "texture_ready", name, port or "material_source") end
        shown("un écran entier", function() linked("FullscreenOverlayNode", "screen") end, "screen")
        shown("un modèle", function() add("SceneObjectNode", "ball") add("MaterialBridgeNode", "bridge") dbg.link("ball", "entity", "bridge", "entity") dbg.link("camera", "texture_ready", "bridge", "material_source") end, "bridge")
        shown("un essaim", function() linked("SwarmNode", "swarm") end, "swarm")
        shown("un texte", function() linked("TextNode", "text", { text = "BBFx" }) end, "text")
        shown("un tunnel", function() linked("TunnelNode", "tube", { size = 400, ring = 200, screen = 1.5 }) end, "tube")
        shown("un panneau", function() linked("BillboardLayerNode", "board") end, "board")
        shown("un fluide", function()
            linked("FluidNode", "fluid", { look = "smoke", amount = 0, melt = 0, material_mode = "melt" })
            linked("FullscreenOverlayNode", "screen") dbg.unlink("camera", "texture_ready", "screen", "material_source") dbg.link("fluid", "texture_ready", "screen", "material_source")
        end, "fluid")
        clean("CAM-029", "camera")
    end },

    { "Débrancher", function()
        T.check("CAM-030 la caméra filme", filming({ mirror = false }))
        C.person(0.3, 0.5, 1) T.wait(20)
        dbg.set("camera", "freeze", 1) T.wait(3)
        local before = grid("camera")
        dbg.set("camera", "freeze", 0) T.wait(3)
        local opened = C.opened()
        C.plug("Trial Camera", false)
        T.check("CAM-031 débranchée, on le dit", T.wait_until(function() return said("Camera \"{}\" no longer answers: its last picture stays", "Trial Camera") end, 400))
        T.wait(60)
        T.check("CAM-032 sa dernière image reste", showing() == "camera" and gap(before, grid("camera")) < 0.01, gap(before, grid("camera")))
        T.check("CAM-032 et le nœud le dit", says("camera", text_of("{}: no longer answers, its last picture stays", "Trial Camera")))
        T.check("CAM-032 le témoin reste allumé : quelqu'un est à l'image", C.state().someone)
        C.person(0.7, 0.5, 1)
        C.plug("Trial Camera", true)
        T.check("CAM-033 rebranchée, elle revient seule", T.wait_until(function() return C.opened() > opened and gap(before, grid("camera")) > 0.01 end, 900), C.opened() - opened)
        T.check("CAM-033 et on le dit", T.wait_until(function() return said("Camera \"{}\" is back", "Trial Camera") end, 120))
        clean("CAM-034", "camera")
        C.answer(false)
        T.check("CAM-035 coupée, plus personne à l'image", T.wait_until(function() return not C.state().someone end, 120))
    end },

    { "Retard", timed = true, function()
        filming({ mirror = false })
        screen()
        for _, seconds in ipairs { 0.5, 2 } do
            C.person(0.2, 0.5, 1) dbg.set("camera", "delay", seconds)
            local from = dbg.steady()
            while dbg.steady() - from < seconds + 0.6 do T.frames(1) end
            from = dbg.steady()
            C.person(0.8, 0.5, 1)
            T.wait_until(function() return where() > 0.5 end, 400)
            T.timed("CAM-050 un retard de " .. seconds .. " s", math.abs(dbg.steady() - from - seconds) < 0.2, dbg.steady() - from)
        end
    end },

    { "Régler", function()
        T.check("CAM-040 la caméra filme", filming({ mirror = false }))
        screen()
        C.person(0.25, 0.5, 1) T.wait(20)
        local function photo(name, values, back)
            set("camera", values) T.wait(8)
            keep("reglage " .. name)
            local x, y, sum = where()
            local at, all = cells("camera", 32, 18)
            set("camera", back) T.wait(4)
            return x, y, sum, at, all
        end
        local x, y, sum = where()
        T.near("CAM-041 la personne est à gauche", x, 0.25, 0.03)
        T.near("CAM-042 en miroir, à droite", (photo("miroir", { mirror = true }, { mirror = false })), 0.75, 0.03)
        local _, _, closer = photo("zoom", { zoom = 2, x = -0.5 }, { zoom = 1, x = 0 })
        T.check("CAM-043 zoom : la personne est plus grande", closer > sum * 2.2, closer / sum)
        T.check("CAM-044 cadrage : elle sort du cadre", select(3, photo("cadrage", { zoom = 3, x = 1 }, { zoom = 1, x = 0 })) < sum * 0.05)
        local low, up = select(2, photo("bas", { zoom = 1.5, y = -1 }, { zoom = 1, y = 0 })), select(2, photo("haut", { zoom = 1.5, y = 1 }, { zoom = 1, y = 0 }))
        T.check("CAM-044 vers le haut du cadre, elle descend à l'écran", up > low + 0.05, low .. " puis " .. up)
        T.near("CAM-045 un demi-tour l'envoie à droite", (photo("demi-tour", { rotation = 180 }, { rotation = 0 })), 0.75, 0.03)
        local _, _, _, at = photo("penchée", { rotation = 30 }, { rotation = 0 })
        T.check("CAM-045 penchée, l'image remplit son cadre", math.min(at(0, 0, 2), at(31, 0, 2), at(0, 17, 2), at(31, 17, 2)) > 0.1)
        local _, _, _, dark = photo("sombre", { light = 0.4 }, { light = 1 })
        local _, _, _, usual = photo("normal", {}, {})
        T.near("CAM-046 clarté", dark(20, 3, 2) / usual(20, 3, 2), 0.4, 0.03)
        local _, _, _, flat = photo("sans contraste", { contrast = 0 }, { contrast = 1 })
        T.near("CAM-047 contraste nul : un gris uni", flat(20, 3, 2) - flat(8, 9, 2), 0, 0.01)
        T.check("CAM-048 sans couleurs : noir et blanc", select(3, photo("noir et blanc", { colors = 0 }, { colors = 1 })) < sum * 0.02)
        dbg.set("camera", "freeze", 1) T.wait(3)
        local still = grid("camera")
        C.person(0.8, 0.5, 1) T.wait(30)
        T.check("CAM-049 l'arrêt sur image tient", gap(still, grid("camera")) == 0, gap(still, grid("camera")))
        dbg.set("camera", "freeze", 0) T.wait(12)
        T.near("CAM-049 relâché, le présent revient", (where()), 0.8, 0.03)
        clean("CAM-051", "camera")
        for _, silly in ipairs { { zoom = 0, x = 50, y = -50 }, { zoom = 1e9, rotation = 1e9 }, { light = -5, contrast = 1e9, colors = -3 }, { delay = 1e9, freeze = -4 }, { film_beats = -8 } } do
            set("camera", silly) T.wait(6)
        end
        T.check("CAM-052 des valeurs impossibles n'arrêtent rien", showing() == "camera")
        clean("CAM-052", "camera")
    end },

    { "Sans caméra", function()
        studio(nil, { count = 0 })
        screen()
        T.check("CAM-060 un film joue", shows("film"))
        T.check("CAM-060 et on le dit", T.wait_until(function() return said("No camera: a film plays in its place") end, 300))
        T.check("CAM-060 le nœud aussi", says("camera", text_of("No camera: a film plays in its place")))
        T.check("CAM-060 aucune question", not C.state().asking)
        dbg.replay(1) T.wait(4) local first = grid("camera")
        keep("film")
        dbg.replay(3) T.wait(4) local later = grid("camera")
        dbg.replay(1) T.wait(4) local again = grid("camera")
        T.check("CAM-061 le film suit la musique et se rejoue pareil", gap(first, later) > 0.003 and gap(first, again) < 0.0005, gap(first, later) .. " ; " .. gap(first, again))
        dbg.replay()
        set("camera", { film = "resources/pack/video/lava.ogg" }) T.wait_until(function() return not dbg.waiting() end, 6000) T.wait(10)
        T.check("CAM-062 un autre film", gap(first, grid("camera")) > 0.05)
        set("camera", { film = "" }) T.wait(10)
        T.check("CAM-062 aucun : noir", showing() == "nothing" and select(1, cells("camera", 4, 4))(2, 2, 1) == 0)
        set("camera", { film = "absent.ogg" }) T.wait(30)
        T.check("CAM-062 un film absent se dit", dbg.node_error("camera") ~= "", dbg.node_error("camera"))
        -- Une caméra branchée après coup : la question arrive alors.
        filming()
        dbg.replay(2) T.wait(20)
        T.check("CAM-063 pendant un export, le film remplace la caméra", showing() == "film" and says("camera", text_of("A film plays in place of the camera during an export")))
        T.check("CAM-063 et elle s'éteint", T.wait_until(function() return not C.state().on end, 120))
        dbg.replay()
        T.check("CAM-063 après, elle revient", shows("camera"))
    end },

    { "Rien gardé", function()
        T.check("CAM-070 la caméra filme", filming())
        screen()
        C.person(0.5, 0.5, 1) T.wait(60)
        local path = T.tmp("camera_rien.bbfx-project")
        dbg.save(path) T.wait(4)
        local file = assert(io.open(path, "rb")) local text = file:read("a") file:close()
        T.check("CAM-071 le projet ne garde que des réglages", #text < 20000 and not has(text, "Trial Camera"), #text)
        set("camera", { camera = "Trial Camera" }) T.wait(3)
        dbg.save(path) T.wait(4)
        file = assert(io.open(path, "rb")) text = file:read("a") file:close()
        T.check("CAM-071 et le nom de la caméra choisie", has(text, "\"camera\": \"Trial Camera\"") or has(text, "\"camera\":\"Trial Camera\""))
        file = assert(io.open(dbg.settings_path(), "rb")) text = file:read("a") file:close()
        local marks = text:match("\"cameraProjects\": %[(.-)%]")
        T.check("CAM-072 les réglages gardent des empreintes, rien d'autre", marks and marks:find("%x%x%x%x%x%x%x%x") and not has(text, "Trial Camera") and not has(marks, "bbfx-project"), marks)
        T.check("CAM-073 aucun fichier d'image dans les dossiers de BBFx", #dbg.camera.files_since_start() == 0, table.concat(dbg.camera.files_since_start(), ", "))
        T.equal("CAM-074 aucun envoi vers Internet", dbg.camera.sent(), 0)
    end },

    { "Assistant", function()
        local function ask(name, args)
            local id = dbg.tool(name, args or {})
            T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 900)
            return dbg.tool_reply(id) or { ok = false, code = "rien", text = "(sans réponse)" }
        end
        local function with_card(name, args, accepted)
            local id = dbg.tool(name, args or {})
            T.wait_until(function() return #dbg.cards() > 0 or dbg.tool_reply(id) ~= nil end, 300)
            local card = dbg.cards()[1]
            if not card then return nil, dbg.tool_reply(id) end
            dbg.card_answer(card.id, accepted)
            T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 900)
            return card, dbg.tool_reply(id) or { ok = false, code = "rien", text = "(sans réponse)" }
        end
        dbg.replay() dbg.performance_mode(false) dbg.new() T.wait(5)
        C.pretend(true)
        dbg.assistant.settings { other_programs = true } T.wait(2)
        local plain = ask("picture")
        T.check("CAM-080 sans caméra, une photo ne demande rien", plain.ok and plain.picture ~= "", plain.text)
        local made = ask("build", { nodes = { { name = "camera", type = "LiveCameraNode" }, { name = "screen", type = "FullscreenOverlayNode" } }, links = { { from = "camera.texture_ready", to = "screen.material_source" } } })
        T.wait(60)
        T.check("CAM-081 l'assistant ajoute une caméra : elle reste éteinte, sans fenêtre", made.ok and not C.state().asking and C.opened() == 0 and showing() == "film", made.text)
        T.check("CAM-081 il l'apprend", has(made.text, "live_camera"), made.text)
        local card, no = with_card("live_camera", { on = true }, false)
        T.check("CAM-082 l'allumer passe par une carte", card and card.title == dbg.tr("Turn the camera on") and #card.lines >= 2, card and card.title .. " | " .. table.concat(card.lines, " | "))
        T.check("CAM-082 refusée, elle reste éteinte", no.code == "refused" and not C.state().allowed and C.opened() == 0, no.text)
        local _, yes = with_card("live_camera", { on = true }, true)
        T.check("CAM-083 acceptée, elle filme", yes.ok and has(yes.text, "Trial Camera") and shows("camera"), yes.text)
        local folder = dbg.channel().pictures
        for _, of in ipairs { "show", "window" } do
            local before = #T.names_in(folder)
            local wait, refused = with_card("picture", { of = of }, false)
            T.wait(10)
            T.check("CAM-084 chaque photo attend une carte : " .. of, wait ~= nil and refused.code == "refused", wait and wait.title)
            T.check("CAM-084 refusée, aucune image n'est faite : " .. of, #T.names_in(folder) == before and refused.picture == "", #T.names_in(folder) - before)
            local once, sent = with_card("picture", { of = of }, true)
            T.check("CAM-085 acceptée, elle part : " .. of, once and sent.ok and sent.picture ~= "", sent.text)
        end
        T.check("CAM-086 les mesures en nombres ne demandent rien", ask("measure").ok)
        local off = ask("live_camera", { on = false })
        T.check("CAM-087 la couper ne demande rien", off.ok and T.wait_until(function() return not C.state().someone end, 120), off.text)
        T.check("CAM-087 et les photos sont de nouveau libres", ask("picture").ok)
        C.pretend { count = 0 } T.wait(30)
        T.check("CAM-088 aucune caméra : l'outil le dit", ask("live_camera", { on = true }).code == "invalid")
        dbg.assistant.settings { other_programs = false }
    end },

    { "Séparer", function()
        -- La forme trouvée, comparée à celle que la caméra d'essai a vraiment dessinée.
        T.check("CAM-100 la caméra filme", filming({ mirror = false }))
        add("SilhouetteNode", "shape", { wait = 0 })
        dbg.link("camera", "texture_ready", "shape", "material_source")
        screen("shape")
        local W, H = 128, 72
        local function common()
            local at = cells("shape", W, H)
            local truth, both, any = C.outline(W, H), 0, 0
            for y = 0, H - 1 do for x = 0, W - 1 do
                local a, b = at(x, y, 4) > 0.5, truth[y * W + x + 1] > 0.5
                if a and b then both = both + 1 end
                if a or b then any = any + 1 end
            end end
            return any > 0 and both / any or 0, any
        end
        local function empty() local at, sum = cells("shape", 32, 18), 0 for y = 0, 17 do for x = 0, 31 do sum = sum + at(x, y, 4) end end return sum / 576 end
        pulse("shape", "learn")
        T.check("CAM-101 le nœud apprend, et le dit", T.wait_until(function() return dbg.get("shape", "learning") == 1 end, 30) and says("shape", text_of("The stage is being learned: stay out of the picture")))
        T.check("CAM-101 puis c'est appris", T.wait_until(function() return dbg.get("shape", "learning") == 0 end, 400) and says("shape", text_of("The stage is learned")))
        T.wait(6)
        T.check("CAM-102 scène vide : personne", empty() < 0.002, empty())
        for _, place in ipairs { { 0.3, 0.5, 1 }, { 0.62, 0.55, 1.2 }, { 0.5, 0.5, 0.7 } } do
            C.person(place[1], place[2], place[3]) T.wait(15)
            local share = common()
            keep(string.format("personne %.2f", place[1]))
            T.check(string.format("CAM-103 fond appris, personne en %.2f : au moins 90 %% en commun", place[1]), share >= 0.9, share)
        end
        local covered = 0
        for _, v in ipairs(C.outline(W, H)) do covered = covered + v / (W * H) end
        -- Mesurée quinze fois par seconde : quinze images rapides tiennent entre deux mesures.
        T.check("CAM-104 la part couverte", T.wait_until(function() return math.abs(dbg.get("shape", "presence") - covered) < 0.02 end, 120), dbg.get("shape", "presence") .. " pour " .. covered)
        pulse("shape", "forget") T.wait(6)
        T.check("CAM-105 oubliée, la scène entière compte", empty() > 0.5, empty())
        C.room { backdrop = true } set("shape", { method = "color", ["ground.r"] = 0.06, ["ground.g"] = 0.73, ["ground.b"] = 0.24, threshold = 0.3 })
        C.person(0.4, 0.5, 1.1) T.wait(20)
        keep("fond vert")
        T.check("CAM-106 fond de couleur : au moins 90 %", common() >= 0.9, (common()))
        C.room { backdrop = false } set("shape", { method = "light parts", threshold = 0.42 }) T.wait(20)
        keep("parties claires")
        T.check("CAM-107 parties claires : au moins 90 %", common() >= 0.9, (common()))
        C.person() set("shape", { method = "dark parts", threshold = 0.6 }) T.wait(20)
        T.check("CAM-107 parties sombres : le sol, pas le mur", (function() local at = cells("shape", 16, 9) return at(12, 8, 4) > 0.8 and at(12, 3, 4) < 0.2 end)())
        clean("CAM-108", "shape")
    end },

    { "Montrer", function()
        T.check("CAM-110 la caméra filme", filming({ mirror = false }))
        add("SceneObjectNode", "ball")
        add("SilhouetteNode", "shape", { wait = 0, color = "1,0.2,0.1" })
        dbg.link("camera", "texture_ready", "shape", "material_source")
        screen("shape")
        pulse("shape", "learn") T.wait(10) T.wait_until(function() return dbg.get("shape", "learning") == 0 end, 400)
        C.person(0.5, 0.5, 1.3) T.wait(15)
        local function part(show, more)
            set("shape", { show = show }) set("shape", more) T.wait(6)
            keep("montrer " .. show .. (more and " +" or ""))
            local at = cells("shape", 160, 90)
            local full, soft, red = 0, 0, 0
            for y = 0, 89 do for x = 0, 159 do
                local a = at(x, y, 4)
                if a > 0.95 then full = full + 1 elseif a > 0.05 then soft = soft + 1 end
                if a > 0.5 and at(x, y, 1) > 0.9 and at(x, y, 2) < 0.3 then red = red + 1 end
            end end
            return full, soft, red
        end
        local person, _, tinted = part("person")
        T.check("CAM-111 la personne, avec ses couleurs", person > 500 and tinted < person * 0.05, person .. ", " .. tinted)
        local filled, soft, red = part("silhouette")
        T.check("CAM-112 la silhouette, pleine et d'une couleur", math.abs(filled - person) < person * 0.05 and red > filled * 0.95, filled .. ", " .. red)
        local line = part("outline")
        T.check("CAM-113 le contour : bien moins que la forme", line > 50 and line < filled * 0.8, line)
        T.check("CAM-113 plus épais sur demande", part("outline", { line = 0.03 }) > line * 1.5)
        local _, softer = part("silhouette", { softness = 1 })
        T.check("CAM-114 des bords adoucis", softer > soft * 1.3, soft .. " puis " .. softer)
        set("shape", { softness = 0.25, see_through = false }) T.wait(6)
        local at = cells("shape", 16, 9)
        T.check("CAM-115 sans transparence : du noir autour", at(0, 4, 4) == 1 and at(0, 4, 1) == 0)
        for _, silly in ipairs { { threshold = -5, softness = 90 }, { line = 1e9, wait = -3 }, { threshold = 1e9 } } do set("shape", silly) T.wait(4) end
        clean("CAM-116", "shape")
    end },

    { "Mouvement", function()
        T.check("CAM-120 la caméra filme", filming({ mirror = false }))
        add("SilhouetteNode", "shape", { wait = 0 })
        dbg.link("camera", "texture_ready", "shape", "material_source")
        T.wait(40)
        local function level(frames) local most = 0 for _ = 1, frames do T.frames(1) most = math.max(most, dbg.get("shape", "motion")) end return most end
        T.wait(60)
        T.check("CAM-121 rien ne bouge : 0, malgré le grain du capteur", level(60) < 0.02, level(20))
        C.person(0.05, 0.5, 1) T.wait(90)
        local least, most, back, last, strongest = 1, 0, 0, 0, 0
        for i = 0, 180 do
            C.person(0.05 + 0.9 * i / 180, 0.5, 1) T.frames(1)
            local x = dbg.get("shape", "motion.x")
            strongest = math.max(strongest, dbg.get("shape", "motion"))
            if i > 20 then least, most, back, last = math.min(least, x), math.max(most, x), math.max(back, last - x), x end
        end
        T.check("CAM-122 quelqu'un traverse : la place passe de gauche à droite", least < 0.25 and most > 0.75 and back < 0.1, string.format("%.2f à %.2f, recul %.2f", least, most, back))
        T.check("CAM-122 et la quantité monte", strongest > 0.15, strongest)
        T.wait(120)
        T.check("CAM-123 arrêté, elle retombe", level(20) < 0.05, level(5))
        for i = 0, 90 do C.person(0.5, 0.2 + 0.6 * i / 90, 0.6) T.frames(1) end
        T.check("CAM-124 vers le bas, la hauteur baisse", dbg.get("shape", "motion.y") < 0.4, dbg.get("shape", "motion.y"))
        clean("CAM-125", "shape")
    end },

    { "Coût", timed = true, function()
        -- Caméra en 1080p sur « Ignition » : aucune image longue, et presque pas de retard.
        dbg.replay() dbg.performance_mode(false)
        dbg.new() T.wait(10)                -- un projet modifié ne se quitte pas sans question : le show ne viendrait pas
        C.pretend(true)
        dbg.gallery_open(true) T.wait_until(function() return dbg.gallery_state().read end, 600)
        dbg.gallery_play("show", "ignition")
        T.wait(2)
        T.wait_until(function() return not dbg.gallery_state().opening end, 2400)
        T.wait(120)
        T.check("CAM-130 « Ignition » joue", dbg.gallery_state().staged and dbg.gallery_state().title == "Ignition" and dbg.music_info().playing, dbg.gallery_state().title)
        add("LiveCameraNode", "camera", { size = "1920 x 1080" })
        add("SwarmNode", "live_wall", { count = 60 })
        dbg.link("camera", "texture_ready", "live_wall", "material_source")
        C.person(0.5, 0.5, 1)
        T.wait_until(function() return C.state().listed end, 300)
        C.answer(true)
        T.check("CAM-130 la caméra en 1080p", shows("camera"), showing())
        T.wait(360)
        local longest, lag, send, last = 0, 0, 0, dbg.steady()
        local from = last
        while dbg.steady() - from < 10 do
            T.frames(1)
            local now, node = dbg.steady(), C.node("camera")
            longest, last, lag, send = math.max(longest, now - last), now, math.max(lag, node.lag), math.max(send, node.send_ms)
        end
        T.timed("CAM-131 aucune image au-delà de 25 ms", longest <= 0.025, longest * 1000)
        T.timed("CAM-132 deux images de retard au plus", lag <= 0.034, lag * 1000)
        T.timed("CAM-133 remise à la carte en 1 ms au plus", send <= 1.0, send)
        C.answer(false) dbg.new() T.wait(5)
        C.pretend(false)
    end },
}
