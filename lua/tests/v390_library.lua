-- v390_library.lua — la bibliothèque de lampes : fiches de la maison, catalogue libre, recherche, import et fichiers
-- hostiles (LUM-199 à 271, 1030 à 1069).
--
-- Tous les fichiers importés ici sont écrits par cette suite, dans le dossier d'essai : aucun ne vient d'ailleurs.

local T = require "tests.harness"

local USER = ((os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/"))
local WORK, OWN = USER .. "/lampes_essai", USER .. "/documents/fixtures"
local lib

-- ── Fabriquer des fichiers ──────────────────────────────────────────────────

local function write(name, text)
    local path = WORK .. "/" .. name
    local file = assert(io.open(path, "wb"))
    file:write(text)
    file:close()
    return path
end
local function read(path)
    local file = io.open(path, "rb")
    if not file then return nil end
    local text = file:read("a")
    file:close()
    return text
end

local crcs = {}
for i = 0, 255 do
    local c = i
    for _ = 1, 8 do c = c & 1 == 1 and 0xEDB88320 ~ (c >> 1) or c >> 1 end
    crcs[i] = c
end
local function crc(text)
    local c = 0xFFFFFFFF
    for i = 1, #text do c = crcs[(c ~ text:byte(i)) & 0xFF] ~ (c >> 8) end
    return c ~ 0xFFFFFFFF
end
--- Une archive zip sans compression. `lie` : la taille annoncée à la place de la vraie.
local function zip(files, lie)
    local body, list, at = {}, {}, 0
    for _, one in ipairs(files) do
        local name, text = one[1], one[2]
        local fixed = string.pack("<I2I2I2I2I2I4I4I4I2I2", 20, 0, 0, 0, 0x5C21, crc(text), #text, lie or #text, #name, 0)
        local piece = "PK\3\4" .. fixed .. name .. text
        list[#list + 1] = "PK\1\2" .. string.pack("<I2", 20) .. fixed .. string.pack("<I2I2I2I4I4", 0, 0, 0, 0, at) .. name
        body[#body + 1] = piece
        at = at + #piece
    end
    local index = table.concat(list)
    return table.concat(body) .. index .. "PK\5\6" .. string.pack("<I2I2I2I2I4I4I2", 0, 0, #files, #files, #index, at, 0)
end
--- Un pavé en glTF binaire, de cette taille.
local function box(x, y, z)
    local corners, faces = {}, { 0,1,3, 0,3,2, 4,6,7, 4,7,5, 0,4,5, 0,5,1, 2,3,7, 2,7,6, 0,2,6, 0,6,4, 1,5,7, 1,7,3 }
    for k = 0, 7 do corners[k + 1] = string.pack("<fff", ((k & 1) - 0.5) * x, ((k >> 1 & 1) - 0.5) * y, ((k >> 2 & 1) - 0.5) * z) end
    local rank = {}
    for i, f in ipairs(faces) do rank[i] = string.pack("<I2", f) end
    local data = table.concat(corners) .. table.concat(rank)
    local json = string.format('{"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0}],"meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1}]}],'
        .. '"buffers":[{"byteLength":%d}],"bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":96},{"buffer":0,"byteOffset":96,"byteLength":72}],'
        .. '"accessors":[{"bufferView":0,"componentType":5126,"count":8,"type":"VEC3","min":[%f,%f,%f],"max":[%f,%f,%f]},{"bufferView":1,"componentType":5123,"count":36,"type":"SCALAR"}]}',
        #data, -x / 2, -y / 2, -z / 2, x / 2, y / 2, z / 2)
    json = json .. (" "):rep(-#json % 4)
    return "glTF" .. string.pack("<I4I4", 2, 12 + 8 + #json + 8 + #data) .. string.pack("<I4", #json) .. "JSON" .. json .. string.pack("<I4", #data) .. "BIN\0" .. data
end

-- ── Lire une fiche ──────────────────────────────────────────────────────────

local function mode(fixture, name)
    for _, m in ipairs(fixture and fixture.modes or {}) do if m.name == name then return m end end
    return { channels = {}, footprint = 0 }
end
--- « pan 16@1/3, tilt 16@2/4 » : ce que fait chaque canal et sa place, l'octet fin après la barre s'il n'est pas à la suite.
local function said(m)
    local out = {}
    for _, c in ipairs(m.channels) do
        out[#out + 1] = c.does .. (c.fine and " 16" or "") .. (c.cell > 0 and "#" .. c.cell or "") .. "@" .. c.place .. (c.fine and c.fine ~= c.place + 1 and "/" .. c.fine or "")
    end
    return table.concat(out, ", ")
end
local function first(m, does)
    for _, c in ipairs(m.channels) do if c.does == does then return c end end
    return { ranges = {} }
end
local function ranges(c)
    local out = {}
    for _, r in ipairs(c.ranges) do out[#out + 1] = string.format("%s %d-%d %g>%g", r.is, r.from, r.to, r.low, r.high) end
    return table.concat(out, " | ")
end
--- Importe un fichier et rend sa fiche.
local function bring(name, text)
    local ids, why = lib.import(write(name, text))
    return ids[1] and lib.get(ids[1]), why, ids
end

-- ── La maison ───────────────────────────────────────────────────────────────

local HOUSE = {
    ["bbfx/beam-head"] = { 16, 24, 8 }, ["bbfx/spot-head"] = { 24, 16 }, ["bbfx/wash-head"] = { 16, 24, 8 }, ["bbfx/par-led"] = { 8, 4, 12 }, ["bbfx/profile"] = { 8, 1, 5 },
    ["bbfx/blinder-2"] = { 2, 1, 4 }, ["bbfx/strobe"] = { 4, 2, 1 }, ["bbfx/bar-18"] = { 16, 80, 8 }, ["bbfx/tube-1m"] = { 48, 4, 8, 64 }, ["bbfx/tube-2m"] = { 96, 4, 8, 128 },
    ["ereimul/elidy-s"] = { 25, 8, 4, 2 }, ["ereimul/elidy-big"] = { 225, 14, 4, 2, 239 }, ["ereimul/elidy-wall"] = { 225, 14, 4, 2, 239 }, ["ereimul/elidy-strip-5"] = { 5, 6, 2 },
    ["ereimul/elidy-strip-15"] = { 15, 6, 2 }, ["ereimul/pixelidy-s"] = { 2, 1 },
}

local function house()
    local list, seen, wrong = lib.list(), {}, {}
    for rank, one in ipairs(list) do seen[one.id] = rank end
    local drawings = {}
    for _, name in ipairs(dbg.gobo_names()) do drawings[name] = true end
    for id, sizes in pairs(HOUSE) do
        local fixture, why = lib.get(id)
        if not seen[id] then wrong[#wrong + 1] = id .. " absente de la liste" end
        if seen[id] and seen[id] > 16 then wrong[#wrong + 1] = id .. " n'est pas en tête" end
        if not fixture then wrong[#wrong + 1] = id .. " : " .. why goto next end
        for i, size in ipairs(sizes) do
            local m = fixture.modes[i]
            if not m or m.footprint ~= size then wrong[#wrong + 1] = id .. " mode " .. i .. " : " .. tostring(m and m.footprint) end
        end
        if #fixture.modes ~= #sizes then wrong[#wrong + 1] = id .. " a " .. #fixture.modes .. " modes" end
        for _, m in ipairs(fixture.modes) do
            local places = {}
            for _, c in ipairs(m.channels) do
                for _, at in ipairs { c.place, c.fine } do
                    if at < 1 or at > m.footprint or places[at] then wrong[#wrong + 1] = id .. " " .. m.name .. " : place " .. at end
                    places[at] = true
                end
                for _, r in ipairs(c.ranges) do
                    if r.is == "gobo" and not (fixture.gobos or {})[math.floor(r.low)] then wrong[#wrong + 1] = id .. " motif " .. r.low end
                end
            end
        end
        for _, gobo in ipairs(fixture.gobos or {}) do if not drawings[gobo] then wrong[#wrong + 1] = id .. " motif inconnu " .. gobo end end
        for _, piece in ipairs { "base", "yoke", "head" } do
            local name = fixture.body[piece] or ""
            if name ~= "" and not read("resources/pack/stage/" .. name) then wrong[#wrong + 1] = id .. " sans maillage " .. name end
        end
        ::next::
    end
    T.check("LUM-200 les seize fiches de la maison", #wrong == 0, table.concat(wrong, " ; "))

    -- L'ordre des canaux d'une dalle ELIDY S, d'après la notice : une LED par canal, de gauche à droite puis de haut en bas.
    local dalle = lib.get("ereimul/elidy-s")
    local cells = {}
    for i, c in ipairs(dalle.modes[1].channels) do cells[i] = c.cell == i and c.does == "cell" and c.place == i end
    local straight = #cells == 25
    for _, ok in ipairs(cells) do straight = straight and ok end
    T.check("LUM-201 ELIDY S : 25 cellules dans l'ordre", straight, said(dalle.modes[1]))
    T.equal("LUM-201 ELIDY S : grille", dalle.cells.columns .. "x" .. dalle.cells.rows, "5x5")
    T.check("LUM-201 la dalle s'adapte à l'œil", dalle.curve == "eye", dalle.curve)

    -- Neuf dalles par alimentation, deux alimentations par univers : 1, 26… 201, puis 226, puis l'univers suivant.
    local name, got = dalle.modes[1].name, {}
    for _, lamp in ipairs { 1, 2, 9, 10, 18, 19 } do
        local universe, channel = lib.address("ereimul/elidy-s", name, lamp, 1, 1)
        got[#got + 1] = universe .. "." .. channel
    end
    T.equal("LUM-202 adresses des dalles à la suite", table.concat(got, " "), "1.1 1.26 1.201 1.226 1.426 2.1")
    local universe, channel = lib.address("bbfx/spot-head", lib.get("bbfx/spot-head").modes[1].name, 22, 1, 1)
    T.equal("LUM-203 un appareil ne chevauche pas deux univers", universe .. "." .. channel, "2.1")
end

-- ── Le catalogue ────────────────────────────────────────────────────────────

--- Ce qu'une position tenue ne doit jamais dire.
local NEVER = { "lamp off", "lamp is off", "lamp power off", "bulb off", "leds? off", "fans? off", "ballast off", "power off", "%f[%w]reset", "shut ?down" }
--- La position tenue par un canal que BBFx ne conduit pas : la fin de son étiquette, « Control: Reserved ».
local function heldAt(label) return (label:match(": (.*)$") or ""):lower() end
local UNDRIVEN, SHUTS = { effect = true, fixed = true, speed = true }, { strobe = true, color_wheel = true, gobo = true, dimmer = true }
--- Les fautes d'un mode, par numéro d'essai. `play` : la lampe jouée à fond, puis à zéro.
local function faultsOf(fixture, m, found)
    local function fault(id, what) if #found[id] < 12 then table.insert(found[id], fixture.id .. " « " .. m.name .. " » : " .. what) end end
    local full, light = lib.play(fixture.id, m.name, 1)
    local none, left = lib.play(fixture.id, m.name, 0)
    if #full ~= m.footprint or #none ~= m.footprint then return fault(1065, "un canal hors du mode, ou jamais écrit") end
    if light < 0.8 then fault(1063, string.format("à fond, %.2f", light)) end
    if left > 0.004 then fault(1064, string.format("à zéro, %.2f", left)) end
    local has = {}
    for _, c in ipairs(m.channels) do
        local label, held = c.label:lower(), heldAt(c.label)
        has[c.does] = true
        if (label .. " " .. c.does):find("laser") then
            if not UNDRIVEN[c.does] then fault(1060, c.label .. " est conduit") end
            if c.rest > 0 and not (held:find("off") or held:find("black") or held:find("close") or held:find("no laser")) then fault(1060, c.label .. " tenu à " .. c.rest) end
        end
        if UNDRIVEN[c.does] then
            for _, word in ipairs(NEVER) do
                if held:find(word) and not (held:find("no reset") or held:find("reset to")) then fault(1061, c.label) end
            end
        end
        -- À fond, la place qu'occupe un canal à positions n'est jamais le noir. Un obturateur sans place ouverte est fermé quand il
        -- ne fait pas d'éclat : la lampe brille.
        local opens = SHUTS[c.does] and c.does ~= "strobe"
        for _, r in ipairs(c.ranges) do opens = opens or c.does == "strobe" and r.is == "open" end
        for _, r in ipairs(opens and c.ranges or {}) do
            local at, word = full:byte(c.place), (" " .. r.label:lower() .. " ")
            if at >= r.from and at <= r.to and r.is ~= "value" and not word:find("open") and (r.is == "closed" or word:find("%Wblackout%W") or word:find("%Wclosed%W") or word:find("%Wleds? off%W")) then fault(1063, c.does .. " à « " .. r.label .. " »") end
        end
    end
    if has.red and has.green and has.blue then
        for _, c in ipairs(m.channels) do
            if c.does == "color_wheel" then fault(1062, "une roue conduite à côté du mélange") end
            local held = heldAt(c.label)
            if UNDRIVEN[c.does] and c.rest > 0 and c.label:lower():find("colou?r macro") and (held == "white" or held:find("^white ")) then fault(1062, c.label) end
        end
    end
end

local function catalogue()
    local archive = read("resources/fixtures/catalogue.zip")
    T.check("LUM-210 catalogue livré, 5 Mo au plus", archive and #archive <= 5 * 1024 * 1024, archive and #archive .. " octets" or "absent")
    local list = lib.list()
    T.check("LUM-210 deux mille appareils", #list >= 2000, #list)
    local licences = read("resources/LICENSES.md") or ""
    T.check("LUM-210 licences des deux sources", licences:find("Open Fixture Library", 1, true) and licences:find("QLC+", 1, true) and licences:find("catalogue.zip", 1, true), "resources/LICENSES.md")

    local wrong, drawings, names, longest, slow = {}, {}, {}, 0, ""
    local found, playing, modes = { [1060] = {}, [1061] = {}, [1062] = {}, [1063] = {}, [1064] = {}, [1065] = {} }, 0, 0
    for _, name in ipairs(dbg.gobo_names()) do drawings[name] = true end
    local function fault(id, what) if #wrong < 12 then wrong[#wrong + 1] = id .. " : " .. what end end
    for rank, one in ipairs(list) do
        if not one.own then
            local from = dbg.steady()
            local fixture, why = lib.get(one.id)
            local took = dbg.steady() - from
            if took > longest then longest, slow = took, one.id end
            if names[one.id] then fault(one.id, "deux fois") end
            names[one.id] = true
            if not fixture then fault(one.id, why)
            else
                local source = fixture.source or ""
                if not HOUSE[one.id] and not source:match("^Open Fixture Library %(MIT%)") and not source:match("^QLC%+ %(Apache 2%.0%)") then fault(one.id, "source " .. source) end
                if fixture.maker ~= one.maker or fixture.model ~= one.model or fixture.kind ~= one.kind then fault(one.id, "la liste dit autre chose") end
                if (one.model .. " " .. one.id):lower():find("laser") then fault(one.id, "un laser") end
                if #fixture.modes == 0 then fault(one.id, "aucun mode") end
                if fixture.body.head == "" and fixture.body.base == "" then fault(one.id, "sans corps") end
                if fixture.body.scale < 0.3 or fixture.body.scale > 3 then fault(one.id, "corps à l'échelle " .. fixture.body.scale) end
                for _, gobo in ipairs(fixture.gobos or {}) do if not drawings[gobo] then fault(one.id, "motif " .. gobo) end end
                for _, m in ipairs(fixture.modes) do
                    if m.footprint < 1 or m.footprint > 512 then fault(one.id, m.name .. " : " .. m.footprint .. " canaux") end
                    local held = 0
                    for _, c in ipairs(m.channels) do
                        held = held + (c.fine and 2 or 1)
                        if c.place > m.footprint or c.fine and c.fine > m.footprint then fault(one.id, m.name .. " déborde") end
                        for _, r in ipairs(c.ranges) do if r.from < 0 or r.to > 255 or r.from > r.to then fault(one.id, "plage " .. r.from .. "-" .. r.to) end end
                    end
                    if held ~= m.footprint then fault(one.id, m.name .. " : " .. held .. " canaux au lieu de " .. m.footprint) end
                    local start = dbg.steady()
                    faultsOf(fixture, m, found)
                    playing, modes = playing + dbg.steady() - start, modes + 1
                end
            end
        end
        if rank % 60 == 0 then T.wait(1) end
    end
    T.check("LUM-211 chaque fiche du catalogue se lit et se tient", #wrong == 0, table.concat(wrong, " ; "))
    print(string.format("  MESURE : la fiche la plus lente à lire, %s, %.1f ms (décompression de sa marque comprise)", slow, longest * 1000))

    print(string.format("  MESURE : %d fiches, %d modes joués à fond et à zéro en %.2f s", #list, modes, playing))
    for id, what in pairs { [1060] = "aucun laser conduit ni allumé", [1061] = "aucune lampe ni ventilateur coupés, aucune remise à zéro tenue", [1062] = "aucune lampe à couleurs mélangées gardée blanche",
        [1063] = "à fond, chaque mode allume sa lampe", [1064] = "à zéro, chaque mode l'éteint", [1065] = "chaque canal écrit une fois, aucun hors du mode" } do
        T.check("LUM-" .. id .. " " .. what, #found[id] == 0 and modes > 6000, table.concat(found[id], " ; "))
    end
    T.timed("LUM-1066 tout le catalogue joué en moins de 5 s", playing < 5, playing)

    -- Des lampes connues, relues à la main dans la notice de leur fabricant.
    local aura = mode(lib.get("martin/mac-aura"), "Standard")
    T.equal("LUM-212 MAC Aura, mode standard", said(aura), "strobe@1, dimmer@2, zoom@3, pan 16@4, tilt 16@6, fixed@8, effect@9, red@10, green@11, blue@12, white@13, temperature@14")
    local tube = lib.get("astera/fp1-titan-tube")
    T.equal("LUM-212 tube Titan : seize pixels, corps de tube", tube.cells.columns .. " " .. tube.body.like, "16 bbfx/tube-1m")
end

local function searching()
    local function ids(words)
        local out = {}
        for i, one in ipairs(lib.search(words)) do out[i] = one.id end
        return out
    end
    T.equal("LUM-215 un mot de la marque", ids("ereimul")[1], "ereimul/elidy-big")
    T.equal("LUM-215 deux mots, sans ordre ni accents", #ids("strip élidy"), 2)
    T.equal("LUM-215 marque et modèle", ids("clay sharpy")[1], "clay-paky/sharpy")
    T.equal("LUM-215 rien ne répond", #ids("zzz introuvable"), 0)
    T.equal("LUM-215 rien de demandé : tout", #ids("  "), #lib.list())
    T.equal("LUM-215 vingt réponses au plus", #lib.search("a", 20), 20)
    for _, id in ipairs { "../settings", "bbfx/../../x", "C:/x", "bbfx/", "BBFX/beam-head", "a/b/c", "" } do
        local found, why = lib.get(id)
        T.check("LUM-217 « " .. id .. " » n'est pas une fiche", not found and why ~= "", tostring(why))
    end
end

-- ── Le format de BBFx ───────────────────────────────────────────────────────

local function format()
    local text = [[{"id":"essai/x","maker":"Essai","model":"X","kind":"spot","modes":[{"name":"A","channels":["pan","tilt","pan fine","tilt fine","dimmer",
        {"does":"strobe","ranges":[{"dmx":[0,9],"is":"closed"},{"dmx":[10,255],"is":"flashes","value":[1,20]}]}]}]}]]
    local once, why = lib.check(text)
    T.check("LUM-220 une fiche se lit", once, why)
    T.equal("LUM-220 et se réécrit à l'identique", lib.check(once or "") or "", once)
    local fixture = bring("sep.json", text)
    T.equal("LUM-221 canaux fins rangés à part", said(fixture.modes[1]), "pan 16@1/3, tilt 16@2/4, dimmer@5, strobe@6")
    for name, bad in pairs {
        ["pas du JSON"] = "{", ["une liste"] = "[]", ["sans nom"] = '{"modes":[]}', ["fonction inconnue"] = '{"model":"X","modes":[{"channels":["fly"]}]}',
        ["trop de canaux"] = '{"model":"X","modes":[{"channels":[' .. ('"red",'):rep(600) .. '"red"]}]}', ["fin sans principal"] = '{"model":"X","modes":[{"channels":["pan fine"]}]}',
        ["cellule absente"] = '{"model":"X","modes":[{"channels":[{"does":"red","cell":9}]}]}', ["couleur"] = '{"model":"X","wheel":["rouge"],"modes":[{"channels":["red"]}]}',
    } do
        local ok, fault = lib.check(bad)
        T.check("LUM-222 refus clair : " .. name, not ok and fault and #fault > 8 and not fault:find("json.exception", 1, true), tostring(fault))
    end
    -- Des valeurs folles sont ramenées à leurs bornes, ou refusées : jamais gardées telles quelles.
    local wild = lib.check('{"model":"X","size":[1e30,-4,0],"beam":{"angle":[-5,900],"lumens":1e30},"cells":{"columns":1,"rows":1},"modes":[{"channels":["red"]}]}')
    T.check("LUM-223 valeurs folles bornées", not wild or not wild:find("e+", 1, true) and not wild:find("900", 1, true), wild)
end

-- ── Importer ────────────────────────────────────────────────────────────────

local OFL = [[{"$schema":"x","name":"Petite Lyre","manufacturerKey":"essai-ab","categories":["Moving Head"],"meta":{"authors":["Une Personne"],"createDate":"2026-01-01","lastModifyDate":"2026-01-01"},
"physical":{"dimensions":[300,450,280],"weight":12,"power":250,"bulb":{"type":"LED","colorTemperature":6000,"lumens":7000},"lens":{"degreesMinMax":[8,40]}},
"wheels":{"Color Wheel":{"slots":[{"type":"Open"},{"type":"Color","name":"Red","colors":["#ff0000"]},{"type":"Color","name":"Blue","colors":["#0000ff"]}]},
"Gobo Wheel":{"slots":[{"type":"Open"},{"type":"Gobo","name":"Dots"},{"type":"Gobo","name":"Leaves"}]}},
"availableChannels":{
"Pan":{"fineChannelAliases":["Pan fine"],"defaultValue":"50%","capability":{"type":"Pan","angleStart":"0deg","angleEnd":"540deg"}},
"Tilt":{"fineChannelAliases":["Tilt fine"],"defaultValue":"50%","capability":{"type":"Tilt","angleStart":"0deg","angleEnd":"270deg"}},
"Speed":{"capability":{"type":"PanTiltSpeed","speedStart":"slow","speedEnd":"fast"}},
"Dimmer":{"capability":{"type":"Intensity"}},
"Shutter":{"capabilities":[{"dmxRange":[0,9],"type":"ShutterStrobe","shutterEffect":"Closed"},{"dmxRange":[10,19],"type":"ShutterStrobe","shutterEffect":"Open"},{"dmxRange":[20,255],"type":"ShutterStrobe","shutterEffect":"Strobe","speedStart":"1Hz","speedEnd":"15Hz"}]},
"Color Wheel":{"capabilities":[{"dmxRange":[0,9],"type":"WheelSlot","slotNumber":1},{"dmxRange":[10,19],"type":"WheelSlot","slotNumber":2},{"dmxRange":[20,29],"type":"WheelSlot","slotNumber":3},{"dmxRange":[30,255],"type":"WheelRotation","speedStart":"slow CW","speedEnd":"fast CW"}]},
"Gobo Wheel":{"capabilities":[{"dmxRange":[0,9],"type":"WheelSlot","slotNumber":1},{"dmxRange":[10,19],"type":"WheelSlot","slotNumber":2},{"dmxRange":[20,255],"type":"WheelSlot","slotNumber":3}]},
"Zoom":{"capability":{"type":"Zoom","angleStart":"40deg","angleEnd":"8deg"}}},
"modes":[{"name":"Court","channels":["Pan","Tilt","Pan fine","Tilt fine","Speed","Dimmer","Shutter","Color Wheel","Gobo Wheel","Zoom",null]}]}]]

local OFL_BAR = [[{"name":"Barre Quatre","manufacturerKey":"essai-ab","categories":["Pixel Bar"],"meta":{"authors":["Une Personne"]},"physical":{"dimensions":[1000,100,120]},
"matrix":{"pixelCount":[4,1,1]},"availableChannels":{"Dimmer":{"capability":{"type":"Intensity"}}},
"templateChannels":{"Red $pixelKey":{"capability":{"type":"ColorIntensity","color":"Red"}},"Green $pixelKey":{"capability":{"type":"ColorIntensity","color":"Green"}},"Blue $pixelKey":{"capability":{"type":"ColorIntensity","color":"Blue"}}},
"modes":[{"name":"13","channels":["Dimmer",{"insert":"matrixChannels","repeatFor":"eachPixelABC","channelOrder":"perPixel","templateChannels":["Red $pixelKey","Green $pixelKey","Blue $pixelKey"]}]}]}]]

local QXF = [[<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE FixtureDefinition>
<FixtureDefinition xmlns="http://www.qlcplus.org/FixtureDefinition">
 <Creator><Name>Q Light Controller Plus</Name><Version>4.12.2</Version><Author>Une Personne</Author></Creator>
 <Manufacturer>Essai Cie</Manufacturer><Model>Lyre Q</Model><Type>Moving Head</Type>
 <Channel Name="Pan" Preset="PositionPan"/><Channel Name="Pan fine" Preset="PositionPanFine"/><Channel Name="Tilt" Preset="PositionTilt"/><Channel Name="Tilt fine" Preset="PositionTiltFine"/>
 <Channel Name="Dimmer" Preset="IntensityMasterDimmer"/>
 <Channel Name="Strobe"><Group Byte="0">Shutter</Group><Capability Min="0" Max="7" Preset="ShutterClose">Closed</Capability><Capability Min="8" Max="15" Preset="ShutterOpen">Open</Capability><Capability Min="16" Max="255" Preset="StrobeFreqRange" Res1="1" Res2="12">Strobe</Capability></Channel>
 <Channel Name="Colors"><Group Byte="0">Colour</Group><Capability Min="0" Max="9" Preset="ColorMacro" Res1="#ffffff">White</Capability><Capability Min="10" Max="19" Preset="ColorMacro" Res1="#ff0000">Red</Capability><Capability Min="20" Max="255">Rainbow</Capability></Channel>
 <Channel Name="Gobos"><Group Byte="0">Gobo</Group><Capability Min="0" Max="9" Preset="GoboMacro" Res1="Others/open.svg">Open</Capability><Capability Min="10" Max="19" Preset="GoboMacro" Res1="Others/x.svg">Spiral</Capability></Channel>
 <Channel Name="Gobo rotation"><Group Byte="0">Gobo</Group><Capability Min="0" Max="127" Preset="RotationClockwiseSlowToFast">CW</Capability><Capability Min="128" Max="135" Preset="RotationStop">Stop</Capability><Capability Min="136" Max="255" Preset="RotationCounterClockwiseSlowToFast">CCW</Capability></Channel>
 <Mode Name="Neuf"><Channel Number="0">Pan</Channel><Channel Number="1">Tilt</Channel><Channel Number="2">Pan fine</Channel><Channel Number="3">Tilt fine</Channel><Channel Number="4">Dimmer</Channel><Channel Number="5">Strobe</Channel><Channel Number="6">Colors</Channel><Channel Number="7">Gobos</Channel><Channel Number="8">Gobo rotation</Channel></Mode>
 <Physical><Bulb Type="LED" Lumens="9000" ColourTemperature="7000"/><Dimensions Weight="14.5" Width="320" Height="480" Depth="260"/><Lens Name="Other" DegreesMin="15" DegreesMax="15"/><Focus Type="Head" PanMax="540" TiltMax="230"/><Technical PowerConsumption="300" DmxConnector="5-pin"/></Physical>
</FixtureDefinition>]]

local HERE = 'Position="{1,0,0,%g}{0,1,0,%g}{0,0,1,%g}{0,0,0,1}"'
--- Une lyre GDTF : axes à 10 cm puis 40 cm de l'accroche, lentille 15 cm plus bas.
local function gdtf(name, extra)
    local function channel(geometry, offset, attribute, low, high, sets)
        return string.format('<DMXChannel DMXBreak="1" Geometry="%s" Offset="%s"><LogicalChannel Attribute="%s"><ChannelFunction Attribute="%s" Name="F" DMXFrom="0/1" Default="0/1" PhysicalFrom="%g" PhysicalTo="%g">%s</ChannelFunction></LogicalChannel></DMXChannel>',
            geometry, offset, attribute, attribute, low, high, sets or "")
    end
    local shutter = '<ChannelSet Name="Closed" DMXFrom="0/1"/><ChannelSet Name="Open" DMXFrom="20/1"/>'
    return [[<?xml version="1.0" encoding="UTF-8"?><GDTF DataVersion="1.2"><FixtureType Name="]] .. name .. [[" LongName="]] .. name .. [[" Manufacturer="Essai GDTF">
<Wheels/><PhysicalDescriptions><Properties><Weight Value="21"/></Properties></PhysicalDescriptions>
<Models><Model Name="Base" File="base" Length="0.4" Width="0.3" Height="0.1"/><Model Name="Yoke" File="yoke" Length="0.4" Width="0.1" Height="0.3"/><Model Name="Head" File="head" Length="0.25" Width="0.25" Height="0.3"/><Model Name="Lens" Length="0.12" Width="0.12" Height="0.01"/></Models>
<Geometries><Geometry Name="Base" Model="Base" ]] .. HERE:format(0, 0, 0) .. [[><Axis Name="Yoke" Model="Yoke" ]] .. HERE:format(0, 0, -0.1) .. [[><Axis Name="Head" Model="Head" ]] .. HERE:format(0, 0, -0.3)
        .. [[><Beam Name="Beam" Model="Lens" BeamAngle="12" BeamRadius="0.06" LuminousFlux="9000" ColorTemperature="6800" LampType="LED" BeamType="Spot" ]] .. HERE:format(0, 0, -0.15) .. [[/></Axis></Axis></Geometry></Geometries>
<DMXModes><DMXMode Name="Essai" Geometry="Base"><DMXChannels>]] .. channel("Yoke", "1,3", "Pan", -270, 270) .. channel("Head", "2,4", "Tilt", -115, 115) .. channel("Beam", "5", "Dimmer", 0, 1)
        .. channel("Beam", "6", "Shutter1", 0, 1, shutter) .. channel("Beam", "7", "ColorAdd_R", 0, 1) .. channel("Beam", "8", "ColorAdd_G", 0, 1) .. channel("Beam", "9", "ColorAdd_B", 0, 1) .. channel("Beam", "10", "Zoom", 6, 40)
        .. (extra or "") .. "</DMXChannels></DMXMode></DMXModes></FixtureType></GDTF>"
end
--- Une barre GDTF de quatre cellules, la première à la gauche de qui la regarde de face (X positif).
local function bar()
    local cells = {}
    for i = 1, 4 do cells[i] = string.format('<GeometryReference Name="Cell %d" Geometry="Cell" %s><Break DMXBreak="1" DMXOffset="%d"/></GeometryReference>', i, HERE:format(0.375 - (i - 1) * 0.25, 0, -0.05), (i - 1) * 3 + 1) end
    local channels = {}
    for i, color in ipairs { "R", "G", "B" } do
        channels[i] = string.format('<DMXChannel DMXBreak="1" Geometry="Cell" Offset="%d"><LogicalChannel Attribute="ColorAdd_%s"><ChannelFunction Attribute="ColorAdd_%s" DMXFrom="0/1" PhysicalFrom="0" PhysicalTo="1"/></LogicalChannel></DMXChannel>', i, color, color)
    end
    return [[<GDTF DataVersion="1.1"><FixtureType Name="Barre" Manufacturer="Essai GDTF"><Models><Model Name="Body" Length="1" Width="0.1" Height="0.1" PrimitiveType="Cube"/></Models><Geometries><Geometry Name="Body" Model="Body" ]] .. HERE:format(0, 0, 0) .. ">" .. table.concat(cells)
        .. [[</Geometry><Beam Name="Cell" BeamAngle="25" BeamRadius="0.03" LuminousFlux="800" LampType="LED" ]] .. HERE:format(0, 0, 0) .. [[/></Geometries><DMXModes><DMXMode Name="Douze" Geometry="Body"><DMXChannels>]] .. table.concat(channels) .. "</DMXChannels></DMXMode></DMXModes></FixtureType></GDTF>"
end

local function importing()
    -- ── Open Fixture Library ──
    local fixture, why = bring("petite-lyre.json", OFL)
    T.check("LUM-230 une fiche d'Open Fixture Library", fixture, why)
    if fixture then
        T.equal("LUM-230 son nom", fixture.id .. " " .. fixture.maker .. " " .. fixture.kind, "essai-ab/petite-lyre Essai AB spot")
        T.equal("LUM-230 ses canaux", said(fixture.modes[1]), "pan 16@1/3, tilt 16@2/4, speed@5, dimmer@6, strobe@7, color_wheel@8, gobo@9, zoom@10, fixed@11")
        T.equal("LUM-230 ses éclats", ranges(first(fixture.modes[1], "strobe")), "closed 0-9 0>1 | open 10-19 0>1 | flashes 20-255 1>15")
        T.equal("LUM-230 sa roue", ranges(first(fixture.modes[1], "color_wheel")):sub(1, 45), "open 0-9 0>1 | color 10-19 0>1 | color 20-29 ")
        T.equal("LUM-230 ses motifs", table.concat(fixture.gobos or {}, " "), "dots foliage")
        T.check("LUM-230 zoom à l'envers, vitesse au repos au plus vite", first(fixture.modes[1], "zoom").inverted and first(fixture.modes[1], "speed").rest == 1, "")
        T.equal("LUM-230 course et faisceau", string.format("%g %g %g-%g %g", fixture.moves.pan, fixture.moves.tilt, fixture.beam.angle[1], fixture.beam.angle[2], fixture.beam.lumens), "540 270 8-40 7000")
        T.check("LUM-230 rien d'estimé, et l'auteur cité", not fixture.estimated and fixture.source:find("Une Personne", 1, true) and fixture.source:find("MIT", 1, true), fixture.source)
        T.check("LUM-230 un corps de la maison, à sa taille", fixture.body.like == "bbfx/spot-head" and fixture.body.head == "stage_spot_head_head.mesh", fixture.body.head)
    end
    fixture = bring("barre.json", OFL_BAR)
    T.equal("LUM-231 une barre et ses cellules", fixture and fixture.cells.columns .. " " .. said(fixture.modes[1]):sub(1, 62), "4 dimmer@1, red#1@2, green#1@3, blue#1@4, red#2@5, green#2@6, bl")

    -- ── QLC+ ──
    fixture, why = bring("lyre-q.qxf", QXF)
    T.check("LUM-235 une fiche de QLC+", fixture, why)
    if fixture then
        local m = fixture.modes[1]
        T.equal("LUM-235 ses canaux", said(m), "pan 16@1/3, tilt 16@2/4, dimmer@5, strobe@6, color_wheel@7, gobo@8, gobo_turn@9")
        T.equal("LUM-235 ses éclats", ranges(first(m, "strobe")), "closed 0-7 0>1 | open 8-15 0>1 | flashes 16-255 1>12")
        T.equal("LUM-235 sa roue", ranges(first(m, "color_wheel")), "open 0-9 0>1 | color 10-19 0>1 | other 20-255 0>1")
        T.equal("LUM-235 son motif", table.concat(fixture.gobos, " ") .. " " .. ranges(first(m, "gobo")), "spiral open 0-9 0>1 | gobo 10-19 1>1")
        T.equal("LUM-235 ses rotations", ranges(first(m, "gobo_turn")), "turn 0-127 0.02>1 | stop 128-135 0>1 | turn 136-255 -0.02>-1")
        T.check("LUM-235 l'obturateur repose ouvert", math.abs(first(m, "strobe").rest * 255 - 11) < 1.1, first(m, "strobe").rest)
        T.equal("LUM-235 taille, poids", string.format("%g %g %g %g", fixture.size[1], fixture.size[2], fixture.size[3], fixture.weight), "0.32 0.48 0.26 14.5")
    end

    -- ── GDTF ──
    local head = { { "description.xml", gdtf("Lyre G") }, { "models/gltf/base.glb", box(1, 1, 1) }, { "models/gltf/yoke.glb", box(400, 300, 100) }, { "models/gltf/head.glb", box(0.25, 0.3, 0.25) } }
    fixture, why = bring("lyre.gdtf", zip(head))
    T.check("LUM-240 une fiche GDTF", fixture, why)
    if fixture then
        local m = fixture.modes[1]
        T.equal("LUM-240 ses canaux", said(m), "pan 16@1/3, tilt 16@2/4, dimmer@5, strobe@6, red@7, green@8, blue@9, zoom@10")
        T.equal("LUM-240 repos au milieu, courses", string.format("%g %g %g %g", first(m, "pan").rest, first(m, "tilt").rest, fixture.moves.pan, fixture.moves.tilt), "0.5 0.5 540 230")
        T.equal("LUM-240 faisceau", string.format("%g-%g %g %g", fixture.beam.angle[1], fixture.beam.angle[2], fixture.beam.lumens, fixture.beam.lens), "6-40 9000 0.06")
        T.equal("LUM-241 ses articulations", string.format("%.3f %.3f %.3f", fixture.body.yoke_drop, fixture.body.head_drop, fixture.body.lens_drop), "0.100 0.300 0.150")
        local named, there = 0, 0
        for _, piece in ipairs { "base", "yoke", "head" } do
            local name = fixture.body[piece]
            if name:match("^essai%-gdtf_lyre%-g_%x+_" .. piece .. "%.mesh$") then named = named + 1 end
            local mesh = read(OWN .. "/bodies/" .. name)
            if mesh and #mesh > 36 * 32 then there = there + 1 end      -- un pavé sans normales : trois sommets à chaque triangle, ses faces restent plates
        end
        T.equal("LUM-241 ses trois pièces, enregistrées", named .. " " .. there, "3 3")
        T.equal("LUM-241 un corps de la maison en secours", fixture.body.like, "bbfx/wash-head")
        dbg.new()
        T.wait(4)
        dbg.create("FixtureNode", "lyre")
        T.wait_until(function() return T.exists("lyre") end, 100)
        dbg.set_param("lyre", "profile", fixture.id)
        dbg.set_param("lyre", "count", "1")
        T.wait(20)
        T.equal("LUM-242 un appareil la porte", dbg.get("lyre", "channels"), 10)
        dbg.clear()
        T.wait(3)
    end
    fixture = bring("barre.gdtf", zip { { "description.xml", bar() } })
    T.equal("LUM-243 une barre GDTF, cellules de gauche à droite", fixture and string.format("%d %g %s", fixture.cells.columns, fixture.cells.step[1], said(fixture.modes[1]):sub(1, 41)), "4 0.25 red#1@1, green#1@2, blue#1@3, red#2@4, gr")

    -- ── MVR ──
    local placed = {}
    for i = 1, 3 do
        placed[i] = string.format('<Fixture name="Lyre %d"><Matrix>{1,0,0}{0,1,0}{0,0,1}{%d,-3000,6000}</Matrix><GDTFSpec>Lyre M.gdtf</GDTFSpec><GDTFMode>Essai</GDTFMode><Addresses><Address break="0">%d</Address></Addresses></Fixture>', i, i * 1000, 505 + (i - 1) * 8)
    end
    placed[4] = '<GroupObject name="Pont"><Matrix>{1,0,0}{0,1,0}{0,0,1}{0,0,2000}</Matrix><ChildList><Fixture name="Dehors"><Matrix>{0,1,0}{-1,0,0}{0,0,1}{0,0,1000}</Matrix><GDTFSpec>Clay Paky@Sharpy@r1.gdtf</GDTFSpec></Fixture></ChildList></GroupObject>'
    local rig = write("salle.mvr", zip { { "GeneralSceneDescription.xml", '<GeneralSceneDescription verMajor="1" verMinor="5"><Scene><Layers><Layer name="L"><ChildList>' .. table.concat(placed) .. "</ChildList></Layer></Layers></Scene></GeneralSceneDescription>" },
        { "Lyre M.gdtf", zip { { "description.xml", gdtf("Lyre M") } } } })
    local ids
    ids, why = lib.import(rig)
    T.equal("LUM-245 une installation apporte ses fiches", table.concat(ids, " ") .. tostring(why), "essai-gdtf/lyre-mnil")
    local list = lib.rig(rig) or {}
    local seen = {}
    for i, one in ipairs(list) do seen[i] = string.format("%s %s %s %d.%d (%g %g %g) %g", one.name, one.profile, one.mode, one.universe, one.channel, one.place[1], one.place[2], one.place[3], one.turn[2]) end
    T.equal("LUM-245 chaque appareil à sa place", seen[2], "Lyre 2 essai-gdtf/lyre-m Essai 2.1 (40 120 60) 0")
    T.equal("LUM-246 un groupe déplace ce qu'il porte, une fiche connue se retrouve", (seen[4] or ""):gsub("%-0", "0"), "Dehors clay-paky/sharpy  0.0 (0 60 0) 90")

    -- ── Deux fois le même, un autre du même nom ──
    local _, _, again = bring("petite-lyre.json", OFL)
    T.equal("LUM-250 importée deux fois, une seule fiche", again[1], "essai-ab/petite-lyre")
    local _, _, other = bring("petite-lyre.json", (OFL:gsub('"lumens":7000', '"lumens":8000')))
    T.equal("LUM-250 une autre du même nom prend la suite", other[1], "essai-ab/petite-lyre-2")
    T.equal("LUM-250 la première n'a pas bougé", lib.get("essai-ab/petite-lyre").beam.lumens, 7000)

    -- ── Sans arrêter l'image ──
    lib.importSoon(write("plus-tard.qxf", (QXF:gsub("Lyre Q", "Lyre Tard"))))
    local done
    T.wait_until(function() done = lib.imported() return done end, 600)
    T.equal("LUM-255 lue dans un autre fil", done and done.ids[1], "essai-cie/lyre-tard")
    T.check("LUM-255 rendue une seule fois", lib.imported() == nil, "")
end

--- La recherche se fait à chaque lettre tapée, une fiche se lit quand on la choisit : ni l'une ni l'autre ne doit se voir.
local function times()
    lib.list()
    local search, reading = 1e9, 1e9
    for _ = 1, 3 do
        local worst = 0
        for _, words in ipairs { "a", "robe", "led par", "moving head wash", "ch", "spot 575" } do
            local from = dbg.steady()
            lib.search(words, 20)
            worst = math.max(worst, dbg.steady() - from)
        end
        search = math.min(search, worst)
        lib.refresh()
        local list, from = lib.search("robe"), dbg.steady()
        for _, one in ipairs(list) do lib.get(one.id) end
        reading = math.min(reading, (dbg.steady() - from) / #list)
        T.wait(2)
    end
    print(string.format("  MESURE : recherche la plus longue %.2f ms, une fiche lue et copiée en Lua %.2f ms", search * 1000, reading * 1000))
    T.timed("LUM-270 chercher parmi deux mille lampes en moins de 4 ms", search < 0.004 * T.unhurried, search * 1000)
    T.timed("LUM-271 lire une fiche en moins de 8 ms", reading < 0.008 * T.unhurried, reading * 1000)
end

-- ── Ce que l'import comprend ────────────────────────────────────────────────

--- Une fiche QLC+ d'un seul mode. Un canal : { nom, préréglage, groupe, octet, { { de, à, étiquette, préréglage, res1 }, … } }.
local function qxf(model, channels, kind)
    local defined, listed = {}, {}
    for i, c in ipairs(channels) do
        local places = {}
        for k, p in ipairs(c[5] or {}) do
            places[k] = string.format('<Capability Min="%d" Max="%d"%s%s>%s</Capability>', p[1], p[2], p[4] and ' Preset="' .. p[4] .. '"' or "", p[5] and ' Res1="' .. p[5] .. '"' or "", p[3])
        end
        defined[i] = c[2] and string.format('<Channel Name="%s" Preset="%s"/>', c[1], c[2])
            or string.format('<Channel Name="%s"><Group Byte="%d">%s</Group>%s%s</Channel>', c[1], c[4] or 0, c[3], c[6] and "<Colour>" .. c[6] .. "</Colour>" or "", table.concat(places))
        listed[i] = string.format('<Channel Number="%d">%s</Channel>', i - 1, c[1])
    end
    return '<?xml version="1.0" encoding="UTF-8"?><FixtureDefinition><Creator><Author>Une Personne</Author></Creator><Manufacturer>Essai Sens</Manufacturer><Model>' .. model .. "</Model><Type>" .. (kind or "Color Changer") .. "</Type>"
        .. table.concat(defined) .. '<Mode Name="M">' .. table.concat(listed) .. '</Mode><Physical><Dimensions Weight="5" Width="300" Height="300" Depth="200"/><Lens Name="Other" DegreesMin="20" DegreesMax="20"/></Physical></FixtureDefinition>'
end
local RGB = { { "Red", "IntensityRed" }, { "Green", "IntensityGreen" }, { "Blue", "IntensityBlue" } }
--- Les canaux de cette fiche : « does repos », le repos en octet.
local function held(m)
    local out = {}
    for _, c in ipairs(m.channels) do out[#out + 1] = c.does .. " " .. math.floor(c.rest * 255 + 0.5) end
    return table.concat(out, ", ")
end
local function sense(model, channels, kind)
    local fixture, why = bring(model:lower():gsub(" ", "-") .. ".qxf", qxf(model, channels, kind))
    return fixture and fixture.modes[1] or { channels = {}, footprint = 0, name = tostring(why) }, fixture, why
end

local function meaning()
    T.equal("LUM-1030 la longueur jointe d'une dalle entre dans sa fiche", lib.get("ereimul/elidy-wall").joined, 0.9)
    local once = lib.check('{"model":"X","joined":0.75,"modes":[{"channels":["red"]}]}') or ""
    T.check("LUM-1030 elle se relit", once:find('"joined": 0.75', 1, true) and lib.check(once) == once, once)

    -- Un laser au milieu d'une lampe : éteint, jamais conduit.
    local m = sense("Trois Rouges", { RGB[1], RGB[2], RGB[3], { "Red Laser", nil, "Intensity", 0, { { 0, 4, "Laser off" }, { 5, 54, "On" }, { 55, 255, "Strobe" } }, "Red" },
        { "Laser Strobe", nil, "Shutter", 0, { { 0, 4, "Blackout" }, { 5, 9, "Full on" }, { 10, 255, "Strobe" } } }, { "Laser Colours", nil, "Colour", 0, { { 0, 9, "Blackout" }, { 10, 49, "Red", "ColorMacro", "#ff0000" }, { 50, 255, "Green", "ColorMacro", "#00ff00" } } } })
    T.equal("LUM-1031 QLC+ : trois canaux de laser éteints", held(m), "red 0, green 0, blue 0, effect 0, effect 0, effect 0")
    local fixture, why = bring("laser-ofl.json", (OFL:gsub('"Dimmer":{"capability"', '"Laser Dimmer":{"capability"'):gsub('"Speed","Dimmer"', '"Speed","Laser Dimmer"'):gsub("Petite Lyre", "Lyre Laser")))
    T.check("LUM-1031 Open Fixture Library : un canal de laser n'est pas conduit", not fixture or said(fixture.modes[1]):find("effect@6", 1, true) and first(fixture.modes[1], "effect").rest == 0, fixture and held(fixture.modes[1]) or why)
    local beam = gdtf("Faux Laser"):gsub('<Beam Name="Beam"(.-)/></Axis>', '<Laser Name="Beam"%1/></Axis>')
    fixture, why = bring("laser.gdtf", zip { { "description.xml", beam } })
    T.check("LUM-1031 GDTF : un laser seul est refusé", not fixture and tostring(why):find("laser", 1, true), tostring(why))

    -- Une position tenue ne coupe ni la lampe ni son ventilateur.
    m = sense("Repos", { RGB[1], RGB[2], RGB[3], { "Maintenance", nil, "Maintenance", 0, { { 0, 49, "Reserved" }, { 130, 139, "Lamp on" }, { 230, 239, "Lamp off" } } }, { "Fan", nil, "Maintenance", 0, { { 0, 9, "Auto" }, { 10, 19, "Off" }, { 20, 255, "Speed" } } },
        { "Power", nil, "Maintenance", 0, { { 0, 9, "Lamp off" }, { 10, 200, "Lamp on" }, { 201, 255, "Reset" } } } })
    T.equal("LUM-1032 repos sans danger, lampe allumée", held(m), "red 0, green 0, blue 0, effect 0, effect 0, effect 105")

    -- Le groupe Intensity ne fait pas un gradateur de tout.
    m = sense("Commande", { { "Dimmer", nil, "Intensity", 0, { { 0, 255, "0-100%" } } }, { "Lamp Control", nil, "Intensity", 0, { { 0, 25, "Free" }, { 26, 100, "Lamp OFF" }, { 101, 255, "Lamp ON" } } },
        { "Dimmer Curves", nil, "Intensity", 0, { { 0, 63, "Linear" }, { 64, 255, "Square law" } } }, { "Dimmer Speed", nil, "Intensity", 0, { { 0, 100, "Nonlinear dimming curve (slowest)" }, { 101, 255, "Fast" } } } })
    T.equal("LUM-1033 commande de lampe, courbe et vitesse : pas des gradateurs", held(m), "dimmer 0, effect 0, effect 0, effect 0")

    -- Les couleurs toutes faites laissent la main au mélange.
    m = sense("Macro", { RGB[1], RGB[2], RGB[3], { "Color Macro", nil, "Colour", 0, { { 0, 9, "Off" }, { 10, 15, "Red", "ColorMacro", "#ff0000" }, { 16, 20, "White", "ColorMacro", "#ffffff" } } },
        { "Colour Mode", nil, "Colour", 0, { { 0, 99, "White", "ColorMacro", "#ffffff" }, { 100, 200, "RGB mix" }, { 201, 255, "Red", "ColorMacro", "#ff0000" } } } })
    T.check("LUM-1036 macro à « Off », roue au mélange", first(m, "effect").rest == 0 and m.channels[5].does == "effect" and m.channels[5].rest * 255 > 99 and m.channels[5].rest * 255 < 201, held(m))
    local wash, macro = lib.get("clay-paky/a-leda-wash-k10"), nil
    for _, c in ipairs(wash.modes[1].channels) do if c.label:lower():find("macro") then macro = c end end
    T.check("LUM-1036 A.Leda Wash K10 : sa macro au repos", macro and macro.does == "effect" and macro.rest == 0, wash.id .. " " .. held(wash.modes[1]))

    -- Gradateur et éclats sur un canal, où que l'auteur l'ait rangé.
    m = sense("Partage", { RGB[1], RGB[2], RGB[3], { "Dimmer/Strobe", nil, "Shutter", 0, { { 0, 127, "Dimmer 0-100%" }, { 128, 247, "Strobe slow to fast" }, { 248, 255, "Open" } } } })
    T.check("LUM-1037 un gradateur à plages", ranges(first(m, "dimmer")):find("^value 0%-127 .-| flashes 128%-247 .-| open 248%-255"), ranges(first(m, "dimmer")))

    -- La position allumée d'un obturateur.
    m = sense("Allume", { RGB[1], { "Shutter A", nil, "Shutter", 0, { { 0, 31, "LED OFF" }, { 32, 63, "LED ON" }, { 64, 95, "Strobe" } } }, { "Shutter B", nil, "Shutter", 0, { { 0, 30, "No Flash/Closed" }, { 31, 100, "Strobe" }, { 101, 130, "Open" } } },
        { "Shutter C", nil, "Shutter", 0, { { 0, 9, "No function" }, { 10, 200, "Strobe slow to fast" }, { 201, 255, "Sound strobe" } } } })
    T.equal("LUM-1038 « LED OFF », « LED ON »", (ranges(m.channels[2] or first(m, "x")):gsub(" [%d.]+>[%d.]+", "")), "closed 0-31 | open 32-63 | flashes 64-95")
    T.equal("LUM-1038 « No Flash/Closed » ferme", (ranges(m.channels[3] or first(m, "x")):gsub(" [%d.]+>[%d.]+", "")), "closed 0-30 | flashes 31-100 | open 101-130")
    T.equal("LUM-1038 les éclats au son ne sont pas des éclats réglés", (ranges(m.channels[4] or first(m, "x")):gsub(" [%d.]+>[%d.]+", "")), "open 0-9 | flashes 10-200 | other 201-255")
    T.equal("LUM-1038 chacun repose ouvert", held(m), "red 0, strobe 47, strobe 115, strobe 4")

    -- Un général et ses sections : une seule fois le niveau.
    m = sense("Serie", { { "Master Dimmer", "IntensityMasterDimmer" }, { "LED 1", nil, "Intensity", 0, { { 0, 255, "0-100%" } } }, { "LED 2", nil, "Intensity", 0, { { 0, 255, "0-100%" } } }, { "Background", nil, "Intensity", 0, { { 0, 255, "0-100%" } } } })
    T.equal("LUM-1039 les sections restent grandes ouvertes, le fond éteint", (held(m):gsub("fixed", "effect")), "dimmer 0, effect 255, effect 255, effect 0")

    T.equal("LUM-1040 un canal fin tient sur un octet", said(mode(bring("fin.json", '{"id":"essai/fin","maker":"Essai","model":"Fin","modes":[{"name":"A","channels":["pan",{"does":"pan fine","bytes":2}]}]}'), "A")), "pan 16@1")

    -- Un canal fin suit celui dont il porte le nom.
    m = sense("Fins", { RGB[1], { "Zoom", nil, "Beam", 0, { { 0, 255, "Zoom" } } }, { "Focus", "BeamFocusNearFar" }, { "Focus Fine", nil, "Beam", 1, { { 0, 255, "Fine" } } } })
    T.equal("LUM-1047 « Focus Fine » va à « Focus »", said(m), "red@1, zoom@2, focus 16@3")

    -- Des couteaux ne sont pas des éclats.
    m = sense("Couteaux", { { "Dimmer", "IntensityMasterDimmer" }, { "Framing Blade 1", nil, "Shutter", 0, { { 0, 255, "In" } } }, { "Blade 1 Rotation", nil, "Shutter", 0, { { 0, 255, "Angle" } } } })
    T.equal("LUM-1048 couteaux sortis, et droits", held(m), "dimmer 0, effect 0, effect 128")

    m = sense("Long", { RGB[1], { ("x"):rep(79) .. "é suite", nil, "Effect", 0, { { 0, 255, "Rien" } } } })
    T.check("LUM-1050 un nom long est coupé entre deux lettres", m.channels[2] and not m.channels[2].label:find("\xEF\xBF\xBD", 1, true) and utf8.len(m.channels[2].label), m.channels[2] and m.channels[2].label or m.name)

    -- Deux modes du même nom : l'un et l'autre se choisissent.
    local twice = lib.check('{"model":"X","modes":[{"name":"Same","channels":["red"]},{"name":"Same","channels":["red","green"]}]}') or ""
    T.check("LUM-1056 deux modes du même nom sont numérotés", twice:find('"Same"', 1, true) and twice:find('"Same (2)"', 1, true), twice)

    m = sense("Roue", { { "Dimmer", "IntensityMasterDimmer" }, { "Color Wheel", nil, "Colour", 0, { { 0, 15, "Open / White" }, { 16, 31, "Red", "ColorMacro", "#ff0000" }, { 32, 47, "Blue", "ColorMacro", "#0000ff" } } } })
    T.equal("LUM-1057 « Open / White » est la place sans filtre", ranges(first(m, "color_wheel")):sub(1, 9), "open 0-15")

    -- Ce qui n'éteint pas la lampe ne se choisit pas ; faute de mieux, BBFx le dit.
    local wheel = { "Color", nil, "Colour", 0, { { 0, 15, "Open" }, { 16, 31, "Red", "ColorMacro", "#ff0000" }, { 32, 255, "Blue", "ColorMacro", "#0000ff" } } }
    local both = qxf("Deux Modes", { RGB[1], RGB[2], RGB[3], wheel }):gsub("</Mode>", '</Mode><Mode Name="Un canal"><Channel Number="0">Color</Channel></Mode>')
    fixture = bring("deux-modes.qxf", both)
    T.equal("LUM-1058 un mode que rien n'éteint est laissé", fixture and #fixture.modes .. " " .. fixture.modes[1].name, "1 M")
    m, fixture, why = sense("Une Roue", { wheel })
    T.check("LUM-1058 une lampe que rien n'éteint se pose, et BBFx le dit", fixture and tostring(why):find("Une Roue", 1, true), tostring(why))

    -- Une place noire éteint la lampe ; elle n'est ni une couleur, ni la place où la lampe attend.
    local function plays(name, channels)
        local got, made = sense(name, channels)
        local _, on = lib.play(made and made.id or "", got.name, 1)
        local _, off = lib.play(made and made.id or "", got.name, 0)
        return said(got) .. string.format(", à fond %.1f, à zéro %.1f", on or -1, off or -1), got
    end
    local text
    text, m = plays("Roue Noire", { { "Color", nil, "Colour", 0, { { 0, 15, "Blackout" }, { 16, 31, "Red", "ColorMacro", "#ff0000" }, { 32, 255, "White" } } } })
    T.equal("LUM-1059 une roue qui a une place noire", text, "color_wheel@1, à fond 1.0, à zéro 0.0")
    T.check("LUM-1059 elle attend sur sa place blanche", ranges(first(m, "color_wheel")):find("^closed 0%-15") and first(m, "color_wheel").rest * 255 > 31, held(m))
    text = plays("Second Volet", { { "Pan", "PositionPan" }, { "Strobe", nil, "Shutter", 0, { { 0, 0, "No strobe" }, { 1, 255, "Strobe slow to fast" } } }, { "Shutter", nil, "Shutter", 0, { { 0, 15, "Closed" }, { 16, 255, "Open" } } } })
    T.equal("LUM-1059 un second volet qui se ferme", text, "pan@1, strobe@2, strobe@3, à fond 1.0, à zéro 0.0")
    text, m = plays("Couleurs Faites", { { "Dimmer", "IntensityMasterDimmer" }, { "Mode", nil, "Effect", 0, { { 0, 9, "Blackout" }, { 10, 19, "Red" }, { 20, 29, "Green" }, { 30, 39, "Blue" }, { 40, 49, "White" }, { 50, 255, "Auto programs" } } } })
    T.equal("LUM-1059 un canal d'effets qui fait toute la couleur devient une roue", text, "dimmer@1, color_wheel@2, à fond 1.0, à zéro 0.0")
    T.equal("LUM-1059 tenue sur le blanc", held(m), "dimmer 0, color_wheel 44")

    -- Une macro dont la source ne dit aucune place neutre est tenue à zéro, jamais sur le blanc.
    m = sense("Teintes", { RGB[1], RGB[2], RGB[3], { "Color Macros", nil, "Colour", 0, { { 0, 7, "Amber", "ColorMacro", "#ffa000" }, { 8, 247, "Red", "ColorMacro", "#ff0000" }, { 248, 255, "White", "ColorMacro", "#ffffff" } } } })
    T.equal("LUM-1036 une macro sans place neutre reste à zéro", held(m), "red 0, green 0, blue 0, effect 0")
end

--- GDTF, plans et bibliothèque : ce qui se range, ce qui se retrouve, ce qui n'attend pas.
local function storing()
    -- Une plage écrite sur deux octets commence au bon octet.
    local flash = '<ChannelSet Name="Closed" DMXFrom="0/2"/><ChannelSet Name="Open" DMXFrom="5120/2"/></ChannelFunction><ChannelFunction Attribute="Shutter1Strobe" Name="S" DMXFrom="32768/2" PhysicalFrom="1" PhysicalTo="10">'
    local fixture, why = bring("octets.gdtf", zip { { "description.xml", (gdtf("Octets"):gsub('<ChannelSet Name="Closed" DMXFrom="0/1"/><ChannelSet Name="Open" DMXFrom="20/1"/>', flash)) } })
    T.equal("LUM-1042 GDTF : une plage sur seize bits", fixture and (ranges(first(fixture.modes[1], "strobe")):gsub(" [%d.]+>[%d.]+", "")) or why, "closed 0-19 | open 20-127 | flashes 128-255")

    -- Une grande matrice, pixel par pixel, dans trois modes.
    local pixels, channels = {}, {}
    for i = 0, 159 do
        pixels[#pixels + 1] = string.format('<Beam Name="P%d" BeamAngle="25" BeamRadius="0.01" LuminousFlux="50" %s/>', i, HERE:format(0.75 - (i % 16) * 0.1, 0, -0.05 - (i // 16) * 0.1))
        for k, color in ipairs { "R", "G", "B" } do
            channels[#channels + 1] = string.format('<DMXChannel DMXBreak="1" Geometry="P%d" Offset="%d"><LogicalChannel Attribute="ColorAdd_%s"><ChannelFunction Attribute="ColorAdd_%s" DMXFrom="0/1"/></LogicalChannel></DMXChannel>', i, i * 3 + k, color, color)
        end
    end
    local modes = {}
    for i = 1, 3 do modes[i] = '<DMXMode Name="M' .. i .. '" Geometry="Body"><DMXChannels>' .. table.concat(channels) .. "</DMXChannels></DMXMode>" end
    local wall = '<GDTF DataVersion="1.1"><FixtureType Name="Matrice" Manufacturer="Essai GDTF"><Models><Model Name="Body" Length="1.6" Width="0.1" Height="1" PrimitiveType="Cube"/></Models><Geometries><Geometry Name="Body" Model="Body" ' .. HERE:format(0, 0, 0) .. ">" .. table.concat(pixels)
        .. "</Geometry></Geometries><DMXModes>" .. table.concat(modes) .. "</DMXModes></FixtureType></GDTF>"
    local from = dbg.steady()
    fixture, why = bring("matrice.gdtf", zip { { "description.xml", wall } })
    local took = dbg.steady() - from
    local lit = {}
    for i, one in ipairs(fixture and fixture.modes or {}) do local cells = {} for _, c in ipairs(one.channels) do cells[c.cell] = true end local n = 0 for _ in pairs(cells) do n = n + 1 end lit[i] = n end
    T.equal("LUM-1043 GDTF : 160 pixels dans chacun des trois modes", fixture and fixture.cells.columns * fixture.cells.rows .. " " .. table.concat(lit, " ") or why, "160 160 160 160")
    T.timed("LUM-1043 lue en moins d'une seconde", took < 1, took)

    -- Des pixels qui ont leur propre adresse de départ.
    local pair = bar():gsub('<Break DMXBreak="1" DMXOffset', '<Break DMXBreak="1" DMXOffset="1"/><Break DMXBreak="2" DMXOffset'):gsub('DMXBreak="1" Geometry="Cell"', 'DMXBreak="Overwrite" Geometry="Cell"'):gsub('Name="Barre"', 'Name="Deux Departs"')
        :gsub("<DMXChannels>", '<DMXChannels><DMXChannel DMXBreak="1" Geometry="Body" Offset="1"><LogicalChannel Attribute="Dimmer"><ChannelFunction Attribute="Dimmer" DMXFrom="0/1"/></LogicalChannel></DMXChannel>')
    fixture, why = bring("departs.gdtf", zip { { "description.xml", pair } })
    T.equal("LUM-1044 GDTF : la tête garde son canal, les pixels suivent", fixture and said(fixture.modes[1]):sub(1, 49) or why, "dimmer@1, red#1@2, green#1@3, blue#1@4, red#2@5, ")

    -- Un plan ne remplace pas une lampe par une autre.
    local placed = {}
    for i, spec in ipairs { "Eurolite@TS-5000.gdtf", "Clay Paky S.p.A.@Sharpy.gdtf", "3.gdtf", "Lyre N.gdtf", "Robe Lighting@Robin 600E Spot.gdtf" } do
        placed[i] = '<Fixture name="L' .. i .. '"><Matrix>{1,0,0}{0,1,0}{0,0,1}{0,0,0}</Matrix><GDTFSpec>' .. spec .. "</GDTFSpec></Fixture>"
    end
    local rig = write("noms.mvr", zip { { "GeneralSceneDescription.xml", "<GeneralSceneDescription><Scene><Layers><Layer><ChildList>" .. table.concat(placed) .. "</ChildList></Layer></Layers></Scene></GeneralSceneDescription>" }, { "Lyre N.gdtf", zip { { "description.xml", gdtf("Lyre N") } } } })
    local _, warning = lib.import(rig)
    local seen = {}
    for i, one in ipairs(lib.rig(rig) or {}) do seen[i] = one.profile end
    T.equal("LUM-1041 la même lampe, ou aucune", (seen[2] or "") .. " " .. (seen[4] or "") .. " " .. tostring(lib.get(seen[1] or "") == nil) .. " " .. tostring(lib.get(seen[3] or "") == nil), "clay-paky/sharpy essai-gdtf/lyre-n true true")
    T.check("LUM-1041 celles qui manquent sont nommées", tostring(warning):find("TS-5000", 1, true) and not tostring(warning):find("Sharpy", 1, true), tostring(warning))
    T.check("LUM-1051 « 3.gdtf » n'est pas la quatrième fiche du plan", seen[3] ~= seen[4], seen[3])

    -- Deux fichiers à la suite : aucun n'est perdu, aucun appel n'attend.
    local start = dbg.steady()
    for _, name in ipairs { "File Un", "File Deux", "File Trois" } do lib.importSoon(write(name:lower():gsub(" ", "-") .. ".qxf", (QXF:gsub("Lyre Q", name)))) end
    local asked, got = dbg.steady() - start, {}
    T.wait_until(function() local done = lib.imported() if done then got[#got + 1] = done.ids[1] or done.error end return #got == 3 end, 1200)
    T.equal("LUM-1046 trois fichiers demandés, trois fiches", table.concat(got, " "), "essai-cie/file-un essai-cie/file-deux essai-cie/file-trois")
    T.timed("LUM-1046 la demande n'attend pas", asked < 0.05, asked)

    -- Un nom que Windows garde pour lui.
    fixture, why = bring("reserve.json", '{"maker":"AUX","model":"COM1","modes":[{"name":"A","channels":["red"]}]}')
    T.check("LUM-1049 une marque « AUX », un modèle « COM1 »", fixture and fixture.id:match("^aux%-fixture/com1%-fixture"), fixture and fixture.id or why)
    T.check("LUM-1049 le nom réservé n'est jamais ouvert", not lib.get("aux/com1") and not lib.get("con/x"), "")

    -- Une fiche abîmée de l'utilisateur ne cache pas celle qui est livrée.
    T.make_folder(OWN .. "/martin")
    local file = assert(io.open(OWN .. "/martin/mac-aura.json", "wb"))
    file:write("{")
    file:close()
    lib.refresh()
    local aura, fault = lib.get("martin/mac-aura")
    T.check("LUM-1051 la fiche livrée sert quand celle de l'utilisateur est abîmée", aura and aura.model == "MAC Aura", tostring(fault))
    os.remove(OWN .. "/martin/mac-aura.json")
    file = assert(io.open(OWN .. "/martin/Ma Lampe.json", "wb"))
    file:write('{"model":"Ma Lampe","modes":[{"channels":["red"]}]}')
    file:close()
    lib.refresh()
    T.equal("LUM-1055 un nom que BBFx ne lit pas n'entre pas dans la liste", #lib.search("ma lampe"), 0)
    os.remove(OWN .. "/martin/Ma Lampe.json")
    lib.refresh()
end

--- Un plan de quarante modèles, chacun avec ses pièces : il se range sans arrêter l'image.
local function arriving()
    local files, placed = {}, {}
    for i = 1, 40 do
        placed[i] = '<Fixture name="L' .. i .. '"><Matrix>{1,0,0}{0,1,0}{0,0,1}{0,0,0}</Matrix><GDTFSpec>Masse ' .. i .. ".gdtf</GDTFSpec></Fixture>"
        files[i] = { "Masse " .. i .. ".gdtf", zip { { "description.xml", gdtf("Masse " .. i) }, { "models/gltf/base.glb", box(i, 1, 1) }, { "models/gltf/yoke.glb", box(1, i, 1) }, { "models/gltf/head.glb", box(1, 1, i) } } }
    end
    table.insert(files, 1, { "GeneralSceneDescription.xml", "<GeneralSceneDescription><Scene><Layers><Layer><ChildList>" .. table.concat(placed) .. "</ChildList></Layer></Layers></Scene></GeneralSceneDescription>" })
    lib.importSoon(write("masse.mvr", zip(files)))
    local worst, done = 0, nil
    T.wait_until(function()
        local from = dbg.steady()
        done = lib.imported()
        worst = math.max(worst, dbg.steady() - from)
        return done
    end, 1800)
    T.equal("LUM-1053 quarante modèles arrivés", done and #done.ids, 40)
    T.timed("LUM-1053 jamais plus de 12 ms dans une image", worst < 0.012 * T.unhurried, worst * 1000)
end

-- ── Fichiers hostiles ───────────────────────────────────────────────────────

local function hostile()
    local before = #lib.list()
    local function refused(id, name, text)
        local ids, why = lib.import(write(name, text))
        T.check("LUM-260 " .. id, #ids == 0 and why and #why > 8, tostring(ids[1]) .. " " .. tostring(why))
    end
    refused("fichier vide", "vide.gdtf", "")
    refused("archive coupée", "coupee.gdtf", zip({ { "description.xml", gdtf("Coupe") } }):sub(1, 900))
    refused("archive sans description", "sans.gdtf", zip { { "autre.txt", "x" } })
    refused("taille annoncée énorme", "bombe.gdtf", zip({ { "description.xml", gdtf("Bombe") } }, 0x7FFFFFF0))
    refused("XML abîmé", "abime.gdtf", zip { { "description.xml", "<GDTF><FixtureType" } })
    refused("JSON trop profond", "profond.json", ("["):rep(200000))
    refused("JSON d'autre chose", "autre.json", '{"name":"paquet","version":"1"}')
    refused("trop gros", "gros.qxf", (" "):rep(9 << 20))
    refused("extension inconnue", "lampe.exe", "MZ")
    refused("un laser", "laser.qxf", (QXF:gsub("Moving Head", "Laser")))
    refused("cent mille clés", "cles.json", (function() local keys = {} for i = 1, 100000 do keys[i] = '"k' .. i .. '":0' end return '{"name":"X","availableChannels":{' .. table.concat(keys, ",") .. "}}" end)())
    -- Une archive dont le contenu ne correspond plus à son empreinte.
    refused("contenu abîmé", "empreinte.gdtf", (zip { { "description.xml", gdtf("Empreinte") } }:gsub('LongName="Empreinte"', 'LongName="Empreintf"')))
    local ids, why = lib.import(WORK .. "/absent.gdtf")
    T.check("LUM-260 fichier absent", #ids == 0 and why and #why > 8, tostring(why))

    -- Une adresse nulle ou négative dans un GDTF, une fiche qui se nomme elle-même, un canal fin en trop : rien ne s'arrête.
    for i, offset in ipairs { "1,0", "1,-5", "0", "-3,2", "4000000000,1" } do
        local result, fault = lib.convert(write("adresse" .. i .. ".gdtf", zip { { "description.xml", (gdtf("Adresse " .. i):gsub('Offset="1,3"', 'Offset="' .. offset .. '"')) } }))
        T.check("LUM-1034 GDTF, adresse « " .. offset .. " »", result or fault and #fault > 8, tostring(fault))
    end
    local loop, reason = bring("boucle.json", '{"id":"bbfx/loop","maker":"x","model":"y","kind":"par","body":{"like":"bbfx/loop"},"modes":[{"name":"A","channels":["dimmer"]}]}')
    T.check("LUM-1035 une fiche qui se nomme elle-même se lit", loop and loop.body.head == "", tostring(reason))
    local fines = {}
    for i = 1, 128 do fines[i] = '{"name":"' .. i .. '","channels":[' .. ('"red","red fine",'):rep(255) .. '"green"]}' end
    local begun = dbg.steady()
    local kept, whyNot = lib.check('{"model":"X","modes":[' .. table.concat(fines, ",") .. "]}")
    T.check("LUM-1054 cent vingt-huit modes de canaux fins se lisent sans attendre", (kept or whyNot) and dbg.steady() - begun < 2 * T.unhurried, dbg.steady() - begun)

    -- Une entité externe ou multipliée n'est ni lue ni développée.
    write("secret.txt", "SECRET-42")
    local entity = QXF:gsub("<!DOCTYPE FixtureDefinition>", '<!DOCTYPE FixtureDefinition [<!ENTITY lu SYSTEM "secret.txt"><!ENTITY a "aaaaaaaaaa"><!ENTITY b "&a;&a;&a;&a;&a;&a;">]>'):gsub("Lyre Q", "Lyre &lu;&b;")
    local fixture = bring("entite.qxf", entity)
    T.check("LUM-261 une entité n'est jamais développée", not fixture or not fixture.model:find("SECRET", 1, true) and not fixture.model:find("aaaaaaaaaa", 1, true), fixture and fixture.model)

    -- Un nom de chemin dans l'archive, dans la fiche ou dans un modèle ne sort jamais du dossier.
    local slip = gdtf("..\\..\\..\\evade"):gsub('File="base"', 'File="../../../evade"')
    fixture = bring("evade.gdtf", zip { { "../../../evade.txt", "x" }, { "description.xml", slip }, { "models/gltf/../../../evade.glb", box(1, 1, 1) } })
    local out                                   -- de un à trois niveaux au-dessus des fiches, là où ces noms arriveraient
    for _, up in ipairs { OWN .. "/..", OWN .. "/../..", OWN .. "/../../..", WORK .. "/..", USER } do
        for _, kind in ipairs { "txt", "glb", "mesh", "json" } do if read(up .. "/evade." .. kind) then out = up .. "/evade." .. kind end end
    end
    T.check("LUM-262 aucun fichier hors du dossier", not out, out)
    T.check("LUM-262 le nom de la fiche est sans danger", not fixture or fixture.id:match("^[%w%-]+/[%w%-]+$"), fixture and fixture.id)

    -- Des formes qui s'appellent en rond, des nombres impossibles : la lecture finit.
    local ring = [[<GDTF DataVersion="1.2"><FixtureType Name="Ronde" Manufacturer="Essai GDTF"><Geometries><Geometry Name="A"><GeometryReference Name="r1" Geometry="A"/><GeometryReference Name="r2" Geometry="A"/><Beam Name="B" BeamAngle="1e40" BeamRadius="-5" LuminousFlux="nan"/></Geometry></Geometries>
        <DMXModes><DMXMode Name="M" Geometry="A"><DMXChannels><DMXChannel DMXBreak="1" Geometry="B" Offset="1"><LogicalChannel Attribute="Dimmer"><ChannelFunction Attribute="Dimmer" DMXFrom="0/1"/></LogicalChannel></DMXChannel></DMXChannels></DMXMode></DMXModes></FixtureType></GDTF>]]
    local from = dbg.steady()
    fixture, why = bring("ronde.gdtf", zip { { "description.xml", ring } })
    T.check("LUM-263 des formes en rond n'arrêtent rien", dbg.steady() - from < 2, dbg.steady() - from)
    T.check("LUM-263 et leurs nombres sont bornés", not fixture or fixture.beam.angle[2] <= 180 and fixture.beam.lumens <= 300000 and fixture.beam.lens > 0, tostring(why))
    -- Un modèle 3D qui nomme un autre fichier du PC : rien n'est ouvert, la lampe garde un corps de la maison.
    local lure = '{"asset":{"version":"2.0"},"buffers":[{"uri":"../secret.txt","byteLength":9}],"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0}],"meshes":[{"primitives":[{"attributes":{"POSITION":0}}]}],"bufferViews":[{"buffer":0,"byteLength":9}],"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"}]}'
    fixture = bring("leurre.gdtf", zip { { "description.xml", gdtf("Leurre") }, { "models/gltf/base.glb", lure }, { "models/gltf/yoke.glb", "glTF" }, { "models/gltf/head.glb", ("x"):rep(500) } })
    T.equal("LUM-264 modèle 3D illisible : corps de la maison", fixture and fixture.body.head, "stage_wash_head_head.mesh")

    -- Mille octets changés au hasard : une faute claire ou une fiche valable, jamais un arrêt.
    math.randomseed(39)
    local survived = 0
    for round = 1, 60 do
        for _, one in ipairs { { "hasard.json", OFL }, { "hasard.qxf", QXF }, { "hasard.gdtf", zip { { "description.xml", gdtf("Hasard") } } } } do
            local bytes = { one[2]:byte(1, 200) }
            local text = one[2]
            for _ = 1, 6 do
                local at = math.random(#text)
                text = text:sub(1, at - 1) .. string.char(math.random(0, 255)) .. text:sub(at + 1)
            end
            local result, fault = lib.convert(write(one[1], text))
            if result or fault and #fault > 0 then survived = survived + 1 end
        end
        if round % 10 == 0 then T.wait(1) end
    end
    T.equal("LUM-265 fichiers abîmés au hasard", survived, 180)
    T.check("LUM-265 rien de tout cela n'a encombré la bibliothèque", #lib.list() - before <= 5, #lib.list() - before)
end

return function()
    lib = bbfx.fixtures
    if not T.check("LUM-199 bbfx.fixtures", lib ~= nil and dbg.user_dir_overridden(), "absent, ou BBFX_USER_DIR n'est pas réglé") then return end
    T.make_folder(WORK)
    T.parts({
        { "house", house }, { "catalogue", catalogue, timed = true }, { "searching", searching }, { "format", format }, { "importing", importing }, { "meaning", meaning }, { "storing", storing, timed = true },
        { "arriving", arriving, timed = true }, { "hostile", hostile },
        { "times", times, timed = true },
    })()
end
