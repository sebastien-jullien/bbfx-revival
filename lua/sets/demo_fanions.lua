-- demo_fanions.lua — le « Texture Set » des Fanions de 2006, avec le moteur seul :
--   bbfx.exe lua/sets/demo_fanions.lua

require 'helpers'
require 'object'
require 'textureset'

bbfx_globals()

print("[demo_fanions] N: next pair of the first set, M: next pair of the second set, S: other set, ESC: quit")

local camera = scene:getRootSceneNode():createChildSceneNode(UID("cam/"))
camera:attachObject(scene:getCamera("MainCamera"))
camera:setPosition(Ogre.Vector3(90, 70, 190))
camera:lookAt(Ogre.Vector3(0, 0, 0), 2)

local cube = Object:fromMesh("cube.mesh")

-- Les couples vont une fois sur deux dans l'un ou l'autre jeu, comme en 2006.
local pairs_of_pictures = {
    { gray = "BumpyMetal.jpg", color = "RustySteel.jpg" },
    { gray = "Chrome.jpg",     color = "Water01.jpg",    factor = -0.6 },
    { gray = "clouds.jpg",     color = "BumpyMetal.jpg", factor = -0.5, rotate = true },
    { gray = "Water01.jpg",    color = "RustySteel.jpg", factor = -3, rotate = true },
}
local halves = { {}, {} }
for i, pair in ipairs(pairs_of_pictures) do table.insert(halves[(i - 1) % 2 + 1], pair) end

local settings = { uscroll = 1 / 60, vscroll = 1 / 90, rspeed = 1 / 150, sweep = "gradient.png", vsweep = 1 / 5 }
local sets = { TextureSet:new(settings, TextureCycle:new(halves[1]), cube), TextureSet:new(settings, TextureCycle:new(halves[2]), cube) }
sets[1]:setSwap(sets[2])
sets[1]:on()
local shown = sets[1]

local function say(set)
    local pair = set.cycle:current()
    print("[demo_fanions] " .. pair.gray .. " / " .. pair.color)
end

local animator, clock = bbfx.Animator.instance(), bbfx.RootTimeNode.instance()
local keys = bbfx.LuaAnimationNode(UID("fanions/"), function()
    if keyboard:wasKeyPressed(110) then sets[1]:next(); say(sets[1]) end       -- N
    if keyboard:wasKeyPressed(109) then sets[2]:next(); say(sets[2]) end       -- M
    if keyboard:wasKeyPressed(115) then shown = shown:swap(); say(shown) end   -- S
end)
keys:addInput("dt")
animator:addNode(clock)
animator:addNode(keys)
animator:addPort(clock, "dt", keys, "dt")
