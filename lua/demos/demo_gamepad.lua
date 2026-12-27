-- demo_gamepad.lua — la première manette branchée anime une petite scène
--
-- Stick gauche : tourne la tête. Gâchette droite : la déforme. Bouton A : un éclair, avec une vibration si
-- la manette en a une. La manette peut être branchée après le départ.

package.path = "lua/?.lua;" .. package.path
if not require 'studio_only' ('demo_gamepad') then return end

local gamepad = bbfx.gamepad
if gamepad.count() > 0 then
    print("[demo_gamepad] " .. gamepad.getName(0) .. " (" .. gamepad.getType(0) .. ")")
else
    print("[demo_gamepad] No gamepad yet: plug one in at any time.")
end
print("  Left stick    : turn the head")
print("  Right trigger : deform it")
print("  Button A      : a flash of light, with a vibration")

dbg.create("GamepadNode", "pad")
dbg.create("SceneObjectNode", "head")
dbg.set_param("head", "mesh_file", "ogrehead.mesh")

-- Un stick va de -1 à 1 et une gâchette de 0 à 1 ; une rotation se donne en degrés.
local function through(name, from, low, high, node, port)
    dbg.create("MapperNode", name)
    dbg.set(name, "in_min", low < 0 and -1 or 0)
    dbg.set(name, "out_min", low)
    dbg.set(name, "out_max", high)
    dbg.link("pad", from, name, "in")
    dbg.link(name, "out", node, port)
end
through("turn", "leftStickX", -120, 120, "head", "rotation.y")
through("tilt", "leftStickY", -45, 45, "head", "rotation.x")

dbg.create("PerlinFxNode", "perlin")
dbg.link("head", "entity", "perlin", "entity")
through("push", "rightTrigger", 0, 0.3, "perlin", "displacement")

dbg.create("LightNode", "lamp")
dbg.set("lamp", "position.x", 80)
dbg.set("lamp", "position.y", 120)
dbg.set("lamp", "position.z", 200)
through("flash", "buttonA", 1, 4, "lamp", "power")

local down = false
local tick = bbfx.LuaAnimationNode("_demo_gamepad_tick", function()
    local now = gamepad.count() > 0 and gamepad.isPressed(0, 0)
    if now and not down then gamepad.rumble(0, 0.6, 0.9, 120) end
    down = now
end)
tick:addInput("dt")
local animator = bbfx.Animator.instance()
animator:addNode(tick)
animator:addPort(bbfx.RootTimeNode.instance(), "dt", tick, "dt")
