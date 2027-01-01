-- v360_link.lua — deux BBFx jouent le même show (OBJ-360-710 à 714).
--
-- Lancé deux fois en même temps, avec BBFX_ROLE=leader et BBFX_ROLE=follower et un même dossier
-- d'échange BBFX_MEET : l'un mène, l'autre suit, chacun note ce qu'il joue et l'autre compare.

package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

local ROLE, MEET = os.getenv("BBFX_ROLE"), os.getenv("BBFX_MEET")
local HOLD = tonumber(os.getenv("BBFX_HOLD") or "20")       -- secondes de tenue mesurées

local function put(name, text)
    local file = assert(io.open(MEET .. "/" .. name .. ".part", "w"))
    file:write(text or "ok")
    file:close()
    os.remove(MEET .. "/" .. name)
    os.rename(MEET .. "/" .. name .. ".part", MEET .. "/" .. name)
end

local function get(name, seconds)
    local from, text = dbg.steady(), nil
    while not text and dbg.steady() - from < (seconds or 60) do
        local file = io.open(MEET .. "/" .. name, "r")
        if file then text = file:read("a") file:close() else T.wait(1) end
    end
    return text
end

--- Attend selon l'horloge du PC : les deux n'ont pas la même cadence d'images.
local function rest(seconds)
    local from = dbg.steady()
    while dbg.steady() - from < seconds do T.wait(1) end
end

--- Attend qu'un ordre soit suivi, cinq secondes au plus : un PC chargé allonge les images des deux côtés. Garde
--- le plus long retard au-delà du délai que celui qui mène laisse à chaque ordre.
local latest = 0
local function followed(state)
    local from = dbg.steady()
    if state() then return end
    while not state() and dbg.steady() - from < 5 do T.wait(1) end
    latest = math.max(latest, dbg.steady() - from)
end

--- La même petite scène des deux côtés.
local function show()
    dbg.new()
    T.wait(4)
    for _, name in ipairs({ "rouge", "bleu" }) do dbg.create("SceneObjectNode", name) end
    dbg.create("MathNode", "calcul")
    T.wait(5)
    dbg.scene_make("Rouge", { "rouge" })
    T.wait(4)
    dbg.scene_make("Bleu", { "bleu" })
    T.wait(4)
    dbg.fader_assign(0, "calcul", "a")
    dbg.fader_assign(1, "calcul", "b")
    dbg.fader_assign(2, "calcul", "t")
    dbg.light.store_look("Attaque")
    dbg.light.store_look("Calme")
    T.wait(3)
end

--- Un export assez long pour qu'un ordre arrive pendant qu'il tourne.
local function export()
    assert(dbg.export_part { target = dbg.user_folder("exports") .. "/lien_" .. ROLE, width = 320, height = 180, fps = 60, from = 0, to = 96 }, dbg.export_error())
    T.wait_until(dbg.exporting, 200)
end

