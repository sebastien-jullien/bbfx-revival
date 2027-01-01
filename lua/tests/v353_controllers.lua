-- v353_controllers.lua — contrôleurs MIDI et OSC, sans matériel
local T = require 'tests.harness'

local NOTE_ON, NOTE_OFF, CC = 0x90, 0x80, 0xB0
local CLOCK, START, STOP = 0xF8, 0xFA, 0xFC

local function create(...)
    for _, n in ipairs({ ... }) do dbg.create(n[1], n[2]); T.wait(3) end
    T.wait(2)
end
local function perform(on) dbg.performance_mode(on); T.wait(4) end
local function sorted(names)
    names = { table.unpack(names) }; table.sort(names)
    return table.concat(names, ",")
end
local function devices() return sorted(dbg.midi_devices()) end
--- Branche ces appareils, et attend que le Studio l'ait vu.
local function plug(names, outputs)
    dbg.midi_ports(names, outputs or {})
    T.wait_until(function() return devices() == sorted(names) end, 600)
    T.wait(2)
end
local function midi(port, status, d1, d2) return dbg.midi_in(port, 0.001, status, d1 or 0, d2 or 0) end

-- ── Un message, tous les lecteurs (OBJ-353-520) ─────────────────────────────
local function readers()
    dbg.new(); T.wait(4)
    plug({ "Pad" })
    create({ "MidiInputNode", "un" }, { "MidiInputNode", "deux" }, { "MathNode", "cible" })
    dbg.midi_activity(true); T.wait(3)
    local seen, learned = dbg.midi_logged(), nil
    bbfx.midi.learn("essai", function(kind, channel, number, value) learned = { kind, channel, number, value } end)
    T.check("CTL-001 le port est ouvert", midi(0, CC + 2, 7, 127)); T.wait(3)
    T.near("CTL-002 premier nœud", dbg.get("un", "cc_value"), 1)
    T.near("CTL-003 second nœud", dbg.get("deux", "cc_value"), 1)
    T.equal("CTL-004 moniteur", dbg.midi_logged() - seen, 1)
    T.check("CTL-005 apprentissage par script", learned and learned[1] == "cc" and learned[2] == 3 and learned[3] == 7 and learned[4] == 1)
    T.equal("CTL-006 il ne laisse pas de liaison", dbg.midi_bindings(), 0)
    T.near("CTL-007 dernière valeur lue par script", bbfx.midi.getCC(3, 7), 1)

    dbg.midi_learn_port("cible", "a"); T.wait(1)
    midi(0, CC + 2, 7, 64); T.wait(3)
    T.equal("CTL-008 apprendre une entrée", dbg.midi_bindings(), 1)
    T.near("CTL-009 elle suit aussitôt", dbg.get("cible", "a"), 64 / 127)
    T.near("CTL-010 les nœuds ont reçu le même message", dbg.get("deux", "cc_value"), 64 / 127)
    midi(0, CC + 2, 7, 10); midi(0, CC + 2, 7, 127); T.wait(3)
    T.near("CTL-011 deux messages dans une image : le dernier compte", dbg.get("cible", "a"), 1)
    dbg.live_set("cible", "a", 0.25); T.wait(10)
    T.near("CTL-012 au repos, l'entrée reste réglable à la main", dbg.get("cible", "a"), 0.25)
    dbg.midi_learn_port("cible", "a"); T.wait(1)
    midi(0, NOTE_ON, 40, 127); T.wait(3)
    T.equal("CTL-013 réapprendre remplace le contrôle", dbg.midi_bindings(), 1)
    T.near("CTL-014 une note aussi pousse une entrée", dbg.get("cible", "a"), 1)
    midi(0, NOTE_OFF, 40, 0); T.wait(3)
    T.near("CTL-015 et la rend en se relâchant", dbg.get("cible", "a"), 0)
    dbg.midi_activity(false)

    -- Filtre de canal
    dbg.set_param("deux", "channel", tostring(5)); T.wait(2)
    midi(0, NOTE_ON + 4, 61, 100); T.wait(3)
    T.near("CTL-016 le canal choisi passe", dbg.get("deux", "note"), 61)
    midi(0, NOTE_ON + 5, 62, 100); T.wait(3)
    T.near("CTL-017 un autre non", dbg.get("deux", "note"), 61)
    T.near("CTL-018 le nœud sans filtre reçoit tout", dbg.get("un", "note"), 62)

    perform(true)
    dbg.fader_assign(0, "cible", "b"); dbg.midi_learn_fader(0); T.wait(1)
    midi(0, CC, 20, 64); T.wait(3)
    T.near("CTL-020 un fader suit le contrôle appris", dbg.get("cible", "b"), 64 / 127)
    T.near("CTL-021 et les nœuds reçoivent ce message aussi", dbg.get("un", "cc_number"), 20)

    -- Pads : bascule, puis pad tenu
    dbg.trigger_set_action(0, 0, "disable:cible"); dbg.midi_learn_trigger(0); T.wait(1)
    midi(0, NOTE_ON, 36, 100); T.wait(3)
    T.check("CTL-022 un pad physique allume le pad", dbg.trigger_active(0, 0) and not dbg.is_enabled("cible"))
    midi(0, NOTE_OFF, 36, 0); T.wait(3)
    T.check("CTL-023 le relâcher ne change rien", dbg.trigger_active(0, 0))
    midi(0, NOTE_ON, 36, 100); midi(0, NOTE_OFF, 36, 0); T.wait(3)
    T.check("CTL-024 un second appui l'éteint", not dbg.trigger_active(0, 0) and dbg.is_enabled("cible"))
    dbg.trigger_momentary(0, 0, true)
    midi(0, NOTE_ON, 36, 100); T.wait(20)
    T.check("CTL-025 un pad tenu le reste tant qu'on appuie", dbg.trigger_active(0, 0) and not dbg.is_enabled("cible"))
    local page = dbg.trigger_page_add(); dbg.trigger_page(page); T.wait(3)
    midi(0, NOTE_OFF, 36, 0); T.wait(3)
    T.check("CTL-026 il se relâche même depuis une autre page", not dbg.trigger_active(0, 0) and dbg.is_enabled("cible"))
    dbg.trigger_set_action(page, 0, "disable:cible"); T.wait(1)
    midi(0, NOTE_ON, 36, 100); T.wait(3)
    T.check("CTL-027 le pad physique commande la page affichée", dbg.trigger_active(page, 0) and not dbg.trigger_active(0, 0))
    midi(0, NOTE_OFF, 36, 0); T.wait(2)
    perform(false)
