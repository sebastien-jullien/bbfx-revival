-- v390_tape.lua — garder un show de console et le revoir sans elle : mêmes octets, mêmes images, saut, boucle, export,
-- fichiers abîmés, coût (LUM-800 à LUM-849).
--
-- La console est tests/fake_dmx.py, à 127.0.0.3 ; rien ne sort de ce PC. Les fichiers sont relus ici par un second lecteur,
-- écrit d'après la description du format (src/light/DmxTape.h) et sans rien reprendre du code de BBFx.

local T = require "tests.harness"

local D, L = dbg.dmx, nil
local BOX, PORT = "127.0.0.3", tonumber(os.getenv("BBFX_DMX_PORT") or "") or 47600
local REPORT = T.tmp("console.lua")
local SCRIPT = os.getenv("BBFX_FAKE_DMX") or (os.getenv("BBFX_REPO") or "../../..") .. "/tests/fake_dmx.py"

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(2)
end
local function seconds(count) local over = dbg.steady() + count; while dbg.steady() < over do T.wait(1) end end
local function out(name, port) return dbg.get(name, port) end
local function pace() return dbg.get("time", "bpm") / 60 end           -- battements par seconde

-- ── La console ──────────────────────────────────────────────────────────────

local running, made = false, {}
local function tell(words) return D.push(BOX, PORT, "BBFX " .. words, true) end
local function start(id)
    if not running then
        os.remove(REPORT)
        local words = string.format('-B "%s" %d %d "%s"', SCRIPT, PORT, PORT + 1, REPORT)
        if T.linux then os.execute("python3 " .. words .. " > /dev/null 2>&1 &") else os.execute('start "" /b python ' .. words .. " > nul 2>&1") end
        running = T.wait_until(function() tell("report 0"); T.wait(6); return io.open(REPORT, "r") ~= nil end, 900)
    end
    return T.check(id .. " la console d'essai répond", running)
end
--- La valeur d'un canal de `BBFX show`, au pas k.
local function sent(k, universe, channel) return (7 * k + 31 * universe + 3 * channel) % 256 end
local function shown(k, universe)
    local values = {}
    for c = 1, 512 do values[c] = sent(k, universe, c) end
    return string.char(table.unpack(values))
end

