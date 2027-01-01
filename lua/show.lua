-- show.lua — écrire un show ou une scène en quelques lignes
--
--   local show = require("show").new("Nom", { music = "resources/pack/music/nom.ogg", bpm = 128, look = { glow = 0.6 } })
--   local champ = show:scene("champ", { background = { 0, 0, 0.01 } })
--   champ:add("SwarmNode", "colonnes", { layout = "grid", count = 10000, size = 300 })
--   show:link("musique.kick", "colonnes.burst")
--   show:curve("colonnes.size", { { 1, 100 }, { 9, 300, "smooth" } })        -- mesure, valeur, allure jusqu'au point suivant
--   show:section { "Intro", bars = 8, scene = "champ", shots = { { "plan" } } }
--   return show:document()
--
-- Un effet ou une scène jouable s'écrit de la même façon et se termine par `return show:pack("Swarms")` : il se
-- pose dans n'importe quel projet, avec ses commandes (`knobs`) et ses couleurs (`palette`, `tint`).
--
-- Les mesures se comptent à partir de 1 ; `show.at(3, 2)` est le deuxième temps de la troisième mesure.
-- Un réglage inconnu, un lien vers rien ou un plan sans nœud arrête la lecture avec son nom.

local Show = {}
Show.__index = Show
local Scene = {}
Scene.__index = Scene

local BEATS = 4

--- Un show vide. `options` : music, bpm, look (réglages du rendu final), about (une phrase).
function Show.new(name, options)
    options = options or {}
    return setmetatable({
        name = name, music = options.music, bpm = options.bpm or 120, look = options.look or {}, about = options.about or "",
        nodes = {}, links = {}, lanes = {}, sections = {}, cues = {}, groups = {}, comments = {}, tries = {}, known = {},
    }, Show)
end

--- La mesure `bar`, temps `beat`, comme nombre de mesures.
function Show.at(bar, beat) return bar + ((beat or 1) - 1) / BEATS end

local function add(show, scene, kind, id, settings)
    if type(kind) ~= "string" or type(id) ~= "string" then error("add(type, name, settings)", 3) end
    if id == "time" then error('"time" is the clock: link it, do not add it', 3) end
    if show.known[id] then error('two nodes are called "' .. id .. '"', 3) end
    show.known[id] = scene or ""
    local node = { id = id, type = kind, settings = settings or {} }
    if scene then node.scene = scene end
    table.insert(show.nodes, node)
    return id
end

--- Un nœud du décor commun : musique, calculs, effets de l'image finie.
function Show:add(kind, id, settings) return add(self, nil, kind, id, settings) end

--- Une scène ; ses objets s'ajoutent par `scene:add(type, nom, réglages)`.
function Show:scene(id, settings)
    add(self, nil, "SceneNode", id, settings)
    return setmetatable({ show = self, id = id }, Scene)
end
function Scene:add(kind, id, settings) return add(self.show, self.id, kind, id, settings) end

local function split(place, level)
    local node, port = place:match("^([^.]+)%.(.+)$")
    if not node then error('"' .. tostring(place) .. '": "node.port" is expected', level + 1) end
    return node, port
end
local function check(show, node, level)
    if not show.known[node] and node ~= "time" then error('no node is called "' .. node .. '"', level + 1) end
end

--- Relie une sortie à une ou plusieurs entrées.
function Show:link(from, ...)
    local node, port = split(from, 2)
    check(self, node, 2)
    for _, to in ipairs({ ... }) do
        local target, input = split(to, 2)
        check(self, target, 2)
        table.insert(self.links, { from_node = node, from_port = port, to_node = target, to_port = input })
    end
end

