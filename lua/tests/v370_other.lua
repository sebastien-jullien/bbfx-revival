-- v370_other.lua — le second BBFx de la suite « answers » : ce qui se passe quand BBFx se ferme, bien ou mal
--
-- BBFX_OTHER = « write » : une conversation, puis une fermeture ordinaire ; « read » : la reprend ; « killed » : BBFx s'arrête
-- d'un coup pendant une réponse ; « find » : dit où il trouve Claude Code, sans le lancer. Le premier BBFx relit ce que celui-ci écrit dans BBFX_OTHER_NOTE.
-- BBFX_FAKE_PROGRAM : le faux programme qui répond ; sans lui, une réponse écrite d'avance.
package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'
local A, part = dbg.assistant, os.getenv("BBFX_OTHER")

local function note(text) local f = assert(io.open(os.getenv("BBFX_OTHER_NOTE"), "wb")) f:write(text) f:close() end
local function over() return T.wait_until(function() return not A.state().answering end, 1200) end

local function answers(said)
    local program = os.getenv("BBFX_FAKE_PROGRAM")
    if program then A.settings { enabled = true, warned = true, provider = "claude", choice = "claude", program = program, checked = true }
    else A.play(said) end
end

T.run { { "other", function()
    dbg.new() T.wait(3) T.ready()
    if part == "write" then
        answers { { tool = "nodes", args = {} }, { say = "Le graphe est vide." } }
        A.ask("Que vois-tu ? é") T.wait(2) over()
        note(A.state().id)
    elseif part == "read" then
        local id = (io.open(os.getenv("BBFX_OTHER_NOTE"), "rb") or error("pas de note")):read("a")
        local found = A.list()[1] or {}
        local opened = A.open(id)
        T.wait(3)
        local now = A.state()
        answers { { say = "Oui, je m'en souviens." } }
        A.ask("Tu te souviens ?") T.wait(2) over()
        note(table.concat({ found.id == id and "liste" or "absente", tostring(opened), #now.messages, now.messages[1].text, now.messages[2].text,
                            A.state().asked:find("Le graphe est vide", 1, true) and "redit" or "su", #A.state().messages }, "|"))
    elseif part == "find" then
        note(A.find("claude"))
    elseif part == "killed" then
        A.settings { enabled = true, warned = true, provider = "claude", choice = "claude", program = os.getenv("BBFX_FAKE_PROGRAM"), checked = true }
        A.ask("sans fin")
        local beat = os.getenv("BBFX_FAKE_AGENT") .. ".beat"
        T.wait_until(function() local f = io.open(beat, "rb") if f then f:close() end return f ~= nil end, 3600)
        note(A.state().answering and "en cours" or "arrêtée")
        dbg.crash()
    end
end } }
