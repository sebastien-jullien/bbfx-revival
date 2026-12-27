-- shots.lua — captures des contenus livrés, à regarder avant une livraison.
-- BBFX_SHOTS=dossier existant, BBFX_KIND=templates|demos|presets, BBFX_PART=1/4 pour un quart
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local dir, kind = os.getenv("BBFX_SHOTS"), os.getenv("BBFX_KIND")
local part, parts = (os.getenv("BBFX_PART") or "1/1"):match("(%d+)/(%d+)")
T.run({ { "planche", function()
  local names = {}
  if kind == "templates" then names = dbg.list_files("lua/templates", ".lua")
  elseif kind == "demos" then for _, n in ipairs(dbg.list_files("lua/demos/projects", "_builder.lua")) do table.insert(names, n) end
  else names = dbg.presets() end
  for i, n in ipairs(names) do
    if i % tonumber(parts) == tonumber(part) % tonumber(parts) then
      if kind == "templates" then dbg.open_template(n) elseif kind == "demos" then dbg.open_demo(n)
      else dbg.new(); T.wait(4); dbg.load_preset(n) end
      T.wait(tonumber(os.getenv("BBFX_FRAMES") or 60))
      dbg.screenshot(dir .. "/" .. n .. ".png")
      T.wait(2)
      local im = dbg.image_stats()
      print("IMG", n, im and string.format("%.1f %.0f", im.busy * 100, im.mean) or "rien", table.concat(dbg.load_problems(), " ; "))
    end
  end
  T.check("fin", true)
end } })