--- Relie une sortie multipliée par `gain`, à laquelle s'ajoute `base` : le geste le plus courant. Une commande poussée
--- hors de 0 à 1 s'arrête à ces bornes ; toute autre sortie passe entière. Une entrée n'a qu'un `drive`.
function Show:drive(from, to, gain, base)
    local node, port = split(to, 2)
    local source = split(from, 2)
    local id = "x " .. node .. " " .. port:gsub("%.", " ")
    if self.known[id] then error('"' .. to .. '" is already driven: use swell, or a MixerNode', 2) end
    local target = self.known[node]
    local settings = { in_min = 0, in_max = 1, out_min = base or 0, out_max = (base or 0) + (gain or 1) }
    if not source:find("controls$") and not source:find("^hit ") then settings.clamp = false end
    add(self, target ~= "" and target or nil, "MapperNode", id, settings)
    self:link(from, id .. ".in")
    self:link(id .. ".out", to)
end

--- Un coup de la musique dosé par une commande : `signal` × `knob` × `gain`, plus `base`.
function Show:hit(signal, knob, place, gain, base)
    local node, port = split(place, 2)
    check(self, node, 2)
    local id = "hit " .. node .. " " .. port:gsub("%.", " ")
    add(self, self.known[node] ~= "" and self.known[node] or nil, "MathNode", id, { operation = 2 })
    self:link(signal, id .. ".a")
    self:link(knob, id .. ".b")
    self:drive(id .. ".out", place, gain, base)
end

--- Une commande que la musique pousse : `knob` × `gain` + `base`, plus le coup `signal` × `strength` × `push`.
function Show:swell(knob, place, gain, base, signal, strength, push)
    local node, port = split(place, 2)
    check(self, node, 2)
    local id = "sum " .. node .. " " .. port:gsub("%.", " ")
    add(self, self.known[node] ~= "" and self.known[node] or nil, "MixerNode", id, { mode = 3 })
    self:drive(knob, id .. ".in_1", gain, base)
    self:hit(signal, strength, id .. ".in_2", push)
    self:link(id .. ".out", place)
end

--- Les commandes de l'effet ou de la scène, dans l'ordre : { "Energy", 0.5 }. Elles s'appellent ensuite `controls.energy`.
function Show:knobs(list, scene)
    local text = {}
    for _, knob in ipairs(list) do table.insert(text, knob[1] .. "=" .. (knob[2] or 0.5)) end
    return add(self, scene, "ControlsNode", "controls", { knobs = table.concat(text, "; ") })
end
function Scene:knobs(list) return self.show:knobs(list, self.id) end

--- Quatre jeux de couleurs ; l'entrée `place` passe de l'un à l'autre.
function Show:palette(id, sets, scene)
    return add(self, scene, "PaletteNode", id, { first_set = sets[1], second_set = sets[2], third_set = sets[3], fourth_set = sets[4] })
end
function Scene:palette(id, sets) return self.show:palette(id, sets, self.id) end

--- Relie une couleur (`colors.main`, `colors.accent`, `colors.deep`) à d'autres : `tint("colors.main", "swarm.color")`.
function Show:tint(from, ...)
    for _, part in ipairs({ ".r", ".g", ".b" }) do
        for _, to in ipairs({ ... }) do self:link(from .. part, to .. part) end
    end
end

--- La commande « Color » et ses quatre jeux : `uses` donne ce que chaque couleur habille, par exemple
--- { main = { "swarm.color" }, accent = { "swarm.second", "rig.color" }, deep = { "mist.color" } }.
function Show:colors(sets, uses, scene)
    self:palette("colors", sets, scene)
    self:link("controls.color", "colors.place")
    for _, color in ipairs({ "main", "accent", "deep" }) do
        if uses[color] then self:tint("colors." .. color, table.unpack(uses[color])) end
    end
end
function Scene:colors(sets, uses) self.show:colors(sets, uses, self.id) end

-- ── Scènes jouables ──
local KNOBS = { "Energy", "Speed", "Density", "Color", "Camera", "Light", "Deform", "Surprise" }

