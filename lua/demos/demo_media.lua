-- demo_media.lua — vidéo, image, suite d'images, GIF et objet 3D lus par un script
--
-- bbfx.media (vidéo lue par ffmpeg, s'il est installé), bbfx.images, bbfx.sequences, bbfx.models.
--   ESC : quitter

package.path = "lua/?.lua;" .. package.path

require 'helpers'
require 'object'
require 'effect'

bbfx_globals()

print("=== BBFx Media Demo ===")

Effect.ambient(0.4, 0.4, 0.45)
Effect.bg(Ogre.ColourValue(0.03, 0.03, 0.07))
local light = Object:fromLight(Ogre.Light.LT_POINT, Ogre.ColourValue(1, 1, 1))
light:setPosition(Ogre.Vector3(4, 8, 14))
local camera = scene:getRootSceneNode():createChildSceneNode(UID("cam/"))
camera:attachObject(scene:getCamera("MainCamera"))
camera:setPosition(Ogre.Vector3(0, 0, 11))
camera:lookAt(Ogre.Vector3(0, 0, 0), 2)

local moving = {}   -- ce qu'il faut faire avancer à chaque image
local function screen(name, x, y, w, h, texture)
    local object = Object:fromMesh(bbfx.geometry.createPlane(name, w, h, 1, 1), bbfx.texturedMaterial(texture))
    object:setPosition(Ogre.Vector3(x, y, 0))
    object.node:pitch(Ogre.Radian(math.pi / 2))   -- le plan est créé à plat : on le dresse face à la caméra
    return object
end

-- ── Vidéo ──────────────────────────────────────────────────────────────
if bbfx.media.ffmpegAvailable() then
    local clip = bbfx.media.openVideo("resources/video/bombe.ogg", { width = 640, height = 360, fps = 25 })
    if clip.isOpen() then
        clip.setLoop(true); clip.play()
        screen("media_video", -3.4, 2.1, 6, 3.4, clip.getTextureName())
        table.insert(moving, function(dt) clip.update(dt) end)
        print("Video    : " .. clip.getWidth() .. "x" .. clip.getHeight() .. " at " .. clip.getFPS() .. " fps")
    end
else
    print("Video    : ffmpeg is not installed, skipped")
end

-- ── Image ──────────────────────────────────────────────────────────────
local image = bbfx.images.load("resources/materials/textures/BeachStones.jpg")
screen("media_image", 3.4, 2.1, 3.4, 3.4, image.getTextureName())
print("Image    : " .. image.getTextureName())

-- ── Suite d'images et GIF ──────────────────────────────────────────────
local function strip(name, sequence, x)
    sequence.setLoop(true); sequence.play()
    local holder = screen(name, x, -2.1, 3.4, 3.4, sequence.getTextureName())
    local materials = {}
    table.insert(moving, function(dt)
        sequence.update(dt)
        local texture = sequence.getTextureName()
        materials[texture] = materials[texture] or bbfx.texturedMaterial(texture)
        holder.movable:setMaterialName(materials[texture])
    end)
    print(string.format("%-9s: %d images", name, sequence.frameCount()))
end
local frames = bbfx.sequences.loadSequence("resources/sequences/pulse", "frame_%04d.png", 1, 16)
frames.setFPS(16)
strip("sequence", frames, -4)
strip("gif", bbfx.sequences.loadGif("resources/sequences/pulse.gif"), 0)

-- ── Objet 3D ───────────────────────────────────────────────────────────
if bbfx.models.isAvailable() then
    local gem = Object:fromMesh(bbfx.models.import("resources/models/gem.obj").getMeshName(), "BaseWhite")
    gem:setPosition(Ogre.Vector3(4, -2.1, 0))
    gem.node:setScale(Ogre.Vector3(1.5, 1.5, 1.5))
    table.insert(moving, function(dt) gem.node:yaw(Ogre.Radian(dt)) end)
    print("Model    : gem.obj")
end

local play = bbfx.LuaAnimationNode("media_play", function(self)
    for _, advance in ipairs(moving) do advance(self:getInput("dt"):getValue()) end
end)
play:addInput("dt")
bbfx.Animator.instance():addNode(play)
bbfx.Animator.instance():addPort(bbfx.RootTimeNode.instance(), "dt", play, "dt")
print("Ready.")
