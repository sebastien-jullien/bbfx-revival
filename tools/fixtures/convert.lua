-- convert.lua — convertit des fiches de lampes par les fonctions mêmes de l'import ; lancé par build.py.
--
-- BBFX_FIXTURES_IN  : une ligne par fichier, « chemin<tab>marque » (marque vide : celle du fichier).
-- BBFX_FIXTURES_OUT : une ligne par fichier, « ok<tab>chemin<tab>fiche en JSON » ou « no<tab>chemin<tab>raison ».

package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

T.run({ { "fixtures", function()
    local list = assert(io.open(assert(os.getenv("BBFX_FIXTURES_IN"), "BBFX_FIXTURES_IN is not set"), "r"))
    local out = assert(io.open(assert(os.getenv("BBFX_FIXTURES_OUT"), "BBFX_FIXTURES_OUT is not set"), "wb"))
    local count = 0
    for line in list:lines() do
        local path, maker = line:match("^(.-)\t(.*)$")
        local text, why = bbfx.fixtures.convert(path, maker ~= "" and maker or nil)
        -- Ce qui est écrit doit se relire à l'identique.
        if text then
            local again, fault = bbfx.fixtures.check(text)
            if not again then text, why = nil, "does not read back: " .. fault
            elseif again ~= text then text, why = nil, "changes when read back" end
        end
        out:write(text and "ok" or "no", "\t", path, "\t", ((text or why):gsub("%s*[\r\n]+%s*", " ")), "\n")
        count = count + 1
        if count % 50 == 0 then T.wait(1) end
    end
    out:close()
    list:close()
    T.check("converted", count > 0, count .. " files")
end } })
