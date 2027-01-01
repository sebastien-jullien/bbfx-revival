-- La salle, ou un film, en relief de points.
local st, stage = require("show").stage("Crowd in Dots", { about = "The room itself becomes a relief of points. Without a camera, a dancer takes its place", colors = { "neon", "gold", "ice", "acid" }, start = { density = 0.6, light = 0.5, deform = 0.4 } })
stage:add("EnvironmentNode", "dark", { surroundings = "studio_neon", strength = 0.2, ambient = { 0.01, 0.01, 0.01 }, floor = "Black Mirror", floor_height = -58, floor_size = 520 })
stage:add("LiveCameraNode", "camera")
-- La même image cinq fois, de plus en plus loin : au milieu ses couleurs, autour celles de la palette.
local places = { { "crowd", 0, 0, 40 }, { "left", -74, -4, -10 }, { "right", 74, -4, -10 }, { "far_left", -140, -8, -70 }, { "far_right", 140, -8, -70 } }
for _, place in ipairs(places) do
    local name = place[1]
    stage:add("GpuParticleNode", name, { count = name == "crowd" and 160000 or 60000, position = { place[2], place[3], place[4] }, shape = "linked picture", birth = "shape", shape_size = 190, life = 0, speed = 0, leave_out = 0.05, flow_size = 40, look = "points", opacity = 1, drag = 4, hold = 1, color_by = name == "crowd" and "shape" or "chance" })
    st:link("camera.texture_ready", name .. ".material_source")
end
-- Derrière, un mur de lampes.
stage:add("SwarmNode", "wall", { mesh = "cube.mesh", layout = "wall", count = 1152, columns = 48, size = 520, copy_size = 4, position = { 0, 20, -190 }, moves = "size", order = "columns", material = "Matter/Matte Black", glow_moves = 3, variety = 0 })
stage:add("ShotNode", "view", { kind = "orbit", radius = 190, angle = -28, turn = 56, height = 10, look = { 0, 0, 0 }, lens = 48, beats = 32, after = "back and forth", ease = "smooth", punch_size = 0.08, wobble = 0.15 })
st:hit("music.kick", "controls.energy", "view.punch", 1.4)
st:drive("controls.energy", "wall.sound", 1.4)
st:drive("controls.speed", "view.turn", 56, 28)              -- le tour s'allonge des deux côtés, sans jamais voir les silhouettes par la tranche
st:drive("controls.speed", "view.angle", -28, -14)
st:drive("controls.camera", "view.radius", -130, 245)
st:drive("controls.light", "wall.glow", 3)
for _, place in ipairs(places) do
    local name = place[1]
    st:drive("controls.energy", name .. ".sound", 2)
    st:drive("controls.speed", name .. ".flow_speed", 2)
    st:drive("controls.density", name .. ".point_size", 5, 1)
    st:drive("controls.light", name .. ".glow", name == "crowd" and 3 or 1.6, 0.1)
    st:drive("controls.deform", name .. ".relief", 0.8, 0.1)
    st:drive("controls.deform", name .. ".flow", 26)
    st:hit("music.snare", "controls.surprise", name .. ".blow", 2)
end
st:tint("colors.main", "left.color", "right.color", "far_left.second", "far_right.second", "wall.color")
st:tint("colors.accent", "far_left.color", "far_right.color", "left.second", "right.second", "wall.second")
return st:pack("Scenes", { "points", "camera", "relief", "crowd" })
