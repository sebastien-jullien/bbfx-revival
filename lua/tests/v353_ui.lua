-- v353_ui.lua — essais d'interface : clics et saisies simulés par le moteur de tests d'ImGui
local T = require 'tests.harness'

return function()
    dbg.new(); T.wait(4)
    dbg.run_ui_tests()
    T.wait(2)
    local r = {}
    T.wait_until(function() r = dbg.ui_tests_result(); return r.done end, 60000)
    T.check("UIT-001 tous les essais d'interface ont tourné", r.done and r.tested >= 39, r.tested)
    T.check("UIT-002 et passent", #r.failed == 0, table.concat(r.failed, " ; "))
    T.equal("UIT-003 aucune erreur pendant ce temps", #dbg.frame_errors(), 0)
    T.clear()
end