--- Note battement et heure à chaque image pendant tant de secondes.
local function follow_beat(seconds)
    local rows, from = {}, dbg.steady()
    while dbg.steady() - from < seconds do
        T.wait(1)
        local s = dbg.show_state()
        rows[#rows + 1] = string.format("%.6f %.6f", s.at, s.beat)
    end
    return table.concat(rows, "\n")
end

local function parse(text)
    local rows = {}
    for t, b in (text or ""):gmatch("([%d%.%-e]+) ([%d%.%-e]+)") do rows[#rows + 1] = { t = tonumber(t), b = tonumber(b) } end
    return rows
end

--- Écart en secondes, image par image : le battement de l'autre au même instant, sur une droite.
local function gaps(mine, theirs, bpm)
    local list, j = {}, 1
    for _, row in ipairs(mine) do
        while j < #theirs and theirs[j + 1].t < row.t do j = j + 1 end
        local a, z = theirs[j], theirs[j + 1]
        if z and a.t <= row.t and z.t - a.t < 0.2 then
            local there = a.b + (z.b - a.b) * (row.t - a.t) / (z.t - a.t)
            list[#list + 1] = math.abs(row.b - there) * 60 / bpm
        end
    end
    table.sort(list)
    return list
end

-- Réglages écrits jusqu'ici ; un dossier neuf n'en a pas encore.
local function settings_text()
    local file = io.open(dbg.settings_path(), "r")
    if not file then return "" end
    local text = file:read("a")
    file:close()
    return text
end

local steps = {}

steps.leader = {
    { "Mener", function()
        show()
        dbg.tempo(128)
        dbg.link_name("Regie")
        dbg.link_fader(1, true)
        dbg.link_lead()
        T.wait_until(function() return dbg.link_state().code ~= "" end, 300)
        local code = dbg.link_state().code
        -- Quatre signes, un tiret, quatre signes ; lettres et chiffres, sans ceux qui se confondent : I, O, 0 et 1.
        T.check("LNK-001 un code court s'affiche", code:match("^[%u%d]+%-[%u%d]+$") ~= nil and code:find("-", 1, true) == 5
            and #code == 9 and not code:find("[IO01]"), code)
        local settings = settings_text()
        T.check("LNK-002 le code n'est pas écrit dans les réglages", not settings:find(code, 1, true) and not settings:find(code:gsub("%-", ""), 1, true))
        put("code", code)
        T.check("LNK-003 l'autre PC est là", get("inside", 90) ~= nil)
        T.wait(20)
        local s = dbg.link_state()
        T.equal("LNK-004 il est affiché", s.guests[1] and s.guests[1].name, "Salle")
    end },
    { "Battement", function()
        dbg.timeline_paused(false)
        rest(10)
        put("measure")
        put("beats", follow_beat(HOLD))
        get("beats_read", HOLD + 60)
    end },
    { "Ordres", function()
        dbg.scene_show("Rouge", 0)
        rest(0.5)
        put("scene_red")
        get("scene_red_seen")
        dbg.scene_show("Bleu", 0)
        rest(0.5)
        put("scene_blue")
        get("scene_blue_seen")
        dbg.trigger_set_action(0, 3, "chord:Verse")
        dbg.trigger_fire(0, 3)
        rest(0.5)
        put("chord")
        get("chord_seen")
        dbg.fader(0, 0.8)
        dbg.fader(1, 0.8)
        rest(0.5)
        put("fader")
        get("fader_seen")
        -- Le pupitre de lumière : l'envoi, vers ce PC seulement, puis un look et le noir.
        dbg.light.routes { { universe = 1, address = "127.0.0.1", remote = 0 } }
        dbg.light.allow(true)
        dbg.light.play("look:Attaque@0", true)
        dbg.light.play("master:0.6", true)
        dbg.light.play("blackout", true)
        rest(0.5)
        put("light")
        get("light_seen")
        dbg.light.allow(false)
        dbg.light.play("blackout", true)
        rest(0.5)
        put("dark")
        get("dark_seen")
        dbg.trigger_set_macro(0, 4, { "blackout:on" })
        dbg.trigger_fire(0, 4)
        rest(0.5)
        put("macro")
        get("macro_seen")
        dbg.light.play("blackout:off", true)
        -- Un fader déjà monté, puis partagé : il part sans autre geste.
        dbg.fader(2, 0.7)
        rest(0.3)
        dbg.link_fader(3, true)
        rest(0.5)
        put("shared_later")
        get("shared_later_seen")
        dbg.seek(200)
        rest(1.0)
        local there = dbg.show_state()
        put("jump", there.beat .. " " .. there.at)
        get("jump_seen")
        dbg.timeline_paused(true)
        rest(0.5)
        put("pause", tostring(dbg.show_state().beat))
        get("pause_seen")
        dbg.timeline_paused(false)
        rest(0.5)
        dbg.tempo(140)
        rest(1.5)
        put("tempo")
        get("tempo_seen")
        dbg.panic_all()
        rest(0.8)
        put("panic")
        get("panic_seen")
    end },
    { "Exports", function()
        dbg.scene_show("Rouge", 0)
        rest(0.5)
        put("before_export")
        get("follower_exports", 90)
        dbg.scene_show("Bleu", 0)
        rest(0.3)
        put("changed")
        get("follower_exported", 120)
        -- À son tour : ce que traverse son export ne part pas.
        export()
        dbg.scene_show("Rouge", 0)
        T.check("LNK-054 celui qui mène exporte", dbg.exporting())
        put("leader_exports")
        get("leader_export_seen", 60)
        T.wait_until(function() return not dbg.exporting() end, 6000)
        dbg.scene_show("Bleu", 0)
        dbg.timeline_paused(false)
        rest(0.5)
    end },
    { "Coupure", function()
        dbg.tempo(128)
        dbg.light.allow(true)
        rest(2)
        get("holds")
        local before = dbg.show_state().beat
        dbg.link_mute(true)                 -- le câble est débranché
        dbg.link_skew(-5000)                -- et ce PC a redémarré : son horloge n'est plus la même au retour (LNK-041)
        put("cut", tostring(before))
        rest(tonumber(os.getenv("BBFX_CUT") or "30"))
        dbg.link_mute(false)
        put("back")
        put("beats2", follow_beat(12))
        get("beats2_read", 90)
        dbg.light.allow(false)
    end },
    { "Silence", function()
        dbg.link_hush(true)                 -- plus aucune réponse, la liaison restant ouverte
        put("hushed")
        get("dropped", 60)
        dbg.link_hush(false)
        put("talks")
        get("rejoined", 60)
    end },
    { "Refus", function()
        local s = get("refused", 90)
        T.check("LNK-050 l'autre a fini", s ~= nil)
        T.wait(20)
    end },
}

steps.follower = {
    { "Suivre", function()
        show()
        dbg.tempo(90)
        dbg.timeline_paused(true)
        dbg.link_name("Salle")
        dbg.link_skew(1234.5)               -- l'horloge de l'autre PC n'est pas la nôtre
        local code = assert(get("code", 90))
        dbg.link_look(true)
        T.check("LNK-010 les BBFx du réseau se trouvent", T.wait_until(function() return #dbg.link_state().found > 0 end, 900))
        dbg.link_look(false)
        dbg.link_join("127.0.0.1", "AAAA-AAAA")
        T.check("LNK-011 un mauvais code est refusé", T.wait_until(function() return dbg.link_state().error ~= "" end, 900), dbg.link_state().error)
        T.check("LNK-012 et aucun ordre ne passe", not dbg.link_state().linked and dbg.show_state().paused and dbg.show_state().bpm == 90)
        dbg.link_stop()
        dbg.link_join("127.0.0.1", code:lower():gsub("%-", " "))
        T.check("LNK-013 le bon code relie, sans tiret ni majuscule", T.wait_until(function() return dbg.link_state().linked end, 900), dbg.link_state().error)
        put("inside")
        T.equal("LNK-014 le nom de celui qui mène est affiché", dbg.link_state().leader, "Regie")
    end },
    { "Battement", function()
        get("measure", 60)
        local mine = parse(follow_beat(HOLD))
        T.near("LNK-020 le tempo est celui de l'autre", dbg.show_state().bpm, 128, 0.001)
        T.check("LNK-021 la lecture aussi", not dbg.show_state().paused and dbg.link_state().following)
        local list = gaps(mine, parse(get("beats", HOLD + 60)), 128)
        local worst, typical = list[math.max(1, math.floor(#list * 0.99))] or 1, list[math.max(1, #list // 2)] or 1
        T.check("LNK-022 même battement à 5 ms", #list > 60 and worst < 0.005, string.format("%d images, milieu %.2f ms, 99 %% sous %.2f ms, pire %.2f ms", #list, typical * 1000, worst * 1000, (list[#list] or 1) * 1000))
        put("beats_read")
    end },
    { "Ordres", function()
        get("scene_red")
        followed(function() return dbg.show_state().scene == "Rouge" end)
        T.equal("LNK-030 la scène suit", dbg.show_state().scene, "Rouge")
        put("scene_red_seen")
        get("scene_blue")
        followed(function() return dbg.show_state().scene == "Bleu" end)
        T.equal("LNK-031 la suivante aussi", dbg.show_state().scene, "Bleu")
        put("scene_blue_seen")
        get("chord")
        followed(function() return dbg.chord_active("Verse") end)
        T.check("LNK-032 un accord suit", dbg.chord_active("Verse"))
        put("chord_seen")
        get("fader")
        followed(function() return math.abs(dbg.get("calcul", "a") - 0.8) < 0.01 end)
        T.near("LNK-033 un fader partagé suit", dbg.get("calcul", "a"), 0.8, 0.01)
        T.near("LNK-034 un fader non partagé reste ici", dbg.get("calcul", "b"), 0, 0.01)
        put("fader_seen")
        get("light")
        local function desk() return dbg.light.desk() end
        followed(function() return desk().blackout and dbg.light.consent().holder ~= "" end)
        T.check("LNK-043 le pupitre suit : maître, noir et look", desk().blackout and math.abs(desk().master - 0.6) < 1e-3 and dbg.light.look() == "Attaque", dbg.light.look())
        dbg.light.routes { { universe = 1, address = "127.0.0.1", remote = 0 } }
        dbg.light.press_send() T.wait(3)
        T.check("LNK-044 un seul PC tient les lampes : celui qui mène", dbg.light.consent().holder == "Regie" and not desk().sending and not dbg.light.consent().asking)
        put("light_seen")
        get("dark")
        followed(function() return not desk().blackout and dbg.light.consent().holder == "" end)
        T.check("LNK-045 il arrête d'envoyer : l'autre peut le faire", not desk().blackout and dbg.light.consent().holder == "")
        dbg.light.allow(true) T.wait(2)
        T.check("LNK-046 et il le fait", desk().sending)
        dbg.light.allow(false)
        put("dark_seen")
        get("macro")
        followed(function() return desk().blackout end)
        T.check("LNK-047 le noir d'une macro suit aussi", desk().blackout)
        put("macro_seen")
        get("shared_later")
        local function third() return (select(3, dbg.fader(2))) end
        followed(function() return math.abs(third() - 0.7) < 0.01 end)
        T.near("LNK-053 un fader partagé une fois monté dit où il est", third(), 0.7, 0.01)
        put("shared_later_seen")
        local beat, at = get("jump"):match("(%S+) (%S+)")
        local function away()
            local here = dbg.show_state()
            return here.beat - (tonumber(beat) + (here.at - tonumber(at)) * 128 / 60)
        end
        followed(function() return math.abs(away()) < 0.05 end)
        T.near("LNK-035 un saut suit", away(), 0, 0.05)
        put("jump_seen")
        beat = tonumber(get("pause"))
        followed(function() return dbg.show_state().paused end)
        T.check("LNK-036 la pause suit, à la même place", dbg.show_state().paused and math.abs(dbg.show_state().beat - beat) < 0.02, dbg.show_state().beat .. " pour " .. beat)
        put("pause_seen")
        get("tempo")
        followed(function() return math.abs(dbg.show_state().bpm - 140) < 0.001 end)
        T.near("LNK-037 un nouveau tempo suit", dbg.show_state().bpm, 140, 0.001)
        put("tempo_seen")
        get("panic")
        followed(function() return not dbg.chord_active("Verse") end)
        T.check("LNK-038 PANIC suit", not dbg.chord_active("Verse"))
        T.timed("LNK-039 chaque ordre est suivi en moins d'une demi-seconde", latest == 0, string.format("jusqu'à %.0f ms de plus", latest * 1000))
        put("panic_seen")
    end },
    { "Exports", function()
        get("before_export")
        followed(function() return dbg.show_state().scene == "Rouge" end)
        export()
        put("follower_exports")
        get("changed", 60)
        rest(1)
        T.check("LNK-050 un ordre reçu pendant un export n'y entre pas", dbg.exporting() and dbg.show_state().scene == "Rouge", dbg.show_state().scene)
        T.wait_until(function() return not dbg.exporting() end, 6000)
        followed(function() return dbg.show_state().scene == "Bleu" end)
        T.equal("LNK-051 il est suivi à la fin", dbg.show_state().scene, "Bleu")
        put("follower_exported")
        get("leader_exports", 90)
        rest(1)
        T.equal("LNK-052 ce que joue l'export de celui qui mène ne part pas", dbg.show_state().scene, "Bleu")
        put("leader_export_seen")
        rest(1)
    end },
    { "Coupure", function()
        T.wait_until(function() return dbg.light.consent().holder ~= "" end, 6000)       -- l'autre finit d'abord son export
        local before = dbg.light.consent().holder
        put("holds")
        get("cut", 60)
        rest(5)
        local a = dbg.show_state()          -- « at » : l'instant exact de ce battement
        rest(8)
        local b = dbg.show_state()
        T.near("LNK-040 le réseau coupé, le show continue au même tempo", (b.beat - a.beat) / (b.at - a.at) * 60, 128, 0.1)
        dbg.light.press_send() T.wait(3)
        T.check("LNK-048 celui qui menait ne répond plus : ses lampes sont libres, le bouton pose la question", before == "Regie" and dbg.light.consent().holder == "" and dbg.light.consent().asking, before)
        dbg.press("Escape") T.wait(3)
        get("back", 120)
        local last, worst = dbg.show_state(), 0
        local from = dbg.steady()
        local rows, longest = {}, 0
        while dbg.steady() - from < 12 do
            local start = dbg.steady()
            T.wait(1)
            longest = math.max(longest, dbg.steady() - start)
            local s = dbg.show_state()
            worst = math.max(worst, math.abs(s.beat - last.beat - (s.at - last.at) * 128 / 60))
            last = s
            rows[#rows + 1] = { t = s.at, b = s.beat }
        end
        T.check("LNK-041 le retour ne fait aucun saut", worst < 0.12, worst)
        T.timed("FIX-3064 et n'arrête pas l'image", longest < 0.06, string.format("%.0f ms", longest * 1000))
        local list = gaps({ table.unpack(rows, math.floor(#rows * 0.6)) }, parse(get("beats2", 60)), 128)
        T.check("LNK-042 et le battement est de nouveau le même", #list > 20 and list[math.floor(#list * 0.95)] < 0.005, #list > 0 and list[math.floor(#list * 0.95)] * 1000)
        T.check("LNK-049 revenu, il les reprend", dbg.light.consent().holder == "Regie" and not dbg.light.desk().sending)
        put("beats2_read")
    end },
    { "Silence", function()
        get("hushed", 60)
        local from = dbg.steady()
        while dbg.link_state().linked and dbg.steady() - from < 10 do T.wait(1) end
        T.check("FIX-3060 celui qui mène ne répond plus : c'est dit", not dbg.link_state().linked, dbg.steady() - from)
        put("dropped")
        get("talks", 60)
        T.check("FIX-3061 il répond de nouveau : le show est suivi", T.wait_until(function() return dbg.link_state().linked and dbg.link_state().following end, 900))
        put("rejoined")
    end },
    { "Refus", function()
        dbg.link_stop()
        T.wait(5)
        dbg.link_version("9.9.9")
        dbg.link_join("127.0.0.1")
        T.check("LNK-051 une autre version est refusée, avec la raison", T.wait_until(function() return dbg.link_state().error:find("version", 1, true) ~= nil end, 900), dbg.link_state().error)
        dbg.link_stop()
        dbg.link_version(bbfx.version or "3.6.0")
        dbg.link_join("127.0.0.1")
        T.check("LNK-052 un PC déjà associé revient sans code", T.wait_until(function() return dbg.link_state().linked end, 900), dbg.link_state().error)
        local settings = settings_text()
        T.check(T.keeps_secrets() and "LNK-053 la clé gardée est illisible" or "LNK-053 sans trousseau, aucune clé n'est gardée",
            (settings:find('"' .. T.vault, 1, true) ~= nil) == T.keeps_secrets())
        dbg.link_stop()
        put("refused")
    end },
}

T.run(assert(steps[ROLE], "BBFX_ROLE : leader ou follower"))
