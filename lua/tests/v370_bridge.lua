-- v370_bridge.lua — un BBFx ouvert aux autres programmes d'IA, pour l'essai du vrai pont (tests/mcp_bridge.py --live)
--
-- BBFX_MEET nomme un dossier : ce script y écrit `open.txt` (l'adresse de canal.json), et s'arrête quand `done.txt` paraît.
-- Une carte est acceptée, sauf si son texte dit « refuse ».
package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'
local meet = os.getenv("BBFX_MEET") or "."
local function read(name) local f = io.open(meet .. "/" .. name, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end

T.run { { "bridge", function()
    dbg.new() T.wait(3) T.ready()
    dbg.assistant.settings { other_programs = true } T.wait(5)
    local channel = dbg.channel()
    T.check("BRG-100 la boucle est ouverte", channel.open)
    local f = assert(io.open(meet .. "/open.tmp", "wb")) f:write(channel.file) f:close()
    os.rename(meet .. "/open.tmp", meet .. "/open.txt")
    local seen = {}
    local over = T.wait_until(function()
        for _, card in ipairs(dbg.cards()) do
            seen[#seen + 1] = card.title
            dbg.card_answer(card.id, not (card.note or ""):find("refuse", 1, true))
        end
        return read("done.txt") ~= nil
    end, 60 * 120)
    T.check("BRG-101 l'essai est allé au bout", over)
    T.check("BRG-102 les cartes se sont affichées ici", #seen == 2, #seen)
    T.check("BRG-103 un nœud posé par l'autre programme", T.exists("from_outside") and T.exists("lua_outside") and not T.exists("never"))
    dbg.assistant.settings { other_programs = false } T.wait(5)
    T.check("BRG-104 refermée, son fichier effacé", not dbg.channel().open and io.open(channel.file, "rb") == nil)
end } }
