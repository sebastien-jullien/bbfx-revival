-- studio_nodes.lua — nœuds du catalogue du Studio écrits en Lua
--
-- Le module rend une table : pour chaque type, une fonction qui reçoit le nom du nœud, le
-- crée, l'inscrit dans le graphe et le rend.

require 'temporal_nodes'

local M = {}

local function temporal(class)
    return function(name) return class:new({ name = name })._node end
end

M.LFONode              = temporal(LFONode)
M.RampNode             = temporal(RampNode)
M.DelayNode            = temporal(DelayNode)
M.EnvelopeFollowerNode = temporal(EnvelopeFollowerNode)

--- Regroupe les huit bandes de l'analyseur en graves (20 à 400 Hz), médiums (400 à 6000 Hz) et
--- aigus (au-delà). `smoothing` : 0 suit le son au plus près, 0.99 l'étale longuement.
function M.BandSplitNode(name)
    local groups = { { "low", 0, 2 }, { "mid", 3, 5 }, { "high", 6, 7 } }
    local level = { low = 0, mid = 0, high = 0 }
    local node = bbfx.LuaAnimationNode(name, function(self)
        local keep = math.max(0, math.min(0.99, self:getInput("smoothing"):getValue()))
        for _, g in ipairs(groups) do
            local sum = 0
            for i = g[2], g[3] do sum = sum + self:getInput("band_" .. i):getValue() end
            level[g[1]] = level[g[1]] * keep + sum / (g[3] - g[2] + 1) * (1 - keep)
            self:getOutput(g[1]):setValue(level[g[1]])
        end
    end)
    for i = 0, 7 do node:addInput("band_" .. i) end
    node:addInput("smoothing")
    node:getInput("smoothing"):setValue(0.3)
    for _, g in ipairs(groups) do node:addOutput(g[1]) end
    bbfx.Animator.instance():addNode(node)
    return node
end

--- Point de passage nommé : rend en sortie ce qu'il reçoit. Sert d'entrée ou de sortie à un
--- groupe de nœuds, qu'on rebranche alors en un seul endroit.
function M.SubgraphNode(name)
    local node = bbfx.LuaAnimationNode(name, function(self)
        self:getOutput("out"):setValue(self:getInput("in"):getValue())
    end)
    node:addInput("in")
    node:addOutput("out")
    bbfx.Animator.instance():addNode(node)
    return node
end

return M
