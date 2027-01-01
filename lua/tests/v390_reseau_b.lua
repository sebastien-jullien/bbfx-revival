-- v390_reseau_b.lua — défauts d'avant la 3.9 corrigés dans le réseau et le MIDI : archives, réglages copiés, adresses, refus,
-- en-têtes, contrôleurs (FIX-3050 à FIX-3099). La coupure et le silence entre deux BBFx sont dans v360_link.lua.
--
-- Les en-têtes se lisent sur tests/fake_web.py, sur ce PC. BBFX_GITHUB_API donne son adresse.

local T = require "tests.harness"

local SITE = os.getenv("BBFX_GITHUB_API") or ""
local SCRIPT = (os.getenv("BBFX_REPO") or "../../..") .. "/tests/fake_web.py"
local PAGES = T.tmp("site_reseau")

local function write(path, bytes) local f = assert(io.open(path, "wb")); f:write(bytes); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local bytes = f:read("a"); f:close(); return bytes end

-- ── Archives ────────────────────────────────────────────────────────────────

local function sum(bytes)
    local crc = 0xFFFFFFFF
    for i = 1, #bytes do
        crc = crc ~ bytes:byte(i)
        for _ = 1, 8 do crc = (crc >> 1) ~ ((crc & 1) * 0xEDB88320) end
    end
    return crc ~ 0xFFFFFFFF
end

