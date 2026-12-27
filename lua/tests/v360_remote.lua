-- v360_remote.lua — commandes venues d'un autre PC (OBJ-360-701 à 704).
-- L'autre PC est joué depuis 127.0.0.2 : pour BBFx, seule 127.0.0.1 est « ce PC ».

local T = require "tests.harness"

local PASSWORD = "phare breton 42"

local function visit(password)
    local id = dbg.visitor(password)
    T.wait_until(function()
        local s = dbg.visitor_state(id)
        return s.inside or s.refusal ~= ""
    end, 240)
    return id, dbg.visitor_state(id)
end

--- Envoie une commande et rend sa réponse.
local function ask(id, command, unsigned)
    local before = #dbg.visitor_state(id).answers
    dbg.visitor_say(id, command, unsigned)
    T.wait_until(function() return #dbg.visitor_state(id).answers > before end, 240)
    local answers = dbg.visitor_state(id).answers
    return answers[before + 1] or ""
end

local function contains(list, text)
    for _, one in ipairs(list) do if one:find(text, 1, true) then return true end end
    return false
end

return T.parts({
    { "Porte fermée d'office", function()
        dbg.remote_set(false, "")       -- un passage précédent a pu en laisser un
        T.check("REM-001 aucun accès du réseau d'office", not dbg.remote_open())
        local id = dbg.visitor(PASSWORD)
        T.wait(120)
        T.check("REM-002 un autre PC n'atteint pas BBFx", not dbg.visitor_state(id).connected)
        dbg.visitors_leave()
        dbg.remote_set(true)
        T.wait(2)
        T.check("REM-003 sans mot de passe, la porte reste fermée", not dbg.remote_open())
    end },

    { "Entrer avec le mot de passe", function()
        dbg.remote_set(true, PASSWORD, false)
        T.wait(2)
        T.check("REM-010 la porte s'ouvre avec un mot de passe", dbg.remote_open())
        local id, s = visit(PASSWORD)
        T.check("REM-011 le bon mot de passe entre", s.inside, s.refusal)
        T.equal("REM-012 une commande répond", ask(id, "1 + 1"), "--> 2")
        dbg.create("MathNode", "calcul")
        T.wait(4)
        ask(id, "dbg.set('calcul', 'a', 7)")
        T.wait(2)
        T.near("REM-013 elle agit sur le show", dbg.get("calcul", "a"), 7)
        local who = dbg.remote_visitors()
        T.check("REM-014 la connexion est affichée", #who == 1 and who[1].address == "127.0.0.2" and who[1].inside and not who[1].this_pc)

        local wire = dbg.visitor_state(id).wire
        T.check("REM-020 le mot de passe ne voyage pas", #wire > 4 and not contains(wire, PASSWORD) and not contains(wire, "phare"))
        local settings = io.open(dbg.settings_path(), "r")
        local text = settings and settings:read("a") or ""
        if settings then settings:close() end
        T.check("REM-021 ni dans les réglages", #text > 0 and not text:find("phare", 1, true) and text:find("remoteKey", 1, true) ~= nil)

        dbg.remote_dismiss(who[1].client)
        T.check("REM-022 une connexion se coupe d'un clic", T.wait_until(function() return not dbg.visitor_state(id).inside end, 120))
        dbg.visitors_leave()
    end },

    { "Accès limité", function()
        local id = visit(PASSWORD)
        for _, case in ipairs({
            { "REM-030 aucun programme", "os.execute('echo non')" },
            { "REM-031 aucun fichier", "io.open('bbfx.log', 'r')" },
            { "REM-032 aucun module", "require('subgraph')" },
            { "REM-033 aucun enregistrement", "dbg.save('D:/ailleurs.bbfx-project')" },
            { "REM-034 aucun chemin", "dbg.set_param('calcul', 'x', '../ailleurs')" },
            { "REM-035 aucun nœud qui contient du code", "dbg.create('LuaAnimationNode', 'cheval')" },
            { "REM-036 aucune fonction prêtée", "dbg.set(function() end)" },
        }) do
            local answer = ask(id, case[2])
            T.check(case[1], answer:sub(1, 6) == "error:", answer)
        end
        T.equal("REM-037 aucune sortie du bac à sable", ask(id, "tostring(getmetatable) .. tostring(rawget) .. tostring(debug) .. tostring(load)"), "--> nilnilnilnil")
        local from = dbg.steady()
        local answer = ask(id, "(function() while true do end end)()")
        T.check("REM-038 une commande sans fin est arrêtée", answer:find("too long", 1, true) ~= nil and dbg.steady() - from < 6.0, answer)
        T.equal("REM-039 et la suivante répond", ask(id, "2 * 21"), "--> 42")
        ask(id, "dbg.get('calcul', 'a')", true)
        T.check("REM-040 une ligne non signée ferme la porte", T.wait_until(function() return not dbg.visitor_state(id).inside end, 120))
        dbg.visitors_leave()
    end },

    { "Accès complet", function()
        dbg.remote_set(true, nil, true)
        T.wait(2)
        local id = visit(PASSWORD)
        T.equal("REM-050 l'accès complet permet les fichiers", ask(id, "type(io.open)"), "--> function")
        -- Changer le mot de passe ferme les connexions ouvertes avec l'ancien.
        dbg.remote_set(true, "un autre mot de passe", false)
        T.check("REM-051 un nouveau mot de passe renvoie tout le monde", T.wait_until(function() return not dbg.visitor_state(id).inside end, 120))
        dbg.visitors_leave()
        local _, old = visit(PASSWORD)
        T.check("REM-052 l'ancien ne marche plus", not old.inside and old.refusal ~= "", old.refusal)
        dbg.visitors_leave()
    end },

    { "Cinq erreurs", function()
        for i = 1, 4 do visit("au hasard " .. i) dbg.visitors_leave() end
        local _, blocked = visit("un autre mot de passe")
        T.check("REM-060 cinq échecs bloquent l'adresse, même avec le bon", not blocked.inside and blocked.refusal:find("blocked", 1, true) ~= nil, blocked.refusal)
        dbg.visitors_leave()
        local seconds = tonumber(blocked.refusal:match("(%d+) s")) or 0
        T.check("REM-061 pendant une minute", seconds > 40 and seconds <= 60, seconds)
        dbg.remote_set(false)
        T.wait(2)
        T.check("REM-062 la porte se referme", not dbg.remote_open())
    end },
})