--- Une scène jouable : son décor, un nœud « music », et toujours les huit mêmes commandes, reliées aux faders.
--- `options` : about, colors (quatre jeux de couleurs), start (valeur de départ d'une commande, 0,5 d'office).
--- Rend le show et sa scène ; le fichier se termine par `return show:pack("Scenes", { mots })`.
function Show.stage(name, options)
    options = options or {}
    local show = Show.new(name, options)
    local stage = show:scene("stage")
    local knobs = {}
    for _, knob in ipairs(KNOBS) do
        local start = (options.start or {})[knob:lower()] or ((knob == "Color" or knob == "Surprise") and 0 or 0.5)
        table.insert(knobs, { knob, start })
    end
    stage:knobs(knobs)
    stage:palette("colors", options.colors or { "violet", "ocean", "sunset", "steel" })
    show:link("controls.color", "colors.place")
    stage:add("MusicNode", "music", { kick_fall = 0.2, snare_fall = 0.2 })
    return show, stage
end

--- La caméra d'une scène jouable : elle tourne lentement, la commande « Camera » l'approche, chaque coup la pousse.
--- `far`, `near` : distances ; `high`, `low` : hauteurs correspondantes ; `more` : autres réglages du plan.
function Scene:camera(far, near, high, low, more)
    local settings = { kind = "orbit", beats = 64, turn = 60, after = "go on", look = { 0, 0, 0 }, lens = 46, punch_size = 0.08 }
    for key, value in pairs(more or {}) do settings[key] = value end
    self:add("ShotNode", "camera", settings)
    self.show:drive("controls.camera", "camera.radius", near - far, far)
    self.show:drive("controls.camera", "camera.height", low - high, high)
    self.show:drive("controls.camera", "camera.height_end", low - high, high)
    self.show:hit("music.kick", "controls.energy", "camera.punch", 1.4)
end

--- Fait tourner une entrée d'angle sans fin : `degrees` par temps de la musique. Le même battement rend le même angle.
function Show:turn(place, degrees)
    local node, port = split(place, 2)
    check(self, node, 2)
    local id = "turn " .. node .. " " .. port:gsub("%.", " ")
    add(self, self.known[node] ~= "" and self.known[node] or nil, "MathNode", id, { operation = 2, b = degrees })
    self:link("time.beat", id .. ".a")
    self:link(id .. ".out", place)
end

local WAYS = { linear = true, smooth = true, ease_in = true, ease_out = true, step = true, bezier = true }