--- Enregistre pendant que `play` joue ; rend l'état final.
local function record(id, play)
    T.check(id .. " l'enregistrement part", D.record())
    T.wait(20)                          -- le port s'ouvre
    play()
    D.record(false)
    T.wait_until(function() local step = D.recording().step; return step ~= "finishing" and step ~= "recording" end, 600)
    local state = D.recording()
    made[#made + 1] = state.file
    return state
end
local function show(protocol, first, count, frames, hold)
    tell(string.format("show %s 127.0.0.4 127.0.0.1 %d %d %d %d", protocol, first, count, frames, hold or 1))
    seconds(frames * 0.025 + 0.5)
    local count, since = D.recording().changes, dbg.steady()        -- sur un PC chargé, la console prend du retard
    while dbg.steady() < since + 0.5 do
        T.wait(1)
        if D.recording().changes ~= count then count, since = D.recording().changes, dbg.steady() end
    end
end
--- Les sources Art-Net d'avant sont oubliées dix secondes après leur dernière trame.
local function hush(universe) return T.wait_until(function() return L.received("artnet", universe) == nil end, 1500) end

-- ── Un second lecteur ───────────────────────────────────────────────────────

local CRC = {}
for i = 0, 255 do
    local c = i
    for _ = 1, 8 do c = c & 1 == 1 and 0xEDB88320 ~ (c >> 1) or c >> 1 end
    CRC[i] = c
end
local function crc(bytes)
    local c = 0xFFFFFFFF
    for i = 1, #bytes do c = CRC[(c ~ bytes:byte(i)) & 255] ~ (c >> 8) end
    return c ~ 0xFFFFFFFF
end
local function number(value)
    local bytes = ""
    while value > 127 do bytes, value = bytes .. string.char(value & 127 | 128), value >> 7 end
    return bytes .. string.char(value)
end
--- Un fichier fini, à partir du corps : le moment où il commence, puis ses entrées.
local function tape(body, last)
    body = body .. number(last or 0) .. "\0"
    return "BBFXDMX1\1" .. body .. string.pack("<I4", crc(body))
end

local function bytes_of(path) local file = assert(io.open(path, "rb")); local all = file:read("a"); file:close(); return all end
local function keep(name, content)
    local path = T.tmp(name .. ".bbfx-dmx")
    local file = assert(io.open(path, "wb")); file:write(content); file:close()
    made[#made + 1] = path
    return path
end

--- { from, seconds, whole, [page] = { { at, octets ou nil }, … } } ; une page est son numéro dans le fichier.
local function reading(path)
    local all = bytes_of(path)
    local at, found, elapsed, live = 10, { pages = {} }, 0, {}
    local function next_number()
        local value, shift = 0, 0
        while true do
            local byte = all:byte(at)
            at = at + 1
            value, shift = value | (byte & 127) << shift, shift + 7
            if byte < 128 then return value end
        end
    end
    found.finished = all:sub(1, 9) == "BBFXDMX1\1"
    found.from = next_number() / 1e6
    while true do
        elapsed = elapsed + next_number()
        local page = next_number()
        if page == 0 then break end
        local runs, values = next_number(), live[page] or ("\0"):rep(512)
        local channel = 1
        for _ = 2, runs do
            channel = channel + next_number()
            local length = next_number()
            values = values:sub(1, channel - 1) .. all:sub(at, at + length - 1) .. values:sub(channel + length)
            at, channel = at + length, channel + length
        end
        live[page] = values
        local list = found.pages[page] or {}
        found.pages[page] = list
        list[#list + 1] = { elapsed / 1e6, runs > 0 and values or nil }
    end
    found.seconds = elapsed / 1e6
    found.whole = found.finished and string.unpack("<I4", all, at) == crc(all:sub(10, at - 1)) and #all == at + 3
    return found
end
local function page_of(sacn, universe) return universe * 2 + 1 + (sacn and 1 or 0) end
--- Ce que la page disait à cet instant.
local function at(list, moment)
    local values
    for _, one in ipairs(list) do if one[1] <= moment then values = one[2] else break end end
    return values
end
local function received(protocol, universe)
    local values = L.received(protocol, universe)
    return values and string.char(table.unpack(values)) or nil
end

-- ── Parties ─────────────────────────────────────────────────────────────────

local function fresh()
    L.allow(false)
    dbg.new()
    T.wait(4)
    L.desk { master = 1, blackout = false, frozen = false, flash = false, limit = 0, located = "", lamp = -1 }
    L.routes {}
    T.wait(4)
end
local function load(name, file, values)
    add("DmxTapeNode", name, { file = file })
    set(name, values)
    T.wait_until(function() return out(name, "length") > 0 or dbg.node_error(name) ~= "" end, 600)
end

--- Quatre univers Art-Net pendant 120 trames, un pas par trame ; gardé une fois pour toutes les parties.
local FIRST
local function first(id)
    if not FIRST and start(id) then FIRST = record(id, function() show("artnet", 1, 4, 120) end).file end
    return FIRST ~= nil
end

--- Ce qui est dans le fichier est ce que la console a envoyé, trame par trame.
local function kept()
    fresh()
    if not first("LUM-800") then return end
    local state = D.recording()
    if not T.equal("LUM-800 un fichier est gardé", state.step, "kept") then return print(state.error) end
    T.check("LUM-801 avec les prises, dans les documents", state.file:gsub("\\", "/"):find("/documents/recordings/BBFx_[%d_%-]+%.bbfx%-dmx$") ~= nil, state.file)
    T.check("LUM-801 le brouillon n'y est plus", not io.open((state.file:gsub("%.bbfx%-dmx$", ".part.bbfx-dmx"))))
    T.equal("LUM-802 univers entendus", state.universes, 4)
    local read, wrong, late = reading(state.file), nil, 0
    T.check("LUM-803 fini, et son contrôle est juste", read.whole)
    for universe = 1, 4 do
        local list = read.pages[page_of(false, universe)] or {}
        T.equal("LUM-804 univers " .. universe .. " : les 120 trames y sont", #list, 120)
        for i, one in ipairs(list) do
            if one[2] ~= shown(i - 1, universe) then wrong = wrong or string.format("univers %d, trame %d", universe, i) end
            late = math.max(late, math.abs(one[1] - list[1][1] - (i - 1) * 0.025))
        end
        T.check("LUM-802 univers " .. universe .. " : la durée va plus loin que lui", state.seconds > list[#list][1], state.seconds)
    end
    T.check("LUM-804 octet par octet, dans l'ordre", not wrong, wrong)
    T.check("LUM-805 à leur heure", late < 0.1, late)
end

--- Le rejeu donne les mêmes octets, où qu'on aille, réseau coupé.
local function same_bytes()
    fresh()
    if not first("LUM-810") then return end
    D.reach("off")
    local read = reading(FIRST)
    load("bande", FIRST, { start = 0 })
    T.equal("LUM-810 aucune erreur, réseau coupé", dbg.node_error("bande"), "")
    T.near("LUM-810 sa longueur", out("bande", "length"), read.seconds, 0.001)
    add("DmxInputNode", "prise", { protocol = "artnet", universe = 3, channel = 10, count = 2 })
    local first = read.pages[page_of(false, 3)][1][1]
    local places = { 0.2, 1.1, 2.6, 1.1, 0.05, 2.9, 0.7 }
    local wrong, off
    for _, moment in ipairs(places) do
        dbg.replay((first + moment) * pace())
        T.frames(3)
        local place = out("bande", "position")
        if math.abs(place - first - moment) > 0.15 then off = string.format("%.3f / %.3f", place, first + moment) end
        for universe = 1, 4 do
            if received("artnet", universe) ~= at(read.pages[page_of(false, universe)], place + 1e-6) then wrong = wrong or universe .. " à " .. moment end
        end
        local wanted = at(read.pages[page_of(false, 3)], place + 1e-6)
        if math.abs(out("prise", "ch1") - wanted:byte(10) / 255) > 0.002 then wrong = wrong or "nœud à " .. moment end
    end
    T.check("LUM-811 la place suit le temps du projet, en avant comme en arrière", not off, off)
    T.check("LUM-812 mêmes octets que la console, nœud d'entrée compris", not wrong, wrong)
    T.check("LUM-813 relié, sans erreur, réseau coupé", out("prise", "connected") == 1 and dbg.node_error("prise") == "", dbg.node_error("prise"))
    local seen
    for _, one in ipairs(L.sources()) do if one.universe == 3 then seen = one.name end end
    T.equal("LUM-813 la source se nomme", seen, "bande")
    -- Image après image, sans saut : rien ne manque et rien ne vient deux fois.
    dbg.replay(0); T.frames(2)
    local bad
    for _ = 1, 100 do
        T.frames(1)
        if received("artnet", 2) ~= at(read.pages[page_of(false, 2)], out("bande", "position") + 1e-6) then bad = bad or out("bande", "position") end
    end
    T.check("LUM-814 et à chaque image d'une lecture suivie", not bad, bad)
    dbg.replay()
    D.reach("local")
end

--- Départ, décalage, boucle, fin.
local function places()
    fresh()
    if not first("LUM-815") then return end
    hush(1)
    local length = reading(FIRST).seconds
    load("bande", FIRST, { start = 2 })
    local beat = pace()
    local function place(moment) dbg.replay(moment * beat); T.frames(2); return out("bande", "playing") == 1 and out("bande", "position") or nil end
    local function near(got, wanted) return got and math.abs(got - wanted) < 0.1 end
    T.check("LUM-815 rien avant le départ", place(1) == nil)
    T.check("LUM-815 et personne n'envoie", L.received("artnet", 1) == nil)
    T.check("LUM-816 départ à deux secondes", near(place(3), 1), place(3))
    T.check("LUM-816 rien après la fin", place(2.2 + length) == nil)
    set("bande", { offset = 1.5 })
    T.check("LUM-817 le début est sauté", near(place(3), 2.5), place(3))
    set("bande", { offset = -0.5 })
    T.check("LUM-817 un décalage négatif attend d'abord", place(2.2) == nil and near(place(3), 0.5), place(3))
    set("bande", { offset = 1, loop = true }); T.wait(2)
    T.check("LUM-818 en boucle, depuis son décalage", near(place(2 + length - 1 + 0.6), 1.6), place(2 + length - 1 + 0.6))
    T.check("LUM-818 et encore", near(place(2 + 2 * (length - 1) + 0.6), 1.6), place(2 + 2 * (length - 1) + 0.6))
    dbg.set("bande", "enabled", 0); T.wait(3)
    T.check("LUM-819 éteint, il rend le réseau", out("bande", "playing") == 0 and L.received("artnet", 1) == nil)
    dbg.replay()
end

--- Une source qui finit, une autre qu'on n'a pas demandée mais qui s'annonce.
local function streaming()
    if not start("LUM-820") then return end
    fresh()
    hush(1)                             -- ce qui parle déjà serait gardé aussi
    local me = { cid = "0102030405060708090a0b0c0d0e0f10", name = "Annonce" }
    local state = record("LUM-820", function()
        for _, packet in ipairs(D.sacn_discovery(me, { 40, 41 })) do D.push("127.0.0.1", PORT + 1, packet) end
        T.wait(20)
        tell("play sacn 127.0.0.5 127.0.0.1 40 100 0.8 200,100 end")
        show("sacn", 41, 1, 60)
    end)
    T.equal("LUM-820 les univers annoncés sont suivis", state.universes, 2)
    local read = reading(state.file)
    local ended = read.pages[page_of(true, 40)] or {}
    T.check("LUM-821 la fin du flux est gardée", #ended == 2 and ended[1][2]:sub(1, 3) == "\200\100\0" and ended[2][2] == nil, #ended)
    T.equal("LUM-821 l'autre continue", #(read.pages[page_of(true, 41)] or {}), 60)
    load("bande", state.file, { start = 0 })
    add("DmxInputNode", "prise", { protocol = "sacn", universe = 40, count = 1, when_lost = "zero" })
    local beat = pace()
    dbg.replay((ended[1][1] + 0.3) * beat); T.frames(3)
    T.near("LUM-822 rejouée, elle parle", out("prise", "ch1"), 200 / 255, 0.002)
    dbg.replay((ended[2][1] + 0.3) * beat); T.frames(3)
    T.check("LUM-822 puis se tait", out("prise", "ch1") == 0 and out("prise", "connected") == 0, out("prise", "ch1"))
    dbg.replay()
end

--- Même image avec la console et sans elle ; deux exports identiques.
local LAMPS = '{"maker":"Essai","model":"rampe_bande","kind":"bar","size":[1,0.1,0.1],"cells":{"columns":8,"rows":1,"step":[0.12,0.1]},"modes":[{"channels":[{"each_cell":["red","green","blue"]}]}]}'
local function images()
    if not start("LUM-825") then return end
    fresh()
    L.routes { { universe = 1, protocol = "artnet", address = "", remote = 1, enabled = false } }      -- la console de cet essai joue l'Art-Net 1
    local folder = (os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/") .. "/documents/fixtures/essai"
    T.make_folder(folder)
    local file = assert(io.open(folder .. "/rampe_bande.json", "wb")); file:write(LAMPS); file:close()
    add("FixtureNode", "rampes", { profile = "essai/rampe_bande", count = 6, universe = 1, channel = 1, source = "network", spacing = 1.4 })
    local beat = pace()
    local function picture(name)
        dbg.replay(4 * beat); T.frames(4)
        local path = T.tmp(name .. ".png")
        dbg.screenshot(path); T.frames(2)
        local bytes = bytes_of(path)
        os.remove(path)
        return bytes
    end
    local dark = picture("noir")
    local live, values = {}, {}
    local state = record("LUM-825", function()
        tell("show artnet 127.0.0.4 127.0.0.1 1 1 4000 0")
        for k = 0, 2 do
            T.wait_until(function() return received("artnet", 1) == shown(k, 1) end, 600)
            live[k], values[k] = picture("direct" .. k), received("artnet", 1)
            dbg.replay(); seconds(0.5)
            tell("next")
        end
    end)
    T.check("LUM-825 trois pas de la console, trois images différentes", live[0] ~= dark and live[0] ~= live[1] and live[1] ~= live[2])
    T.check("LUM-825 ce que la console disait à chacune", values[0] == shown(0, 1) and values[1] == shown(1, 1) and values[2] == shown(2, 1))
    tell("stop"); running = false
    hush(1)
    T.check("LUM-826 la console partie, tout est éteint", picture("apres") == dark)
    D.reach("off")
    local steps = reading(state.file).pages[page_of(false, 1)]
    load("bande", state.file, { start = 0 })
    for k = 0, 2 do
        set("bande", { offset = steps[k + 1][1] + 0.1 - 4 })
        T.check("LUM-827 pas " .. k .. " : même image, au point près, console absente et réseau coupé", picture("rejoue" .. k) == live[k])
    end
    -- L'export : au fil du morceau, deux fois.
    set("bande", { offset = 0 })
    local function export(name)
        local place = T.tmp(name)
        T.make_folder(place)
        T.check("LUM-828 l'export part", dbg.export_part { target = place, width = 320, height = 180, fps = 10, from = 0, to = 4.5 * beat }, dbg.export_error())
        T.wait(3)
        T.wait_until(function() return not dbg.exporting() end, 6000)
        local all, distinct, names = {}, {}, T.names_in(place)
        table.sort(names)
        for i, one in ipairs(names) do all[i] = bytes_of(place .. "/" .. one); distinct[all[i]] = true end
        T.remove_folder(place)
        local count = 0
        for _ in pairs(distinct) do count = count + 1 end
        return all, count
    end
    local first, seen = export("bande_un")
    local second = export("bande_deux")
    local differ
    for i = 1, math.max(#first, #second) do if first[i] ~= second[i] then differ = differ or i end end
    T.check("LUM-828 l'export suit l'enregistrement", #first >= 40 and seen >= 3, #first .. " images, " .. seen .. " différentes")
    T.check("LUM-829 deux exports, les mêmes fichiers", not differ, differ)
    T.check("LUM-829 pendant que la console se tait", dbg.node_error("bande") == "" and dbg.node_error("rampes") == "", dbg.node_error("rampes"))
    D.reach("local")
    os.remove(folder .. "/rampe_bande.json")
end

--- Le morceau conduit, quand il y en a un.
local function music()
    fresh()
    if not first("LUM-830") then return end
    dbg.music_load("resources/pack/music/regie.ogg")
    T.wait_until(function() return dbg.music_info().analyzed end, 900)
    load("bande", FIRST, { start = 10 })
    dbg.seek(0); T.wait(3)
    local beats, moment = 0, nil
    for beat = 16, 40, 0.5 do                       -- le battement qui tombe vers la onzième seconde
        dbg.replay(beat); T.frames(2)
        if out("bande", "playing") == 1 then beats, moment = beat, out("bande", "position"); break end
    end
    T.check("LUM-830 il part quand le morceau y arrive", moment and moment < 0.6, moment)
    dbg.replay(beats + 4); T.frames(2)
    local tempo = out("time", "bpm")
    T.near("LUM-830 puis suit ses battements", out("bande", "position") - (moment or 0), 4 * 60 / tempo, 0.06)
    dbg.replay()
end

--- Rien ne repart vers les lampes.
local function silent()
    fresh()
    if not first("LUM-832") or not start("LUM-832") then return end
    L.routes { { universe = 1, protocol = "artnet", address = BOX, remote = 9, enabled = true } }
    tell("reset")
    load("bande", FIRST, { start = 0 })
    hush(1)
    local begun = reading(FIRST).pages[page_of(false, 1)][1][1]      -- sur un PC chargé, la console commence tard : avant elle, c'est un silence
    dbg.seek(pace() * (begun + 0.5))    -- l'enregistrement ne dure que quelques secondes
    L.allow(true)
    T.wait(10)
    local before = D.packets()
    local heard, over = false, dbg.steady() + 1
    while dbg.steady() < over do T.wait(1); heard = heard or L.received("artnet", 1) ~= nil end
    T.check("LUM-832 il joue", heard, string.format("à %.2f s, première trame à %.2f", out("bande", "position"), begun))
    T.equal("LUM-832 envoi permis, rien ne part de lui-même", D.packets(), before)
    -- Le même univers envoyé par la scène n'emporte que ce que la scène y écrit.
    add("DmxOutputNode", "sortie", { universe = 1, channel = 10, count = 1 }); dbg.set("sortie", "ch1", 0.5)
    seconds(0.3)                        -- la valeur d'avant part encore jusqu'à l'image suivante
    tell("reset")
    local flow, others
    T.wait_until(function()             -- les premiers paquets d'un chemin neuf peuvent se perdre
        tell("report 1"); T.wait(10)
        local ok, read = pcall(dofile, REPORT)
        flow = ok and type(read) == "table" and read.flows["artnet:9"]
        return flow and flow.count >= 20
    end, 600)
    others = 0
    for i, value in ipairs(flow and flow.values or {}) do if i ~= 10 then others = others + value end end
    T.check("LUM-833 un univers partagé ne porte que ce que la scène y écrit", flow and flow.values[10] == 128 and others == 0 and flow.distinct == 1,
        flow and string.format("canal 10 à %s, %s ailleurs, %s trames différentes", flow.values[10], others, flow.distinct) or "rien reçu")
    L.allow(false)
end

--- Gardé avec le projet, et prêt dès son ouverture.
local function project()
    fresh()
    if not first("LUM-839") then return end
    load("bande", FIRST, { start = 3, offset = 0.25, loop = true })
    local path = T.tmp("enregistrement.bbfx-project")
    dbg.save(path)
    local file = assert(io.open(path, "rb"))
    local media = bbfx.json.decode(file:read("a")).media
    file:close()
    T.equal("LUM-839 le projet cite l'enregistrement parmi ses fichiers", media.recordings and media.recordings[1], FIRST)
    dbg.new(); T.wait(3)
    dbg.load(path); T.wait(4)
    os.remove(path)
    T.check("LUM-839 rouvert, il est prêt et réglé de même", T.exists("bande") and out("bande", "length") > 0 and out("bande", "start") == 3 and out("bande", "offset") == 0.25
        and dbg.get_param("bande", "loop") == true, dbg.node_error("bande"))
end

--- Un fichier abîmé est refusé, avec la raison.
local function damaged()
    local tr = dbg.tr
    local DAMAGED, OTHER, NEWER, EMPTY = tr("This recording is damaged."), tr("This is not a DMX recording."), tr("This recording was made by a newer version of BBFx."), tr("This recording is empty.")
    local entry = number(1000) .. number(3) .. number(2) .. number(0) .. number(3) .. "\1\2\3"
    local good = tape(number(0) .. entry, 500)
    local cases = {
        { "bon", good, "" },
        { "vide", "", OTHER }, { "texte", "Bonjour, ceci n'est pas un enregistrement", OTHER }, { "suite", "BBFXDMX2" .. good:sub(9), NEWER },
        { "sans rien", tape(number(0)), EMPTY }, { "coupé", good:sub(1, -3), DAMAGED }, { "coupé plus tôt", good:sub(1, 16), DAMAGED },
        { "trop long", good .. "x", DAMAGED }, { "retouché", good:sub(1, -8) .. "\9" .. good:sub(-6), DAMAGED },
        { "canal 600", tape(number(0) .. number(0) .. number(3) .. number(2) .. number(510) .. number(3) .. "abc"), DAMAGED },
        { "plage immense", tape(number(0) .. number(0) .. number(3) .. number(2) .. number(0) .. number(1 << 40) .. "abc"), DAMAGED },
        { "plage vide", tape(number(0) .. number(0) .. number(3) .. number(2) .. number(0) .. number(0)), DAMAGED },
        { "univers immense", tape(number(0) .. number(0) .. number(1 << 30) .. number(1)), DAMAGED },
        { "nombre sans fin", tape(number(0) .. ("\255"):rep(40)), DAMAGED },
        { "durée absurde", tape(number(0) .. number(1 << 45) .. entry), DAMAGED },
        -- L'heure du show, sur une installation qui tourne depuis une semaine, un mois ou un an.
        { "commencé après huit jours", tape(number(8 * 86400000000) .. entry), "" }, { "commencé après un an", tape(number(1 << 45) .. entry), "" },
    }
    local many = {}
    for page = 1, 1100 do many[page] = number(0) .. number(page) .. number(1) end
    cases[#cases + 1] = { "mille cent univers", tape(number(0) .. table.concat(many)), DAMAGED }
    for _, one in ipairs(cases) do T.equal("LUM-835 " .. one[1], D.tape(keep("abime", one[2])).error, one[3]) end
    T.equal("LUM-835 absent", D.tape(T.tmp("nulle_part.bbfx-dmx")).error, tr("The file cannot be opened."))

    -- En cours d'écriture quand le PC s'est arrêté : tout ce qui est entier se joue.
    local open = "BBFXDMX1\0" .. number(0) .. entry .. entry .. entry
    local half = D.tape(keep("abime", open:sub(1, -3)))
    T.check("LUM-836 un fichier laissé en cours se joue jusqu'à sa dernière entrée", half.error == "" and math.abs(half.seconds - 0.002) < 1e-6, half.error .. tostring(half.seconds))

    -- N'importe quels octets : lus ou refusés, jamais un arrêt.
    math.randomseed(390)
    local whole = FIRST and bytes_of(FIRST):sub(10, 6000) or (entry):rep(200)
    local opened, refused = 0, 0
    for _ = 1, 400 do
        local bytes = { whole:byte(1, math.random(20, 3000)) }
        for _ = 1, math.random(1, 12) do bytes[math.random(#bytes)] = math.random(0, 255) end
        local parts = {}
        for i = 1, #bytes, 200 do parts[#parts + 1] = string.char(table.unpack(bytes, i, math.min(i + 199, #bytes))) end
        if D.tape(keep("abime", "BBFXDMX1\0" .. table.concat(parts))).error == "" then opened = opened + 1 else refused = refused + 1 end
    end
    T.check("LUM-837 quatre cents fichiers faussés au hasard, sans arrêt", opened + refused == 400 and opened > 0 and refused > 0, opened .. " lus, " .. refused .. " refusés")

    fresh()
    load("bande", keep("abime", good:sub(1, -3)))
    T.equal("LUM-838 le nœud dit la raison", dbg.node_error("bande"), DAMAGED)
    set("bande", { file = keep("repare", good) })
    T.wait_until(function() return out("bande", "length") > 0 end, 300)
    T.equal("LUM-838 et repart avec un bon fichier", dbg.node_error("bande"), "")
end

--- Trente-deux univers, quarante trames par seconde.
local function heavy()
    if not start("LUM-840") then return end
    fresh()
    seconds(1)
    local before, images, from = 0, 0, 0
    local state = record("LUM-840", function()
        tell("show artnet 127.0.0.4 127.0.0.1 1 32 400 1")
        T.wait_until(function() return D.recording().universes == 32 end, 300)
        before, from = D.recording().cost, dbg.steady()
        while dbg.steady() < from + 8 do T.wait(1); images = images + 1 end
        before = (D.recording().cost - before) / images
        seconds(2.5)
    end)
    T.equal("LUM-840 trente-deux univers", state.universes, 32)
    T.equal("LUM-840 aucune trame perdue en dix secondes", state.changes, 32 * 400)
    print(string.format("  à l'enregistrement : %.3f ms par image, %.1f images par seconde ; %.1f Mo en dix secondes, tous les canaux en mouvement", before, images / 8, state.bytes / 1e6))
    T.timed("LUM-841 enregistrer coûte moins de 0,3 ms par image", before < 0.3, string.format("%.3f ms", before))
    load("bande", state.file, { start = 0 })
    dbg.seek(1); T.wait(5)
    local sum, count, worst = 0, 0, 0
    for _ = 1, 240 do
        T.wait(1)
        if out("bande", "playing") == 1 then local cost = D.replay_cost(); sum, count, worst = sum + cost, count + 1, math.max(worst, cost) end
    end
    print(string.format("  au rejeu : %.3f ms par image, %.3f au plus, sur %d images", sum / math.max(count, 1), worst, count))
    T.timed("LUM-842 rejouer coûte moins de 0,3 ms par image", count > 200 and sum / count < 0.3, string.format("%.3f ms sur %d images", sum / math.max(count, 1), count))
    -- Un saut au hasard repart d'un état gardé, pas du début.
    local longest = 0
    for _, second in ipairs { 9, 0.5, 8, 2, 9.5, 5 } do dbg.replay(second * pace()); T.frames(1); longest = math.max(longest, D.replay_cost()) end
    dbg.replay()
    T.timed("LUM-843 un saut ne se voit pas", longest < 4, string.format("%.3f ms", longest))
end

local suite = T.parts {
    { "Garder", kept },
    { "Mêmes octets", same_bytes },
    { "Départ et boucle", places },
    { "Une source qui finit", streaming },
    { "Mêmes images", images },
    { "Avec un morceau", music },
    { "Rien ne repart", silent },
    { "Dans un projet", project },
    { "Fichiers abîmés", damaged },
    { "Trente-deux univers", heavy, timed = true },
}

return function()
    L = dbg.light
    local reach, port, routes = D.reach(), D.port(), L.routes()
    D.reach("local"); D.port(PORT)
    suite()
    L.allow(false)
    dbg.new(); T.wait(10)
    L.desk { limit = 4 }
    L.routes(routes)
    if running then tell("stop") end
    os.remove(REPORT)
    for _, file in ipairs(made) do os.remove(file) end
    D.port(port); if reach == "off" then D.reach("off") end
end
