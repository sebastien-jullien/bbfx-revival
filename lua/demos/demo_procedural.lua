-- demo_procedural.lua — formes et textures calculées, sans aucun fichier
--
-- bbfx.noise, bbfx.geometry, bbfx.sdf, bbfx.fractals et bbfx.lsystem, montrés dans une scène.
--   ESC : quitter

package.path = "lua/?.lua;" .. package.path

require 'helpers'
require 'object'
require 'effect'

bbfx_globals()

print("=== BBFx Procedural Demo ===")

-- ── Textures ───────────────────────────────────────────────────────────
local cloud = bbfx.noise.generateTexture(256, 256, { kind = "fbm", octaves = 5, seed = 42 })
local mandelbrot = bbfx.fractals.mandelbrot(512, 512,
    { centerX = -0.75, centerY = 0.0, zoom = 1.2, maxIter = 200, colorScheme = "fire" })
local julia = bbfx.fractals.julia(512, 512,
    { cReal = -0.8, cImag = 0.156, zoom = 1.0, maxIter = 200, colorScheme = "ocean" })
print("Textures : " .. table.concat({ cloud, mandelbrot, julia }, ", "))

-- ── Formes ─────────────────────────────────────────────────────────────
local blob = bbfx.sdf.toMesh("demo_blob", function(x, y, z)
    local a = bbfx.sdf.sphere(x, y, z, -0.5, 0, 0, 0.8)
    local b = bbfx.sdf.sphere(x, y, z, 0.5, 0, 0, 0.8)
    return bbfx.sdf.opSmoothUnion(a, b, 0.3)
end, -2, -2, -2, 2, 2, 2, 32)
local tree = bbfx.lsystem.create({
    axiom = "F", rules = { F = "F[+F]F[-F]F" }, iterations = 4, angle = 25.7, step = 1.0,
}).generateMesh("demo_tree")
local shapes = {
    { bbfx.geometry.createPlane("demo_plane", 3, 3, 4, 4), mandelbrot },
    { bbfx.geometry.createSphere("demo_sphere", 1.5, 24, 48), cloud },
    { bbfx.geometry.createTorus("demo_torus", 1.2, 0.45, 24, 48), julia },
    { bbfx.geometry.createCylinder("demo_cylinder", 1, 2.6, 32), mandelbrot },
    { blob },
    { tree },
}

-- ── Scène ──────────────────────────────────────────────────────────────
Effect.ambient(0.35, 0.35, 0.4)
Effect.bg(Ogre.ColourValue(0.03, 0.03, 0.07))
local light = Object:fromLight(Ogre.Light.LT_POINT, Ogre.ColourValue(1, 1, 1))
light:setPosition(Ogre.Vector3(4, 8, 14))
local camera = scene:getRootSceneNode():createChildSceneNode(UID("cam/"))
camera:attachObject(scene:getCamera("MainCamera"))
camera:setPosition(Ogre.Vector3(0, 0, 11))
camera:lookAt(Ogre.Vector3(0, 0, 0), 2)

local turning = {}
for i, shape in ipairs(shapes) do
    local object = Object:fromMesh(shape[1], shape[2] and bbfx.texturedMaterial(shape[2]) or "BaseWhite")
    local column, row = (i - 1) % 3 - 1, i <= 3 and 1 or -1
    object:setPosition(Ogre.Vector3(column * 4, row * 2.2, 0))
    if shape[1] == "demo_plane" then
        object.node:pitch(Ogre.Radian(math.pi / 2))     -- créé à plat : on le dresse face à la caméra
    elseif shape[1] == tree then
        object.node:roll(Ogre.Radian(math.pi / 2))      -- l'arbre pousse vers la droite : on le redresse
        object.node:setScale(Ogre.Vector3(0.045, 0.045, 0.045))
        object:setPosition(Ogre.Vector3(column * 4, -3.8, 0))
    else
        object.node:pitch(Ogre.Radian(0.5))
        table.insert(turning, object)
    end
end

local time = bbfx.RootTimeNode.instance()
local turn = bbfx.LuaAnimationNode("procedural_turn", function(self)
    for _, object in ipairs(turning) do object.node:yaw(Ogre.Radian(self:getInput("dt"):getValue() * 0.5)) end
end)
turn:addInput("dt")
bbfx.Animator.instance():addNode(turn)
bbfx.Animator.instance():addPort(time, "dt", turn, "dt")

print("Ready: 3 textures, " .. #shapes .. " shapes.")