--- Une courbe de la Timeline : { { mesure, valeur, allure }, … }. Allures : linear, smooth, ease_in, ease_out, step.
--- Un réglage n'a qu'une courbe.
function Show:curve(place, points)
    local node, port = split(place, 2)
    check(self, node, 2)
    for _, lane in ipairs(self.lanes) do
        if lane.id == place then error(place .. ": this setting already has a curve, write all its points in it", 2) end
    end
    local low, high, keys, before = math.huge, -math.huge, {}, -math.huge
    for i, p in ipairs(points) do
        local beat = (p[1] - 1) * BEATS
        if beat < before then error(place .. ": point " .. i .. " comes before the previous one", 2) end
        if p[3] and not WAYS[p[3]] then error(place .. ": point " .. i .. ': "' .. tostring(p[3]) .. '" is not known', 2) end
        before = beat
        low, high = math.min(low, p[2]), math.max(high, p[2])
        table.insert(keys, { beat = beat, value = p[2], mode = p[3] or "linear" })
    end
    if low == high then high = low + 1 end
    table.insert(self.lanes, {
        id = place, nodeName = node, portName = port, displayName = node .. " / " .. port, hue = (#self.lanes * 0.125) % 1,
        muted = false, collapsed = true, minVal = low, maxVal = high, keyframes = keys,
    })
end

--- Une section, à la suite des précédentes (voir bbfx.score.write).
function Show:section(line) table.insert(self.sections, line) end
--- Un repère : { "action", bar = 1, beat = 1, section = "nom", every = false }.
function Show:cue(line) table.insert(self.cues, line) end

--- Les pads du mode Performance : { { "Nom", "scene:nom", hue = 0.5 }, … }, seize au plus.
function Show:pads(list)
    self.triggers = {}
    for i = 1, 16 do
        local pad = list[i] or {}
        self.triggers[i] = { label = pad[1] or "", action = pad[2] or "", hue = pad.hue or 0, momentary = pad.momentary or false }
    end
end

--- Un cadre titré autour de ces nœuds, dans l'éditeur. Le commentaire se lit sur le premier.
function Show:group(title, comment, nodes)
    for _, id in ipairs(nodes) do check(self, id, 2) end
    table.insert(self.groups, { name = title, hue = (0.55 + #self.groups * 0.17) % 1, nodes = nodes })
    self.comments[nodes[1]] = comment
end

--- Pose dans ce show un contenu de la bibliothèque, dont les nœuds s'appellent ensuite `name/nœud` : une scène
--- (`lua/scenes/<name>.lua`), ou un effet (`lua/presets/<name>.lua`) dans la scène `into`. `pack` : ce contenu, s'il
--- est déjà lu. Rend le nom de sa scène.
function Show:include(name, into, pack)
    pack = pack or require((into and "presets." or "scenes.") .. name)
    local stage = into and into.id
    local function full(node) return node == "time" and node or name .. "/" .. node end
    for _, n in ipairs(pack.nodes) do
        local settings = n.settings
        if settings and settings.parent_node and settings.parent_node ~= "" then      -- une copie : `require` garde l'original
            settings = {}
            for k, v in pairs(n.settings) do settings[k] = v end
            settings.parent_node = full(settings.parent_node)
        end
        add(self, n.scene and full(n.scene) or n.type ~= "SceneNode" and stage or nil, n.type, full(n.name), settings)
        if n.type == "SceneNode" then stage = full(n.name) end
    end
    for _, l in ipairs(pack.links) do
        table.insert(self.links, { from_node = full(l.from), from_port = l.fromPort, to_node = full(l.to), to_port = l.toPort })
    end
    return stage, pack
end

--- Une chose à essayer, proposée par « How it's made » : une phrase, et les nœuds qu'elle montre.
function Show:try(text, ...)
    for _, id in ipairs({ ... }) do check(self, id, 2) end
    table.insert(self.tries, { text = text, nodes = { ... } })
end

--- Un effet ou une scène jouable, à poser dans un projet. `tags` : mots de recherche.
function Show:pack(family, tags)
    local nodes, links = {}, {}
    for _, n in ipairs(self.nodes) do table.insert(nodes, { name = n.id, type = n.type, settings = n.settings, scene = n.scene }) end
    for _, l in ipairs(self.links) do table.insert(links, { from = l.from_node, fromPort = l.from_port, to = l.to_node, toPort = l.to_port }) end
    return {
        name = self.name, version = 3, category = family, description = self.about, tags = tags or {},
        nodes = nodes, links = links, primary = self.known.controls and "controls" or nodes[1].name,
    }
end

-- ── Disposition dans l'éditeur ──
local PIN, WIDE, GAP, TALL = 24, 330, 60, 1500       -- hauteur d'une prise, largeur d'une colonne, marge, hauteur d'un bloc

--- Range les nœuds par blocs : une rangée par scène, un bloc par groupe, une colonne par étape du calcul. Un nœud
--- hors groupe rejoint le bloc du premier nœud qu'il conduit ; les caméras ont le leur. Les nœuds sont repliés :
--- seules leurs prises reliées se voient. Rend les noms des nœuds repliés.
local function lay_out(show)
    local block, feeds, pins, names = {}, {}, {}, {}
    for i, group in ipairs(show.groups) do for _, id in ipairs(group.nodes) do block[id] = block[id] or i end end
    for _, n in ipairs(show.nodes) do feeds[n.id], pins[n.id] = {}, { left = {}, right = {} } end
    for _, l in ipairs(show.links) do
        if pins[l.from_node] then
            table.insert(feeds[l.from_node], l.to_node)
            pins[l.from_node].right[l.from_port] = true
        end
        if pins[l.to_node] then pins[l.to_node].left[l.to_port] = true end
    end
    local function home(id, depth)
        if block[id] or depth > 6 then return block[id] end
        for _, to in ipairs(feeds[id] or {}) do
            local found = home(to, depth + 1)
            if found then return found end
        end
    end
    -- La rangée d'une scène, dans l'ordre où elles sont écrites ; la rangée 0 est le décor commun.
    local row_of, rows = { [""] = 0 }, { [0] = {} }
    for _, n in ipairs(show.nodes) do
        if n.type == "SceneNode" then
            table.insert(rows, {})
            row_of[n.id] = #rows
        end
    end
    local blocks = {}
    for _, n in ipairs(show.nodes) do
        local row = n.type == "SceneNode" and row_of[n.id] or row_of[n.scene or ""] or 0
        local key = row .. "/" .. (n.type == "ShotNode" and "shots" or tostring(home(n.id, 0) or "rest"))
        if not blocks[key] then
            blocks[key] = {}
            table.insert(rows[row], blocks[key])
        end
        table.insert(blocks[key], n)
        table.insert(names, n.id)
    end
    local function count(set) local c = 0; for _ in pairs(set) do c = c + 1 end; return c end
    local top = 40      -- une place nulle voudrait dire « à ranger »
    for row = 0, #rows do
        local left, tallest = 40, 0
        for _, members in ipairs(rows[row]) do
            local inside, stage = {}, {}
            for _, n in ipairs(members) do inside[n.id] = true end
            -- Étape d'un nœud : le plus long chemin jusqu'à lui, dans son bloc. Une boucle s'arrête d'elle-même.
            for _, n in ipairs(members) do stage[n.id] = 0 end
            for _ = 1, 8 do
                for _, n in ipairs(members) do
                    for _, to in ipairs(feeds[n.id]) do
                        if inside[to] and stage[to] < stage[n.id] + 1 and stage[n.id] < 8 then stage[to] = stage[n.id] + 1 end
                    end
                end
            end
            local columns = {}
            for _, n in ipairs(members) do
                local s = stage[n.id]
                columns[s] = columns[s] or {}
                table.insert(columns[s], n)
            end
            for s = 0, 9 do
                if columns[s] then
                    local down = 0
                    for _, n in ipairs(columns[s]) do
                        local tall = 74 + PIN * math.max(count(pins[n.id].left) + (show.comments[n.id] and 2 or 0), count(pins[n.id].right), 1)
                        if down > 0 and down + tall > TALL then left, down = left + WIDE, 0 end
                        n.position = { x = left, y = top + down }
                        down = down + tall + GAP
                        tallest = math.max(tallest, down)
                    end
                    left = left + WIDE
                end
            end
            left = left + GAP * 2
        end
        if tallest > 0 then top = top + tallest + GAP * 3 end
    end
    return names
end

--- Le projet complet, comme un fichier `.bbfx-project`.
function Show:document()
    for _, s in ipairs(self.sections) do
        local name = tostring(s[1] or s.name)
        if s.scene and not self.known[s.scene] then error('section "' .. name .. '": no scene is called "' .. s.scene .. '"', 2) end
        for _, shot in ipairs(s.shots or {}) do
            local id = shot
            if type(shot) == "table" then id = shot[1] or shot.shot end
            if not id or not self.known[id] then error('section "' .. name .. '": no shot is called "' .. tostring(id) .. '"', 2) end
        end
    end
    local folded = lay_out(self)
    local render = { pipeline = "hdr" }
    for key, value in pairs(self.look) do render[key] = value end
    local document = {
        version = bbfx.version, title = self.name, about = self.about,
        graph = { nodes = self.nodes, links = self.links },
        timeline = { bpm = self.bpm, time_signature = BEATS .. "/4" },
        render = render,
        score = bbfx.score.build(self.sections, self.cues),
        extra = { nodeEditor = { groups = self.groups, comments = next(self.comments) and self.comments or nil, collapsed = folded } }, tries = self.tries,
    }
    if #self.lanes > 0 then document.automation = { lanes = self.lanes } end
    if self.triggers then document.performance = { triggerPages = { self.triggers } } end
    if self.music then document.music = { path = self.music, grid = { bpm = self.bpm, first_beat_s = 0 } } end
    return document
end

return Show