--- Écrit une archive sans compression. Un fichier : `name`, `body` ; `sum` et `size` : ce qu'elle en dit, au lieu du vrai.
local function archive(path, files)
    local out, list, at = {}, {}, 0
    for _, one in ipairs(files) do
        local said, size = one.sum or sum(one.body), one.size or #one.body
        local entry = string.pack("<I4I2I2I2I2I2I4I4I4I2I2", 0x04034B50, 20, 0, 0, 0, 33, said, #one.body, size, #one.name, 0) .. one.name .. one.body
        list[#list + 1] = string.pack("<I4I2I2I2I2I2I2I4I4I4I2I2I2I2I2I4I4", 0x02014B50, 20, 20, 0, 0, 0, 33, said, #one.body, size, #one.name, 0, 0, 0, 0, 0, at) .. one.name
        out[#out + 1] = entry
        at = at + #entry
    end
    local directory = table.concat(list)
    write(path, table.concat(out) .. directory .. string.pack("<I4I2I2I2I2I4I4I2", 0x06054B50, 0, 0, #files, #files, #directory, at, 0))
end

local ID = "bbfx-essai.archive"
local function manifest()
    return { name = "manifest.json", body = bbfx.json.encode({ id = ID, name = "Archive", version = "1.0.0", type = "Node", bbfx_version = ">=3.5",
        author = { name = "Essais" }, description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" } }) }
end
--- Installe une archive faite de ces fichiers ; rend la réponse, et le dossier du plugin s'il est installé.
local function install(...)
    if bbfx.plugin.info(ID) then bbfx.plugin.uninstall(ID) end
    local path = T.tmp("archive.zip")
    archive(path, { manifest(), { name = "init.lua", body = "return {}" }, ... })
    local done = bbfx.plugin.install(path)
    os.remove(path)
    local info = bbfx.plugin.info(ID)
    return done, info and info.directory
end

local function archives()
    -- « été.lua » tel que l'Explorateur de Windows l'écrit : page 850, sans dire que ce n'est pas de l'UTF-8.
    local done, folder = install({ name = "\x82t\x82.lua", body = "return 42" })
    T.check("FIX-3055 un nom accentué écrit par Windows s'installe", done.ok, done.error)
    T.equal("FIX-3056 sous son vrai nom", folder and read(folder .. "/été.lua"), "return 42")
    done, folder = install({ name = "abime.lua", body = "return 43", sum = sum("return 42") })
    T.check("FIX-3057 un contenu abîmé est refusé, et le dit", not done.ok and tostring(done.error):find("damaged", 1, true) ~= nil and not folder, done.error)
    done, folder = install({ name = "menteur.lua", body = ("x"):rep(1000), size = 0 })
    T.check("FIX-3058 une taille annoncée à zéro, mille octets dedans : refusé", not done.ok and not folder, done.error)
    done, folder = install({ name = "vide.lua", body = "" })
    T.check("FIX-3059 un fichier vraiment vide passe", done.ok and folder and read(folder .. "/vide.lua") == "", done.error)
    if bbfx.plugin.info(ID) then bbfx.plugin.uninstall(ID) end
end

-- ── Show partagé et porte ───────────────────────────────────────────────────

local function link()
    local before = dbg.link_settings()
    T.check("FIX-3051 les réglages du show disent leur PC", before:find('"host":"[^"]+"') ~= nil, before)
    local mine = before:gsub('"identity":"%x+"', '"identity":"0123456789abcdef"')
    dbg.link_settings((mine:gsub('"host":"[^"]*"', '"host":"AUTRE"')))
    T.check("FIX-3052 copiés d'un autre PC, ils ne donnent pas son identité", not dbg.link_settings():find("0123456789abcdef", 1, true))
    dbg.link_settings(mine)
    T.check("FIX-3053 ceux de ce PC, si", dbg.link_settings():find("0123456789abcdef", 1, true) ~= nil)
    dbg.link_settings(before)

    dbg.link_join("192.168.1", "")
    local state = dbg.link_state()
    T.check("FIX-3062 une adresse mal écrite est dite aussitôt", state.role == "alone" and state.error == dbg.tr("This is not a network address"), state.role .. " | " .. state.error)
    dbg.link_join(" 127.0.0.1 ", "AAAA-AAAA")
    T.equal("FIX-3063 des espaces autour ne gênent pas", dbg.link_state().role, "follower")
    dbg.link_stop()
end

local function refusals()
    dbg.remote_set(true, "phare breton 42", false); T.wait(2)
    local id = dbg.visitor("au hasard")
    T.wait_until(function() return dbg.visitor_state(id).refusal ~= "" end, 600)
    local wanted, seen = dbg.tr("wrong key"), false
    T.wait_until(function()
        for _, note in ipairs(dbg.link_notes()) do seen = seen or note:find(wanted, 1, true) ~= nil end
        return seen
    end, 120)
    T.check("FIX-3066 le panneau Réseau dit le refus dans la langue de l'interface", seen, table.concat(dbg.link_notes(), " | "))
    dbg.visitors_leave()
    dbg.remote_set(false, "")

    local function greeting(rounds) return dbg.greeting_read("BBFX show 3.9.0 " .. ("ab"):rep(16) .. " " .. rounds .. " " .. ("cd"):rep(16) .. " 0123456789abcdef") end
    T.check("FIX-3067 un serveur qui demande un million de tours est refusé", greeting(20000) and not greeting(1000000) and not greeting(0))
end

-- ── En-têtes ────────────────────────────────────────────────────────────────

local function headers()
    T.remove_folder(PAGES); T.make_folder(PAGES)
    local words = string.format('-B "%s" %s "%s"', SCRIPT, SITE:match(":(%d+)$") or "0", PAGES)
    if T.linux then os.execute("python3 " .. words .. " > /dev/null 2>&1 &") else os.execute('start "" /b python ' .. words .. " > nul 2>&1") end
    if not T.check("FIX-3080 le site d'essai répond", T.wait_until(function() return read(PAGES .. "/requests.txt") ~= nil end, 900), "BBFX_GITHUB_API=" .. SITE) then return end
    write(PAGES .. "/bonjour", "salut")
    local given = bbfx.http.getSync(SITE .. "/bonjour", 10).headers
    bbfx.http.getSync(SITE .. "/stop", 10)          -- tout de suite : un essai qui s'interrompt ne le laisse pas ouvert
    T.equal("FIX-3081 un en-tête se trouve sous n'importe quelle écriture", table.concat({ given["Content-Length"] or "?", given["content-length"] or "?", given["CONTENT-LENGTH"] or "?" }, " "), "5 5 5")
    T.check("FIX-3082 un absent reste absent", given["X-Absent"] == nil and given[1] == nil)
    T.remove_folder(PAGES)
end

-- ── MIDI ────────────────────────────────────────────────────────────────────

local CC = 0xB0
local function plug(...)
    local names = { ... }
    dbg.midi_ports(names, {})
    T.wait_until(function() return #dbg.midi_devices() == #names end, 600)
    T.wait(2)
end
local function midi(status, one, two) return dbg.midi_in(0, 0.001, status, one, two) end

local function names()
    T.equal("FIX-3070 sous Linux, les numéros du port ne font pas partie du nom", dbg.midi_steady_name("nanoKONTROL2:nanoKONTROL2 MIDI 1 28:0"), "nanoKONTROL2:nanoKONTROL2 MIDI 1")
    T.equal("FIX-3071 un nom qui finit par un chiffre reste entier", dbg.midi_steady_name("Launchpad 2"), "Launchpad 2")
    plug("Clavier")
    dbg.midi_bindings_json('[{"device":"Clavier 28:0","midiType":"cc","number":7,"targetType":"fader","targetIndex":0}]')
    T.check("FIX-3072 un projet d'avant retrouve son appareil", dbg.midi_bindings_json():find('"device":"Clavier"', 1, true) ~= nil, dbg.midi_bindings_json())
    dbg.midi_bindings_json("[]")
end

local function mappings()
    local function shipped(name) return assert(read("data/mappings/" .. name .. ".bbfx-mapping"), name) end
    local empty = {}
    for _, name in ipairs { "apc_mini", "launchpad", "nanokontrol2" } do
        for _, one in ipairs(bbfx.json.decode(shipped(name))) do
            if one.targetType == "port" and one.targetNode == "" then empty[#empty + 1] = name .. " " .. one.number end
        end
    end
    T.equal("FIX-3073 aucune ligne sans effet dans les mappings livrés", table.concat(empty, ", "), "")

    dbg.new(); T.wait(4)
    plug("nanoKONTROL2")
    dbg.create("MathNode", "cible"); T.wait_until(function() return T.exists("cible") end)
    dbg.midi_bindings_json(shipped("nanokontrol2"))
    dbg.performance_mode(true); T.wait(4)
    dbg.trigger_set_action(0, 0, "disable:cible"); dbg.trigger_momentary(0, 0, true); T.wait(1)
    midi(CC, 32, 127)
    T.check("FIX-3074 le premier bouton S du nanoKONTROL2 allume le premier pad", T.wait_until(function() return dbg.trigger_active(0, 0) and not dbg.is_enabled("cible") end))
    midi(CC, 32, 0)
    T.check("FIX-3075 et le relâche", T.wait_until(function() return not dbg.trigger_active(0, 0) and dbg.is_enabled("cible") end))
    dbg.performance_mode(false)
    dbg.midi_bindings_json("[]")
    dbg.new(); T.wait(4)
end

local function taken()
    plug()
    dbg.midi_refuse(true)
    plug("Pris")
    T.check("FIX-3076 un appareil pris par un autre programme ne donne rien", not midi(CC, 7, 10))
    dbg.midi_refuse(false)
    T.check("FIX-3077 rendu, BBFx le reprend tout seul", T.wait_until(function() return midi(CC, 7, 20) end, 900))
    dbg.midi_ports()
end

-- ── OSC ─────────────────────────────────────────────────────────────────────

local function addresses()
    local port = 40000 + (tonumber(os.getenv("BBFX_COMMAND_PORT") or "") or 33195) % 1000
    if not T.check("FIX-3078 le port d'essai s'ouvre", bbfx.osc.listen(port)) then return end
    local last
    local listening = bbfx.osc.on("/tard", function(_, value) last = value end)
    for i = 1, 6000 do
        bbfx.osc.send("127.0.0.1:" .. port, "/essai/" .. i, i)
        if i % 100 == 0 then T.wait(1) end
    end
    T.wait_until(function() return #bbfx.osc.discoveredAddresses() >= 5000 end, 300)
    bbfx.osc.send("127.0.0.1:" .. port, "/tard", 7)
    T.wait_until(function() return last end)
    T.check("FIX-3079 cinq mille adresses retenues au plus, et les autres arrivent quand même", #bbfx.osc.discoveredAddresses() == 5000 and last == 7,
        #bbfx.osc.discoveredAddresses() .. " | " .. tostring(last))
    bbfx.osc.off(listening)
end

return T.parts {
    { "Archives", archives },
    { "Show partagé", link },
    { "Refus", refusals },
    { "En-têtes", headers },
    { "Noms MIDI", names },
    { "Mappings livrés", mappings },
    { "Contrôleur pris", taken },
    { "Adresses OSC", addresses },
}
