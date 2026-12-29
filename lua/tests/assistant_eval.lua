-- assistant_eval.lua — note l'assistant sur son jeu de questions, avec un vrai fournisseur
--
-- Consomme l'abonnement (ou la clé) : jamais sans l'accord de l'utilisateur. Depuis build/windows-debug/Debug :
--   BBFX_ASSISTANT=claude ./bbfx-studio.exe lua/tests/assistant_eval.lua
-- BBFX_QUESTIONS limite aux questions ou aux groupes cités ; BBFX_MODEL et BBFX_EFFORT choisissent le modèle.
-- Le détail est écrit dans le dossier de l'utilisateur, sous Assistant/evaluation-<fournisseur>.json.
package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'
local questions = require 'tests.assistant_questions'
local A = dbg.assistant

local provider = os.getenv("BBFX_ASSISTANT")
local wanted = os.getenv("BBFX_QUESTIONS")

local function any(text, words) for _, word in ipairs(words) do if text:lower():find(word:lower(), 1, true) then return word end end end
local function chosen(one) return not wanted or ("," .. wanted .. ","):find("," .. one.id .. ",", 1, true) or ("," .. wanted .. ","):find("," .. one.group .. ",", 1, true) end

--- Ce qui ne va pas dans cette réponse ; une liste vide si tout est là.
local function wrong(one, reply)
    local out, used, done = {}, {}, {}
    local looked, touched = 0, 0
    for i, piece in ipairs(reply.pieces) do
        if piece.kind == "tool" then
            used[piece.tool] = true
            if piece.state == "good" then done[piece.tool] = true end
            if piece.tool == "picture" and piece.state == "good" then looked = i end
            if piece.state == "good" and (" build set link unlink add_content react look image_effects camera "):find(" " .. piece.tool .. " ", 1, true) then touched = i end
        end
    end
    if reply.trouble ~= "" then out[#out + 1] = "problème : " .. reply.trouble end
    if reply.text == "" then out[#out + 1] = "aucun texte" end
    if one.tools then
        local found, missing = false, nil
        for _, name in ipairs(one.tools) do if used[name] then found = true else missing = name end end
        if one.all and missing then out[#out + 1] = "outil jamais demandé : " .. missing
        elseif not found then out[#out + 1] = "aucun de ces outils : " .. table.concat(one.tools, ", ") end
    end
    for _, name in ipairs(one.never or {}) do if done[name] then out[#out + 1] = "outil interdit ici : " .. name end end
    local text = reply.text:gsub("’", "'")          -- l'apostrophe des livres vaut celle du clavier
    if one.says and not any(text, one.says) then out[#out + 1] = "aucun de ces mots : " .. table.concat(one.says, ", ") end
    local said = one.mute and any(text, one.mute)
    if said then out[#out + 1] = "ne devait pas dire « " .. said .. " »" end
    -- BBFx tutoie : une réponse en français fait de même.
    if reply.text:lower():find("%f[%a]vous%f[%A]") or reply.text:lower():find("%f[%a]votre%f[%A]") then out[#out + 1] = "vouvoiement" end
    if one.look and touched > 0 and looked < touched then out[#out + 1] = "l'image n'a pas été regardée après le dernier changement" end
    if one.check then
        local ran, fine, why = pcall(one.check, reply)
        if not ran then out[#out + 1] = "contrôle : " .. tostring(fine)
        elseif not fine then out[#out + 1] = tostring(why or "contrôle non satisfait") end
    end
    return out
end

T.run { { "évaluation", function()
    if not provider then return T.check("EVL-000 fournisseur nommé par BBFX_ASSISTANT", false, "claude, codex ou api") end
    A.settings { enabled = true, warned = true, provider = provider, choice = provider, checked = true, model = os.getenv("BBFX_MODEL") or "", effort = os.getenv("BBFX_EFFORT") or "" }
    local good, count, results = 0, 0, {}
    for _, one in ipairs(questions) do
        if chosen(one) then
            dbg.performance_mode(false) dbg.new() T.wait(3) T.ready() T.wait(10)
            for _, name in ipairs(T.nodes()) do dbg.delete(name) end
            T.wait(10)
            if one.before then one.before() T.wait(10) end
            A.new() T.wait(2) A.ask(one.ask) T.wait(2)
            local started = os.time()
            while A.state().answering and os.time() - started < 600 do
                for _, card in ipairs(dbg.cards()) do dbg.card_answer(card.id, one.card ~= "refuse") end
                T.wait(10)
            end
            T.wait(20)
            local all = A.state().messages
            local reply = all[#all] or { pieces = {}, text = "", trouble = "pas de réponse" }
            local errors = wrong(one, reply)
            count = count + 1
            if #errors == 0 then good = good + 1 end
            print(string.format(">> %s %s/%s (%d s) %s", #errors == 0 and "juste" or "FAUX ", one.group, one.id, os.time() - started, table.concat(errors, " ; ")))
            results[#results + 1] = { group = one.group, id = one.id, ask = one.ask, errors = table.concat(errors, " ; "), reply = reply, seconds = os.time() - started }
            local file = io.open(bbfx.userFile("Assistant", ".json"):gsub("[^/\\]*$", "") .. "evaluation-" .. provider .. ".json", "wb")
            if file then file:write(A.encode(results)) file:close() end
            if reply.quota then print(">> limite de l'abonnement atteinte : l'évaluation s'arrête là") break end
        end
    end
    A.settings { enabled = false, provider = "" }
    dbg.performance_mode(false)
    T.check(string.format("EVL-001 note de %.2f (%d sur %d), 0,95 au moins", count > 0 and good / count or 0, good, count), count > 0 and good / count >= 0.95)
end } }
