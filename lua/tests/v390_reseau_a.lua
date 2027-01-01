-- v390_reseau_a.lua — défauts d'avant la 3.9 corrigés dans ce qui arrive du dehors : messages OSC, horloge MIDI, PC déjà
-- acceptés (FIX-3000 à FIX-3049).

local T = require "tests.harness"

local PORT, OWN, HELD = 9133, 9134, 9135
local TO = "127.0.0.1:" .. PORT

local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end

-- ── OSC ─────────────────────────────────────────────────────────────────────

local function padded(text) return text .. ("\0"):rep(4 - #text % 4) end
--- Un paquet OSC écrit octet par octet : adresse, genres, puis les valeurs déjà mises en forme.
local function raw(address, kinds, ...) dbg.osc_send_raw(PORT, padded(address) .. padded("," .. kinds) .. table.concat({ ... })) end
local function float(value) return string.pack(">f", value) end

--- Appelle `send`, attend le message sur ce motif et rend son adresse et ses valeurs.
local function hear(pattern, send)
    local got
    local handle = bbfx.osc.on(pattern, function(address, ...) got = got or { address = address, n = select("#", ...), ... } end)
    send()
    T.wait_until(function() return got end, 300)
    bbfx.osc.off(handle)
    return got or { n = -1 }
end

local function kinds()
    dbg.new(); T.wait(4)
    T.check("FIX-3000 le port d'essai s'ouvre", bbfx.osc.listen(PORT))
    local got = hear("/essai/double", function() raw("/essai/double", "dff", string.pack(">d", 0.25), float(0.5), float(0.75)) end)
    T.equal("FIX-3001 un nombre à double précision ne décale pas la suite", table.concat(got, " "), "0.25 0.5 0.75")
    got = hear("/essai/long", function() raw("/essai/long", "hi", string.pack(">i8", 1 << 40), string.pack(">i4", 7)) end)
    T.equal("FIX-3002 un nombre trop long s'arrête au plus grand, le suivant est juste", table.concat(got, " "), "2147483647 7")
    got = hear("/essai/vrai", function() raw("/essai/vrai", "TFf", float(0.5)) end)
    T.equal("FIX-3003 vrai et faux comptent pour 1 et 0", table.concat(got, " "), "1 0 0.5")
    got = hear("/essai/bloc", function() raw("/essai/bloc", "bf", string.pack(">I4", 3), "abc\0", float(0.5)) end)
    T.check("FIX-3004 un bloc est sauté, la valeur d'après est juste", got.n == 2 and got[1] == "" and got[2] == 0.5, table.concat(got, " "))
    got = hear("/essai/faux", function() raw("/essai/faux", "bf", string.pack(">I4", 0xFFFFFFFF), float(0.5)) end)
    T.equal("FIX-3005 un bloc plus long que le paquet arrête la lecture", got.n, 0)
    got = hear("/essai/inconnu", function() raw("/essai/inconnu", "fxf", float(0.25), float(0.5)) end)
    T.equal("FIX-3006 un genre inconnu aussi : ce qui le précède reste", table.concat(got, " "), "0.25")

    add("OscInputNode", "osc", { port = tostring(PORT) })
    bbfx.osc.send(TO, "/bbfx/stop")
    T.check("FIX-3007 la lecture est arrêtée", T.wait_until(function() return dbg.show_state().paused end))
    bbfx.osc.send(TO, "/bbfx/essai", 0.5)
    T.wait_until(function() return dbg.get("osc", "value1") == 0.5 end)
    raw("/bbfx/play", "F")
    T.check("FIX-3008 « faux » arrive comme un 0", T.wait_until(function() return dbg.get("osc", "value1") == 0 end))
    T.check("FIX-3009 et ne lance pas la lecture", dbg.show_state().paused)
    raw("/bbfx/play", "T")
    T.check("FIX-3010 « vrai » la lance", T.wait_until(function() return not dbg.show_state().paused end))
end

local function long()
    bbfx.osc.listen(PORT)
    local addresses = {}
    for i = 1, 300 do addresses[i] = "/essai/canal/" .. i end
    dbg.osc_send_group(PORT, addresses, 0.5)
    T.check("FIX-3011 un groupe de 300 canaux arrive", T.wait_until(function() return bbfx.osc.get("/essai/canal/300") == 0.5 end))
    T.equal("FIX-3012 du premier au dernier", bbfx.osc.get("/essai/canal/1"), 0.5)
end

local function patterns()
    bbfx.osc.listen(PORT)
    local got = hear("/xy*", function() bbfx.osc.send(TO, "/xy1", 0.25, 0.75, "bleu") end)
    T.equal("FIX-3013 la fonction reçoit l'adresse", got.address, "/xy1")
    T.equal("FIX-3014 puis toutes les valeurs", table.concat(got, " "), "0.25 0.75 bleu")
    local wide, narrow, one, all = 0, 0, 0, 0
    local handles = {
        bbfx.osc.on("/a*", function() wide = wide + 1 end),
        bbfx.osc.on("/a/*", function() narrow = narrow + 1 end),
        bbfx.osc.on("/a/fader?", function() one = one + 1 end),
        bbfx.osc.on("/a/fader12", function() all = all + 1 end),
    }
    bbfx.osc.send(TO, "/a/fader3", 1.0); bbfx.osc.send(TO, "/a/fader12", 1.0)
    T.wait_until(function() return all > 0 end); T.wait(3)
    T.equal("FIX-3015 l'étoile ne passe pas un « / »", wide, 0)
    T.equal("FIX-3016 elle prend tout ce qui est entre deux", narrow, 2)
    T.equal("FIX-3017 le point d'interrogation, un seul caractère", one, 1)
    for _, handle in ipairs(handles) do bbfx.osc.off(handle) end
end

local function refused()
    bbfx.osc.listen(PORT)
    T.check("FIX-3018 un autre logiciel tient ce port", dbg.udp_port_hold(HELD))
    T.check("FIX-3019 l'écouter est refusé", not bbfx.osc.listen(HELD))
    T.equal("FIX-3020 et l'écoute d'avant continue", hear("/essai/encore", function() bbfx.osc.send(TO, "/essai/encore", 0.5) end)[1], 0.5)
    dbg.udp_port_hold(0)
end

--- Un programme lancé par BBFx et encore ouvert ne garde pas les ports de BBFx.
local function child()
    T.check("FIX-4400 BBFx tient ce port", dbg.udp_port_hold(HELD))
    T.shell(T.linux and "sleep 5 > /dev/null 2>&1 &" or 'start "" /b ping -n 6 127.0.0.1 >nul 2>&1')
    dbg.udp_port_hold(0)
    T.check("FIX-4401 rendu, il est libre alors que ce programme tourne encore", dbg.udp_port_free(HELD))
end

--- Un nœud éteint : personne ne lit plus son port.
local function waiting()
    dbg.new(); T.wait(4)
    add("OscInputNode", "seul", { port = tostring(OWN) })
    local to = "127.0.0.1:" .. OWN
    local function send(count) for _ = 1, count do bbfx.osc.send(to, "/bbfx/essai", 0.25) end end
    bbfx.osc.send(to, "/bbfx/essai", 0.75)
    T.check("FIX-3021 le nœud reçoit", T.wait_until(function() return dbg.get("seul", "value1") == 0.75 end))
    dbg.set("seul", "enabled", 0); T.wait(3)
    T.wait_until(function() send(500); return dbg.osc_waiting(OWN) >= 10000 end, 1200)
    send(500); T.wait(10)
    T.equal("FIX-3022 éteint, il garde dix mille messages au plus", dbg.osc_waiting(OWN), 10000)
    dbg.set("seul", "enabled", 1); T.wait(5)
    T.equal("FIX-3023 rallumé, il ne rejoue pas les anciens", dbg.get("seul", "value1"), 0.75)
    bbfx.osc.send(to, "/bbfx/essai", 0.5)
    T.check("FIX-3024 et entend les nouveaux", T.wait_until(function() return dbg.get("seul", "value1") == 0.5 end))
end

-- ── Horloge MIDI ────────────────────────────────────────────────────────────

local CLOCK, START, CONTINUE, STOP, POSITION = 0xF8, 0xFA, 0xFB, 0xFC, 0xF2

--- Branche cet appareil, ou aucun, et attend que BBFx s'en aperçoive : il refait sa recherche de temps en temps.
local function plug(name)
    dbg.midi_ports({ name }, {})
    T.wait_until(function() return table.concat(dbg.midi_devices(), ",") == (name or "") end, 600)
    T.wait(2)
end

--- Un appareil qui bat la mesure, comme dans v360_clock : ses tops tombent à l'heure exacte, l'arrivée se fait par image.
local Device = {}
Device.__index = Device
local function device(name, bpm)
    T.wait(80)          -- le précédent s'est tu
    plug(name); dbg.clock_source("midi_clock")
    return setmetatable({ name = name, bpm = bpm }, Device)
end

function Device:send(status, a, b)
    local now = dbg.steady()
    dbg.midi_in(0, self.last and now - self.last or 0, status, a or 0, b or 0)
    self.last = now
end

function Device:run(frames, on_frame)
    local over, seen = dbg.steady() + frames / 60, 0
    while seen < frames or dbg.steady() < over do
        seen = seen + 1
        local now = dbg.steady()
        self.next = self.next or now
        while self.next <= now do
            dbg.midi_in(0, self.last and self.next - self.last or 0, CLOCK, 0, 0)
            self.last, self.next = self.next, self.next + 60 / self.bpm / 24
        end
        T.wait(1)
        if on_frame then on_frame() end
    end
end

--- Le câble est débranché, puis rebranché : l'heure de l'appareil repart de zéro.
function Device:replug(frames)
    plug(); T.wait(frames)
    plug(self.name)
    self.last, self.next = nil, nil
end

local function placed()
    dbg.new(); T.wait(4)
    local d = device("Horloge neuve", 120)
    d:send(POSITION, 0, 1)          -- 128 doubles croches : le battement 32
    d:send(CONTINUE)
    d:run(30)
    local beat = dbg.show_state().beat
    T.check("FIX-3025 un appareil neuf part de la place qu'il a dite", beat >= 32 and beat < 35, beat)
    d:send(STOP)
end

local function stopped()
    dbg.new(); T.wait(4)
    local d = device("Horloge arrêtée", 120)
    d:run(30); d:send(START); d:run(60)
    d:send(POSITION, 64, 0)         -- le battement 16
    d:send(STOP); T.wait(6)
    T.near("FIX-3026 une place dite juste avant l'arrêt est gardée", dbg.show_state().beat, 16, 0.05)
end

local function replugged()
    dbg.new(); T.wait(4)
    local d = device("Horloge débranchée", 120)
    add("MidiInputNode", "midi")
    d:run(30); d:send(START); d:run(150)
    d:replug(90)
    local before, worst = dbg.show_state(), 0
    d:run(60, function()
        local shown = dbg.show_state()
        worst = math.max(worst, math.abs(shown.beat - before.beat - (shown.at - before.at) * 2))
        before = shown
    end)
    T.check("FIX-3027 rebranché, le battement ne saute pas", worst < 0.5, worst)
    d.bpm = 90
    d:replug(20)
    d:run(60)
    T.near("FIX-3028 et le nœud lit le nouveau tempo", dbg.get("midi", "clock_bpm"), 90, 2)
    d:send(STOP); T.wait(4)
    dbg.clock_source("manual"); dbg.midi_ports()
end

-- ── PC déjà acceptés ────────────────────────────────────────────────────────

local function friends()
    local mine = dbg.link_friends()
    local shut = T.vault .. "QUJD"          -- chiffrée, mais par une clé qui n'est pas là
    local back = bbfx.json.decode(dbg.link_friends(bbfx.json.encode({
        followers = { { id = "essai-ferme", name = "Régie", key = shut }, { id = "essai-clair", name = "Bar", key = "QUJD" } },
        leaders = { { id = "essai-meneur", name = "Salle", key = shut } },
    })))
    T.equal("FIX-3029 une clé qui ne s'ouvre pas aujourd'hui est rendue telle quelle", back.followers[1] and back.followers[1].key, shut)
    T.equal("FIX-3030 avec le nom de son PC", back.followers[1] and back.followers[1].name, "Régie")
    T.equal("FIX-3031 une clé jamais chiffrée n'est pas gardée", #back.followers, 1)
    T.equal("FIX-3032 celui qui mène est gardé aussi", back.leaders[1] and back.leaders[1].id, "essai-meneur")
    dbg.link_friends(mine)
    T.equal("FIX-3033 la liste d'avant revient", #bbfx.json.decode(dbg.link_friends()).followers, #bbfx.json.decode(mine).followers)
end

return T.parts({
    { "Genres OSC", kinds },
    { "Longs paquets OSC", long },
    { "Motifs OSC", patterns },
    { "Port OSC refusé", refused },
    { "Port gardé par un autre", child },
    { "Entrée OSC éteinte", waiting },
    { "Place dite par l'horloge", placed },
    { "Place dite à l'arrêt", stopped },
    { "Horloge rebranchée", replugged },
    { "PC déjà acceptés", friends },
})
