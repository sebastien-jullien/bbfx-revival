-- demo_rtt.lua — rendu dans une texture : la scène, filmée puis projetée sur un écran
--
-- bbfx.renderTexture et bbfx.frameBuffer.
--   ESC : quitter

package.path = "lua/?.lua;" .. package.path

require 'helpers'
require 'object'
require 'effect'

bbfx_globals()

print("=== BBFx Render-to-Texture Demo ===")

Effect.ambient(0.5, 0.5, 0.5)
Effect.bg(Ogre.ColourValue(0.03, 0.03, 0.07))
local light = Object:fromLight(Ogre.Light.LT_POINT, Ogre.ColourValue(1, 1, 1))
light:setPosition(Ogre.Vector3(100, 200, 200))

local head = Object:fromMesh("ogrehead.mesh")
head:setPosition(Ogre.Vector3(-55, 0, 0))

local main = scene:getRootSceneNode():createChildSceneNode(UID("cam/"))
main:attachObject(scene:getCamera("MainCamera"))
main:setPosition(Ogre.Vector3(0, 0, 200))
main:lookAt(Ogre.Vector3(0, 0, 0), 2)

-- Une seconde caméra, placée de l'autre côté, filme la tête dans la texture.
local spy = scene:createCamera("rtt_camera")
spy:setNearClipDistance(1)
local spyNode = scene:getRootSceneNode():createChildSceneNode(UID("cam/"))
spyNode:attachObject(spy)
spyNode:setPosition(Ogre.Vector3(-55, 40, 110))
spyNode:lookAt(Ogre.Vector3(-55, 0, 0), 2)

local target = bbfx.renderTexture.create("demo_rt", 512, 512, { format = "RGBA8", msaa = 0, depthBuffer = true })
assert(target and target.setCamera("rtt_camera"), "render texture unavailable")
print("Render texture: " .. target.getTextureName() .. " (" .. target.getWidth() .. "x" .. target.getHeight() .. ")")

local screen = Object:fromMesh(bbfx.geometry.createPlane("rtt_screen", 90, 90, 1, 1), bbfx.texturedMaterial("demo_rt"))
screen:setPosition(Ogre.Vector3(55, 0, 0))
screen.node:pitch(Ogre.Radian(math.pi / 2))   -- le plan est créé à plat : on le dresse face à la caméra

local frames = 0
local film = bbfx.LuaAnimationNode("rtt_film", function(self)
    head.node:yaw(Ogre.Radian(self:getInput("dt"):getValue() * 0.6))
    target.update()
    frames = frames + 1
    if frames == 30 then
        local r, g, b = bbfx.frameBuffer.getPixel("demo_rt", 256, 256)
        print(string.format("Centre of the texture: (%d, %d, %d)", r, g, b))
        local file = bbfx.userFile("screenshots", ".png")
        if bbfx.frameBuffer.saveToFile(file, "demo_rt") then print("Saved: " .. file) end
    end
end)
film:addInput("dt")
bbfx.Animator.instance():addNode(film)
bbfx.Animator.instance():addPort(bbfx.RootTimeNode.instance(), "dt", film, "dt")
