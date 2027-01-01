-- v390_dmx.lua — le réseau des lampes : paquets octet par octet, accord, cadence, noir, réception, mur de LED, arrêt brutal
-- (LUM-301 à LUM-399, LUM-850 à LUM-889).
--
-- Rien ne sort de ce PC : le faux boîtier (tests/fake_dmx.py) vit à 127.0.0.3, sur des ports à lui.
-- BBFX_FAKE_DMX : son chemin, s'il n'est pas à sa place dans les sources (BBFX_REPO : où elles sont, quand le programme est compilé
-- ailleurs). BBFX_STUDIO : le programme des essais à deux Studios ; BBFX_ENGINE : le moteur seul.

local T = require "tests.harness"

local D, L = dbg.dmx, nil
local BOX, PORT = "127.0.0.3", tonumber(os.getenv("BBFX_DMX_PORT") or "") or 47600
local REPORT = T.tmp("boitier.lua")
local TESTS = (os.getenv("BBFX_REPO") or "../../..") .. "/tests/"
local SCRIPT = os.getenv("BBFX_FAKE_DMX") or TESTS .. "fake_dmx.py"
local USER = ((os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/"))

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

-- ── Le faux boîtier ─────────────────────────────────────────────────────────

local stamp, running = 0, false
local function tell(words, port) return D.push(BOX, port or PORT, "BBFX " .. words, true) end
local function box()
    stamp = stamp + 1
    tell("report " .. stamp)
    local found
    T.wait_until(function()
        local ok, read = pcall(dofile, REPORT)
        if ok and type(read) == "table" and read.stamp == stamp then found = read end
        return found ~= nil
    end, 180)
    return found
end
local function start()
    if running then return true end
    os.remove(REPORT)
    local words = string.format('-B "%s" %d %d "%s"', SCRIPT, PORT, PORT + 1, REPORT)
    if T.linux then os.execute("python3 " .. words .. " > /dev/null 2>&1 &") else os.execute('start "" /b python ' .. words) end
    running = T.wait_until(function() tell("report 0"); T.wait(6); return io.open(REPORT, "r") ~= nil end, 900)
    return running
end
local function flow(protocol, universe) local now = box(); return now and now.flows[protocol .. ":" .. universe], now end
--- L'image d'après, puis encore : ce qui est demandé est sur le câble. Au moins 0,3 s, le temps de plusieurs envois.
local function settled(protocol, universe) T.wait(20); return flow(protocol, universe) end

--- Repart d'un projet vide : pupitre neuf, ces routes, l'accord donné ou non, le boîtier sans mémoire.
local function fresh(routes, allowed)
    L.allow(false)
    dbg.new()
    T.wait(4)
    L.desk { master = 1, blackout = false, frozen = false, flash = false, limit = 0, located = "", lamp = -1 }
    L.routes(routes or {})
    T.wait(12)                          -- les derniers noirs partent
    tell("reset")
    if allowed then L.allow(true) end
    T.wait(2)
end
local function route(protocol, remote, universe, more)
    local one = { universe = universe or 1, protocol = protocol, address = BOX, remote = remote }
    for key, value in pairs(more or {}) do one[key] = value end
    return one
end
local function head(values, count) return table.concat(values, ",", 1, count) end
local function hex(text) return (text:gsub("%s", "")) end
local function characters(text, room) return (text:gsub(".", function(c) return string.format("%02x", c:byte()) end)) .. ("00"):rep(room - #text) end

-- ── Paquets ─────────────────────────────────────────────────────────────────

--- Les octets attendus sont écrits à la main d'après les deux normes, champ par champ.
local function bytes()
    local ART = "4172742d4e657400"      -- « Art-Net » et un zéro
    T.equal("LUM-301 ArtDmx : 0x5000, version 14, ordre, univers 0x1234, longueur, valeurs", D.artdmx(0x1234, { 1, 2, 255, 128 }, 9),
        ART .. hex "0050 000e 09 00 34 12 0004 0102ff80")
    T.equal("LUM-301 une longueur impaire est complétée", D.artdmx(0, { 7 }, 1), ART .. hex "0050 000e 01 00 00 00 0002 0700")
    local full = {}
    for i = 1, 512 do full[i] = i % 256 end
    T.equal("LUM-301 un univers entier fait 530 octets", #D.artdmx(1, full, 1) // 2, 530)
    T.equal("LUM-302 ArtPoll", D.artpoll(), ART .. hex "0020 000e 00 00")
    T.equal("LUM-302 ArtSync", D.artsync(), ART .. hex "0052 000e 00 00")
    local replies = D.artreply { 0x123, 0x124, 0x125, 0x126, 0x127, 0x7ff0 }
    T.equal("LUM-303 six univers, trois réponses : quatre au plus par paquet, tous du même bloc", #replies, 3)
    local first = replies[1]
    T.equal("LUM-303 une réponse fait 239 octets", #first // 2, 239)
    T.equal("LUM-303 début de la réponse : adresse, port, univers, marque", first:sub(1, 52), ART .. hex "0021 02000001 3619 0000 01 02 00ff 00 e0 0000")
    T.equal("LUM-303 nom court", first:sub(53, 88), characters("BBFx", 18))
    T.equal("LUM-303 ports : quatre, qui sortent du DMX", first:sub(345, 402), hex "0004 80808080 00000000 80808080 00000000 03040506 000000 000000 06")
    T.equal("LUM-303 fin : adresse physique, adresse, rang, quinze bits", first:sub(403, 426), hex "010203040506 02000001 01 08")

    -- E1.31 : bloc racine à 0, cadre à 38, valeurs à 115 ; les longueurs comptent depuis leur propre place.
    local me = { cid = "000102030405060708090a0b0c0d0e0f", name = "Essai", priority = 120 }
    local values = {}
    for i = 1, 512 do values[i] = 0 end
    values[1], values[512] = 200, 9
    local packet = D.sacn(me, 0x0102, values, 7, 0x0a0b)
    T.equal("LUM-304 sACN : 638 octets", #packet // 2, 638)
    T.equal("LUM-304 bloc racine", packet:sub(1, 76), hex "0010 0000 4153432d45312e3137000000 726e 00000004" .. me.cid)
    T.equal("LUM-304 cadre : longueur, vecteur, nom", packet:sub(77, 216), hex "7258 00000002" .. characters("Essai", 64))
    T.equal("LUM-304 priorité, synchro, ordre, options, univers", packet:sub(217, 230), hex "78 0a0b 07 00 0102")
    T.equal("LUM-304 bloc des valeurs", packet:sub(231, 254), hex "720b 02 a1 0000 0001 0201 00 c8")
    T.equal("LUM-304 dernière valeur", packet:sub(-2), "09")
    T.equal("LUM-305 fin de flux : le bit 6 des options", D.sacn(me, 1, values, 7, 0, true):sub(225, 226), "40")
    T.equal("LUM-306 synchro : 49 octets", D.sacn_sync(me, 0x0a0b, 3), hex "0010 0000 4153432d45312e3137000000 7021 00000008" .. me.cid .. hex "700b 00000001 03 0a0b 0000")
    local pages = D.sacn_discovery(me, { 5, 1, 300 })
    T.equal("LUM-307 annonce : une page, les univers dans l'ordre", pages[1], hex "0010 0000 4153432d45312e3137000000 706e 00000008" .. me.cid .. hex "7058 00000002"
        .. characters("Essai", 64) .. hex "00000000 700e 00000001 00 00 0001 0005 012c")
    local many = {}
    for i = 1, 600 do many[i] = i end
    pages = D.sacn_discovery(me, many)
    T.check("LUM-307 six cents univers : deux pages, 512 puis 88", #pages == 2 and #pages[1] // 2 == 120 + 1024 and #pages[2] // 2 == 120 + 176, #pages)

    local read = D.read("artnet", D.artdmx(300, { 5, 6, 7, 8 }, 44))
    T.check("LUM-308 un paquet se relit", read and read.universe == 300 and read.sequence == 44 and head(read.values) == "5,6,7,8", read and head(read.values))
    read = D.read("sacn", packet)
    T.check("LUM-308 en sACN aussi", read and read.universe == 0x0102 and read.priority == 120 and read.name == "Essai" and read.sync == 0x0a0b and #read.values == 512 and read.values[1] == 200, read and read.name)
    local taken = 0
    for _, whole in ipairs { { "artnet", D.artdmx(1, full, 1) }, { "artnet", first }, { "sacn", packet }, { "sacn", pages[1] } } do
        for size = 0, #whole[2] // 2 - 1, 7 do
            local part = D.read(whole[1], whole[2]:sub(1, size * 2))
            if part and part.kind == 0 then taken = taken + 1 end      -- 0 : des valeurs
        end
    end
    T.equal("LUM-309 un paquet coupé ne donne jamais de valeurs", taken, 0)
    T.check("LUM-309 un texte quelconque est refusé", not D.read("artnet", ("61"):rep(600)) and not D.read("sacn", ("61"):rep(638)))
end

-- ── Accord ──────────────────────────────────────────────────────────────────

local function consent()
    if not T.check("LUM-310 le faux boîtier répond", start()) then return end
    fresh { route("artnet", 5) }
    local before = D.packets()
    add("ArtnetOutputNode", "console", { dest_ip = BOX, universe = 5 }); add("DmxOutputNode", "canaux", { universe = 1, channel = 10, count = 2 })
    dbg.set("console", "ch1", 1); dbg.set("canaux", "ch1", 0.5)
    T.wait(30)
    T.equal("LUM-311 sans accord, rien ne part", D.packets(), before)
    T.check("LUM-311 mais l'univers se voit", L.value(1, 1) == 255 and L.value(1, 10) == 128, L.value(1, 1) .. " " .. L.value(1, 10))
    for _, name in ipairs { "console", "canaux" } do T.equal("LUM-312 " .. name .. " dit pourquoi", dbg.node_error(name), dbg.tr("Sending to the lamps is off: turn it on in Lights")) end
    local sent, why = bbfx.artnet.send(BOX, 5, 3, 255)
    T.check("LUM-312 Lua aussi", sent == false and why == dbg.tr("Sending to the lamps is off: turn it on in Lights"), why)

    L.allow(true)
    T.wait(20)
    local now = flow("artnet", 5)
    T.check("LUM-313 l'accord donné, les deux nœuds remplissent le même univers", now and now.values[1] == 255 and now.values[10] == 128 and now.values[2] == 0, now and head(now.values, 12))
    T.equal("LUM-313 un seul flux, sans trou dans les numéros", now and now.breaks, 0)
    T.check("LUM-313 toujours 512 canaux", now and now.least == 512 and now.most == 512, now and now.least)
    T.equal("LUM-313 plus de message", dbg.node_error("console"), "")
    local differs
    for i, value in ipairs(L.shown(1)) do if now and now.values[i] ~= value then differs = differs or i end end
    T.check("LUM-850 la carte DMX montre les 512 valeurs du câble", now and #now.values == 512 and #L.shown(1) == 512 and not differs, differs)
    D.reach("off"); T.wait(5)
    T.equal("LUM-314 BBFX_DMX=off : le nœud le dit", dbg.node_error("console"), dbg.tr("The network of the lamps is off on this PC"))
    before = D.packets(); T.wait(70)
    T.equal("LUM-314 et rien ne part", D.packets(), before)
    D.reach("local")

    -- Un script seul, sans boîtier au tableau : son envoi refusé nomme le boîtier, et la question d'accord le montre.
    L.allow(false); fresh {}
    T.equal("FIX-4416 aucun boîtier d'abord", #D.pages(), 0)
    T.check("FIX-4416 l'envoi est refusé", bbfx.artnet.send(BOX, 57, 1, 200) == false)
    T.check("FIX-4416 son boîtier est retenu", #D.pages() == 1 and D.pages()[1].remote == 57, #D.pages())
    before = D.packets()
    L.press_send(); T.wait(4)
    T.check("FIX-4417 le bouton d'envoi pose la question", L.consent().asking)
    T.equal("FIX-4417 rien n'est parti", D.packets(), before)
    L.allow(true); T.wait(10)
    T.check("FIX-4417 aucun boîtier n'est dit atteint tant que rien ne lui est donné", not L.consent().reaching)
    T.check("FIX-4417 l'accord donné, l'envoi part", bbfx.artnet.send(BOX, 57, 1, 200)); T.wait(20)
    T.check("FIX-4417 et arrive", (flow("artnet", 57) or { values = {} }).values[1] == 200 and L.consent().why == "", L.consent().why)
end

-- ── Cadence ─────────────────────────────────────────────────────────────────

local function rate()
    if not start() then return T.check("LUM-315 le faux boîtier répond", false) end
    fresh({ route("artnet", 5), route("sacn", 9, 2) }, true)
    add("DmxOutputNode", "un", { universe = 1, channel = 1, count = 1 }); add("DmxOutputNode", "deux", { universe = 2, channel = 1, count = 1 })
    -- Une valeur qui bouge, à une image toutes les 45 ms : la cadence du câble n'est pas celle de l'image.
    local function run(pause, length)
        local over, i, images = dbg.steady() + length, 0, 0
        while dbg.steady() < over do
            i = i + 1
            for _, name in ipairs { "un", "deux" } do dbg.set(name, "ch1", (i % 200 + 1) / 255) end
            local busy = dbg.steady() + pause
            while dbg.steady() < busy do end
            T.wait(1); images = images + 1
        end
        return images / length
    end
    run(0, 0.5); tell("reset")
    local images = run(0.045, 3)
    local now = box()
    for _, name in ipairs { "artnet:5", "sacn:9" } do
        local one = now.flows[name] or { count = 0, span = 1, median = 0, late = 0, longest = 0, breaks = -1 }
        local pace = one.count / math.max(one.span, 0.1)
        print(string.format("MESURE %s : %.1f trames par seconde à %.0f images par seconde ; écart médian %.1f ms, 99 %% sous %.1f ms, le plus long %.1f ms",
            name, pace, images, one.median * 1000, one.late * 1000, one.longest * 1000))
        T.timed("LUM-315 " .. name .. " part quarante fois par seconde", pace > 38.5 and pace < 41, pace)
        T.timed("LUM-315 " .. name .. " régulièrement", one.late < 0.035, one.late)
        T.equal("LUM-316 " .. name .. " numérote sans trou", one.breaks, 0)
    end
    -- Immobile : un rappel toutes les 0,8 à 1 seconde, et rien de plus.
    T.wait(60); tell("reset"); seconds(4.2)
    now = box()
    for _, name in ipairs { "artnet:5", "sacn:9" } do
        local one = now.flows[name] or { count = 0, longest = 9 }
        T.check("LUM-317 " .. name .. " immobile : rappelé chaque seconde", one.count >= 4 and one.count <= 6 and one.longest <= 1.0, one.count .. " trames, " .. one.longest .. " s")
    end
    local state = L.routes()[1]
    T.check("LUM-317 le témoin d'envoi le dit", state.age >= 0 and state.age < 1.1 and state.error == "", state.age)

    -- Huit univers pleins qui changent à chaque image : ce que l'image paie.
    local routes = {}
    for i = 1, 8 do routes[i] = route("artnet", 10 + i, i) end
    fresh(routes, true)
    dbg.create("LuaAnimationNode", "plein"); T.wait(4)
    local written, composed, n = {}, {}, 0
    function _G.lum_fill() n = n + 1; written[n] = D.fill(8, n % 256) end
    dbg.write_code("plein", "lum_fill()")
    for _ = 1, 90 do T.wait(1); composed[#composed + 1] = D.cost() end
    table.sort(written); table.sort(composed)
    local a, b = written[#written // 2 + 1] or 99, composed[#composed // 2 + 1]
    print(string.format("MESURE huit univers pleins : %.2f ms pour les écrire, %.2f ms pour les composer et les remettre au fil d'envoi", a, b))
    T.timed("LUM-318 huit univers coûtent moins d'une milliseconde par image", a + b < 1.0, a + b)
    local far = box()
    T.check("LUM-318 et partent tous les huit", far.flows["artnet:11"] and far.flows["artnet:18"] and far.flows["artnet:18"].breaks == 0, far.flows["artnet:18"] and far.flows["artnet:18"].breaks)
    dbg.delete("plein"); T.wait(4); _G.lum_fill = nil
end

-- ── Le noir ─────────────────────────────────────────────────────────────────

local function dark()
    if not start() then return T.check("LUM-320 le faux boîtier répond", false) end
    local function lit(protocol, remote)
        fresh({ route(protocol, remote) }, true)
        add("DmxOutputNode", "lampe", { universe = 1, count = 2 }); add("DmxOutputNode", "moteur", { universe = 1, channel = 20, count = 1, in_dark = "keep" })
        dbg.set("lampe", "ch1", 1); dbg.set("moteur", "ch1", 0.5)
        T.wait(20)
        local now = flow(protocol, remote)
        return T.check("LUM-320 " .. protocol .. " : la lampe et le moteur sont servis", now and now.values[1] == 255 and now.values[20] == 128, now and head(now.values, 20))
    end
    lit("artnet", 5)
    L.desk { blackout = true }; T.wait(20)
    local now = flow("artnet", 5)
    T.check("LUM-321 le noir éteint la lampe, pas le moteur", now.values[1] == 0 and now.values[20] == 128, head(now.values, 20))
    L.desk { blackout = false, master = 0.5 }; T.wait(20)
    T.equal("LUM-321 le maître la tient à moitié", flow("artnet", 5).values[1], 128)
    L.desk { master = 1, frozen = true }; T.wait(4); dbg.set("lampe", "ch1", 0.2); T.wait(20)
    now = flow("artnet", 5)
    T.check("LUM-322 le gel garde le câble", now.values[1] == 128 or now.values[1] == 255, now.values[1])
    L.desk { frozen = false }; dbg.set("lampe", "ch1", 1); T.wait(10)
    dbg.set("lampe", "enabled", 0); T.wait(15)
    T.equal("LUM-323 un nœud éteint éteint sa lampe", flow("artnet", 5).values[1], 0)
    dbg.set("lampe", "enabled", 1); T.wait(15)
    T.equal("LUM-323 rallumé, il la rallume", flow("artnet", 5).values[1], 255)
    dbg.set_param("lampe", "count", "1"); dbg.set("lampe", "ch1", 1); dbg.delete("lampe"); T.wait(15)
    now = flow("artnet", 5)
    T.check("LUM-323 supprimé aussi, et le moteur reste", now.values[1] == 0 and now.values[20] == 128, head(now.values, 20))

    for _, case in ipairs { { "artnet", 5 }, { "sacn", 9 } } do
        lit(case[1], case[2])
        L.allow(false); T.wait(20)
        now = flow(case[1], case[2])
        T.check("LUM-324 " .. case[1] .. " : l'accord retiré, le noir part trois fois au moins, moteur en place", now.values[1] == 0 and now.values[20] == 128 and now.same >= 3, now.same .. " fois : " .. head(now.values, 20))
        if case[1] == "sacn" then T.equal("LUM-324 puis trois fins de flux", now.ended, 3) end
        local count = now.count
        seconds(1.5)
        T.equal("LUM-324 " .. case[1] .. " : puis plus rien", flow(case[1], case[2]).count, count)
        lit(case[1], case[2])
        dbg.new(); T.wait(20)
        now = flow(case[1], case[2])
        T.check("LUM-325 " .. case[1] .. " : changer de projet éteint aussi", now.values[1] == 0 and now.values[20] == 128 and now.same >= 3, now.same .. " fois : " .. head(now.values, 20))
        T.check("LUM-325 et l'accord est à redonner", not L.desk().sending)
    end
end

-- ── Un nœud dans une scène ──────────────────────────────────────────────────

local function scenes()
    if not start() then return T.check("LUM-326 le faux boîtier répond", false) end
    fresh({ route("artnet", 5) }, true)
    add("ArtnetOutputNode", "rouge", { dest_ip = "", universe = 1, channel_count = 1 }); dbg.scene_make("Rouge", { "rouge" }); T.wait(4)
    add("ArtnetOutputNode", "bleu", { dest_ip = "", universe = 1, channel_count = 2 }); dbg.scene_make("Bleu", { "bleu" }); T.wait(4)
    dbg.set("rouge", "ch1", 1); dbg.set("bleu", "ch2", 1)
    dbg.scene_show("Rouge"); T.wait(120)
    local now = flow("artnet", 5)
    T.check("LUM-326 la scène à l'image tient ses lampes", now.values[1] == 255 and now.values[2] == 0, head(now.values, 3))
    dbg.scene_show("Bleu"); T.wait(150)
    now = flow("artnet", 5)
    T.check("LUM-326 celle qui la quitte les rend", now.values[1] == 0 and now.values[2] == 255, head(now.values, 3))
    T.equal("LUM-326 deux scènes sur un même univers ne sont pas un conflit", #L.clashes(), 0)
    add("DmxOutputNode", "a", { universe = 3, count = 1 }); add("DmxOutputNode", "b", { universe = 3, count = 1 })
    dbg.set("a", "ch1", 0.2); dbg.set("b", "ch1", 0.8); T.wait(4)
    local clash = L.clashes()[1] or {}
    T.check("LUM-327 deux nœuds sur le même canal en sont un", clash.universe == 3 and clash.channel == 1, clash.first)
    T.equal("LUM-327 la plus haute valeur gagne", L.value(3, 1), 204)
end

-- ── Export ──────────────────────────────────────────────────────────────────

local function export()
    if not start() then return T.check("LUM-330 le faux boîtier répond", false) end
    fresh({ route("artnet", 5) }, true)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); dbg.set("lampe", "ch1", 1)
    add("MidiOutputNode", "midi"); add("OscOutputNode", "osc", { target_port = 9471 })
    T.wait(20)
    dbg.replay(0)
    for i = 1, 5 do dbg.set("lampe", "ch1", i / 10); dbg.replay(i) end
    T.wait(2)
    local before = D.packets()
    for i = 6, 30 do dbg.set("lampe", "ch1", i / 40); dbg.replay(i); T.wait(1) end
    T.equal("LUM-330 une partie rejouée à pas fixe n'envoie rien", D.packets(), before)
    T.check("LUM-330 ses univers se calculent quand même", L.value(1, 1) > 0, L.value(1, 1))
    dbg.replay(); T.wait(20)
    T.check("LUM-331 le direct reprend l'envoi", D.packets() > before and flow("artnet", 5).age < 1, D.packets())
end

-- ── Limite d'éclats ─────────────────────────────────────────────────────────

local function flashes()
    if not start() then return T.check("LUM-335 le faux boîtier répond", false) end
    --- Fait clignoter toute la lumière dix fois par seconde au plus, pendant `length` secondes. Rend, par seconde, les éclats
    --- comptés sur le câble et ceux qui ont été demandés.
    local function blink(limit, length)
        fresh({ route("artnet", 5) }, true)
        L.desk { limit = limit }
        add("DmxOutputNode", "rampe", { universe = 1, count = 8 })
        local from, on, turned, asked = dbg.steady(), false, 0, 0
        while dbg.steady() - from < length do
            if dbg.steady() - turned >= 0.05 then
                on, turned = not on, dbg.steady()
                if on then asked = asked + 1 end
                for i = 1, 8 do dbg.set("rampe", "ch" .. i, on and 1 or 0) end
            end
            T.wait(1)
        end
        local now, count, low, lit = flow("artnet", 5), 0, true, 0
        for _, one in ipairs(now.track) do
            if one[2] < 90 then low = true elseif one[2] > 165 and low then count, low = count + 1, false end
            if one[2] > 165 then lit = lit + 1 end
        end
        return count / length, asked / length, lit
    end
    local free, wanted = blink(0, 3)
    local held, tried, lit = blink(4, 4)
    print(string.format("MESURE éclats sur le câble : %.1f par seconde sur %.1f sans limite, %.1f sur %.1f avec la limite de quatre", free, wanted, held, tried))
    T.timed("LUM-335 assez d'images par seconde pour en juger", tried > 5.5, tried)
    T.timed("LUM-335 sans limite, tous les éclats passent", free > wanted * 0.8, free .. " sur " .. wanted)
    T.check("LUM-336 la limite n'en laisse passer que quatre", held > 1.5 and held <= 4.5, held)
    T.check("LUM-336 et la lumière n'est pas coupée pour autant", lit > 0, lit)
    fresh({ route("artnet", 5) }, true)
    L.desk { limit = 4 }
    add("DmxOutputNode", "rampe", { universe = 1, count = 2 })
    dbg.set("rampe", "ch1", 1); dbg.set("rampe", "ch2", 1); T.wait(20)
    T.equal("LUM-337 une lumière qui s'allume une fois n'est pas touchée", flow("artnet", 5).values[1], 255)
end

-- ── Deux octets ─────────────────────────────────────────────────────────────

local function fine()
    fresh()
    dbg.create("LuaAnimationNode", "ecrit"); T.wait(4)
    function _G.lum_write()
        D.write("ecrit", 1, 1, 0.5, { bytes = 2, intensity = false })
        D.write("ecrit", 1, 10, 0.25, { fine = 14, intensity = false })
        D.write("ecrit", 1, 512, 1, { bytes = 2 })
    end
    dbg.write_code("ecrit", "lum_write()"); T.wait(6)
    local half, quarter = math.floor(0.5 * 65535 + 0.5), math.floor(0.25 * 65535 + 0.5)
    T.equal("LUM-340 deux octets qui se suivent", L.value(1, 1) * 256 + L.value(1, 2), half)
    T.equal("LUM-340 deux octets à deux places", L.value(1, 10) * 256 + L.value(1, 14), quarter)
    T.check("LUM-340 rien entre les deux", L.value(1, 11) == 0 and L.value(1, 13) == 0)
    T.equal("LUM-341 le dernier canal n'a pas de canal fin", L.value(1, 512), 255)
    dbg.delete("ecrit"); T.wait(4)
    T.equal("LUM-341 plus rien ne l'écrit : la position reste", L.value(1, 1) * 256 + L.value(1, 2), half)
    T.equal("LUM-341 et la lumière s'éteint", L.value(1, 512), 0)
    _G.lum_write = nil
end

-- ── Réception ───────────────────────────────────────────────────────────────

local function out(name, port) return dbg.get(name, port) end
local function reach(name, port, value, frames) return T.wait_until(function() return math.abs(out(name, port) - value) < 0.003 end, frames or 240) end

local function hearing()
    if not start() then return T.check("LUM-350 le faux boîtier répond", false) end
    fresh()
    add("DmxInputNode", "art", { protocol = "artnet", universe = 7, channel = 3, count = 4 })
    add("ArtnetInputNode", "avant", { universe = 7, channel_count = 3 })
    add("DmxInputNode", "streaming", { protocol = "sacn", universe = 8, count = 3 })
    T.check("LUM-350 rien n'arrive : non relié, âge inconnu", out("art", "connected") == 0 and out("art", "age") == -1, out("art", "age"))
    T.wait(20)
    tell("play artnet 127.0.0.4 127.0.0.1 7 0 3 10,20,30,40,50,255")
    tell("play sacn 127.0.0.4 127.0.0.1 8 100 3 11,22,33 end")
    T.check("LUM-351 Art-Net : le premier canal choisi", reach("art", "ch1", 30 / 255) and reach("art", "ch4", 1), out("art", "ch1"))
    T.check("LUM-351 le nœud d'avant lit depuis le canal 1", reach("avant", "ch1", 10 / 255) and reach("avant", "ch3", 30 / 255), out("avant", "ch1"))
    T.check("LUM-352 sACN", reach("streaming", "ch2", 22 / 255), out("streaming", "ch2"))
    T.check("LUM-353 relié, et l'âge de la dernière trame", out("art", "connected") == 1 and out("art", "age") >= 0 and out("art", "age") < 0.3, out("art", "age"))
    local known
    for _, one in ipairs(L.sources()) do if one.protocol == "sacn" and one.universe == 8 then known = one end end
    T.check("LUM-353 la source se nomme", known and known.name == "Desk 127.0.0.4" and known.priority == 100, known and known.name)

    -- Deux sources : la plus haute valeur à égalité, sinon la priorité.
    tell("play artnet 127.0.0.5 127.0.0.1 7 0 2 90,1,1,1")
    T.check("LUM-354 deux sources Art-Net se mélangent, la plus haute valeur gagne", reach("avant", "ch1", 90 / 255) and math.abs(out("avant", "ch3") - 30 / 255) < 0.003, out("avant", "ch1"))
    tell("play sacn 127.0.0.5 127.0.0.1 8 150 1 1,2,3 end")
    T.check("LUM-355 en sACN, la plus haute priorité est suivie seule", reach("streaming", "ch2", 2 / 255), out("streaming", "ch2"))
    T.check("LUM-355 et rend la main à la fin de son flux", reach("streaming", "ch2", 22 / 255, 200), out("streaming", "ch2"))

    -- Une source qui se tait : 2,5 secondes en sACN, dix en Art-Net.
    set("streaming", { when_lost = "zero" })
    tell("play sacn 127.0.0.6 127.0.0.1 18 100 1 200")
    add("DmxInputNode", "perdu", { protocol = "sacn", universe = 18, count = 1, when_lost = "zero" })
    if T.check("LUM-356 une source sans fin de flux", reach("perdu", "ch1", 200 / 255), out("perdu", "ch1")) then
        T.wait_until(function() return out("perdu", "age") > 0.2 end, 300)
        local last = dbg.steady() - out("perdu", "age")
        T.wait_until(function() return out("perdu", "connected") == 0 end, 600)
        local gone = dbg.steady() - last
        T.check("LUM-356 est oubliée après 2,5 secondes", gone > 2.4 and gone < 3.2 and out("perdu", "ch1") == 0, gone)
    end
    local since = dbg.steady()
    T.wait_until(function() return out("avant", "connected") == 0 end, 900)
    T.check("LUM-357 en Art-Net, après dix ; les dernières valeurs restent d'office", out("avant", "connected") == 0 and math.abs(out("avant", "ch3") - 30 / 255) < 0.003,
        string.format("%.1f s, %.3f", dbg.steady() - since, out("avant", "ch3")))

    -- Ce qui ne doit jamais allumer une lampe.
    add("DmxInputNode", "sage", { protocol = "sacn", universe = 28, count = 2 })
    tell("play sacn 127.0.0.4 127.0.0.1 28 100 0.6 250,250 128"); tell("play sacn 127.0.0.5 127.0.0.1 28 100 0.6 250,250 0 221")
    seconds(0.9)
    T.check("LUM-358 un paquet d'aperçu et un code de départ autre que zéro sont ignorés", out("sage", "connected") == 0 and out("sage", "ch1") == 0, out("sage", "ch1"))
    for _, junk in ipairs { "", "41", ("00"):rep(1500), D.artdmx(7, { 1, 2 }, 1):sub(1, 30), D.artdmx(7, { 1, 2 }, 1) .. "ffff" } do
        for _, port in ipairs { PORT, PORT + 1 } do D.push("127.0.0.1", port, junk) end
    end
    tell("play artnet 127.0.0.4 127.0.0.1 7 0 1 77")
    if not T.check("LUM-359 des paquets abîmés n'arrêtent pas l'écoute", reach("avant", "ch1", 77 / 255), out("avant", "ch1")) then
        for _, one in ipairs(L.sources()) do print("  source", one.protocol, one.universe, one.name, one.address, one.age) end
        print("  écoute", D.problem("artnet"), "boîtier", box() ~= nil)
    end
end

local function searching()
    if not start() then return T.check("LUM-360 le faux boîtier répond", false) end
    fresh { route("artnet", 0x123) }
    add("ArtnetInputNode", "oreille", { universe = 0x123, channel_count = 1 }); T.wait(20)
    tell("reset"); tell("poll 127.0.0.1")
    seconds(0.9)
    local now = box()
    -- Un univers écouté il y a moins de dix secondes est encore annoncé, dans son propre paquet.
    local mine, count = nil, 0
    for _, one in ipairs(now.answers) do
        local answer = D.read("artnet", one.packet)
        for _, output in ipairs(answer and answer.outputs or {}) do if output == 0x123 then mine, count = answer, count + 1 end end
    end
    T.check("LUM-360 BBFx répond à qui cherche les appareils", mine and mine.name == "BBFx", #now.answers)
    T.equal("LUM-360 une seule réponse par question", count, 1)
    local seen
    T.wait_until(function() for _, one in ipairs(L.boxes()) do if one.name == "Fake box" then seen = one end end; D.search(); return seen end, 400)
    T.check("LUM-361 et trouve les boîtiers, avec leurs univers", seen and seen.address:find(BOX, 1, true) and seen.outputs[1] == 0x123 and seen.outputs[2] == 0x124, seen and seen.address)
    now = box()
    T.equal("LUM-361 la question est la bonne", now.poll, D.artpoll())
    -- À côté d'un autre logiciel du même PC, l'envoi direct à 127.0.0.1 peut lui revenir : 127.0.0.2 reste à BBFx.
    D.push("127.0.0.2", PORT, D.artdmx(0x123, { 99, 0 }, 1))
    T.check("LUM-362 BBFx s'entend aussi à 127.0.0.2", reach("oreille", "ch1", 99 / 255), out("oreille", "ch1"))
end

-- ── sACN ────────────────────────────────────────────────────────────────────

local function streaming()
    if not start() then return T.check("LUM-365 le faux boîtier répond", false) end
    fresh()
    D.routes { route("sacn", 9, 1, { priority = 130 }), route("sacn", 21, 2, { address = "" }), route("artnet", 5, 3, { sync = true }), route("artnet", 6, 4, { sync = true }) }
    tell("group 21"); tell("group 64214"); T.wait(4)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); add("DmxOutputNode", "autre", { universe = 2, count = 1 })
    dbg.set("lampe", "ch1", 1); dbg.set("autre", "ch1", 0.2)
    add("DmxOutputNode", "ensemble", { universe = 3, count = 1 }); add("DmxOutputNode", "aussi", { universe = 4, count = 1 })
    D.send(true); T.wait(30)
    local now, all = flow("sacn", 9)
    local me = D.source()
    T.check("LUM-365 envoi direct : priorité, nom, identité", now and now.priority == 130 and now.name == me.name and now.cid == me.cid and now.values[1] == 255, now and now.name)
    T.equal("LUM-365 octet pour octet, comme la norme", now and now.last, now and D.sacn({ cid = me.cid, name = me.name, priority = 130 }, 9, now.values, tonumber(now.last:sub(223, 224), 16)))
    local group = all.flows["sacn:21"]
    T.check("LUM-366 sans adresse, l'envoi groupé arrive à qui suit l'univers", group and group.values[1] == 51, group and group.values[1])
    local signals, frames = all.others["5200"] or 0, all.flows["artnet:5"] and all.flows["artnet:5"].count or 0
    T.check("LUM-366 ArtSync suit chaque trame des univers à montrer ensemble", frames > 0 and math.abs(signals - frames) <= 1, signals .. " signaux pour " .. frames .. " trames")
    T.wait_until(function() all = box(); return all.others.sacn_discovery end, 700)
    local listed = all.others.sacn_discovery_last and D.read("sacn", all.others.sacn_discovery_last)
    T.check("LUM-367 l'annonce dit les univers envoyés", listed and listed.universes[1] == 9 and listed.universes[2] == 21 and #listed.universes == 2, listed and #listed.universes)
end

-- ── Lua ─────────────────────────────────────────────────────────────────────

local function scripts()
    if not start() then return T.check("LUM-370 le faux boîtier répond", false) end
    fresh(); D.send(true)               -- sans la question du Studio : Lua nomme ici son boîtier après l'accord
    T.check("LUM-370 bbfx.artnet.send", bbfx.artnet.send(BOX, 40, 1, 200) == true)
    T.check("LUM-370 bbfx.artnet.sendBulk", bbfx.artnet.sendBulk(BOX, 40, 10, { 255, 128, 1 }) == true)
    T.check("LUM-370 des décimaux vont de 0 à 1", bbfx.artnet.sendBulk(BOX, 40, 20, { 1.0, 0.5 }) == true)
    T.check("LUM-370 des valeurs calculées, à virgule, restent de 0 à 255", bbfx.artnet.sendBulk(BOX, 40, 30, { 400 / 2, 3.0 }) == true)
    T.wait(20)
    local now = flow("artnet", 40)
    T.check("LUM-371 tout tient dans un univers, à côté des routes", now and now.values[1] == 200 and now.values[10] == 255 and now.values[11] == 128 and now.values[12] == 1 and now.values[20] == 255 and now.values[21] == 128
        and now.values[30] == 200 and now.values[31] == 3, now and head(now.values, 31))
    seconds(1.2)
    T.check("LUM-371 et reste, rappelé chaque seconde", flow("artnet", 40).values[1] == 200 and flow("artnet", 40).age < 1.1)
    local pages = D.pages()
    T.check("LUM-372 le boîtier nommé par Lua est connu", #pages == 1 and pages[1].address == BOX and pages[1].remote == 40, #pages)
    bbfx.artnet.release(BOX, 40); T.wait(20)
    now = flow("artnet", 40)
    T.equal("LUM-372 rendu, il s'éteint", now.values[1], 0)
    for _, wrong in ipairs { { BOX, 40000, 1, 1 }, { BOX, 1, 0, 1 }, { BOX, 1, 513, 1 }, { "pas une adresse", 1, 1, 1 } } do
        local ok, why = bbfx.artnet.send(table.unpack(wrong))
        T.check("LUM-373 refusé, avec sa raison : " .. table.concat(wrong, " "), ok == false and type(why) == "string" and why ~= "", why)
    end
end

-- ── Un mur de LED ───────────────────────────────────────────────────────────

local function wall()
    if not start() then return T.check("LUM-380 le faux boîtier répond", false) end
    fresh({ route("artnet", 5), route("artnet", 6, 2) }, true)
    add("GraphicNode", "image"); T.wait(10)
    add("ArtnetVideoMapperNode", "mur", { target_ip = "", start_universe = 1, pixel_count_x = 20, pixel_count_y = 10, gamma = 1 })
    dbg.link("image", "texture_ready", "mur", "source_texture"); T.ready(40)
    local now, all = flow("artnet", 5)
    local sum = 0
    for _, value in ipairs(now and now.values or {}) do sum = sum + value end
    T.check("LUM-380 l'image reliée allume les LED", sum > 0, sum)
    dbg.perf_detail(true); dbg.perf_clear(); T.wait(60)
    local cost, board
    for _, line in ipairs(dbg.perf_report().lines) do if line.name == "mur" then cost, board = line.cpu, line.gpu end end
    dbg.perf_detail(false)
    print(string.format("MESURE mur de 200 LED : %.3f ms de calcul par image, %.3f de carte", cost or -1, board or -1))
    T.timed("LUM-380 sans attendre la carte graphique", (cost or 99) < 1.0, cost)
    T.equal("LUM-380 deux cents LED : deux univers", dbg.get("mur", "packet_count"), 2)
    T.check("LUM-380 170 LED dans le premier : les deux derniers canaux sont vides", now and now.values[511] == 0 and now.values[512] == 0)
    T.check("LUM-380 le second arrive aussi", all and all.flows["artnet:6"] ~= nil)
    set("mur", { start_channel = 511 }); T.wait(20)
    T.equal("LUM-381 une LED ne se coupe pas : la suite passe à l'univers suivant", dbg.get("mur", "packet_count"), 3)
    set("mur", { start_channel = 101 }); T.wait(20)
    T.equal("LUM-381 le premier canal", L.value(1, 100), 0)
    set("mur", { start_channel = 1 }); T.wait(20)
    local left = 0
    for _, value in ipairs(flow("artnet", 5).values) do left = left + value end
    T.check("LUM-382 le mur est allumé", left > 0, left)
    dbg.set("image", "enabled", 0); T.wait(20)
    left = 0
    for _, value in ipairs(flow("artnet", 5).values) do left = left + value end
    T.equal("LUM-382 la source éteinte, le mur s'éteint", left, 0)
    dbg.set("image", "enabled", 1); T.wait(30)
    left = 0
    for _, value in ipairs(flow("artnet", 5).values) do left = left + value end
    T.check("LUM-382 et revient avec elle", left > 0, left)
    dbg.delete("image"); T.wait(20)
    left = 0
    for _, value in ipairs(flow("artnet", 5).values) do left = left + value end
    T.equal("LUM-383 la source supprimée, le mur s'éteint", left, 0)

    -- Quatre couleurs, une par coin : la première LED est en haut à gauche, la suite va vers la droite, puis descend.
    local side, rows = 64, {}
    local corners = { { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 }, { 255, 255, 255 } }
    for y = side - 1, 0, -1 do                  -- un BMP se range du bas vers le haut
        local row = {}
        for x = 0, side - 1 do
            local c = corners[(y >= side // 2 and 2 or 0) + (x >= side // 2 and 2 or 1)]
            row[#row + 1] = string.char(c[3], c[2], c[1])
        end
        rows[#rows + 1] = table.concat(row)
    end
    local path, pixels = T.tmp("coins.bmp"), table.concat(rows)
    local file = assert(io.open(path, "wb"))
    file:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, side, side, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    file:close()
    add("MultiTextureBankNode", "coins", { presets = path, slot_count = "1" })
    set("mur", { pixel_count_x = 4, pixel_count_y = 2 })
    dbg.link("coins", "slot_0", "mur", "source_texture"); T.ready(60); T.wait(20)
    local function led(place) return string.format("%d,%d,%d", L.value(1, place * 3 - 2), L.value(1, place * 3 - 1), L.value(1, place * 3)) end
    T.equal("LUM-384 le mur montre l'image à l'endroit", led(1) .. " " .. led(4) .. " " .. led(5) .. " " .. led(8), "255,0,0 0,255,0 0,0,255 255,255,255")
    set("mur", { pixel_format = "RGBW" }); T.wait(12)
    T.equal("LUM-385 en RGBW, le blanc va à la LED blanche", string.format("%d,%d,%d,%d", L.value(1, 29), L.value(1, 30), L.value(1, 31), L.value(1, 32)), "0,0,0,255")
end

-- ── Anciens projets ─────────────────────────────────────────────────────────

local function before()
    fresh()
    local path = T.tmp("ancien.bbfx-project")
    local file = assert(io.open(path, "wb"))
    file:write([[{"version":"3.8.0","graph":{"links":[],"nodes":[
        {"id":"console","type":"ArtnetOutputNode","params":{"dest_ip":"2.0.0.1","universe":0,"channel_count":4},"ports":{"ch1":0.5}},
        {"id":"mur","type":"ArtnetVideoMapperNode","params":{"target_ip":"255.255.255.255","start_universe":0,"pixel_format":"RGBW"}}]}}]])
    file:close()
    dbg.load(path); T.wait(10)
    os.remove(path)
    T.equal("LUM-390 l'adresse d'un ancien projet reste", dbg.get_param("console", "dest_ip"), "2.0.0.1")
    T.equal("LUM-390 son univers aussi", tostring(dbg.get_param("console", "universe")), "0")
    T.equal("LUM-390 et le blanc de ses LED", dbg.get_param("mur", "white"), "brightest")
    T.check("LUM-390 il ne part plus sans accord, et le dit", not L.desk().sending and dbg.node_error("console") == dbg.tr("Sending to the lamps is off: turn it on in Lights"), dbg.node_error("console"))
    local page = D.pages()[1] or {}
    T.check("LUM-391 son boîtier est connu du service", page.address == "2.0.0.1" and page.remote == 0, page.address)
    T.equal("LUM-851 une adresse de diffusion reste écrite dans le projet", dbg.get_param("mur", "target_ip"), "255.255.255.255")
    T.equal("LUM-851 mais rien n'y part, et le mur dit pourquoi", dbg.node_error("mur"), dbg.tr("This address reaches every device of the network: give the one of the box"))
    local everyone = false
    for _, one in ipairs(D.pages()) do everyone = everyone or one.address == "255.255.255.255" end
    T.check("LUM-851 elle n'est la page de personne", not everyone)
    add("ArtnetOutputNode", "neuf"); add("ArtnetVideoMapperNode", "neuf_mur")
    T.check("LUM-392 un nœud neuf ne vise aucune adresse", dbg.get_param("neuf", "dest_ip") == "" and dbg.get_param("neuf_mur", "target_ip") == "" and dbg.get_param("neuf_mur", "white") == "shared")
    dbg.new(); T.wait(4)
end

-- ── Où est le zéro ──────────────────────────────────────────────────────────

--- Écrit une fiche dans le dossier de l'utilisateur ; rend son nom.
local written = {}
local function sheet(name, channels, more)
    if not written[name] then
        T.make_folder(USER .. "/documents/fixtures/essai")
        local file = assert(io.open(USER .. "/documents/fixtures/essai/" .. name .. ".json", "wb"))
        file:write('{"maker":"Essai","model":"' .. name .. '","kind":"par","beam":{"angle":[20,20]},' .. (more or "") .. '"modes":[{"channels":[' .. channels .. ']}]}')
        file:close()
        written[name] = true
    end
    return "essai/" .. name
end
local function lamp(name, profile, channel, values)
    add("FixtureNode", name, { profile = profile, count = 1, universe = 1, channel = channel })
    set(name, { dimmer = 1, ["color.r"] = 1, ["color.g"] = 1, ["color.b"] = 1 }); set(name, values)
end
local FLIPPED = function() return sheet("fil-retourne", '{"does":"dimmer","inverted":true}') end
local SHUTTER = function() return sheet("fil-obturateur", '{"does":"strobe","ranges":[{"dmx":[0,9],"is":"closed"},{"dmx":[10,19],"is":"open"},{"dmx":[20,120],"is":"flashes","value":[1,20]}]},"focus"') end
local SHARED = function() return sheet("fil-partage", '{"does":"dimmer","ranges":[{"dmx":[0,0],"is":"closed"},{"dmx":[1,127],"is":"flashes","value":[1,20]},{"dmx":[128,255],"is":"value"}]}') end
local BAR = function() return sheet("fil-barre", '"dimmer",{"each_cell":["red","green","blue"]}', '"cells":{"columns":4,"rows":1,"step":[0.1,0],"colored":true},') end

--- Trois lampes dont le noir n'est pas l'octet 0, un moteur, le même univers en Art-Net et en sACN.
local function stubborn()
    fresh({ route("artnet", 5), route("sacn", 9) }, true)
    lamp("retourne", FLIPPED(), 1); lamp("obturateur", SHUTTER(), 2); lamp("partage", SHARED(), 4)
    add("DmxOutputNode", "moteur", { universe = 1, channel = 20, count = 1, in_dark = "keep" }); dbg.set("moteur", "ch1", 0.5)
    T.wait(20)
end
local function seen(one) return one and string.format("%d %d %d %d", one.values[1], one.values[2], one.values[4], one.values[20]) or "rien reçu" end
local function lit(id)
    local all = select(2, settled("artnet", 5))
    for _, name in ipairs { "artnet:5", "sacn:9" } do T.equal(id .. " " .. name .. " : les trois lampes sont allumées", seen(all.flows[name]), "0 14 255 128") end
end
--- Le noir, reçu par le boîtier : la lampe retournée à 255, l'obturateur dans sa plage fermée, le gradateur partagé hors de ses éclats.
local function black(id, how, moment)
    local all = moment or select(2, settled("artnet", 5))
    for _, name in ipairs { "artnet:5", "sacn:9" } do
        local one = all.flows[name]
        T.check(id .. " " .. name .. " : " .. how .. " éteint les trois lampes, moteur en place", seen(one) == "255 0 0 128" and one.same >= 3, seen(one) .. ", " .. (one and one.same or 0) .. " fois")
    end
end

--- Après l'arrêt simulé, l'envoi reprend. Rien n'ayant changé, les valeurs ne repartent qu'au prochain rappel (0,8 s).
local function breathe() D.breathe(); seconds(1) end

local function zeros()
    if not start() then return T.check("LUM-852 le faux boîtier répond", false) end
    stubborn(); lit("LUM-852")
    L.desk { blackout = true }; black("LUM-852", "le noir"); L.desk { blackout = false }; lit("LUM-852")
    L.desk { master = 0 }; black("LUM-852", "le maître à zéro"); L.desk { master = 1 }
    for _, name in ipairs { "retourne", "obturateur", "partage" } do dbg.set(name, "enabled", 0) end
    black("LUM-853", "un nœud éteint")
    for _, name in ipairs { "retourne", "obturateur", "partage" } do dbg.set(name, "enabled", 1) end
    lit("LUM-853")
    L.desk { frozen = true }; T.wait(4)
    for _, name in ipairs { "retourne", "obturateur", "partage" } do dbg.set(name, "enabled", 0) end
    lit("LUM-854")
    L.desk { blackout = true }; black("LUM-854", "gelé, le noir"); L.desk { blackout = false }; lit("LUM-854")
    D.last_breath(); T.wait(10)
    black("LUM-854", "gelé, l'arrêt brutal", box())
    breathe(); L.desk { frozen = false }
    for _, name in ipairs { "retourne", "obturateur", "partage" } do dbg.set(name, "enabled", 1) end
    lit("LUM-855")
    D.last_breath(); T.wait(10)
    black("LUM-855", "l'arrêt brutal", box())
    breathe(); lit("LUM-855")
    L.allow(false); black("LUM-855", "l'accord retiré")
    L.allow(true); lit("LUM-856")
    for _, name in ipairs { "retourne", "obturateur", "partage" } do dbg.delete(name) end
    black("LUM-856", "un nœud supprimé")
    stubborn(); lit("LUM-856")
    dbg.new(); black("LUM-856", "changer de projet")

    -- La scène quittée.
    stubborn()
    dbg.scene_make("Lampes", { "retourne", "obturateur", "partage" }); T.wait(4)
    add("LuaAnimationNode", "vide"); dbg.scene_make("Vide", { "vide" }); T.wait(4)
    dbg.scene_show("Lampes"); T.wait(150); lit("LUM-857")
    dbg.scene_show("Vide"); T.wait(150); black("LUM-857", "la scène quittée")

    -- Le maître descend : l'octet reste hors des éclats, et chaque lampe ne fait que baisser.
    stubborn()
    local bad, last = nil, { 0, 255 }
    tell("reset"); tell("watch 4")
    for i = 20, 0, -1 do
        L.desk { master = i / 20 }; T.wait(3)
        local flipped, shared = L.value(1, 1), L.value(1, 4)
        if shared > 0 and shared < 128 or shared > last[2] or flipped < last[1] or (L.value(1, 2) ~= 14 and L.value(1, 2) ~= 0) then bad = bad or i * 5 .. " % : " .. flipped .. " " .. shared end
        last = { flipped, shared }
    end
    T.check("LUM-858 du maître plein à zéro, aucun gradateur ne passe par ses éclats", not bad, bad)
    T.wait(12)
    local crossed
    for _, one in ipairs(flow("artnet", 5).track) do if one[2] > 0 and one[2] < 128 then crossed = one[2] end end
    T.check("LUM-858 ni sur le câble", not crossed, crossed)
    T.equal("LUM-858 et tout est éteint à la fin", last[1] .. " " .. L.value(1, 2) .. " " .. last[2], "255 0 0")
    L.desk { master = 1 }
end

-- ── Toutes les fiches livrées ───────────────────────────────────────────────

local function sheets()
    local from = dbg.steady()
    local found = D.sheets()
    print(string.format("MESURE %d modes contrôlés en %.1f s ; %d n'ont rien qui les éteigne, et leur nœud le dit", found.modes, dbg.steady() - from, #found.never))
    T.check("LUM-859 tout le catalogue se lit", found.modes > 6000, found.modes)
    for _, one in ipairs {
        { "LUM-859", "dark", "le noir éteint chaque appareil" }, { "LUM-860", "master", "un maître qui descend ne fait clignoter personne" },
        { "LUM-861", "flashes", "aucun appareil ne clignote plus vite que demandé" }, { "LUM-862", "rest", "un canal que rien ne règle garde son octet de repos" },
        { "LUM-863", "full", "à pleine force, chacun éclaire, sans clignoter" } } do
        local list = found[one[2]]
        T.check(one[1] .. " " .. one[3], #list == 0, #list .. " modes : " .. table.concat(list, " ; ", 1, math.min(#list, 6)))
    end
end

-- ── Éclats de trop ──────────────────────────────────────────────────────────

--- Dix éclats par seconde demandés de toutes les façons ; le câble n'en porte que quatre.
local function crowded()
    if not start() then return T.check("LUM-864 le faux boîtier répond", false) end
    --- `turn(allumé)` bascule vingt fois par seconde. Rend les éclats par seconde comptés sur `watched`, et ceux demandés.
    local function beat(watched, dim, bright, turn)
        tell("reset"); tell("watch " .. watched); T.wait(4)
        local from, on, turned, asked = dbg.steady(), false, 0, 0
        while dbg.steady() - from < 4 do
            if dbg.steady() - turned >= 0.05 then
                on, turned = not on, dbg.steady()
                if on then asked = asked + 1 end
                turn(on)
            end
            T.wait(1)
        end
        local count, low, brightest = 0, true, 0
        for _, one in ipairs(flow("artnet", 5).track) do
            brightest = math.max(brightest, one[2])
            if one[2] < dim then low = true elseif one[2] > bright and low then count, low = count + 1, false end
        end
        return count / 4, asked / 4, brightest
    end
    local function judge(id, what, watched, dim, bright, turn)
        L.desk { limit = 0 }; T.wait(20)
        local free, wanted = beat(watched, dim, bright, turn)
        L.desk { limit = 4 }; T.wait(70)
        local held, tried, brightest = beat(watched, dim, bright, turn)
        print(string.format("MESURE %s : %.1f éclats par seconde sur %.1f sans limite, %.1f sur %.1f avec", what, free, wanted, held, tried))
        T.timed(id .. " " .. what .. " : assez d'images par seconde pour en juger", tried > 5.5 and free > wanted * 0.7, free .. " sur " .. wanted)
        T.check(id .. " " .. what .. " : quatre éclats par seconde au plus", held <= 4.5, held)
        T.check(id .. " " .. what .. " : la lumière n'est pas coupée pour autant", brightest > bright, brightest)
    end
    local function one(name, profile) return function() fresh({ route("artnet", 5) }, true); lamp(name, profile, 1); T.wait(20) end end
    one("a", FLIPPED())()
    judge("LUM-864", "gradateur retourné", "-1", 90, 165, function(on) dbg.set("a", "dimmer", on and 1 or 0) end)
    one("a", SHUTTER())()
    judge("LUM-864", "obturateur seul", "1", 6, 12, function(on) dbg.set("a", "dimmer", on and 1 or 0) end)
    one("a", SHARED())()
    judge("LUM-864", "gradateur qui partage ses éclats", "1", 160, 200, function(on) dbg.set("a", "dimmer", on and 1 or 0) end)
    one("a", BAR())()
    judge("LUM-865", "couleurs sous un gradateur fixe", "1*2", 90, 165, function(on) for _, c in ipairs { "r", "g", "b" } do dbg.set("a", "color." .. c, on and 1 or 0) end end)
    fresh({ route("artnet", 5) }, true)
    add("DmxOutputNode", "fixe", { universe = 1, channel = 1, count = 1 }); add("DmxOutputNode", "battu", { universe = 1, channel = 2, count = 1 })
    dbg.set("fixe", "ch1", 1); dbg.set("battu", "ch1", 1); T.wait(20)
    judge("LUM-866", "un nœud éteint et rallumé", "1+2", 145, 200, function(on) dbg.set("battu", "enabled", on and 1 or 0) end)
    L.desk { frozen = true }; T.wait(4)
    judge("LUM-867", "le noir battu sur un câble gelé", "1", 90, 165, function(on) L.desk { blackout = not on } end)
    L.desk { frozen = false, blackout = false }
end

-- ── À qui sont les canaux ───────────────────────────────────────────────────

local function owners()
    if not start() then return T.check("LUM-868 le faux boîtier répond", false) end
    -- Un univers laissé à une console.
    fresh({ route("artnet", 5), route("artnet", 6, 2) }, true)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); add("DmxOutputNode", "moteur", { universe = 1, channel = 20, count = 1, in_dark = "keep" })
    add("DmxOutputNode", "autre", { universe = 2, count = 1 })
    dbg.set("lampe", "ch1", 1); dbg.set("moteur", "ch1", 0.5); dbg.set("autre", "ch1", 1); T.wait(20)
    dbg.create("LuaAnimationNode", "oreille"); T.wait(4)
    function _G.lum_heed() D.heed(1) end
    dbg.write_code("oreille", "lum_heed()"); T.wait(20)
    local now = flow("artnet", 5)
    seconds(1.2)
    T.check("LUM-868 écouté, mais écrit par BBFx aussi : il part toujours", flow("artnet", 5).count > now.count)
    dbg.delete("lampe"); dbg.delete("moteur"); T.wait(20)
    now = flow("artnet", 5)
    T.check("LUM-868 rendu à la console : le noir d'abord, moteur en place", now.values[1] == 0 and now.values[20] == 128, head(now.values, 20))
    seconds(1.5)
    local later, all = flow("artnet", 5)
    T.equal("LUM-868 puis plus une trame, même de moteur", later.count, now.count)
    T.check("LUM-868 les autres univers continuent", all.flows["artnet:6"].age < 1.1 and all.flows["artnet:6"].values[1] == 255, all.flows["artnet:6"].age)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); dbg.set("lampe", "ch1", 1); T.wait(20)
    T.equal("LUM-868 un nœud qui y écrit le reprend", flow("artnet", 5).values[1], 255)
    dbg.delete("oreille"); T.wait(4); _G.lum_heed = nil

    -- Le projet suivant ne reçoit rien du précédent, que l'on ait envoyé ou non.
    fresh { route("artnet", 5) }
    add("DmxOutputNode", "brouillard", { universe = 1, channel = 100, count = 1, in_dark = "keep" }); dbg.set("brouillard", "ch1", 1); T.wait(10)
    T.equal("LUM-869 la machine du premier projet, sans envoi", L.value(1, 100), 255)
    dbg.new(); T.wait(4)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); dbg.set("lampe", "ch1", 1); T.wait(4)
    tell("reset"); tell("watch 100"); L.allow(true); T.wait(20)
    now = flow("artnet", 5)
    local most = 0
    for _, one in ipairs(now and now.track or { { 0, 999 } }) do most = math.max(most, one[2]) end
    T.check("LUM-869 elle ne se met jamais en marche dans le suivant", now and now.values[1] == 255 and most == 0, most)

    -- Couper puis remettre l'envoi ne ramène aucun moteur à zéro.
    fresh({ route("artnet", 5) }, true)
    add("DmxOutputNode", "lyre", { universe = 1, channel = 20, count = 1, in_dark = "keep" }); dbg.scene_make("Lyres", { "lyre" }); T.wait(4)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); dbg.scene_make("Lampe", { "lampe" }); T.wait(4)
    dbg.set("lyre", "ch1", 0.5); dbg.set("lampe", "ch1", 1)
    dbg.scene_show("Lyres"); T.wait(120); dbg.scene_show("Lampe"); T.wait(150)
    T.equal("LUM-870 la lyre d'une scène qui dort garde sa place", flow("artnet", 5).values[20], 128)
    tell("reset"); tell("watch 20"); D.send(false); T.wait(20); D.send(true); T.wait(20)
    now = flow("artnet", 5)
    local least = 255
    for _, one in ipairs(now and now.track or {}) do least = math.min(least, one[2]) end
    T.check("LUM-870 l'envoi coupé puis remis, elle n'a pas bougé", now and now.values[20] == 128 and now.values[1] == 255 and least == 128, least)
end

-- ── Adresses ────────────────────────────────────────────────────────────────

local function addresses()
    if not start() then return T.check("LUM-871 le faux boîtier répond", false) end
    fresh({}, true)
    local everyone = dbg.tr("This address reaches every device of the network: give the one of the box")
    local sent, why = bbfx.artnet.send("255.255.255.255", 0, 1, 255)
    T.check("LUM-871 Lua n'envoie pas à tout le réseau", sent == false and why == everyone, why)
    D.routes { route("artnet", 5, 1, { address = "127.255.255.255" }) }
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); dbg.set("lampe", "ch1", 1)
    local before = D.packets(); T.wait(20)
    T.check("LUM-871 une route non plus, et le dit", D.packets() == before and L.routes()[1].error == everyone, L.routes()[1].error)

    -- Deux écritures de la même adresse sont un seul boîtier.
    fresh()
    D.routes { route("artnet", 5), route("artnet", 5, 2, { address = BOX .. ":" .. PORT }) }
    add("DmxOutputNode", "a", { universe = 1, count = 1 }); add("DmxOutputNode", "b", { universe = 2, count = 2 })
    dbg.set("a", "ch1", 0.2); dbg.set("b", "ch2", 1)
    D.send(true); T.wait(40)
    local now = flow("artnet", 5)
    T.check("LUM-872 deux écritures d'une adresse : un seul flux, sans trou dans les numéros", now and now.breaks == 0 and now.values[1] == 51 and now.values[2] == 255 and now.distinct <= 2,
        now and now.breaks .. " trous, " .. now.distinct .. " contenus, " .. head(now.values, 2))

    -- Une valeur donnée par Lua suit son boîtier, même si une route vers lui apparaît.
    fresh(); D.send(true)
    bbfx.artnet.send(BOX, 40, 1, 200); T.wait(20)
    T.equal("LUM-873 la valeur donnée par Lua", flow("artnet", 40).values[1], 200)
    L.routes { route("artnet", 40, 3) }; T.wait(20)
    T.equal("LUM-873 une route vers ce boîtier la garde", flow("artnet", 40).values[1], 200)
    T.equal("LUM-873 dans l'univers du projet", L.value(3, 1), 200)
    bbfx.artnet.release(BOX, 40); T.wait(20)
    T.equal("LUM-873 rendue, elle s'éteint", flow("artnet", 40).values[1], 0)

    -- Ce qu'un arrêt brutal saurait éteindre : tous les univers, si nombreux soient-ils.
    fresh()
    local routes = {}
    for i = 1, 600 do routes[i] = route("artnet", 1000 + i, i, { address = "127.0.0.9" }) end      -- personne n'y écoute
    D.routes(routes)
    dbg.create("LuaAnimationNode", "plein"); T.wait(4)
    function _G.lum_fill() D.fill(600, 9) end
    dbg.write_code("plein", "lum_fill()"); D.send(true); T.wait(30)
    T.equal("LUM-874 six cents univers : six cents noirs prêts", D.prepared(), 600)
    D.send(false); T.wait(20)
    dbg.delete("plein"); T.wait(4); _G.lum_fill = nil
    D.routes {}
end

-- ── Beaucoup de monde ───────────────────────────────────────────────────────

local function crowds()
    if not start() then return T.check("LUM-875 le faux boîtier répond", false) end
    fresh()
    for i = 0, 29 do add("DmxInputNode", "u" .. i, { protocol = "sacn", universe = 100 + i, count = 1 }) end
    T.wait(30)
    tell("show sacn 127.0.0.4 group 100 30 200 1000")
    local missing = {}
    T.wait_until(function()
        missing = {}
        for i = 0, 29 do if out("u" .. i, "connected") ~= 1 then missing[#missing + 1] = 100 + i end end
        return #missing == 0
    end, 400)
    T.check("LUM-875 trente univers en envoi groupé, trente reçus", #missing == 0, #missing .. " muets : " .. table.concat(missing, " "))
    T.check("LUM-875 chacun le sien", math.abs(out("u7", "ch1") - (31 * 107 + 3) % 256 / 255) < 0.003, out("u7", "ch1"))

    fresh { route("artnet", 0x123) }
    add("DmxInputNode", "foule", { protocol = "sacn", universe = 61, count = 1 }); add("ArtnetInputNode", "oreille", { universe = 0x123, channel_count = 1 }); T.wait(30)
    tell("reset"); tell("crowd 127.0.0.1 61 300")
    T.wait_until(function() return out("foule", "connected") == 1 end, 240)
    T.wait(20)
    local count, most = 0, 0
    for _, one in ipairs(L.sources()) do if one.protocol == "sacn" and one.universe == 61 then count, most = count + 1, math.max(most, one.priority) end end
    T.check("LUM-876 trois cents sources d'un coup : seize sont suivies", count >= 1 and count <= 16, count)
    T.equal("LUM-876 une priorité que la norme ne connaît pas vaut la plus haute", most, 200)
    seconds(1)
    -- Chaque recherche vient d'un port différent : la réponse revient aussi au port de la norme, où le boîtier l'entend.
    local answers = 0
    for _, one in ipairs(box().answers) do local read = D.read("artnet", one.packet); if read and read.name == "BBFx" then answers = answers + 1 end end
    T.check("LUM-877 trois cents recherches d'un coup : des réponses, au port de la norme, mais pas trois cents", answers >= 1 and answers <= 200, answers)
end

--- Un autre programme tient le port sans le partager.
local function beside()
    if not start() then return T.check("LUM-878 le faux boîtier répond", false) end
    fresh()
    local port, script = PORT + 20, T.tmp("tient.py")
    local file = assert(io.open(script, "wb"))
    file:write(string.format([[
import socket, time
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
if hasattr(socket, "SO_EXCLUSIVEADDRUSE"): s.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
s.bind(("0.0.0.0", %d))
time.sleep(12)
]], port))
    file:close()
    if T.linux then os.execute('python3 -B "' .. script .. '" > /dev/null 2>&1 &') else os.execute('start "" /b python -B "' .. script .. '"') end
    seconds(1.5)
    D.port(port)
    add("DmxInputNode", "art", { protocol = "artnet", universe = 7, count = 1 })
    T.wait_until(function() return D.problem("artnet") ~= "" end, 400)
    local why = D.problem("artnet")
    local advised = why:find("127.0.0.2", 1, true) ~= nil
    T.check("LUM-878 un port pris se dit", why ~= "", why)
    D.push("127.0.0.2", port, D.artdmx(7, { 99, 0 }, 1)); T.wait(20)
    T.equal("LUM-878 l'adresse conseillée est vraiment entendue, sinon elle n'est pas conseillée", advised, math.abs(out("art", "ch1") - 99 / 255) < 0.003)
    D.port(PORT); dbg.delete("art"); os.remove(script)
end

-- ── Fermeture et arrêt brutal ───────────────────────────────────────────────

local function ending()
    if not start() then return T.check("LUM-395 le faux boîtier répond", false) end
    fresh({ route("artnet", 5) }, true)
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); add("DmxOutputNode", "moteur", { universe = 1, channel = 20, count = 1, in_dark = "keep" })
    dbg.set("lampe", "ch1", 1); dbg.set("moteur", "ch1", 0.5); T.wait(20)
    D.last_breath(); T.wait(10)
    local now = flow("artnet", 5)
    T.check("LUM-395 le dernier souffle éteint, moteur en place", now.values[1] == 0 and now.values[20] == 128, head(now.values, 20))
    local count = now.count
    seconds(1.2)
    T.equal("LUM-395 et plus rien ne part après lui", flow("artnet", 5).count, count)
    breathe()

    -- Un boîtier qui montre ses univers ensemble attend le signal : sans lui, le noir reste dans sa mémoire.
    fresh({}, true)
    D.routes { route("artnet", 5, 1, { sync = true }) }
    add("DmxOutputNode", "lampe", { universe = 1, count = 1 }); dbg.set("lampe", "ch1", 1); T.wait(20)
    D.last_breath(); T.wait(10)
    local all = box()
    now = all.flows["artnet:5"]
    T.check("LUM-879 « ensemble » coché, l'arrêt brutal envoie le signal après le noir", now and now.values[1] == 0 and now.same >= 3 and all.signals >= 1, all.signals .. " signaux après la dernière trame")
    breathe()
    fresh()

    -- Un second Studio, qui finit de toutes les façons. Il partage la source d'identité du premier, comme deux BBFx d'un même PC.
    local program = os.getenv("BBFX_STUDIO") or (T.linux and "bbfx-studio" or "bbfx-studio.exe")
    local me = D.source()
    local settings, seed = T.tmp("dmx_studio") .. "/settings", io.open(USER .. "/settings/sacn-source.txt", "rb")
    T.make_folder(settings)
    if T.check("LUM-880 l'identité de ce PC est gardée avec les réglages", seed ~= nil) then
        local copy = assert(io.open(settings .. "/sacn-source.txt", "wb"))
        copy:write(seed:read("a")); copy:close(); seed:close()
    end
    -- « crash », « stack » et « heap » : trois fautes ; « exit » : un script s'arrête ; les autres : tests/end_studio.py.
    for _, way in ipairs(T.linux and { "quit", "exit", "crash", "stack", "heap", "hangup" } or { "quit", "exit", "crash", "stack", "heap", "console", "session" }) do
        local script, folder, log, ready = T.tmp("dmx_" .. way .. ".lua"), T.tmp("dmx_studio"), T.tmp("dmx_" .. way .. ".log"), T.tmp("dmx_" .. way .. ".pret")
        local outside = way == "console" or way == "session" or way == "hangup"      -- finis du dehors, une fois le fichier `ready` écrit
        os.remove(ready)
        local file = assert(io.open(script, "wb"))
        file:write(string.format([[
            dbg.dmx.reach("local"); dbg.dmx.port(%d)
            print("IDENTITE " .. dbg.dmx.source().cid)
            dbg.create("DmxOutputNode", "a"); dbg.create("DmxOutputNode", "b")
            local images = 0
            dbg.each_frame(function()
                images = images + 1
                if images == 20 then
                    dbg.light.routes { { universe = 1, protocol = "artnet", address = "%s", remote = 55 }, { universe = 2, protocol = "sacn", address = "%s", remote = 56 } }
                    dbg.set_param("b", "universe", "2"); dbg.set("a", "ch1", 1); dbg.set("b", "ch1", 1); dbg.light.allow(true)
                end
                if images == 80 then
                    if "%s" == "quit" then dbg.quit(0) elseif "%s" == "exit" then os.exit(0) elseif %s then io.open(%q, "wb"):close() else dbg.dmx.crash("%s") end
                end
            end)]], PORT, BOX, BOX, way, way, tostring(outside), ready, way))
        file:close()
        tell("reset")
        local slash = function(path) return T.linux and path or (path:gsub("/", "\\")) end
        local given = T.linux and string.format('BBFX_USER_DIR="%s" BBFX_COMMAND_PORT=33549 ', folder) or string.format('set "BBFX_USER_DIR=%s" && set "BBFX_COMMAND_PORT=33549" && ', slash(folder))
        local whole = (T.linux and "./" or ".\\") .. program
        if outside then T.shell(given .. (T.linux and "python3" or "python") .. string.format(' -B "%s" %s "%s" "%s" "%s" "%s"', TESTS .. "end_studio.py", way, ready, log, whole, script))
        else T.shell(given .. whole .. ' "' .. script .. '" > "' .. slash(log) .. '" 2>&1') end
        T.wait(10)
        all = box()
        local art, stream = all.flows["artnet:55"], all.flows["sacn:56"]
        T.check("LUM-396 " .. way .. " : les lampes étaient allumées", art and art.distinct == 2 and stream and stream.distinct == 2, art and art.distinct)
        T.check("LUM-397 " .. way .. " : le noir est arrivé en Art-Net", art and art.tail >= 3, art and art.tail)
        T.check("LUM-398 " .. way .. " : en sACN aussi, puis la fin du flux", stream and stream.tail >= 3 and stream.ended >= 3, stream and stream.ended)
        if way == "quit" then
            local file = io.open(log, "rb")
            local other = file and file:read("a"):match("IDENTITE (%x+)")
            if file then file:close() end
            T.check("LUM-880 deux BBFx ouverts ensemble sur un PC sont deux sources", other and #other == 32 and other ~= me.cid, other)
        end
        os.remove(script); os.remove(ready)
    end
    -- Une faute qui tient un verrou ne doit ni bloquer la fermeture, ni laisser un rapport vide.
    local kind, small, kept = T.linux and ".txt" or ".dmp", {}, dbg.list_files(settings .. "/crashes", T.linux and ".txt" or ".dmp")
    for _, name in ipairs(kept) do
        local file = io.open(settings .. "/crashes/" .. name .. kind, "rb")
        local size = file and #file:read("a") or 0
        if file then file:close() end
        if size < 1000 then small[#small + 1] = name .. " : " .. size .. " octets" end
    end
    T.check("LUM-882 chaque faute laisse un rapport lisible, aucun n'est vide", #kept >= 2 and #small == 0, #kept .. " rapports ; " .. table.concat(small, " ; "))
end

--- Le moteur sans Studio : `bbfx --dmx script.lua`, une séance de six secondes.
local function engine()
    if not start() then return T.check("LUM-881 le faux boîtier répond", false) end
    fresh()
    local program, folder = os.getenv("BBFX_ENGINE") or (T.linux and "bbfx" or "bbfx.exe"), T.tmp("dmx_moteur")
    local file = io.open(program, "rb")
    if not T.check("LUM-881 le moteur est à côté du Studio", file ~= nil, program) then return end
    file:close()
    T.make_folder(folder)
    local script, log = T.tmp("dmx_moteur.lua"), T.tmp("dmx_moteur.log")
    file = assert(io.open(script, "wb"))
    file:write(string.format([[
        local ok, why = bbfx.artnet.send("%s", 57, 1, 200)
        print("ENVOI", ok, why)
        local from = os.time()
        bbfx.Animator.instance():addNode(bbfx.LuaAnimationNode("fin", function() if os.time() - from >= 6 then bbfx.Engine.instance():stopRendering() end end))
        ]], BOX))
    file:close()
    tell("reset")
    local given = T.linux and string.format('BBFX_USER_DIR="%s" BBFX_DMX=local BBFX_DMX_PORT=%d ', folder, PORT) or string.format('set "BBFX_USER_DIR=%s" && set "BBFX_DMX=local" && set "BBFX_DMX_PORT=%d" && ', folder:gsub("/", "\\"), PORT)
    T.shell(given .. (T.linux and "./" or ".\\") .. program .. ' --dmx "' .. script .. '" > "' .. (T.linux and log or log:gsub("/", "\\")) .. '" 2>&1')
    T.wait(10)
    local now = flow("artnet", 57)
    T.check("LUM-881 le moteur seul éteint ses lampes en finissant", now and now.tail >= 3 and now.span > 4, now and now.tail .. " noirs après " .. now.span .. " s")
    T.check("LUM-881 aussitôt, quelle que soit la durée de la séance", now and now.longest < 1.5, now and now.longest)
    os.remove(script)
end

local suite = T.parts {
    { "Octets", bytes },
    { "Accord", consent },
    { "Cadence", rate, timed = true },
    { "Le noir", dark },
    { "Où est le zéro", zeros },
    { "Toutes les fiches", sheets },
    { "Éclats de trop", crowded, timed = true },
    { "À qui sont les canaux", owners },
    { "Adresses", addresses },
    { "Scènes", scenes },
    { "Export", export },
    { "Limite d'éclats", flashes, timed = true },
    { "Deux octets", fine },
    { "Réception", hearing },
    { "Recherche", searching },
    { "Beaucoup de monde", crowds },
    { "Port pris", beside },
    { "sACN", streaming },
    { "Lua", scripts },
    { "Mur de LED", wall, timed = true },
    { "Anciens projets", before },
    { "Fermeture", ending },
    { "Moteur seul", engine },
}

return function()
    L = dbg.light
    local reach, port, routes = D.reach(), D.port(), L.routes()
    D.reach("local"); D.port(PORT)
    suite()
    D.breathe()
    L.allow(false)
    dbg.new(); T.wait(10)
    L.desk { limit = 4 }
    L.routes(routes)
    if running then tell("stop") end
    os.remove(REPORT)
    D.port(port); if reach == "off" then D.reach("off") end
end
