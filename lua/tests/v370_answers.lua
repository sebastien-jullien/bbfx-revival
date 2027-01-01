-- v370_answers.lua — l'assistant : conversation, limites, accords, conversations gardées (OBJ-370-401 à 437)
--
-- Les réponses sont écrites d'avance (`dbg.assistant.play`) : rien ne part, aucun abonnement n'est entamé. Les deux
-- programmes et le service en ligne ont leurs doubles, lancés par la recette : BBFX_FAKE_AGENT (tests/fake_agent.cpp)
-- et BBFX_FAKE_SERVICE (tests/fake_service.py).
local T = require 'tests.harness'
local A = dbg.assistant

local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function has(text, part) return type(text) == "string" and text:find(part, 1, true) ~= nil end
local function fresh() dbg.new() T.wait(3) T.ready() T.wait(5) end
local function last() local all = A.state().messages; return all[#all] or { pieces = {}, text = "", trouble = "" } end
local function over(frames) return T.wait_until(function() local now = A.state(); return not now.answering and #now.waiting == 0 end, frames or 1200) end

--- Joue une réponse écrite d'avance et attend sa fin.
local function answer(question, steps, frames)
    A.play(steps)
    A.ask(question)
    T.wait(2)
    over(frames)
    return last()
end

--- Cette question à un vrai fournisseur (son double), jusqu'au bout.
local function asked(question, frames)
    A.ask(question)
    T.wait(2)
    over(frames or 3600)
    return last()
end

local parts = {
    { "Une réponse complète", function()
        fresh()
        A.settings { enabled = false }
        A.new() T.wait(2)
        T.check("ANS-001 rien n'est prêt tant qu'aucun fournisseur n'est vérifié", not A.state().ready)
        A.ask("bonjour") T.wait(3)
        T.equal("ANS-001 une question ne part pas", #A.state().messages, 0)
        local reply = answer("Fais tourner un cristal", {
            { say = "Je regarde le projet." },
            { tool = "build", args = { nodes = { { name = "crystal", type = "SceneObjectNode" }, { name = "wave", type = "LFONode" } }, links = { { from = "wave.out", to = "crystal.rotation.y" } } } },
            { say = "Le cristal tourne. **À toi !**" } })
        local now = A.state()
        T.check("ANS-002 la question et sa réponse", #now.messages == 2 and now.messages[1].mine and now.messages[1].text == "Fais tourner un cristal", #now.messages)
        T.equal("ANS-002 trois morceaux, dans l'ordre", #reply.pieces, 3)
        T.check("ANS-002 le texte entier", reply.text == "Je regarde le projet.\n\nLe cristal tourne. **À toi !**", reply.text)
        T.check("ANS-003 l'outil a agi", T.exists("crystal") and T.link_count("wave", "out", "crystal", "rotation.y") == 1, A.state().heard[1])
        local tool = reply.pieces[2]
        T.check("ANS-003 une ligne dit ce qu'il a fait, qui se déplie", tool.kind == "tool" and tool.state == "good" and has(tool.text, "2") and has(tool.detail, "SceneObjectNode"), tool.text)
        T.equal("ANS-004 le titre vient de la question", now.title, "Fais tourner un cristal")
        T.check("ANS-005 la consommation", reply.sent == 120 and reply.received == 34, reply.sent)
        T.equal("ANS-006 finie sans problème", reply.trouble, "")
    end },

    { "Au fil de l'écriture", function()
        A.new() T.wait(2)
        A.play { { say = ("mot "):rep(120) }, { wait = 30 } }
        A.ask("raconte")
        T.wait_until(function() return #last().text > 20 end, 120)
        local early = #last().text
        T.check("ANS-010 les premiers mots arrivent avant la fin", early > 20 and early < 400 and A.state().answering, early)
        T.wait(3)
        T.check("ANS-010 la suite s'ajoute", #last().text > early, #last().text)
        over()
        T.equal("ANS-010 tout est là", #last().text, 480)
    end },

    { "Une réponse à la fois", function()
        A.new() T.wait(2)
        A.play { { say = "première" }, { wait = 40 } }
        A.play { { say = "seconde" } }
        A.ask("un") T.wait(3)
        A.ask("deux") T.wait(2)
        T.check("ANS-011 la seconde attend son tour", #A.state().waiting == 1 and #A.state().messages == 2, #A.state().waiting)
        T.wait_until(function() return #A.state().messages == 4 end, 600) over()
        T.check("ANS-011 puis elle part", last().text == "seconde", last().text)
        A.play { { say = "longue" }, { wait = 2000 } }
        A.ask("trois") T.wait(10) A.ask("quatre") T.wait(2)
        A.stop() T.wait(3)
        T.check("ANS-012 arrêtée, avec ce qu'elle a dit, et rien après", not A.state().answering and last().text == "longue" and #last().trouble > 0 and #A.state().waiting == 0, last().trouble)
    end },

    { "Le contexte joint", function()
        fresh() A.new() T.wait(2)
        dbg.create("SceneObjectNode", "crystal") T.wait(5)
        dbg.select("crystal") T.wait(3)
        answer("Règle celui-là", { { say = "bien" } })
        local sent = A.state().asked
        T.check("ANS-020 le nœud choisi", has(sent, 'Selected node: "crystal" (SceneObjectNode)'), sent)
        T.check("ANS-020 la langue, le mode et la position", has(sent, "Interface in") and has(sent, "Mode: design") and has(sent, "bar "), sent)
        T.check("ANS-020 la question vient en dernier", sent:sub(-#"Règle celui-là") == "Règle celui-là", sent:sub(-40))
        T.check("ANS-021 le fournisseur garde le fil : rien n'est redit", not has(sent, "Earlier in this conversation"), sent)
        answer("et encore", { { say = "oui" } })
        T.check("ANS-021 ni la fois d'après", not has(A.state().asked, "Earlier in this conversation"), A.state().asked)
    end },

    { "Annuler une réponse", function()
        fresh() A.new() T.wait(2)
        dbg.create("SceneObjectNode", "mine") T.wait(5)
        local size = dbg.get("mine", "scale.x")
        local reply = answer("ajoute trois choses", {
            { tool = "build", args = { nodes = { { name = "a1", type = "LFONode" } } } },
            { tool = "build", args = { nodes = { { name = "a2", type = "LFONode" } } } },
            { tool = "set", args = { node = "mine", values = { ["scale"] = { 3, 3, 3 } } } }, { say = "fait" } })
        T.check("ANS-030 tout est là", T.exists("a1") and T.exists("a2") and dbg.get("mine", "scale.x") == 3, dbg.get("mine", "scale.x"))
        T.equal("ANS-030 une seule entrée dans l'historique", reply.undo, "top")
        A.undo(reply.group) T.wait(5)
        T.check("ANS-031 annulée d'un coup", not T.exists("a1") and not T.exists("a2") and T.exists("mine") and dbg.get("mine", "scale.x") == size, dbg.get("mine", "scale.x"))
        reply = answer("encore", { { tool = "build", args = { nodes = { { name = "b1", type = "LFONode" } } } } })
        dbg.ui_delete("mine") T.wait(5)
        T.equal("ANS-032 un geste venu après la couvre", last().undo, "below")
        A.undo(reply.group) T.wait(5)
        T.check("ANS-032 rien de l'utilisateur n'est défait", T.exists("b1") and not T.exists("mine"))
    end },

    { "Les accords", function()
        fresh() A.new() T.wait(2)
        local code = "node:getOutput('out'):setValue(42)"
        A.play { { tool = "write_script", args = { node = "script", code = code, about = "ne fait rien" } }, { say = "fini" } }
        A.ask("écris un script")
        T.wait_until(function() return #dbg.cards() > 0 end, 300)
        local card = dbg.cards()[1] or {}
        T.check("ANS-040 la carte montre le code entier", card.code == code, card.code)
        T.check("ANS-040 elle a sa place dans la conversation", last().pieces[2] and last().pieces[2].kind == "card" and last().pieces[2].state == "running", #last().pieces)
        T.check("ANS-041 rien n'est fait avant la réponse", not T.exists("script"))
        local before = A.state().elapsed
        T.wait(30)
        T.check("ANS-041 l'attente ne compte pas dans la durée", A.state().elapsed - before < 0.1, A.state().elapsed - before)
        dbg.card_answer(card.id, true) over()
        T.check("ANS-042 validée, c'est fait et noté", T.exists("script") and last().pieces[2].state == "good", A.state().heard[1])
        A.play { { tool = "write_script", args = { node = "other", code = code, about = "x" } }, { say = "tant pis" } }
        A.ask("un autre")
        T.wait_until(function() return #dbg.cards() > 0 end, 300)
        dbg.card_answer(dbg.cards()[1].id, false) over()
        T.check("ANS-043 refusée, rien n'est fait, et le modèle le sait", not T.exists("other") and has(A.state().heard[1], "refused"), A.state().heard[1])
        dbg.card_patience(1)
        A.play { { tool = "write_script", args = { node = "late", code = code, about = "x" } }, { say = "trop tard" } }
        A.ask("encore un") over()
        dbg.card_patience(600)
        T.check("ANS-044 sans réponse, elle expire", not T.exists("late") and has(A.state().heard[1], "expired") and #dbg.cards() == 0, A.state().heard[1])
        A.play { { tool = "write_script", args = { node = "cut", code = code, about = "x" } } }
        A.ask("arrêtée")
        T.wait_until(function() return #dbg.cards() > 0 end, 300)
        A.stop() T.wait(5)
        T.check("ANS-045 la réponse arrêtée, sa carte s'en va", #dbg.cards() == 0 and not T.exists("cut"), #dbg.cards())
    end },

    { "Les limites", function()
        fresh() A.new() T.wait(2)
        A.settings { calls = 5 }
        local steps = {}
        for _ = 1, 7 do steps[#steps + 1] = { tool = "nodes" } end
        steps[#steps + 1] = { say = "je conclus" }
        local reply = answer("cherche", steps)
        local heard = A.state().heard
        T.check("ANS-050 au-delà, les outils sont refusés", has(heard[5], "limit") == false and has(heard[6], "limit") and has(heard[7], "limit"), heard[6])
        T.check("ANS-050 et la réponse se conclut", reply.text == "je conclus" and reply.pieces[6].state == "bad", reply.text)
        A.settings { calls = 60, minutes = 0 }
        reply = answer("dure", { { say = "début" }, { wait = 4000 } })
        T.check("ANS-051 la durée la borne, avec ce qu'elle a dit", #reply.trouble > 0 and not A.state().answering, reply.trouble)
        A.settings { minutes = 10 }
        local id = dbg.tool("state", {}, "une-autre-conversation")
        T.wait(3)
        T.equal("ANS-052 une réponse finie n'agit plus", dbg.tool_reply(id).code, "closed")
    end },

    { "En mode Performance", function()
        fresh() A.new() T.wait(2)
        dbg.create("SceneObjectNode", "crystal") T.wait(5)
        A.show(true) T.wait(3)
        dbg.performance_mode(true) T.wait(5)
        T.check("ANS-060 fermé d'office", not A.is_shown())
        local function pads() for _, one in ipairs(dbg.perf_layout()) do if one.name == "pad" then return one.x0 end end return 0 end
        local wide, size = pads(), dbg.get("crystal", "scale.x")
        A.show(true) T.wait(5)
        T.check("ANS-060 ouvert, il se pose à côté de l'image", A.is_shown() and pads() > 0 and pads() < wide - 200, pads() .. ", avant " .. wide)
        A.play { { tool = "set", args = { node = "crystal", values = { scale = { 2, 2, 2 } } } }, { tool = "node", args = { node = "crystal" } } }
        A.ask("plus grand")
        T.wait_until(function() return #dbg.cards() > 0 end, 300)
        T.check("ANS-061 un geste qui change l'image demande un accord", #dbg.cards() == 1 and dbg.get("crystal", "scale.x") == size, #dbg.cards())
        if dbg.cards()[1] then dbg.card_answer(dbg.cards()[1].id, true) end
        over()
        T.check("ANS-061 validé, il est fait ; lire reste libre", dbg.get("crystal", "scale.x") == 2 and #A.state().heard == 2, dbg.get("crystal", "scale.x"))
        A.settings { asks_while_playing = false }
        answer("encore", { { tool = "set", args = { node = "crystal", values = { scale = { 3, 3, 3 } } } } })
        T.equal("ANS-062 réglable : sans accord", dbg.get("crystal", "scale.x"), 3)
        A.settings { asks_while_playing = true }
        A.show(false) dbg.performance_mode(false) T.wait(5)
    end },

    { "Les conversations gardées", function()
        for _, one in ipairs(A.list()) do A.remove(one.id) end
        A.new() T.wait(2)
        answer("Le néon violet", { { say = "Voici un néon." } })
        local first = A.state().id
        A.new() T.wait(2)
        answer("La pluie d'or", { { tool = "nodes" }, { say = "Voici une pluie." } })
        local second = A.state().id
        T.check("ANS-070 deux conversations, la dernière d'abord", #A.list() == 2 and A.list()[1].id == second, #A.list())
        A.pin(first, true) T.wait(2)
        T.check("ANS-071 épinglée, elle passe devant", A.list()[1].id == first and A.list()[1].pinned)
        A.rename(first, "Mes néons") T.wait(2)
        T.equal("ANS-071 renommée", A.list()[1].title, "Mes néons")
        T.check("ANS-072 on cherche dans les titres et les messages, sans accents", #A.list("neons") == 1 and #A.list("voici une") == 1 and #A.list("voici") == 2 and #A.list("zèbre") == 0, #A.list("neons"))
        T.check("ANS-073 rouverte, elle est entière", A.open(second) and A.state().messages[2].text == "Voici une pluie." and A.state().messages[2].pieces[1].tool == "nodes", A.state().messages[2] and A.state().messages[2].text)
        answer("et après ?", { { say = "La suite." } })
        T.equal("ANS-073 elle reprend", #A.state().messages, 4)
        local file = A.save(second)
        local text = read(file)
        T.check("ANS-074 écrite en texte", has(text, "La pluie d'or") and has(text, "La suite."), file)
        A.remove(first) T.wait(2)
        T.equal("ANS-075 supprimée", #A.list(), 1)
        A.remove(second) T.wait(2)
        T.check("ANS-075 celle qu'on lisait laisse une page neuve", #A.list() == 0 and #A.state().messages == 0)
        T.check("ANS-076 un identifiant venu d'ailleurs n'est pas un chemin", not A.open("../settings"))
    end },

    { "Les questions pour commencer", function()
        fresh() A.new() T.wait(2)
        for _, name in ipairs(dbg.names and dbg.names() or T.nodes()) do dbg.delete(name) end
        T.wait(5)
        local empty = table.concat(A.state().starters, "|")
        dbg.create("SceneObjectNode", "crystal") T.wait(5)
        dbg.select("crystal") T.wait(3)
        local chosen = table.concat(A.state().starters, "|")
        dbg.set_param("crystal", "mesh_file", "nowhere.mesh") T.wait(10)
        local broken = table.concat(A.state().starters, "|")
        T.check("ANS-080 trois listes différentes", empty ~= chosen and chosen ~= broken and broken ~= empty, broken)
        T.check("ANS-080 le nœud choisi y est nommé", has(chosen, "crystal"), chosen)
    end },

    { "Le quota épuisé, l'autre fournisseur", function()
        fresh() A.new() T.wait(2)
        A.settings { choice = "codex", checked = true, provider = "claude" }
        A.settings { choice = "claude", checked = true }
        for i = 1, 8 do answer("question " .. i, { { say = "réponse " .. i } }) end
        local reply = answer("la dernière", { { fail = "Claude AI usage limit reached|1767000000" } })
        T.check("ANS-090 la limite est dite", reply.quota and #reply.trouble > 0, reply.trouble)
        T.equal("ANS-090 l'autre est proposé", A.state().other, "codex")
        A.play { { say = "je reprends" } }
        A.continue_with("codex") T.wait(2) over()
        local sent = A.state().asked
        T.check("ANS-091 la conversation continue, la question posée une fois", last().text == "je reprends" and #A.state().messages == 18, #A.state().messages)
        A.settings { choice = "codex", checked = false } A.settings { choice = "claude", checked = false, provider = "", enabled = false }
        T.check("ANS-091 la question repart", has(sent, "la dernière"), sent)
    end },

    { "Dire ce qui ne va pas", function()
        A.new() T.wait(2)
        local said = {}
        for name, raw in pairs { login = "Not logged in. Please run /login", offline = "API Error: Connection error.", quota = "usage limit reached", missing = "not installed", model = "model not found: x", other = "boom" } do
            said[name] = answer(name, { { fail = raw } }).trouble
        end
        local seen, twice = {}, nil
        for name, text in pairs(said) do if seen[text] then twice = name end seen[text] = true end
        T.check("ANS-100 un texte par cause", twice == nil and #said.login > 0, twice or said.login)
        T.check("ANS-100 l'inconnu garde ses mots", has(said.other, "boom"), said.other)
        local short, long = answer("accent", { { fail = "arrêté" } }).trouble, answer("long", { { fail = ("é"):rep(400) } }).trouble
        T.check("ANS-101 un message ne perd pas une lettre accentuée", has(short, "arrêté") and utf8.len(short) and utf8.len(long) and #long < 600, short)
    end },

    { "Arrêter arrête aussi l'attente", function()
        fresh() A.new() T.wait(2)
        dbg.create("LFONode", "wave") T.wait(5)
        dbg.midi_ports({ "Essai" }) T.wait(3)
        A.play { { tool = "learn_control", args = { to = { input = "wave.amplitude" } } } }
        A.ask("relie la prochaine molette")
        T.check("ANS-141 l'outil attend une commande", T.wait_until(function() return dbg.ui_state().midi_learn end, 300))
        A.stop() T.wait(3)
        T.check("ANS-141 arrêtée, plus rien n'écoute", not dbg.ui_state().midi_learn)
        dbg.midi_in(0, 0.01, 0xB0, 40, 64) T.wait(4)
        T.check("ANS-141 et la molette touchée ensuite n'est reliée à rien", not has(dbg.midi_bindings_json(), "wave"), dbg.midi_bindings_json())
        dbg.midi_ports() T.wait(2)
    end },

    { "Après un échec", function()
        fresh() A.new() T.wait(2)
        for _, raw in ipairs { "You've hit your session limit", "You've hit your weekly limit · resets Mon 9am", "You've hit your Opus limit" } do
            T.check("ANS-142 limite reconnue : " .. raw, answer("limite", { { fail = raw } }).quota)
        end
        A.new() T.wait(2)
        A.play { { say = "je commence" }, { wait = 900 } }
        A.ask("un") T.wait_until(function() return #last().text > 5 end, 300)
        A.stop() T.wait(3)
        A.play { { fail = "No conversation found with session ID: 0f1e" } }
        A.play { { say = "je reprends" } }
        A.ask("deux") T.wait(2) over()
        T.check("ANS-143 une session oubliée reprend, même jamais aboutie", last().text == "je reprends" and last().trouble == "" and #A.state().messages == 4, last().trouble)

        A.new() T.wait(2)
        A.play { { wait = 20 }, { fail = "usage limit reached" } }
        A.play { { say = "réponse" } } A.play { { say = "réponse" } }
        A.ask("un") A.ask("deux")
        T.wait_until(function() return #last().trouble > 0 end, 600) T.wait(10)
        T.check("ANS-145 la question suivante attend", #A.state().messages == 2 and A.state().waiting[1] == "deux", #A.state().messages)
        A.ask("trois") T.wait(2) over()
        T.check("ANS-145 une nouvelle question relance la file", #A.state().messages == 6 and A.state().messages[5].text == "deux", #A.state().messages)
    end },

    { "Annuler ce qu'on peut, et le dire", function()
        fresh() A.new() T.wait(2)
        dbg.create("LFONode", "mine") T.wait(5)
        A.play { { tool = "build", args = { nodes = { { name = "a", type = "LFONode" } } } }, { wait = 60 },
                 { tool = "build", args = { nodes = { { name = "b", type = "LFONode" } } } }, { tool = "undo_answer" }, { say = "voilà" } }
        A.ask("deux nœuds")
        T.wait_until(function() return T.exists("a") end, 300)
        dbg.ui_delete("mine") T.wait(3)
        over()
        local heard = A.state().heard
        T.check("ANS-144 l'utilisateur a agi pendant la réponse : le début reste, et c'est dit", has(heard[3], "in between") and T.exists("a") and not T.exists("b"), heard[3])

        A.new() T.wait(2)
        answer("un nœud", { { tool = "build", args = { nodes = { { name = "seul", type = "LFONode" } } } }, { say = "voilà" } })
        local id = A.state().id
        A.new() T.wait(2) A.open(id) T.wait(2)
        T.equal("ANS-150 l'annulation reste offerte au retour", last().undo, "top")

        for _, one in ipairs(A.list()) do A.remove(one.id) end
        A.new() T.wait(2) answer("la première", { { say = "oui" } })
        local first = A.state().id
        A.new() T.wait(2) answer("la seconde", { { say = "oui" } })
        A.rename(first, "Encore") T.wait(2)
        T.check("ANS-149 renommer ne change pas l'ordre", A.list()[2].id == first and A.list()[2].title == "Encore", A.list()[1].title)
        A.pin(first, true) A.pin(first, false) T.wait(2)
        T.equal("ANS-149 ni épingler puis désépingler", A.list()[2].id, first)
    end },

    { "Les adresses sûres", function()
        for url, safe in pairs {
            ["https://api.openai.com/v1"] = true, ["http://localhost:1234/v1"] = true, ["http://127.0.0.1:11434/v1"] = true, ["http://[::1]:80/v1"] = true,
            ["http://api.openai.com/v1"] = false, ["http://localhost@evil.example/v1"] = false, ["http://localhost.evil.example/v1"] = false, ["ftp://localhost/"] = false,
            ["file:///c:/x"] = false, ["https://user:pw@evil.example/"] = false, [""] = false, ["http://127.0.0.1.evil.example"] = false } do
            T.equal("ANS-110 " .. url, A.safe_address(url), safe)
        end
    end },

    { "Le guide et la configuration", function()
        local guide = read("resources/assistant/guide.md") or ""
        T.check("ANS-120 le guide est livré, et court", #guide > 2000 and #guide < 9000, #guide)
        local known = {}
        for _, name in ipairs(A.catalogue()) do known[name] = true end
        local wrong
        for name in guide:gmatch("`([a-z_]+)`") do if not known[name] and name ~= "amount" then wrong = name end end        -- `amount` est un réglage de `react`
        T.check("ANS-120 chaque outil qu'il nomme existe", wrong == nil, wrong)
        for page in guide:gmatch("page:([%w/%-]+)") do T.check("ANS-120 la page " .. page .. " existe", A.has_page(page)) end
        local config = A.decode(A.configuration())
        local bbfx = config.mcpServers.bbfx
        T.check("ANS-121 la configuration nomme le pont, le canal et la documentation", has(bbfx.command, "bbfx-mcp") and read(bbfx.command) ~= nil and bbfx.args[1] == "--channel" and bbfx.args[3] == "--docs", bbfx.command)
    end },
}

parts[#parts + 1] = { "Reprise après une fermeture", function()
    local folder, note, log = T.tmp("autre_bbfx"):gsub("\\", "/"), T.tmp("autre_note.txt"):gsub("\\", "/"), T.tmp("autre_journal.txt"):gsub("\\", "/")
    T.make_folder(folder)
    T.other_studio(folder, "lua/tests/v370_other.lua", log, { BBFX_OTHER = "write", BBFX_OTHER_NOTE = note })
    local id = read(note) or ""
    T.check("ANS-077 une conversation dans un autre BBFx", #id > 8, (read(log) or ""):sub(-300))
    T.other_studio(folder, "lua/tests/v370_other.lua", log, { BBFX_OTHER = "read", BBFX_OTHER_NOTE = note })
    T.equal("ANS-078 fermé puis rouvert : elle est là, s'ouvre et continue", read(note), "liste|true|2|Que vois-tu ? é|Le graphe est vide.|su|4")
    os.remove(note) os.remove(log)
    T.remove_folder(folder)
end }

parts[#parts + 1] = { "Le jeu d'évaluation est jouable", function()
    local questions = require 'tests.assistant_questions'
    T.check("ANS-130 au moins 60 questions", #questions >= 60, #questions)
    local known, ids, wrong = {}, {}, {}
    for _, name in ipairs(A.catalogue()) do known[name] = true end
    for _, one in ipairs(questions) do
        if ids[one.id] then wrong[#wrong + 1] = one.id .. " deux fois" end
        ids[one.id] = true
        for _, list in ipairs { one.tools or {}, one.never or {} } do for _, name in ipairs(list) do if not known[name] then wrong[#wrong + 1] = one.id .. " : " .. name end end end
        if one.before or one.check then
            dbg.performance_mode(false) fresh()
            local ok, err = pcall(function() if one.before then one.before() end T.wait(3) if one.check then one.check { text = "", pieces = {} } end end)
            if not ok then wrong[#wrong + 1] = one.id .. " : " .. tostring(err) end
        end
    end
    dbg.performance_mode(false)
    dbg.forget_errors("boum")        -- celle d'une question sur un script en panne
    T.check("ANS-130 chaque décor se pose, chaque contrôle se lit", #wrong == 0, table.concat(wrong, " ; "))
end }

-- ── Les deux programmes, joués par leurs doubles ──
local play = os.getenv("BBFX_FAKE_AGENT")
if play then
    local folder = os.getenv("BBFX_FAKE_FOLDER") or "."
    local suffix = T.linux and "" or ".exe"
    local function use(name, script)
        write(play, A.encode(script))
        os.remove(play .. ".heard")
        A.settings { enabled = true, warned = true, provider = name, choice = name, program = folder .. "/bbfx-fake-" .. name .. suffix, checked = true }
    end
    local function heard() local text = read(play .. ".heard"); return text and A.decode(text) or { args = {}, files = {}, keys = {}, replies = {} } end
    local function given(args, name) for i, one in ipairs(args) do if one == name then return args[i + 1] or "" end end end
    local function config(args, name) for _, one in ipairs(args) do if one:sub(1, #name + 1) == name .. "=" then return one:sub(#name + 2) end end end

    for _, name in ipairs { "claude", "codex" } do
        parts[#parts + 1] = { "Le programme " .. name, function()
            fresh() A.new() T.wait(2)
            use(name, { say = "Le graphe a un nœud : « é, à ».", tools = { { name = "build", args = { nodes = { { name = "by_" .. name, type = "LFONode" } } } }, { name = "picture", args = {} } } })
            local reply = asked("Regarde le graphe")
            local got = heard()
            T.check("ANS-200 " .. name .. " répond", has(reply.text, "« é, à »") and reply.trouble == "", reply.trouble .. reply.text)
            T.check("ANS-200 " .. name .. " agit par la boucle locale", T.exists("by_" .. name) and has(got.replies and got.replies[2] or "", "[picture]"), got.replies and got.replies[1])
            T.check("ANS-201 dans un dossier à lui, sans fichier de l'utilisateur", has(got.folder, "assistant/workspace") and #got.files <= 3, got.folder)
            T.check("ANS-201 avec le guide et le pont", has(got.guide, "assistant of BBFx") and got.bridge, #(got.guide or ""))
            T.equal("ANS-202 sans clé d'API dans son environnement", #got.keys, 0)
            T.check("ANS-203 la question et son contexte", has(got.input, "Given by BBFx") and got.input:sub(-17) == "Regarde le graphe", got.input)
            if name == "claude" then
                T.check("ANS-204 aucun outil du PC, aucun autre réglage", given(got.args, "--tools") == "" and given(got.args, "--allowedTools") == "mcp__bbfx" and given(got.args, "--setting-sources") == ""
                    and table.concat(got.args, " "):find("--strict%-mcp%-config") ~= nil, table.concat(got.args, " "))
            else
                T.check("ANS-204 aucun outil du PC, aucun autre réglage", has(table.concat(got.args, " "), "--disable shell_tool") and given(got.args, "-s") == "read-only" and has(table.concat(got.args, " "), "--ignore-user-config")
                    and config(got.args, "web_search") == "'disabled'", table.concat(got.args, " "))
            end
            use(name, { say = "La suite." })
            asked("Et ensuite ?")
            got = heard()
            local session = "session-" .. name
            T.check("ANS-205 la session reprend", given(got.args, name == "claude" and "--resume" or "resume") == session and not has(got.input, "Earlier in"), table.concat(got.args, " "))
        end }
        parts[#parts + 1] = { "Ce qui ne va pas avec " .. name, function()
            local said, twice = {}, nil
            for _, mode in ipairs { "quota", "logout", "offline", "model", "crash" } do
                A.new() T.wait(2)
                use(name, { mode = mode })
                local reply = asked("question")
                if said[reply.trouble] or #reply.trouble == 0 then twice = mode end
                said[reply.trouble] = true
                if mode == "quota" then T.check("ANS-210 " .. name .. " : quota reconnu", reply.quota, reply.trouble) end
            end
            T.check("ANS-210 " .. name .. " : un texte par cause", twice == nil, twice)
            A.new() T.wait(2)
            A.settings { choice = name, program = folder .. "/nowhere" .. suffix, provider = name, checked = true, enabled = true, warned = true }
            T.check("ANS-211 " .. name .. " : programme absent", #asked("question").trouble > 0, last().trouble)
            if name == "codex" then
                use(name, { mode = "features" })
                local reply = asked("question")
                T.check("ANS-212 Codex ne démarre pas si ses outils ne se coupent pas", #reply.trouble > 40 and read(play .. ".heard") == nil, reply.trouble)
                -- Un PC surchargé met du temps à le lancer : ce silence n'est pas celui d'une vieille version.
                local old = reply.trouble
                A.patience(2) use(name, { mode = "silent" })
                reply = asked("question")
                A.patience()
                T.check("ANS-213 un silence se dit comme un silence", has(reply.trouble, dbg.tr("{} did not answer in time: this PC is probably overloaded. Close what you do not need, then try again."):match("^{}(.-):"))
                    and reply.trouble ~= old and read(play .. ".heard") == nil, reply.trouble)
            end
        end }
    end
    parts[#parts + 1] = { "Tout s'arrête ensemble", function()
        A.new() T.wait(2)
        local beat = play .. ".beat"
        os.remove(beat)
        use("claude", { mode = "slow", say = "Je commence" })
        A.ask("sans fin")
        T.wait_until(function() return read(beat) ~= nil and #last().text > 5 end, 3600)     -- un PC surchargé met longtemps à le lancer
        T.check("ANS-220 le programme et ce qu'il a lancé tournent", read(beat) ~= nil and A.state().answering, read(beat))
        A.stop()
        T.wait(60)
        T.wait_until(function() local a = read(beat) T.wait(30) return a == read(beat) end, 300)
        local first = read(beat) T.wait(60)
        T.check("ANS-220 arrêtés tous les deux", first == read(beat), read(beat))
    end }
    parts[#parts + 1] = { "Le programme retrouve sa session après une fermeture", function()
        local other, note, log, script = T.tmp("rouvert"):gsub("\\", "/"), T.tmp("rouvert_note.txt"):gsub("\\", "/"), T.tmp("rouvert_journal.txt"):gsub("\\", "/"), T.tmp("rouvert.json"):gsub("\\", "/")
        T.make_folder(other)
        write(script, A.encode { say = "Le graphe est vide." })
        local values = { BBFX_OTHER = "write", BBFX_OTHER_NOTE = note, BBFX_FAKE_AGENT = script, BBFX_FAKE_PROGRAM = folder .. "/bbfx-fake-claude" .. suffix }
        T.other_studio(other, "lua/tests/v370_other.lua", log, values)
        values.BBFX_OTHER = "read"
        T.other_studio(other, "lua/tests/v370_other.lua", log, values)
        T.equal("ANS-079 la conversation est là et continue", read(note), "liste|true|2|Que vois-tu ? é|Le graphe est vide.|su|4")
        local got = A.decode(read(script .. ".heard") or "{}")
        T.check("ANS-079 il reprend la session qu'il connaît", given(got.args or {}, "--resume") == "session-claude", table.concat(got.args or {}, " "))
        for _, path in ipairs { note, log, script, script .. ".heard" } do os.remove(path) end
        T.remove_folder(other)
    end }
    if not T.linux then parts[#parts + 1] = { "Claude Code installé par npm", function()
        local other, note, log = T.tmp("npm"):gsub("\\", "/"), T.tmp("npm_note.txt"):gsub("\\", "/"), T.tmp("npm_journal.txt"):gsub("\\", "/")
        T.make_folder(other .. "/node_modules/@anthropic-ai/claude-code/bin")
        write(other .. "/claude.cmd", "@echo off") write(other .. "/node_modules/@anthropic-ai/claude-code/bin/claude.exe", "faux")
        local system = os.getenv("SystemRoot") or "C:\\Windows"
        T.other_studio(other, "lua/tests/v370_other.lua", log, { BBFX_OTHER = "find", BBFX_OTHER_NOTE = note, USERPROFILE = other:gsub("/", "\\"), PATH = other:gsub("/", "\\") .. ";" .. system .. "\\System32;" .. system })
        T.check("ANS-146 il se trouve dans son paquet", has((read(note) or ""):gsub("\\", "/"), "npm/node_modules/@anthropic-ai/claude-code/bin/claude.exe"), read(note))
        for _, path in ipairs { note, log } do os.remove(path) end
        T.remove_folder(other)
    end } end
    parts[#parts + 1] = { "BBFx s'arrête d'un coup", function()
        local other, note, log, script = T.tmp("tombe"):gsub("\\", "/"), T.tmp("tombe_note.txt"):gsub("\\", "/"), T.tmp("tombe_journal.txt"):gsub("\\", "/"), T.tmp("tombe.json"):gsub("\\", "/")
        T.make_folder(other)
        write(script, A.encode { mode = "slow", say = "Je commence" })
        T.other_studio(other, "lua/tests/v370_other.lua", log, { BBFX_OTHER = "killed", BBFX_OTHER_NOTE = note, BBFX_FAKE_AGENT = script, BBFX_FAKE_PROGRAM = folder .. "/bbfx-fake-claude" .. suffix })
        T.equal("ANS-221 une réponse était en cours", read(note), "en cours")
        T.wait(60)
        local beat = script .. ".beat"
        local first = read(beat) T.wait(90)
        T.check("ANS-221 le programme avait lancé le sien", first ~= nil, "aucun signe de vie en une minute")
        T.check("ANS-221 rien ne reste derrière lui", first == read(beat), read(beat))
        for _, path in ipairs { note, log, script, beat, script .. ".heard" } do os.remove(path) end
        T.remove_folder(other)
    end }
    parts[#parts + 1] = { "La vérification", function()
        A.settings { provider = "", enabled = false }
        A.new() T.wait(2)
        for _, name in ipairs { "claude", "codex" } do
            write(play, A.encode { say = "Il y a deux nœuds.", tools = { { name = "state", args = {} } } })
            local program = folder .. "/bbfx-fake-" .. name .. suffix
            A.check(name, { program = program })
            T.wait_until(function() local c = A.state().checking; return c and c.over end, 3600)
            local check = A.state().checking or { steps = {} }
            local text = {} for _, one in ipairs(check.steps) do text[#text + 1] = one.state .. ":" .. one.text end
            text = table.concat(text, "\n")
            T.check("ANS-230 " .. name .. " : version, connexion, question", check.passed and has(text, "9.9.9") and #check.steps >= 3 and has(text, "Il y a deux"), text)
            T.check("ANS-231 la boucle se referme ensuite", not dbg.channel().open)
            write(play, A.encode { say = "Je ne vois rien." })
            A.check(name, { program = program })
            T.wait_until(function() local c = A.state().checking; return c and c.over end, 3600)
            T.check("ANS-232 " .. name .. " : sans outil, elle échoue", A.state().checking and not A.state().checking.passed)
            write(play, A.encode { mode = "logout" })
            A.check(name, { program = program })
            T.wait_until(function() local c = A.state().checking; return c and c.over end, 3600)
            T.check("ANS-232 " .. name .. " : sans connexion, elle échoue", A.state().checking and not A.state().checking.passed)
        end
        A.check("claude", { program = folder .. "/nowhere" .. suffix })
        T.wait_until(function() local c = A.state().checking; return c and c.over end, 1200)
        T.check("ANS-232 programme absent", A.state().checking and not A.state().checking.passed and #A.state().checking.steps == 1)
        A.forget_check() T.wait(2)
        T.equal("ANS-233 aucune conversation n'en garde trace", #A.state().messages, 0)
    end }
end

-- ── Un service compatible avec l'API d'OpenAI, joué par son double ──
local port = os.getenv("BBFX_FAKE_SERVICE")
if port then
    local address = "http://127.0.0.1:" .. port .. "/v1/"
    local requests = os.getenv("BBFX_FAKE_REQUESTS")
    local function use(model) A.settings { enabled = true, warned = true, provider = "api", address = address, key = "sk-essai-123", choice = "api", model = model, checked = true } end
    local function received() return A.decode(read(requests) or "[]") end
    parts[#parts + 1] = { "Un service en ligne", function()
        fresh() A.new() T.wait(2)
        use("plain")
        local reply = asked("Bonjour")
        T.check("ANS-300 il répond au fil de l'eau", has(reply.text, "tout va bien") and reply.trouble == "", reply.trouble .. reply.text)
        T.check("ANS-301 la consommation", reply.sent == 100 and reply.received == 10, reply.sent)
        local all = received()
        local one = all[#all]
        T.check("ANS-302 adresse, clé et modèle", one.path == "/v1/chat/completions" and one.key == "Bearer sk-essai-123" and one.asked.model == "plain", one.path)
        T.check("ANS-302 le même catalogue de 52 outils, et le guide", #one.asked.tools == 52 and has(one.asked.messages[1].content, "assistant of BBFx"), #one.asked.tools)
        use("five")
        reply = asked("Cinq choses")
        T.check("ANS-303 cinq outils enchaînés", #reply.pieces == 6 and reply.pieces[5].kind == "tool" and reply.pieces[5].state == "good" and has(reply.text, "tout va bien"), #reply.pieces)
        T.equal("ANS-303 la consommation s'ajoute", reply.sent, 600)
        T.check("ANS-304 la conversation lui est redite", has(received()[#received()].asked.messages[2].content, "Earlier in this conversation"))
        use("both")
        reply = asked("Deux à la fois")
        T.check("ANS-305 deux outils demandés ensemble", #reply.pieces == 3 and reply.pieces[2].state == "good", #reply.pieces)
        use("sees")
        reply = asked("Regarde")
        local shown = received()[#received()].asked.messages
        T.check("ANS-306 la photo lui est montrée", type(shown[#shown].content) == "table" and has(shown[#shown].content[2].image_url.url, "data:image/png;base64,"), type(shown[#shown].content))
        T.equal("ANS-147 aucune photo ne reste sur le disque", #T.names_in(dbg.channel().pictures), 0)
        use("blind")
        reply = asked("Regarde encore")
        T.check("ANS-307 un modèle qui ne voit pas : dit, et la réponse continue", reply.trouble == "" and reply.pieces[2] and reply.pieces[2].kind == "note" and has(reply.text, "tout va bien"), reply.trouble)
        use("chatty")
        reply = asked("Avec les à-côtés d'OpenRouter")
        T.check("ANS-308 des lignes de commentaire n'arrêtent pas la réponse", reply.trouble == "" and #reply.pieces == 2 and reply.pieces[1].kind == "tool" and reply.pieces[1].state == "good" and has(reply.text, "tout va bien"), reply.trouble .. #reply.pieces)
        local again = received()[#received()].asked.messages
        local mine = again[#again - 1]
        T.check("ANS-308 ce que le modèle a signé lui revient tel quel", mine.role == "assistant" and mine.tool_calls[1].extra_content.google.thought_signature == "sig-1" and mine.reasoning_details[1].data == "abc", mine.role)
        use("whole")
        reply = asked("D'un bloc")
        T.check("ANS-309 une réponse qui n'arrive pas par morceaux", reply.trouble == "" and #reply.pieces == 2 and reply.pieces[1].state == "good" and has(reply.text, "tout va bien"), reply.trouble .. #reply.pieces)
    end }
    parts[#parts + 1] = { "Ce qui ne va pas avec un service", function()
        local said, twice = {}, nil
        for _, model in ipairs { "toolless", "poor", "locked" } do
            A.new() T.wait(2) use(model)
            local reply = asked("question")
            if said[reply.trouble] or #reply.trouble == 0 then twice = model end
            said[reply.trouble] = true
            if model == "poor" then T.check("ANS-310 crédit épuisé reconnu", reply.quota, reply.trouble) end
        end
        T.check("ANS-310 un texte par cause", twice == nil, twice)
        A.new() T.wait(2) use("plain") A.settings { address = "http://service.example/v1" }
        T.check("ANS-311 une adresse extérieure sans https est refusée", has(asked("question").trouble, "https"), last().trouble)
        A.new() T.wait(2) A.settings { address = "http://127.0.0.1:9/v1" }
        T.check("ANS-312 personne au bout", #asked("question").trouble > 0, last().trouble)
        A.new() T.wait(2) use("broken")
        local cut = asked("coupée")
        T.check("ANS-316 une réponse coupée en route : dit, et le début reste", has(cut.text, "Je commence") and #cut.trouble > 0, cut.trouble)
        A.new() T.wait(2) use("slow")
        A.ask("sans fin") T.wait_until(function() return #last().text > 10 end, 900)
        A.stop() T.wait(5)
        T.check("ANS-313 arrêté", not A.state().answering and #last().trouble > 0, last().trouble)
        local settings = read(A.settings_file()) or ""
        T.check("ANS-314 la clé n'est jamais en clair sur le disque", not has(settings, "sk-essai-123") and not has(read(dbg.channel().journal) or "", "sk-essai-123"))
        A.check("api", { address = address, model = "check" })
        T.wait_until(function() local c = A.state().checking; return c and c.over end, 1800)
        T.check("ANS-315 vérifié par une vraie question", A.state().checking and A.state().checking.passed, A.state().checking and A.state().checking.steps[1] and A.state().checking.steps[1].text)
        A.forget_check()
        local function tried(key)
            A.check("api", { address = address, model = "check", key = key })
            T.wait_until(function() local c = A.state().checking; return c and c.over end, 1800)
            A.forget_check()
            return received()[#received()].key
        end
        T.equal("ANS-140 la clé essayée est celle de la fenêtre", tried("une-autre"), "Bearer une-autre")
        T.check("ANS-140 une clé oubliée ne sert plus", tried("") ~= "Bearer sk-essai-123", received()[#received()].key)
        A.settings { enabled = false, other_programs = false } T.wait(3)
        T.check("ANS-148 éteint, rien n'écoute", not dbg.channel().open)
        A.check("api", { address = address, model = "slow", key = "x" })
        T.check("ANS-148 la vérification ouvre la boucle", T.wait_until(function() return dbg.channel().open end, 1800))
        A.forget_check() T.wait(5)
        T.check("ANS-148 abandonnée, elle la referme", not dbg.channel().open)
    end }
end

parts[#parts + 1] = { "Tout est remis", function()
    A.settings { enabled = false, provider = "", other_programs = false, key = "", choice = "api", checked = false, model = "" }
    A.settings { choice = "claude", program = "", checked = false } A.settings { choice = "codex", program = "", checked = false }
    A.new() T.wait(3)
    T.check("ANS-999 éteint, rien n'écoute", not A.state().ready and not dbg.channel().open)
end }

return T.parts(parts)