end

-- ── Débranché, rebranché (OBJ-353-521) ──────────────────────────────────────
local function hot_plug()
    dbg.new(); T.wait(4)
    plug({ "Pad" })
    create({ "MidiInputNode", "un" }, { "MathNode", "cible" })
    dbg.midi_learn_port("cible", "a"); T.wait(1)
    midi(0, CC, 11, 127); T.wait(3)
    midi(0, NOTE_ON, 50, 100); T.wait(3)
    T.near("CTL-030 note tenue", dbg.get("un", "gate"), 1)
    plug({})
    T.check("CTL-031 débranché : plus rien n'arrive", not midi(0, CC, 11, 0))
    T.near("CTL-032 la note tenue est relâchée", dbg.get("un", "gate"), 0)
    T.check("CTL-033 pour les scripts aussi", not bbfx.midi.isNoteOn(1, 50))
    plug({ "Clavier", "Pad" })
    T.check("CTL-034 rebranché sur une autre prise : il revient", midi(1, CC, 11, 0)); T.wait(3)
    T.near("CTL-035 et commande toujours son entrée", dbg.get("cible", "a"), 0)
    T.check("CTL-036 le nouvel appareil est ouvert aussi", midi(0, CC, 11, 127)); T.wait(3)
    T.near("CTL-037 sans prendre la commande de l'autre", dbg.get("cible", "a"), 0)
    T.near("CTL-038 mais les nœuds l'entendent", dbg.get("un", "cc_value"), 1)

    -- Un projet retient l'appareil par son nom.
    local saved = dbg.midi_bindings_json()
    T.check("CTL-039 le nom de l'appareil est enregistré", saved:find('"device":"Pad"', 1, true), saved)
    dbg.midi_bindings_json((saved:gsub('"Pad"', '"Neuf"')))    -- ouvert avant que l'appareil soit là
    plug({ "Autre", "Clavier", "Neuf" })
    midi(2, CC, 11, 127); T.wait(3)
    T.near("CTL-040 la liaison retrouve l'appareil branché après coup", dbg.get("cible", "a"), 1)

    -- Deux appareils du même nom.
    dbg.midi_ports({ "Autre", "Clavier", "Neuf", "Neuf" })
    T.wait_until(function() return #dbg.midi_devices() == 4 end, 600)
    T.equal("CTL-041 deux appareils identiques sont distingués", devices(), "Autre,Clavier,Neuf,Neuf (2)")
    T.check("CTL-042 et ouverts tous les deux", midi(2, CC, 1, 1) and midi(3, CC, 1, 1))
    dbg.midi_clear_bindings()
end

-- ── Horloge reçue (OBJ-353-525) ─────────────────────────────────────────────
local function received_clock()
    for _, channel in ipairs({ 0, 3 }) do
        for i, bpm in ipairs({ 90, 128, 174 }) do
            dbg.new(); T.wait(4)
            plug({ "Horloge" })
            create({ "MidiInputNode", "midi" })
            dbg.set_param("midi", "channel", tostring(channel))
            dbg.link("midi", "clock_bpm", "time", "bpm"); T.wait(5)
            local id = 50 + i * 4 + (channel > 0 and 20 or 0)
            local label = bpm .. (channel > 0 and ", canal filtré" or "")
            T.near("CTL-0" .. id .. " sans horloge, le tempo reste (" .. label .. ")", dbg.tempo(), 120, 0.01)
            midi(0, START)
            -- Heures d'arrivée arrondies à la milliseconde, comme celles de Windows.
            local last, beats = 0, 0
            for k = 0, 95 do
                local at = math.floor(k * 60000 / bpm / 24 + 0.5) / 1000
                dbg.midi_in(0, at - last, CLOCK, 0, 0); last = at
                if k % 6 == 5 then T.wait(1); beats = beats + dbg.get("midi", "clock_beat") end
            end
            T.wait(2)
            T.near("CTL-0" .. id + 1 .. " tempo reçu (" .. label .. ")", dbg.get("midi", "clock_bpm"), bpm, 1)
            T.near("CTL-0" .. id + 2 .. " il pilote BBFx (" .. label .. ")", dbg.tempo(), bpm, 1)
            T.near("CTL-0" .. id + 3 .. " quatre battements, transport en marche", beats * dbg.get("midi", "transport"), 4)
        end
    end
    midi(0, STOP); T.wait(3)
    T.near("CTL-084 arrêt reçu", dbg.get("midi", "transport"), 0)
end

-- ── Sorties MIDI ────────────────────────────────────────────────────────────
local function sending()
    dbg.new(); T.wait(4)
    plug({}, { "Synthé", "Boîte" }); T.wait(40)
    create({ "MidiOutputNode", "sortie" })
    dbg.midi_sent()
    dbg.set("sortie", "send_note", 1); T.wait(3)
    dbg.set("sortie", "send_note", 0); T.wait(3)
    T.equal("CTL-090 une note part sur la première sortie", table.concat(dbg.midi_sent(), "|"), "Synthé: 90 3C 64|Synthé: 80 3C 00")
    dbg.set_param("sortie", "output_device", tostring(1))
    -- Un message part au milieu d'une image : son heure est comprise entre deux relevés.
    local asked, started, before, stopped, sent
    -- 32 messages au plus par image : au-delà de 0,3 s, le retard se rattrape ensuite.
    local steady = T.sampled("CTL-093 au tempo de l'entrée bpm", 0.3, function()
        dbg.midi_sent()
        asked = dbg.steady()
        dbg.set("sortie", "bpm", 240); dbg.set_param("sortie", "mode", tostring(1)); T.wait(1)
        started = dbg.steady()
        before = started
        local last, slowest = started, 0
        while last - started <= 2 do
            T.wait(1)
            local now = dbg.steady()
            before, last, slowest = last, now, math.max(slowest, now - last)
        end
        dbg.set_param("sortie", "mode", tostring(0)); T.wait(1)
        stopped = dbg.steady()
        T.wait(1)
        sent = dbg.midi_sent()
        return slowest
    end)
    T.equal("CTL-091 l'horloge commence par un départ, sur la sortie choisie", sent[1], "Boîte: FA")
    T.equal("CTL-092 et finit par un arrêt", sent[#sent], "Boîte: FC")
    local ticks, least, most = #sent - 2, (before - started) * 96 - 2, (stopped - asked) * 96 + 2   -- 240 battements par minute, 24 par temps
    if steady then T.check("CTL-093 au tempo de l'entrée bpm", ticks >= least and ticks <= most, string.format("%d messages, entre %.0f et %.0f", ticks, least, most)) end
    plug({}, { "Boîte" }); T.wait(40)
    dbg.midi_sent(); dbg.set("sortie", "send_note", 1); T.wait(3)
    T.equal("CTL-094 la sortie suit son appareil", dbg.midi_sent()[1], "Boîte: 90 3C 64")
    dbg.midi_ports({}, {}); T.wait(40)
end

-- ── OSC ─────────────────────────────────────────────────────────────────────
local function osc()
    dbg.new(); T.wait(4)
    create({ "OscInputNode", "un" }, { "OscInputNode", "deux" }, { "MathNode", "cible" })
    for _, n in ipairs({ "un", "deux" }) do dbg.set_param(n, "port", tostring(9123)) end
    T.wait(5)
    local heard = 0
    T.check("CTL-100 un script partage le port de deux nœuds", bbfx.osc.listen(9123))
    local handle = bbfx.osc.on("/bbfx/essai", function() heard = heard + 1 end)
    local to = "127.0.0.1:9123"
    bbfx.osc.send(to, "/bbfx/essai", 0.75)
    T.wait_until(function() return dbg.get("un", "value1") ~= 0 end, 300); T.wait(2)
    T.near("CTL-101 le premier nœud reçoit", dbg.get("un", "value1"), 0.75)
    T.near("CTL-102 le second aussi (OBJ-353-522)", dbg.get("deux", "value1"), 0.75)
    T.equal("CTL-103 et le script, une fois", heard, 1)
    bbfx.osc.off(handle)

    bbfx.osc.send(to, "/bbfx/bpm", 97.0)
    T.wait_until(function() return dbg.tempo() ~= 120 end, 300)
    T.near("CTL-104 /bbfx/bpm 97 change le tempo (OBJ-353-523)", dbg.tempo(), 97, 0.01)
    dbg.osc_send_int(9123, "/bbfx/bpm", 133)
    T.wait_until(function() return dbg.tempo() ~= 97 end, 300)
    T.near("CTL-105 envoyé en entier aussi", dbg.tempo(), 133, 0.01)
    bbfx.osc.send(to, "/bbfx/bpm", 0.0); T.wait(20)
    T.near("CTL-106 un tempo absurde est ignoré", dbg.tempo(), 133, 0.01)
    bbfx.osc.send(to, "/bbfx/set/cible/a", 5.0)
    T.wait_until(function() return dbg.get("cible", "a") == 5 end, 300)
    T.near("CTL-107 /bbfx/set règle une entrée", dbg.get("cible", "a"), 5)
    bbfx.osc.send(to, "/bbfx/node/disable/cible")
    T.wait_until(function() return not dbg.is_enabled("cible") end, 300)
    T.check("CTL-108 /bbfx/node/disable éteint un nœud", not dbg.is_enabled("cible"))
    local before = #T.nodes()
    bbfx.osc.send(to, "/bbfx/preset/load/perlin_pulse")
    T.wait_until(function() return #T.nodes() > before end, 300); T.wait(20)
    local once = #T.nodes() - before
    dbg.clear(); T.wait(4); dbg.preset("perlin_pulse"); T.wait(10)
    T.equal("CTL-109 un preset demandé à deux nœuds n'est chargé qu'une fois", once, #T.nodes())

    -- Envoi : une fois au départ, puis aux changements (OBJ-353-524)
    dbg.new(); T.wait(4)
    bbfx.osc.listen(9124)
    local got = {}
    handle = bbfx.osc.on("/bbfx/sortie", function(_, v) table.insert(got, v) end)
    create({ "OscOutputNode", "envoi" })
    dbg.set_param("envoi", "address", "/bbfx/sortie"); dbg.set_param("envoi", "target_port", tostring(9124))
    dbg.set("envoi", "value1", 0.5); T.wait(60)
    local sent = #got
    T.check("CTL-110 la valeur est partie", sent >= 1 and got[sent] == 0.5, sent)
    T.wait(120)
    T.equal("CTL-111 une valeur constante n'est plus envoyée", #got, sent)
    dbg.set("envoi", "value1", 0.5004); T.wait(20)
    T.equal("CTL-112 un petit changement part", #got, sent + 1)
    dbg.set("envoi", "send", 1); T.wait(60)
    T.equal("CTL-113 demander l'envoi en fait partir un seul", #got, sent + 2)
    bbfx.osc.off(handle)
end

--- Une commande apprise parcourt la plage de l'entrée qu'elle pousse.
local function ranges()
    dbg.new(); T.wait(4); dbg.midi_clear_bindings(); plug({ "Pad" })
    create({ "SceneObjectNode", "objet" }, { "LightNode", "lampe" })
    for i, case in ipairs({ { "objet", "rotation.y", 360 }, { "objet", "position.x", 100 }, { "lampe", "diffuse.r", 1 } }) do
        dbg.midi_learn_port(case[1], case[2]); T.wait(1)
        midi(0, CC, 20 + i, 127); T.wait(3)
        T.near("CTL-12" .. i .. " en butée, " .. case[2] .. " est à son maximum", dbg.get(case[1], case[2]), case[3])
    end
    midi(0, CC, 21, 0); T.wait(3)
    T.near("CTL-124 et l'autre butée donne le minimum", dbg.get("objet", "rotation.y"), -360)
end

--- Une manette (virtuelle) : branchée, apprise, débranchée.
local function gamepad()
    dbg.new(); T.wait(4); dbg.learn_clear()
    local before = dbg.gamepad_count()
    T.check("CTL-130 une manette se branche", dbg.gamepad_plug(true)); T.wait(6)
    T.equal("CTL-131 elle est vue une fois", dbg.gamepad_count(), before + 1)
    T.equal("CTL-132 et pas une deuxième au démarrage", dbg.gamepad_count(true), before + 1)
    if before == 0 then      -- les liaisons suivent la première manette
        create({ "SceneObjectNode", "objet" }, { "LightNode", "lampe" }, { "GamepadNode", "pad" })
        dbg.gamepad_move("leftStickX", 0.7); T.wait(4)
        T.near("CTL-133 le nœud donne le stick", dbg.get("pad", "leftStickX"), 0.7, 0.05)
        dbg.gamepad_move("leftStickX", 0); T.wait(4)
        for i, name in ipairs({ "leftStickX", "rightStickY", "buttonA", "leftBumper", "dpadUp", "start" }) do
            dbg.learn_clear(); dbg.learn_start("objet", "position.y"); T.wait(2)
            T.check("CTL-134 " .. name .. " : rien n'est appris au repos", dbg.learn_pending())
            dbg.gamepad_move(name, 1); T.wait(4)
            T.check("CTL-135 " .. name .. " est apprise dès qu'elle bouge", not dbg.learn_pending())
            T.near("CTL-136 et conduit l'entrée", dbg.get("objet", "position.y"), 1, 0.02)
            dbg.gamepad_move(name, 0); T.wait(4)
            T.near("CTL-137 jusqu'au retour", dbg.get("objet", "position.y"), 0, 0.02)
        end
        dbg.learn_clear()
        dbg.rack_learn_gamepad("lampe"); T.wait(2)
        dbg.gamepad_move("leftStickX", 1); T.wait(4); dbg.gamepad_move("leftStickX", 0); T.wait(4)
        dbg.gamepad_move("buttonX", 1); T.wait(4)
        T.equal("CTL-138 l'appui qui apprend ne bascule pas", dbg.get("lampe", "enabled"), 1)
        dbg.gamepad_move("buttonX", 0); T.wait(4); dbg.gamepad_move("buttonX", 1); T.wait(4)
        T.equal("CTL-139 l'appui suivant éteint le nœud", dbg.get("lampe", "enabled"), 0)
        dbg.gamepad_move("buttonX", 0); T.wait(4); dbg.gamepad_move("buttonX", 1); T.wait(4)
        T.equal("CTL-140 et le suivant le rallume", dbg.get("lampe", "enabled"), 1)
        dbg.gamepad_move("buttonX", 0); T.wait(4)
    end
    dbg.gamepad_plug(false); T.wait(6)
    T.equal("CTL-141 débranchée, elle disparaît", dbg.gamepad_count(), before)
end

return T.parts({
    { "Lecteurs", readers },
    { "Branchements", hot_plug },
    { "Horloge reçue", received_clock },
    { "Sorties MIDI", timed = true, sending },      -- sur un PC chargé, CTL-093 ne se mesure pas
    { "OSC", osc },
    { "Bornes", ranges },
    { "Manette", function()
        gamepad()
        dbg.midi_clear_bindings(); dbg.midi_ports(); T.wait(3)
    end },
})
